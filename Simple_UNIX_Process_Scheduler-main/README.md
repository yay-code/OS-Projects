# OS-Assignment-3

## Team Member Names
- Dhruv Agarwal (2024187)
- Akshit K Bansal (2024058)

**Group Number:** 18  

---

## Contributions
- Approach was discussed and work was equally divided between the 2 group members.  
- All the files with code written were checked and written by both of the members.  

---

## 1. Objective
Implement a simplified **Round-Robin Process Scheduler** on UNIX using **POSIX shared memory**, **semaphores**, and **signals**. The system schedules user-submitted jobs fairly in fixed time slices, with consistent state tracked in shared memory shared between the shell and scheduler.

---

## 2. System Overview

### Components (as implemented)
- **SimpleShell**
  - CLI for `submit ./job` and `exit`.
  - On submit: `fork()` job → **immediately `SIGSTOP`** the child → enqueue into shared memory.
  - Installs **`SIGCHLD` handler** to detect job termination and mark it completed in shared memory.
- **SimpleScheduler**
  - Round-robin daemon: dequeues up to `NCPU` jobs, sends `SIGCONT`, sleeps for `TSLICE` ms, then `SIGSTOP`s unfinished jobs and requeues them.
  - Updates **waiting** and **completion** slices each cycle in shared memory.
- **Shared Memory** (`/shell_scheduler_shm`)
  - Circular **job queue** (PIDs, names, history indices).
  - **Job history** array (waiting/completion slices, completion flag).
  - Control fields: `head/tail/count`, `job_counter`, and `exit` flag.
- **Semaphore** (`shm->mutex`)
  - A single POSIX semaphore protecting **every** enqueue/dequeue and history update (both shell and scheduler respect it).

---

## 3. Execution Flow (end-to-end)

### Step 1 — Start
- Shell creates shared memory, initializes semaphore, forks **scheduler** (`execl("./scheduler", ...)`).

### Step 2 — Submit
- User: `submit ./job_name`.
- Shell `fork()`s job and **immediately `SIGSTOP`s** it (belt-and-suspenders; jobs also include `dummy_main.h`).
- Shell `sem_wait()` → enqueue job (PID, name, history idx) → init history (0 slices, `is_completed=0`) → `sem_post()`.

### Step 3 — Schedule
- Scheduler loop:
  1. If `exit` flag set and all jobs completed → exit.
  2. Dequeue up to `NCPU` jobs (under semaphore).
  3. `SIGCONT` each to run for **`TSLICE`** ms.
  4. Sleep for `TSLICE`.
  5. Under semaphore:
     - Increment **waiting slices** for all still-queued jobs.
     - For each ran job:
       - If **not completed** (checked via history flag set by shell), `SIGSTOP` and **requeue**; add **completion slice**.
       - If completed, **do not** requeue.

### Step 4 — Completion Detection (Shell)
- The shell’s `SIGCHLD` handler runs on job exit:
  - `while ((pid = waitpid(-1, &status, WNOHANG)) > 0) { … }`
  - Under semaphore: locate matching history entry by PID and set **`is_completed = 1`**.
  - This makes the scheduler skip that job next cycle.

### Step 5 — Exit
- User: `exit`.
- Shell sets `shm->exit = 1`, waits for scheduler to terminate, then prints **Name, PID, Completion Time, Waiting Time, Status**.
- Cleanup: `sem_destroy`, `munmap`, `shm_unlink`.

---

## 4. `dummy_main.h` — Role and How It Works
- **Purpose:** Guarantee every job **starts paused** so the scheduler controls first execution.
- **Mechanism in code:**  
  - Redefines `main` → `dummy_main` via `#define main dummy_main`.  
  - Provides a real `main` that does `raise(SIGSTOP)` **before** calling `dummy_main(argc, argv)`.  
- **Effect:** Even if the shell’s safety `SIGSTOP` is missed, the job self-stops at entry. Scheduler later resumes it with `SIGCONT`.

---

## 5. Synchronization & IPC (specific to this code)
- **Shared memory:** single segment `/shell_scheduler_shm` holds queue, history, and control fields accessed by **both** processes.
- **Semaphore (`shm->mutex`):** every enqueue/dequeue and every history update (including from the **SIGCHLD handler**) is wrapped in `sem_wait`/`sem_post` to prevent races.
- **Signals:**
  - **`SIGCONT`/`SIGSTOP` (scheduler):** implement preemption per time slice and requeueing.
  - **`SIGCHLD` (shell):** reaps jobs with `waitpid(-1, WNOHANG)` and sets `is_completed=1` in shared memory to inform the scheduler.

---

## 6. Scheduling Summary
- Up to `NCPU` jobs run concurrently per round.
- Each gets `TSLICE` ms; unfinished jobs are preempted and requeued.
- **Waiting** and **completion** slices accumulated per job (used for final stats).
- Loop ends when **all jobs** are marked completed and/or the shell requests exit.

---

## 7. Reliability Notes
- Deterministic start control via `dummy_main.h` + shell’s immediate `SIGSTOP`.
- No busy-wait: completion is signal-driven (`SIGCHLD`).
- Robust teardown: scheduler exits via shared `exit` flag; shell prints stats and frees all IPC resources.



## Github Repo Link
[https://github.com/dhruv-agarwal-cse/Simple_UNIX_Shell](https://github.com/dhruv-agarwal-cse/Simple_UNIX_Process_Scheduler)
