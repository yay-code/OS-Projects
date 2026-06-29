#include "utils.h"

// Global shared memory variable
shared_data* shm;

// Custom handler for trimming a string of its leading and trailing whitespaces
void trim_string(char *str) {
    char *start = str;
    while (*start == ' ' || *start == '\t') {
        start++;
    }

    char *end = str + strlen(str) - 1;
    while (end >= str && (*end == ' ' || *end == '\t')) {
        end--;
    }

    ssize_t str_len = end - start + 1;
    memmove(str, start, str_len);
    str[str_len] = '\0';
}

// Parses the raw user CLI string to a refined 2d array (array of words i.e. a single command)
int parse_input(char *input, char cmd[MAX_WORDS][MAX_WORD_SIZE]) {
    int word_count = 0;
    char *temp1 = NULL;
    char *word = strtok_r(input, " ", &temp1);

    while (word) {
        trim_string(word);
        strncpy(cmd[word_count], word, MAX_WORD_SIZE-1);
        cmd[word_count][MAX_WORD_SIZE-1] = '\0';
        word_count++;
        word = strtok_r(NULL, " ", &temp1);
    }

    return word_count;
}


void launch(char command[MAX_WORDS][MAX_WORD_SIZE]) {
    char job_name[MAX_WORD_SIZE];
    if (strncmp(command[1], "./", 2) == 0) strncpy(job_name, command[1] + 2, MAX_WORD_SIZE - 1);
    else strncpy(job_name, command[1], MAX_WORD_SIZE - 1);
    job_name[MAX_WORD_SIZE - 1] = '\0';

    int job_pid = fork();
    if (job_pid < 0) {
        perror("fork failed");
        exit(1);
    }

    if (job_pid == 0) {
        execl(command[1], command[1], (char *)NULL);
        perror("execl failed");
        _exit(1);
    } else {

        struct job job;
        job.pid = job_pid;
        strncpy(job.name, job_name, MAX_WORD_SIZE - 1);
        job.name[MAX_WORD_SIZE - 1] = '\0';

        sem_wait(&shm->mutex);

        job.history_idx = shm->job_counter;
        shm->job_counter++;
        enqueue(job);
        shm->history_arr[job.history_idx].pid = job.pid;
        strncpy(shm->history_arr[job.history_idx].name, job_name, MAX_WORD_SIZE - 1);
        shm->history_arr[job.history_idx].name[MAX_WORD_SIZE - 1] = '\0';
        shm->history_arr[job.history_idx].completion_slices = 0;
        shm->history_arr[job.history_idx].waiting_slices = 0;
        shm->history_arr[job.history_idx].is_completed = 0;

        sem_post(&shm->mutex);
    }
}


void create_shared_memory() {
    // First, unlink any existing shared memory object
    shm_unlink("/shell_scheduler_shm");
    
    int fd = shm_open("/shell_scheduler_shm", O_CREAT | O_RDWR, 0600);
    if (fd == -1) {
        perror("shm_open");
        exit(1);
    }

    if (ftruncate(fd, sizeof(shared_data)) == -1 ){
        perror("ftruncate");
        close(fd);
        shm_unlink("/shell_scheduler_shm");
        exit(1);
    }

    shm = mmap(NULL, sizeof(shared_data), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shm == MAP_FAILED) {
        perror("mmap");
        close(fd);
        shm_unlink("/shell_scheduler_shm");
        exit(1);
    }
    
    close(fd);
    
    // Initialize the shared memory
    memset(shm, 0, sizeof(shared_data));
    sem_init(&shm->mutex, 1, 1); 
    
    // Global shm is set in this function
}


void display_stats(int tslice) {
    printf("\nScheduler Summary =>");
    printf("\n%-20s  %-15s  %-20s %-20s %-20s", "Name", "PID", "Completion Time", "Waiting Time", "Status");
    for (int i = 0; i < shm->job_counter; i++) {
        struct job_history j = shm->history_arr[i];
        printf("\n%-20s  %-15d  %-17d %-2s %-17d %-2s %-20s", j.name, j.pid, (tslice*j.completion_slices), "ms", (tslice*j.waiting_slices), "ms", j.is_completed? "completed" : "stopped");
    }
}


void exit_shell(int scheduler_pid, int tslice) {
    sem_wait(&shm->mutex);
    shm->exit = 1;
    sem_post(&shm->mutex);

    waitpid(scheduler_pid, NULL, 0);
    
    sem_wait(&shm->mutex);
    display_stats(tslice);
    sem_post(&shm->mutex);

    sem_destroy(&shm->mutex);
    munmap(shm, sizeof(shared_data));
    shm_unlink("/shell_scheduler_shm");
    return;
}

static void handle_children(int signum) {
    (void)signum;  // unused parameter
    int status;
    pid_t pid;

    // Reap all finished children (non-blocking)
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Use semaphore to safely access shared memory
        sem_wait(&shm->mutex);
        
        // Loop through history array and mark completed
        for (int i = 0; i < shm->job_counter; i++) {
            if (shm->history_arr[i].pid == pid) {
                shm->history_arr[i].is_completed = 1;
                break;
            }
        }
        
        sem_post(&shm->mutex);
    }
}




int main(int args, char* argv[]) {
    if (args != 3) {
        printf("Incorrect number of arguements provided\n");
        return 1;
    }

    char input[MAX_CHARS];
    char command[MAX_WORDS][MAX_WORD_SIZE];

    create_shared_memory();

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_children;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP; // ignore stop/continue signals
    sigaction(SIGCHLD, &sa, NULL);


    int ncpu = atoi(argv[1]);
    int tslice = atoi(argv[2]);

    if (ncpu <= 0 || tslice <= 0) { 
        printf("Invalid Values\n"); 
        return 1; 
    }

    int scheduler_pid = fork();
    if (scheduler_pid < 0) {
        perror("Scheduler process fork failed");
        exit(1);
    }
    if (scheduler_pid == 0) {
        execl("./scheduler", "scheduler", argv[1], argv[2], (char *)NULL);
        perror("execl failed");
        exit(1);
    }
    
    while (1) {
        printf(">> Simple Shell: ~$ ");
        if (fgets(input, sizeof(input), stdin) == NULL) break;
        input[strcspn(input, "\n")] = '\0';
        
        trim_string(input);
        if (input[0] == '\0') continue;

        int num_words = parse_input(input, command);
        if (num_words == 0) continue;

        if ((strcmp(command[0], "submit") == 0) && (num_words == 2)) { 
            launch(command);
        } else if ((strcmp(command[0], "exit") == 0) && (num_words == 1)) {
            exit_shell(scheduler_pid, tslice);
            break;
        } else {
            printf("Invalid Command!\n");
        }
    }

    return 0;
}
