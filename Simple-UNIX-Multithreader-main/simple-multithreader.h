#include <iostream>
#include <list>
#include <functional>
#include <stdlib.h>
#include <cstring>
#include <sys/time.h>
#include <pthread.h> // Required for pthread types & functions
#include <algorithm> //Required for std::min

int user_main(int argc, char **argv);

typedef struct {
  int low;
  int high;
  std::function<void(int)> lambda;
} thread_args1;

typedef struct {
  int low1;
  int high1;
  int low2;
  int high2;
  std::function<void(int,int)> lambda;
} thread_args2;


void *thread_func1(void *ptr) { 
  thread_args1 *t = (thread_args1*)ptr; 
  for (int i = t->low; i < t->high; ++i) { 
    t->lambda(i); 
  }
  return nullptr; 
}


void *thread_func2(void *ptr) { 
  thread_args2 *t = (thread_args2*)ptr; 
  for (int i = t->low1; i < t->high1; ++i) { 
    for (int j = t->low2; j < t->high2; ++j) { 
        t->lambda(i,j);
    }
  }
  return nullptr; 
}


void parallel_for(int low, int high, std::function<void(int)> && lambda, int numThreads) { 
  struct timeval start; 
  struct timeval end; 

  if (gettimeofday(&start, NULL) != 0) { 
    perror("Time cannot be retrieved"); 
    exit(1); 
  }

  int total = high - low;
  int chunk = (total + numThreads - 1) / numThreads; // Because total may not be divisible by numThreads so leftover iterations will be counted as a separate chunk

  pthread_t tid[numThreads];
  thread_args1 args[numThreads];
  
  for (int i = 0; i < numThreads - 1; ++i) { // Creating numThreads-1 threads, main thread will do the last chunk
    args[i].low  = low + i*chunk; 
    args[i].high = std::min( (low + (i+1)*chunk), high ); // To avoid going out of bounds
    args[i].lambda = lambda;

    if (args[i].low < args[i].high) { // Skipping empty chunks
      if (pthread_create(&tid[i], NULL, thread_func1, (void*) &args[i]) != 0) { 
        perror("Thread could not be created"); 
        exit(1);
      }
    }
  }

  // main thread executing the last chunk
  args[numThreads - 1].low  = low + (numThreads - 1)*chunk;
  args[numThreads - 1].high = std::min(low + numThreads*chunk, high);
  args[numThreads - 1].lambda = lambda;

  if (args[numThreads - 1].low < args[numThreads - 1].high) {
    thread_func1((void*)&args[numThreads - 1]);
  }

  // Waiting for other threads to finish
  for (int i = 0; i < numThreads - 1; ++i) { 
    if (args[i].low < args[i].high) {
      if (pthread_join(tid[i], NULL) != 0) { 
        perror("Thread could not be joined"); 
        exit(1); 
      }
    }
  }

  if (gettimeofday(&end,NULL) != 0) { 
    perror("Time cannot be retrieved"); 
    exit(1); 
  }

  double start_ms = start.tv_sec * 1000.0 + start.tv_usec / 1000.0;
  double end_ms   = end.tv_sec   * 1000.0 + end.tv_usec   / 1000.0;
  std::cout << "Execution time: "<< end_ms - start_ms << "ms" << std::endl; 
}


void parallel_for(int low1, int high1, int low2, int high2, std::function<void(int,int)> && lambda, int numThreads) { 
  struct timeval start; 
  struct timeval end; 

  if (gettimeofday(&start,NULL) != 0) { 
    perror("Time cannot be retrieved"); 
    exit(1); 
  }

  int total = high1 - low1;
  int chunk = (total + numThreads - 1) / numThreads; // Because total may not be divisible by numThreads so leftover iterations will be counted as a separate chunk

  pthread_t tid[numThreads];
  thread_args2 args[numThreads];


  for (int i = 0; i < numThreads - 1; ++i) { 
    args[i].low1  = low1 + i*chunk; 
    args[i].high1 = std::min(low1 + (i+1)*chunk, high1); // To avoid going out of bounds
    args[i].low2  = low2; 
    args[i].high2 = high2; 
    args[i].lambda = lambda; 

    if (args[i].low1 < args[i].high1) {
      if (pthread_create(&tid[i], NULL, thread_func2, (void*)&args[i]) != 0) { 
        perror("Thread cannot be created"); 
        exit(1); 
      }
    }
  }

  int last = numThreads - 1;
  args[numThreads - 1].low1  = low1 + last*chunk;
  args[numThreads - 1].high1 = std::min(low1 + (last+1)*chunk, high1);
  args[numThreads - 1].low2  = low2;
  args[numThreads - 1].high2 = high2;
  args[numThreads - 1].lambda = lambda;

  if (args[last].low1 < args[last].high1) {
    thread_func2((void*)&args[last]);
  }

  for(int i = 0; i < numThreads - 1; ++i ){ 
    if (args[i].low1 < args[i].high1) {
      if (pthread_join(tid[i],NULL) != 0) {
        perror("Thread cannot be joined"); 
        exit(1); 
      }
    }
  }

  if (gettimeofday(&end,NULL) != 0) { 
    perror("Time cannot be retrieved"); 
    exit(1); 
  }

  double start_ms = start.tv_sec * 1000.0 + start.tv_usec / 1000.0;
  double end_ms   = end.tv_sec   * 1000.0 + end.tv_usec   / 1000.0;
  std::cout << "Execution time: " << (end_ms - start_ms) << "ms" << std::endl; 
}


void demonstration(std::function<void()> && lambda) {
  lambda();
}


int main(int argc, char **argv) {
  /* 
   * Declaration of a sample C++ lambda function
   * that captures variable 'x' by value and 'y'
   * by reference. Global variables are by default
   * captured by reference and are not to be supplied
   * in the capture list. Only local variables must be 
   * explicity captured if they are used inside lambda.
   */
  int x=5,y=1;
  // Declaring a lambda expression that accepts void type parameter
  auto /*name*/ lambda1 = /*capture list*/[/*by value*/ x, /*by reference*/ &y](void) {
    /* Any changes to 'x' will throw compilation error as x is captured by value */
    y = 5;
    std::cout<<"====== Welcome to Assignment-"<<y<<" of the CSE231(A) ======\n";
    /* you can have any number of statements inside this lambda body */
  };
  // Executing the lambda function
  demonstration(lambda1); // the value of x is still 5, but the value of y is now 5

  int rc = user_main(argc, argv);
 
  auto /*name*/ lambda2 = [/*nothing captured*/]() {
    std::cout<<"====== Hope you enjoyed CSE231(A) ======\n";
    /* you can have any number of statements inside this lambda body */
  };
  demonstration(lambda2);
  return rc;
}

#define main user_main
