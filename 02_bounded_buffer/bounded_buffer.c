#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE 5
#define PRODUCER_COUNT 2
#define CONSUMER_COUNT 2
#define ITEMS_PER_PRODUCER 10
#define TOTAL_ITEMS (PRODUCER_COUNT * ITEMS_PER_PRODUCER)

int buffer[BUFFER_SIZE];

int in = 0;
int out = 0;
int count = 0;

int produced = 0;
int consumed = 0;
int produced_sum = 0;
int consumed_sum = 0;

pthread_mutex_t mutex;
sem_t empty;
sem_t full;

void print_buffer(void)
{
    printf(" | Buffer: [");

    for (int i = 0; i < BUFFER_SIZE; i++) {
        if (buffer[i] == -1)
            printf(" - ");
        else
            printf(" %d ", buffer[i]);
    }

    printf("] Count: %d/%d\n", count, BUFFER_SIZE);
}

void *producer(void *arg)
{
    int id = *(int *)arg;

    for (int i = 0; i < ITEMS_PER_PRODUCER; i++) {
        int item = id * 100 + i + 1;

        sem_wait(&empty);
        pthread_mutex_lock(&mutex);

        buffer[in] = item;
        in = (in + 1) % BUFFER_SIZE;

        count++;
        produced++;
        produced_sum += item;

        printf("[Producer %d] Produced: %d", id, item);
        print_buffer();

        pthread_mutex_unlock(&mutex);
        sem_post(&full);

        usleep(100000);
    }

    return NULL;
}

void *consumer(void *arg)
{
    int id = *(int *)arg;

    for (int i = 0; i < TOTAL_ITEMS / CONSUMER_COUNT; i++) {

        sem_wait(&full);
        pthread_mutex_lock(&mutex);

        int item = buffer[out];
        buffer[out] = -1;
        out = (out + 1) % BUFFER_SIZE;

        count--;
        consumed++;
        consumed_sum += item;

        printf("[Consumer %d] Consumed: %d", id, item);
        print_buffer();

        pthread_mutex_unlock(&mutex);
        sem_post(&empty);

        usleep(300000);
    }

    return NULL;
}

int main(void)
{
    pthread_t producers[PRODUCER_COUNT];
    pthread_t consumers[CONSUMER_COUNT];

    int producer_ids[PRODUCER_COUNT];
    int consumer_ids[CONSUMER_COUNT];

    for (int i = 0; i < BUFFER_SIZE; i++)
        buffer[i] = -1;

    pthread_mutex_init(&mutex, NULL);
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);

    printf("===== Bounded Buffer Test =====\n");
    printf("Producers  : %d\n", PRODUCER_COUNT);
    printf("Consumers  : %d\n", CONSUMER_COUNT);
    printf("Buffer Size: %d\n\n", BUFFER_SIZE);

    for (int i = 0; i < PRODUCER_COUNT; i++) {
        producer_ids[i] = i + 1;

        if (pthread_create(&producers[i], NULL,
                           producer, &producer_ids[i]) != 0)
            return EXIT_FAILURE;
    }

    for (int i = 0; i < CONSUMER_COUNT; i++) {
        consumer_ids[i] = i + 1;

        if (pthread_create(&consumers[i], NULL,
                           consumer, &consumer_ids[i]) != 0)
            return EXIT_FAILURE;
    }

    for (int i = 0; i < PRODUCER_COUNT; i++)
        pthread_join(producers[i], NULL);

    for (int i = 0; i < CONSUMER_COUNT; i++)
        pthread_join(consumers[i], NULL);

    printf("\n===== Test Result =====\n");
    printf("Total Produced : %d\n", produced);
    printf("Total Consumed : %d\n", consumed);
    printf("Produced Sum   : %d\n", produced_sum);
    printf("Consumed Sum   : %d\n", consumed_sum);
    printf("Remaining Items: %d\n", count);

    int passed = produced == TOTAL_ITEMS &&
                 consumed == TOTAL_ITEMS &&
                 produced_sum == consumed_sum &&
                 count == 0;

    printf("Verification   : %s\n",
           passed ? "PASS" : "FAIL");

    pthread_mutex_destroy(&mutex);
    sem_destroy(&empty);
    sem_destroy(&full);

    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
