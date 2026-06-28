
#ifndef OUTPUT_H
#define OUTPUT_H

#include <pthread.h>

/* Output() function declaration */
void output(int* A, int n, int t1_swaps, int t2_swaps, int totalSwaps, pthread_t t1_id, pthread_t t2_id);

#endif
