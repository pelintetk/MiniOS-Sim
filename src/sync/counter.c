
#include <stdio.h>
#include <pthread.h>
#include <time.h>
#include "counter.h"

typedef struct {
    long long *counter;
    long iterations;
    pthread_mutex_t *mutex;
} CounterArgs;

static void *counter_worker(void *arg) {
    CounterArgs *args = (CounterArgs *)arg;

    for (long i = 0; i < args->iterations; i++) {

        if (args->mutex != NULL) {
            pthread_mutex_lock(args->mutex);
        }

        (*args->counter)++;

        if (args->mutex != NULL) {
            pthread_mutex_unlock(args->mutex);
        }
    }

    return NULL;
}

int run_counter(int thread_count, int iterations, int use_mutex) {

    if (thread_count <= 0 || thread_count > 64 || iterations <= 0) {
        fprintf(stderr, "Error: invalid counter arguments\n");
        return 1;
    }

    pthread_t threads[64];
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

    long long counter = 0;
    long long expected = (long long)thread_count * iterations;

    CounterArgs args = {
        .counter = &counter,
        .iterations = iterations,
        .mutex = use_mutex ? &mutex : NULL
    };

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    for (int i = 0; i < thread_count; i++) {
        if (pthread_create(&threads[i], NULL,
                           counter_worker, &args) != 0) {
            fprintf(stderr, "Error: pthread_create failed\n");
            return 1;
        }
    }

    for (int i = 0; i < thread_count; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_gettime(CLOCK_MONOTONIC, &end);

    double elapsed =
        (end.tv_sec - start.tv_sec) +
        (end.tv_nsec - start.tv_nsec) / 1000000000.0;

    printf("Mode: %s\n",
       use_mutex ? "SAFE (mutex)" : "UNSAFE (no mutex)");
    printf("Expected: %lld\n", expected);
    printf("Actual: %lld\n", counter);
    printf("Elapsed: %.6f seconds\n", elapsed);

    pthread_mutex_destroy(&mutex);
    return 0;
}
