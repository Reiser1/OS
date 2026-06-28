#ifndef SORT_H
#define SORT_H

#include <pthread.h>

/* Struct to hold shared sorting data */
typedef struct {
    int* A;
    int n;
    int totalSwaps;
    int t1_swaps;
    int t2_swaps;
    int t1_turn;
    int done_t1;
    int done_t2;
    int exited_t1;
    int exited_t2;
    int isSorted;
    int iteration;
    pthread_mutex_t mutex;
    pthread_cond_t cond_t1;
    pthread_cond_t cond_t2;
    pthread_cond_t cond_main;
} SortData;

/* Struct to pass thread arguments */
typedef struct {
    SortData* shared;
    int isT1;
} ThreadArgs;

/* sort() function declaration */
void* sort(void* arg);

#endif
