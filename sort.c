
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "sort.h"

/*
 * Thread function for parallel sorting using even-odd transposition sort.
 * Each thread alternates between sorting even and odd indexed pairs.
 */
void* sort(void* arg) {
    ThreadArgs* args = (ThreadArgs*) arg;      /* Cast input argument to ThreadArgs */
    SortData* data = args->shared;             /* Shared data structure */
    int isT1 = args->isT1;                     /* 1 if thread is T1, 0 if T2 */
    int i, local_swaps;                        /* Loop counter and local swap counter */

    while (1) {
        pthread_mutex_lock(&data->mutex);      /* Lock mutex for shared data */

        /* Check if sorting is already complete */
        if (data->isSorted) {
            pthread_mutex_unlock(&data->mutex);
            break;
        }

        /*
         * Wait until it is this thread's turn.
         * If the other thread has exited, exit as well.
         */
        while ((isT1 && !data->t1_turn) || (!isT1 && data->t1_turn)) {
            if ((isT1 && data->exited_t2) || (!isT1 && data->exited_t1)) {
                pthread_mutex_unlock(&data->mutex);
                pthread_exit(NULL);
            }

            /* Wait for the appropriate condition variable */
            pthread_cond_wait(isT1 ? &data->cond_t1 : &data->cond_t2, &data->mutex);

            /* Recheck if sorted after waking up */
            if (data->isSorted) {
                pthread_mutex_unlock(&data->mutex);
                break;
            }
        }

        /* Recheck if sorting completed between turns */
        if (data->isSorted) {
            pthread_mutex_unlock(&data->mutex);
            break;
        }

        local_swaps = 0;   /* Reset local swap count for this pass */

        /*
         * Perform sorting:
         * T1 handles even indexed pairs (0,1), (2,3), ...
         * T2 handles odd indexed pairs (1,2), (3,4), ...
         */
        if (isT1) {
            for (i = 0; i < data->n - 1; i += 2) {
                if (data->A[i] > data->A[i + 1]) {
                    int temp = data->A[i];
                    data->A[i] = data->A[i + 1];
                    data->A[i + 1] = temp;
                    local_swaps++;
                }
            }
            data->t1_swaps += local_swaps;
            data->done_t1 = (local_swaps == 0);  /* Mark if done */
        } else {
            for (i = 1; i < data->n - 1; i += 2) {
                if (data->A[i] > data->A[i + 1]) {
                    int temp = data->A[i];
                    data->A[i] = data->A[i + 1];
                    data->A[i + 1] = temp;
                    local_swaps++;
                }
            }
            data->t2_swaps += local_swaps;
            data->done_t2 = (local_swaps == 0);  /* Mark if done */
        }

        data->totalSwaps += local_swaps;   /* Accumulate total swaps */

        /*
         * If both threads made no swaps, sorting is complete.
         * Notify the main thread.
         */
        if (data->done_t1 && data->done_t2) {
            data->isSorted = 1;
            data->t1_turn = !data->t1_turn;
            pthread_cond_signal(isT1 ? &data->cond_t2 : &data->cond_t1);
            pthread_cond_signal(&data->cond_main);
            pthread_mutex_unlock(&data->mutex);
            break;
        }

        /* Toggle turn and signal the other thread */
        data->t1_turn = !data->t1_turn;
        pthread_cond_signal(isT1 ? &data->cond_t2 : &data->cond_t1);
        pthread_mutex_unlock(&data->mutex);
    }

    /* Mark this thread as exited and notify the main thread */
    pthread_mutex_lock(&data->mutex);
    if (isT1) {
        data->exited_t1 = 1;
    } else {
        data->exited_t2 = 1;
    }
    pthread_cond_signal(&data->cond_main);
    pthread_mutex_unlock(&data->mutex);

    pthread_exit(NULL);
    return NULL;
}
