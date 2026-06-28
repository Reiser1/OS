
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "sort.h"
#include "output.h"

int main(int argc, char* argv[]) {
    FILE* file;
    int num = 0, count = 0, i;
    pthread_t t1, t2;                    /* Thread identifiers */
    SortData data;                       /* Shared data structure for threads */
    ThreadArgs args1, args2;             /* Arguments passed to threads */
    int* A;                              /* Dynamic array to hold input values */
    char filename[256];                 /* Holds file name with .txt appended */

    /* Check for input argument */
    if (argc < 2) {
        printf("Usage: %s ToSort\n", argv[0]);
        return 1;
    }

    /* Form filename from input argument */
    snprintf(filename, sizeof(filename), "%s.txt", argv[1]);
    file = fopen(filename, "r");
    if (file == NULL) {
        perror("Error opening file");
        return 1;
    }

    /* Count number of integers in file */
    while (fscanf(file, "%d", &num) == 1) {
        count++;
    }

    /* Allocate memory for array */
    A = (int*) malloc(sizeof(int) * count);
    if (A == NULL) {
        perror("Memory allocation failed");
        fclose(file);
        return 1;
    }

    /* Read integers into array */
    rewind(file);
    for (i = 0; i < count; i++) {
        fscanf(file, "%d", &A[i]);
    }
    fclose(file);

    /* Initialize shared data */
    data.A = A;
    data.n = count;
    data.totalSwaps = 0;
    data.t1_swaps = 0;
    data.t2_swaps = 0;
    data.t1_turn = 1;
    data.done_t1 = 0;
    data.done_t2 = 0;
    data.exited_t1 = 0;
    data.exited_t2 = 0;
    data.iteration = 1;
    data.isSorted = 0;

    pthread_mutex_init(&data.mutex, NULL);         /* Initialize mutex */
    pthread_cond_init(&data.cond_t1, NULL);        /* Initialize condition vars */
    pthread_cond_init(&data.cond_t2, NULL);
    pthread_cond_init(&data.cond_main, NULL);

    /* Prepare thread arguments */
    args1.shared = &data;
    args1.isT1 = 1;
    args2.shared = &data;
    args2.isT1 = 0;

    /* Create threads */
    pthread_create(&t1, NULL, sort, &args1);
    pthread_create(&t2, NULL, sort, &args2);

    /* Wait for both threads to exit */
    pthread_mutex_lock(&data.mutex);
    while (!(data.exited_t1 && data.exited_t2)) {
        pthread_cond_wait(&data.cond_main, &data.mutex);
    }
    pthread_mutex_unlock(&data.mutex);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    /* Output final sorted result and statistics */
    output(A, data.n, data.t1_swaps, data.t2_swaps, data.totalSwaps, t1, t2);

    free(A);  /* Free allocated memory */
    return 0;
}