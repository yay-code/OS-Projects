#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <semaphore.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <signal.h>
#include <errno.h>

#define MAX_JOBS 150
#define MAX_CHARS 150
#define MAX_WORDS 30
#define MAX_WORD_SIZE 50

struct job {
    int pid;
    char name[MAX_WORD_SIZE];
    int history_idx;
};

struct job_history {
    int pid;
    char name[MAX_WORD_SIZE];
    int completion_slices;
    int waiting_slices;
    int is_completed;
};

typedef struct {
    // Jobs Queue
    struct job queue[MAX_JOBS];
    int head, tail;
    int count;

    // Job History
    struct job_history history_arr[MAX_JOBS];
    int job_counter;

    int exit; // exit flag: 1 if shell has to exit, 0 otherwise
    sem_t mutex;
} shared_data;

// Global shared memory pointer
extern shared_data* shm;

// Enqueue and Dequeue helpers( will be called under sem_wait() )
static inline void enqueue(struct job j) {
    if (shm->count == MAX_JOBS) return;
    shm->queue[shm->tail] = j;
    shm->tail = (shm->tail + 1) % MAX_JOBS;
    shm->count++;
    return;
}

static inline struct job dequeue(void) {
    struct job empty_job = {0};
    if (shm->count == 0) return empty_job;
    
    struct job job = shm->queue[shm->head];
    shm->head = (shm->head + 1) % MAX_JOBS;
    shm->count--;
    return job; 
}