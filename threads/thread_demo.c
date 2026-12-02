#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *calculate_sum(void *arg)
{
    int *sum = arg;

    *sum = 0;
    for (int i = 1; i <= 5; i++) {
        *sum += i;
    }

    printf("[Worker] Calculation complete.\n");
    return NULL;
}

int main(void)
{
    pthread_t worker;
    int sum = 0;

    printf("[Main] Creating a worker thread.\n");

    int error = pthread_create(&worker, NULL, calculate_sum, &sum);
    if (error != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(error));
        return EXIT_FAILURE;
    }

    error = pthread_join(worker, NULL);
    if (error != 0) {
        fprintf(stderr, "pthread_join: %s\n", strerror(error));
        return EXIT_FAILURE;
    }

    printf("[Main] Sum from 1 to 5 = %d\n", sum);
    return EXIT_SUCCESS;
}
