#include "utils.h"
#define MS 1000

// Global shared memory variable
shared_data* shm;

void access_shared_memory() {
    int fd = shm_open("/shell_scheduler_shm", O_RDWR, 0600);
    if (fd == -1) {
        perror("shm_open");
        exit(1);
    }

    shm = mmap(NULL, sizeof(shared_data), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shm == MAP_FAILED) {
        perror("mmap");
        close(fd);
        exit(1);
    }
    close(fd);
    
    // Global shm is set in this function
}


void update_job_history(struct job j, int c_slices, int w_slices) {
    shm->history_arr[j.history_idx].completion_slices += c_slices;
    shm->history_arr[j.history_idx].waiting_slices += w_slices;
    return;
}


int main(int argc, char** argv) {
    int ncpu = atoi(argv[1]);
    int tslice = atoi(argv[2]);

    access_shared_memory();

    while (1) {
        sem_wait(&shm->mutex);
        int job_count = shm->count;
        int exit_flag = shm->exit;
        sem_post(&shm->mutex);

        if (exit_flag) break;
        if (job_count == 0) {
            usleep(tslice*MS);
            continue;
        }

        struct job running_jobs[ncpu];
        int running_job_count = ncpu<job_count?ncpu:job_count;

        sem_wait(&shm->mutex);
        for (int i = 0; i < running_job_count; i++) {
            running_jobs[i] = dequeue();
        }
        sem_post(&shm->mutex);

        for (int i = 0; i < running_job_count; i++) {
            kill(running_jobs[i].pid, SIGCONT);
        }

        usleep(tslice*MS);

        sem_wait(&shm->mutex);

        int remaining_job_count = (job_count-running_job_count);
        for (int i = 0; i < remaining_job_count; i++) {
            int queue_idx = (shm->head + i) % MAX_JOBS;
            update_job_history(shm->queue[queue_idx], 0, 1);
        }

        for (int i = 0; i < running_job_count; i++) {
            struct job j = running_jobs[i];
            
            if (shm->history_arr[j.history_idx].is_completed != 1) {
                kill(running_jobs[i].pid, SIGSTOP);
                enqueue(j);
            }
            update_job_history(j, 1, 0);
        }

        sem_post(&shm->mutex);
    }
    munmap(shm, sizeof(shared_data));
    return 0;

}
