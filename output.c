
#include <stdio.h>
#include <pthread.h>
#include "output.h"

/* Function to print sorted array and swap results */
void output(int* A, int n, int t1_swaps, int t2_swaps, int totalSwaps, pthread_t t1_id, pthread_t t2_id) {
    int i;

    printf("\nThread 1 ID: %lu\n", (unsigned long)t1_id);
    printf("Swaps: %d\n", t1_swaps);

    printf("\nThread 2 ID: %lu\n", (unsigned long)t2_id);
    printf("Swaps: %d\n", t2_swaps);

    printf("\nTotal Swaps: %d\n", totalSwaps);

    printf("\nSorted Array:\n");
    printf("A = (");
    for (i = 0; i < n; i++) {
        if (i == n - 1) {
            printf("%d", A[i]);
        } else {
            printf("%d, ", A[i]);
        }
    }
    printf(")\n");
}
