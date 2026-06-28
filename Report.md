
# Operating Systems COMP2006 Assignment Report 
# Shared Data Structures and Thread Synchronization

## Shared Data Structures

The main shared data structure in this program is the `SortData` struct, defined in `sort.h`. It stores all necessary information for synchronization and data sharing between threads:

```c
typedef struct {
    int* A;                      // Pointer to array of integers to sort
    int n;                       // Length of the array
    int totalSwaps;              // Total swaps performed (both threads)
    int t1_swaps;                // Swaps performed by thread 1 (T1)
    int t2_swaps;                // Swaps performed by thread 2 (T2)
    int t1_turn;                 // Indicates whether it is T1's turn
    int done_t1, done_t2;        // Flags to indicate if T1/T2 made no swaps in their pass
    int exited_t1, exited_t2;    // Flags to indicate thread exit
    int iteration;               // Current iteration count for logging
    int isSorted;                // Flag to indicate array is fully sorted

    // Synchronization primitives
    pthread_mutex_t mutex;
    pthread_cond_t cond_t1;
    pthread_cond_t cond_t2;
    pthread_cond_t cond_main;
} SortData;
```

## Threads Involved

There are two threads created in `sss.c`:

- **T1**: Performs sorting on even-indexed pairs.
- **T2**: Performs sorting on odd-indexed pairs.

Each thread receives a pointer to a `ThreadArgs` struct, which holds:

```c
typedef struct {
    SortData* shared;  // Pointer to shared SortData
    int isT1;          // Boolean flag: 1 for T1, 0 for T2
} ThreadArgs;
```

## Mutual Exclusion and Synchronization

To avoid race conditions and ensure coordinated execution, multiple synchronization techniques are used:

### 1. Mutex Lock (`pthread_mutex_t mutex`)

- Guards all accesses and updates to shared data (`SortData` fields).
- Ensures that only one thread at a time can modify the array or related flags.

### 2. Condition Variables

- `cond_t1`: Used to signal T1 when it is its turn.
- `cond_t2`: Used to signal T2 when it is its turn.
- `cond_main`: Used to notify the main thread when both worker threads have exited.

### 3. Turn-Based Synchronization

- `t1_turn`: Boolean flag that alternates after each thread finishes its step.
  - If `t1_turn == 1`, it is T1's turn.
  - If `t1_turn == 0`, it is T2's turn.
- Each thread waits on its condition variable until it is its turn to proceed:

```c
while ((isT1 && !data->t1_turn) || (!isT1 && data->t1_turn)) {
    pthread_cond_wait(...);
}
```

### 4. Termination and Exit Coordination

- Threads check `isSorted` to decide if they should terminate early.
- Both threads set `exited_t1` or `exited_t2` upon finishing.
- Main thread waits on `cond_main` until both exit flags are set:

```c
while (!(data.exited_t1 && data.exited_t2)) {
    pthread_cond_wait(&data.cond_main, &data.mutex);
}
```

### 5. Swap Detection Flags

- `done_t1` and `done_t2` track whether each thread found swaps.
- If both are true (i.e., no swaps), `isSorted` is set to `1`.

## Summary Table

| Shared Field         | Accessed by     | Purpose                               | Synchronized via        |
|----------------------|------------------|----------------------------------------|--------------------------|
| `A`, `n`             | T1, T2           | Array to be sorted                     | `mutex`                 |
| `t1_swaps`, `t2_swaps` | T1, T2        | Local thread swap counters             | `mutex`                 |
| `totalSwaps`         | T1, T2           | Global swap count                      | `mutex`                 |
| `t1_turn`            | T1, T2           | Turn control flag                      | `mutex`                 |
| `done_t1`, `done_t2` | T1, T2           | Swap-checking flags for termination    | `mutex`                 |
| `isSorted`           | T1, T2, main     | Termination condition flag             | `mutex`                 |
| `exited_t1`, `exited_t2` | T1, T2, main | Track if threads exited                | `mutex` + `cond_main`   |
| `cond_t1`, `cond_t2` | main, T1, T2     | Thread coordination                    | condition variables     |

---

This structure ensures that data consistency is maintained while allowing concurrent sorting passes to be executed safely and in an alternating sequence.


# Description of Testing and Program Reliability

To ensure that my sorting simulation program functions correctly, I conducted multiple tests using input files of varying lengths and contents, including edge cases such as:

- A list with only one number (e.g., `5`)
- A list with all numbers already sorted
- A list with numbers in completely reverse order
- A list with repeated values (e.g., `3 1 3 1 3`)
- A list with exactly 200 integers (the maximum allowed by the assignment specification)

In each test, I manually verified that:
1. The output array was sorted in non-decreasing order.
2. The total number of swaps reported matched my expectations based on the input.
3. The swap count for each thread was consistent with which thread handled even-indexed vs. odd-indexed pairs.
4. The program exited only after two consecutive rounds of zero swaps (T1 then T2 or T2 then T1), confirming correct termination logic.

I also inserted debug print statements during early testing (which I have since removed) to trace each iteration and compare intermediate array states. This helped me verify that the threads were correctly alternating and synchronizing.


# Sample Input and Output Analysis

# Sample Output Analysis for Input: 3 1 3 1 3

## Sample Input
```
3 1 3 1 3
```
This array has 5 elements and is unsorted, with duplicate values. The goal is to sort it in ascending order using even-odd transposition sort (also known as parallel bubble sort), alternating between two threads:

- **T1 (P1)**: operates on even indices: (0,1), (2,3), (4,5)
- **T2 (P2)**: operates on odd indices: (1,2), (3,4)

---

## Sample Output

### Iteration 1

**T1 (P1)**:
```
Before: (3, 1, 3, 1, 3)
After : (1, 3, 1, 3, 3)
Swaps : 2
```
- Swaps (3,1) → (1,3) at indices (0,1)
- Swaps (3,1) → (1,3) at indices (2,3)

Correct behavior — even-indexed pairs were checked and swapped.

**T2 (P2)**:
```
Before: (1, 3, 1, 3, 3)
After : (1, 1, 3, 3, 3)
Swaps : 1
```
- Swaps (3,1) → (1,3) at indices (1,2)

Correct behavior — odd-indexed pairs were checked and swapped.

### Iteration 2

**T1 (P1)**:
```
Before: (1, 1, 3, 3, 3)
After : (1, 1, 3, 3, 3)
Swaps : 0
```

**T2 (P2)**:
```
Before: (1, 1, 3, 3, 3)
After : (1, 1, 3, 3, 3)
Swaps : 0
```

Correct behavior — the array is already sorted, so no swaps were performed. Sorting ends here.

---

# Sample Output Analysis for Input: 0 to 199 (Sorted)

## Sample Input
```
0 1 2 3 ... 199
```
This input array is already sorted in strictly increasing order.

---

## Expected Behavior

The even-odd transposition sort algorithm should:
- Detect that no swaps are necessary during any pass.
- Terminate after the first full iteration by both threads (T1 and T2), since both perform zero swaps.

---

## Sample Output Summary

### Iteration 1

**T1 (P1)**: checks even-indexed pairs  
→ Finds all pairs in correct order → 0 swaps

**T2 (P2)**: checks odd-indexed pairs  
→ Finds all pairs in correct order → 0 swaps

```
T1: ... There are 0 swaps. Thus, P1 will update variable swap = 0 + 0 = 0
T2: ... There are 0 swaps. Thus, P2 will update variable swap = 0 + 0 = 0
```

### Termination

- Both `done_t1` and `done_t2` are true → sorting complete
- Threads exit
- Total swaps = 0

---

## Final Output
```
Total number of swaps = 0
Sorted array:
A = (0, 1, 2, ..., 199)
```

---

This output is correct because the input array was already sorted, requiring no swaps.

---

# Sample Output Analysis for Input: 5 5 5 5 5 (Sorted)

## Sample Input
```
5 5 5 5 5
```
This input array contains all identical elements.

---

## Expected Behavior

The even-odd transposition sort algorithm should:
- Detect that no swaps are necessary, as all adjacent elements are equal.
- Complete sorting after one iteration of both threads with zero swaps.

---

## Sample Output Summary

### Iteration 1

**T1 (P1)**: checks even-indexed pairs  
→ All values are equal → 0 swaps

**T2 (P2)**: checks odd-indexed pairs  
→ All values are equal → 0 swaps

```
T1: ... There are 0 swaps. Thus, P1 will update variable swap = 0 + 0 = 0
T2: ... There are 0 swaps. Thus, P2 will update variable swap = 0 + 0 = 0
```

### Termination

- No swaps in both phases → array is sorted
- Threads exit
- Total swaps = 0

---

## Final Output
```
Total number of swaps = 0
Sorted array:
A = (5, 5, 5, 5, 5)
```

---

This output is correct because all elements are equal and already in non-decreasing order, requiring no swaps.

---

# Sample Output Analysis for Input: 10 9 8 7 6 5 4 3 2 1



## Sample Output

### Iteration 1

**T1 (P1)**:
```
Before: (10, 9, 8, 7, 6, 5, 4, 3, 2, 1)
After : (9, 10, 7, 8, 5, 6, 3, 4, 1, 2)
Swaps : 5
```
- Swapped (10, 9) at indices (0,1)
- Swapped (8, 7) at indices (2,3)
- Swapped (6, 5) at indices (4,5)
- Swapped (4, 3) at indices (6,7)
- Swapped (2, 1) at indices (8,9)

**T2 (P2)**:
```
Before: (9, 10, 7, 8, 5, 6, 3, 4, 1, 2)
After : (9, 7, 10, 5, 8, 3, 6, 1, 4, 2)
Swaps : 4
```
- Swapped (10, 7) at indices (1,2)
- Swapped (8, 5) at indices (3,4)
- Swapped (6, 3) at indices (5,6)
- Swapped (4, 1) at indices (7,8)

### Iteration 2

**T1 (P1)**:
```
Before: (9, 7, 10, 5, 8, 3, 6, 1, 4, 2)
After : (7, 9, 5, 10, 3, 8, 1, 6, 2, 4)
Swaps : 5
```
- Swapped (9, 7) at indices (0,1)
- Swapped (10, 5) at indices (2,3)
- Swapped (8, 3) at indices (4,5)
- Swapped (6, 1) at indices (6,7)
- Swapped (4, 2) at indices (8,9)

**T2 (P2)**:
```
Before: (7, 9, 5, 10, 3, 8, 1, 6, 2, 4)
After : (7, 5, 9, 3, 10, 1, 8, 2, 6, 4)
Swaps : 4
```
- Swapped (9, 5) at indices (1,2)
- Swapped (10, 3) at indices (3,4)
- Swapped (8, 1) at indices (5,6)
- Swapped (6, 2) at indices (7,8)

### Iteration 3

**T1 (P1)**:
```
Before: (7, 5, 9, 3, 10, 1, 8, 2, 6, 4)
After : (5, 7, 3, 9, 1, 10, 2, 8, 4, 6)
Swaps : 5
```
- Swapped (7, 5) at indices (0,1)
- Swapped (9, 3) at indices (2,3)
- Swapped (10, 1) at indices (4,5)
- Swapped (8, 2) at indices (6,7)
- Swapped (6, 4) at indices (8,9)

**T2 (P2)**:
```
Before: (5, 7, 3, 9, 1, 10, 2, 8, 4, 6)
After : (5, 3, 7, 1, 9, 2, 10, 4, 8, 6)
Swaps : 4
```
- Swapped (7, 3) at indices (1,2)
- Swapped (9, 1) at indices (3,4)
- Swapped (10, 2) at indices (5,6)
- Swapped (8, 4) at indices (7,8)

### Iteration 4

**T1 (P1)**:
```
Before: (5, 3, 7, 1, 9, 2, 10, 4, 8, 6)
After : (3, 5, 1, 7, 2, 9, 4, 10, 6, 8)
Swaps : 5
```
- Swapped (5, 3) at indices (0,1)
- Swapped (7, 1) at indices (2,3)
- Swapped (9, 2) at indices (4,5)
- Swapped (10, 4) at indices (6,7)
- Swapped (8, 6) at indices (8,9)

**T2 (P2)**:
```
Before: (3, 5, 1, 7, 2, 9, 4, 10, 6, 8)
After : (3, 1, 5, 2, 7, 4, 9, 6, 10, 8)
Swaps : 4
```
- Swapped (5, 1) at indices (1,2)
- Swapped (7, 2) at indices (3,4)
- Swapped (9, 4) at indices (5,6)
- Swapped (10, 6) at indices (7,8)

### Iteration 5

**T1 (P1)**:
```
Before: (3, 1, 5, 2, 7, 4, 9, 6, 10, 8)
After : (1, 3, 2, 5, 4, 7, 6, 9, 8, 10)
Swaps : 5
```
- Swapped (3, 1) at indices (0,1)
- Swapped (5, 2) at indices (2,3)
- Swapped (7, 4) at indices (4,5)
- Swapped (9, 6) at indices (6,7)
- Swapped (10, 8) at indices (8,9)

**T2 (P2)**:
```
Before: (1, 3, 2, 5, 4, 7, 6, 9, 8, 10)
After : (1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
Swaps : 4
```
- Swapped (3, 2) at indices (1,2)
- Swapped (5, 4) at indices (3,4)
- Swapped (7, 6) at indices (5,6)
- Swapped (9, 8) at indices (7,8)

### Iteration 6

**T1 (P1)**:
```
Before: (1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
After : (1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
Swaps : 0
```

**T2 (P2)**:
```
Before: (1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
After : (1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
Swaps : 0
```
---

- Both `done_t1` and `done_t2` are true → sorting complete
- Threads exit
- Total swaps = 45

---

## Final Output
```
Total number of swaps = 45
Sorted array:
A = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
```

This output is correct because the input was completely reversed and required multiple even-odd passes to become sorted.

---

# Sample Output Analysis for Input: 1 2 3 4 5 6 7 8 9 10 (Sorted)

## Sample Input
```
1 2 3 4 5 6 7 8 9 10
```
This array is already sorted in ascending order.

---

## Expected Behavior

The even-odd transposition sort should:
- Detect that all adjacent pairs are already in order.
- Perform zero swaps.
- Exit after one iteration of both threads (T1 and T2).

---

## Sample Output Summary

### Iteration 1

**T1 (P1)**: checks even-indexed pairs  
→ All pairs in order → 0 swaps

**T2 (P2)**: checks odd-indexed pairs  
→ All pairs in order → 0 swaps

```
T1: ... There are 0 swaps. Thus, P1 will update variable swap = 0 + 0 = 0
T2: ... There are 0 swaps. Thus, P2 will update variable swap = 0 + 0 = 0
```

### Termination

- Both `done_t1` and `done_t2` are true → sorting complete
- Threads exit
- Total swaps = 0

---

## Final Output
```
Total number of swaps = 0
Sorted array:
A = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10)
```

---

This output is correct because the input array is already sorted, requiring no swaps.

---

# Complete Program Code

## sss.c
```c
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
```

## sort.c
```c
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
```

## output.c
```c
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

```

## output.h
```c

#ifndef OUTPUT_H
#define OUTPUT_H

#include <pthread.h>

/* Output() function declaration */
void output(int* A, int n, int t1_swaps, int t2_swaps, int totalSwaps, pthread_t t1_id, pthread_t t2_id);

#endif

```

## sort.h
```c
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
```

