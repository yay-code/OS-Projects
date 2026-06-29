# OS-Assignment-5 (Parallel For and Lambda Demonstration)

## Team Member Names
- Dhruv Agarwal (2024187)
- Akshit K Bansal (2024058)

**Group Number:** 18

---

## Contributions
- The approach and logic were mutually discussed and planned.
- Code implementation, debugging, and testing were carried out jointly by both members.
- Final review and documentation were completed collaboratively.

---

## Overview
This project demonstrates the implementation of parallel loop execution in C++ using POSIX threads along with lambda function usage.  
The code contains two overloaded `parallel_for` functions that support both one-dimensional and two-dimensional parallel looping.  
Additionally, the project includes lambda demonstration code showing capture methods and function passing.

---

## Core Components

### 1. `parallel_for(int low, int high, std::function<void(int)> && lambda, int numThreads)`
- Divides a single loop range into chunks assigned to separate threads.
- Uses `pthread_create()` for thread creation and `pthread_join()` for synchronization.
- Executes remaining iterations (if not evenly divisible) sequentially in the main thread itself.
- Measures execution time using `gettimeofday()`.

### 2. `parallel_for(int low1, int high1, int low2, int high2, std::function<void(int,int)> && lambda, int numThreads)`
- Supports nested loop parallelization.
- Parallelizes the outer loop while the inner loop runs inside each thread.
- Handles leftover iterations sequentially in the main thread itself.
- Displays total execution time.

### 3. Lambda Demonstration
- Shows how lambda expressions can be passed as function parameters using r-value references.
- Demonstrates variable capture by value and by reference.

---

## Thread Arguments Structure
```cpp
void *thread_func1(void *ptr) { 
  thread_args1 *t = (thread_args1*)ptr; 
  for (int i = t->low; i < t->high; ++i) { 
    t->lambda(i); 
  }
  return nullptr; 
}
```

```cpp
void *thread_func2(void *ptr) { 
  thread_args2 *t = (thread_args2*)ptr; 
  for (int i = t->low1; i < t->high1; ++i) { 
    for (int j = t->low2; j < t->high2; ++j) { 
        t->lambda(i,j);
    }
  }
  return nullptr; 
}

```

---

## Github Repo Link
https://github.com/dhruv-agarwal-cse/Simple-UNIX-Multithreader



