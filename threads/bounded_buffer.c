#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CAPACITY = 2, PAIRS = 2, ITEMS_PER_THREAD = 3 };

static int buffer[CAPACITY];
static int write_index;
static int read_index;
static int count;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;
static pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;

static void check_thread_call(int error, const char *operation)
{
    if (error != 0) {
        fprintf(stderr, "%s: %s\n", operation, strerror(error));
        exit(EXIT_FAILURE);
    }
}

static void *produce(void *arg)
{
    int id = *(const int *)arg;

    for (int i = 1; i <= ITEMS_PER_THREAD; i++) {
        int item = id * 10 + i;

        pthread_mutex_lock(&mutex);
        while (count == CAPACITY) {
            pthread_cond_wait(&not_full, &mutex);
        }

        buffer[write_index] = item;
        write_index = (write_index + 1) % CAPACITY;
        count++;
        printf("[Producer %d] put %d (buffer: %d/%d)\n",
               id, item, count, CAPACITY);

        pthread_cond_signal(&not_empty);
        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

static void *consume(void *arg)
{
    int id = *(const int *)arg;

    for (int i = 0; i < ITEMS_PER_THREAD; i++) {
        pthread_mutex_lock(&mutex);
        while (count == 0) {
            pthread_cond_wait(&not_empty, &mutex);
        }

        int item = buffer[read_index];
        read_index = (read_index + 1) % CAPACITY;
        count--;
        printf("[Consumer %d] got %d (buffer: %d/%d)\n",
               id, item, count, CAPACITY);

        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

int main(void)
{
    pthread_t producers[PAIRS];
    pthread_t consumers[PAIRS];
    int ids[PAIRS] = {1, 2};

    for (int i = 0; i < PAIRS; i++) {
        check_thread_call(
            pthread_create(&producers[i], NULL, produce, &ids[i]),
            "pthread_create producer");
        check_thread_call(
            pthread_create(&consumers[i], NULL, consume, &ids[i]),
            "pthread_create consumer");
    }

    for (int i = 0; i < PAIRS; i++) {
        check_thread_call(pthread_join(producers[i], NULL), "pthread_join producer");
        check_thread_call(pthread_join(consumers[i], NULL), "pthread_join consumer");
    }

    printf("[Main] All threads finished. Remaining items: %d\n", count);

    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);
    pthread_mutex_destroy(&mutex);

    return count == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
