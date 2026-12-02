#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define THREAD_COUNT 3

typedef struct {
    int id;
    int result;
} ThreadData;

void *thread_func(void *arg)
{
    ThreadData *data = (ThreadData *)arg;

    printf("[Thread %d] Started (TID: %lu)\n",
           data->id, (unsigned long)pthread_self());

    for (int i = 1; i <= 3; i++) {
        printf("[Thread %d] Working: %d/3\n",
               data->id, i);
        sleep(1);
    }

    data->result = data->id * 100;

    printf("[Thread %d] Finished\n", data->id);

    pthread_exit(&data->result);
}

int main(void)
{
    pthread_t threads[THREAD_COUNT];
    ThreadData data[THREAD_COUNT];

    printf("===== Thread Basic Test =====\n");
    printf("[Main] Program started\n");

    for (int i = 0; i < THREAD_COUNT; i++) {
        data[i].id = i + 1;
        data[i].result = 0;

        if (pthread_create(&threads[i], NULL,
                           thread_func, &data[i]) != 0) {
            fprintf(stderr, "Thread creation failed\n");

            for (int j = 0; j < i; j++)
                pthread_join(threads[j], NULL);

            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < THREAD_COUNT; i++) {
        void *result;

        if (pthread_join(threads[i], &result) != 0) {
            fprintf(stderr, "Thread join failed\n");
            return EXIT_FAILURE;
        }

        printf("[Main] Thread %d result: %d\n",
               i + 1, *(int *)result);
    }

    printf("[Main] All threads completed\n");
    printf("=============================\n");

    return EXIT_SUCCESS;
}
