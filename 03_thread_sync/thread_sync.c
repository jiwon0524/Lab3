#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define REPEAT_COUNT 5

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

int flag = 0;
int parent_count = 0;
int child_count = 0;

void print_message(const char *message)
{
    time_t now = time(NULL);
    struct tm time_info;
    char timestamp[32];

    localtime_r(&now, &time_info);
    strftime(timestamp, sizeof(timestamp),
             "%H:%M:%S", &time_info);

    printf("[%s] %s\n", timestamp, message);
    fflush(stdout);
}

void *child_thread(void *arg)
{
    (void)arg;

    for (int i = 0; i < REPEAT_COUNT; i++) {

        pthread_mutex_lock(&mutex);

        while (flag != 1)
            pthread_cond_wait(&cond, &mutex);

        print_message("hello child");
        child_count++;

        sleep(1);

        flag = 0;

        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }

    return NULL;
}

int main(void)
{
    pthread_t child;

    printf("===== Thread Synchronization Test =====\n");
    printf("Method: Binary Flag + Mutex + Condition Variable\n");
    printf("Interval: 1 second\n\n");

    if (pthread_create(&child, NULL,
                       child_thread, NULL) != 0) {
        fprintf(stderr, "Thread creation failed\n");
        return EXIT_FAILURE;
    }

    for (int i = 0; i < REPEAT_COUNT; i++) {

        pthread_mutex_lock(&mutex);

        while (flag != 0)
            pthread_cond_wait(&cond, &mutex);

        print_message("hello parent");
        parent_count++;

        sleep(1);

        flag = 1;

        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }

    pthread_join(child, NULL);

    printf("\n===== Test Result =====\n");
    printf("Parent Count : %d\n", parent_count);
    printf("Child Count  : %d\n", child_count);
    printf("Total Count  : %d\n",
           parent_count + child_count);

    int passed = parent_count == REPEAT_COUNT &&
                 child_count == REPEAT_COUNT &&
                 flag == 0;

    printf("Verification : %s\n",
           passed ? "PASS" : "FAIL");

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);

    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
