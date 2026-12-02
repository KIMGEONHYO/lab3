#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { REPEATS = 3 };

static int child_turn = 1;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t turn_changed = PTHREAD_COND_INITIALIZER;

static void print_messages(int is_child)
{
    for (int i = 0; i < REPEATS; i++) {
        pthread_mutex_lock(&mutex);
        while (child_turn != is_child) {
            pthread_cond_wait(&turn_changed, &mutex);
        }
        pthread_mutex_unlock(&mutex);

        puts(is_child ? "hello child" : "hello parent");
        fflush(stdout);

        /* 마지막 출력 이후에는 기다릴 필요가 없다. */
        if (is_child || i < REPEATS - 1) {
            sleep(1);
        }

        pthread_mutex_lock(&mutex);
        child_turn = !is_child;
        pthread_cond_signal(&turn_changed);
        pthread_mutex_unlock(&mutex);
    }
}

static void *run_child(void *arg)
{
    (void)arg;
    print_messages(1);
    return NULL;
}

int main(void)
{
    pthread_t child;
    int error = pthread_create(&child, NULL, run_child, NULL);
    if (error != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(error));
        return EXIT_FAILURE;
    }

    print_messages(0);

    error = pthread_join(child, NULL);
    if (error != 0) {
        fprintf(stderr, "pthread_join: %s\n", strerror(error));
        return EXIT_FAILURE;
    }

    pthread_cond_destroy(&turn_changed);
    pthread_mutex_destroy(&mutex);
    return EXIT_SUCCESS;
}
