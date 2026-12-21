#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct {
    int *buffer;
    int capacity;
    int front;
    int rear;
    int count;
    int finished;
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} Buffer;

typedef struct {
    int *values;
    int start;
    int end;
} ProducerData;

Buffer b;

int total_consumed = 0;
long long total_sum = 0;

pthread_mutex_t result_mutex = PTHREAD_MUTEX_INITIALIZER;

void initializeBuffer(int capacity) {
    b.buffer = (int *)malloc(capacity * sizeof(int));
    if (b.buffer == NULL) {
        printf("Memory allocation failed\n");
        exit(1);
    }

    b.capacity = capacity;
    b.front = 0;
    b.rear = 0;
    b.count = 0;
    b.finished = 0;

    pthread_mutex_init(&b.mutex, NULL);
    pthread_cond_init(&b.not_full, NULL);
    pthread_cond_init(&b.not_empty, NULL);
}

void insert(int value) {
    pthread_mutex_lock(&b.mutex);

    while (b.count == b.capacity) {
        pthread_cond_wait(&b.not_full, &b.mutex);
    }

    b.buffer[b.rear] = value;
    b.rear++;

    if (b.rear == b.capacity) {
        b.rear = 0;
    }

    b.count++;
    pthread_cond_signal(&b.not_empty);
    pthread_mutex_unlock(&b.mutex);
}

int removeItem(int *value) {
    pthread_mutex_lock(&b.mutex);

    while (b.count == 0 && b.finished == 0) {
        pthread_cond_wait(&b.not_empty, &b.mutex);
    }

    if (b.count == 0 && b.finished == 1) {
        pthread_mutex_unlock(&b.mutex);
        return 0;
    }

    *value = b.buffer[b.front];
    b.front++;

    if (b.front == b.capacity) {
        b.front = 0;
    }

    b.count--;
    pthread_cond_signal(&b.not_full);
    pthread_mutex_unlock(&b.mutex);
    return 1;
}

void *produce(void *arg) {
    ProducerData *data;
    data = (ProducerData *)arg;
    int i;

    for (i = data->start; i < data->end; i++) {
        insert(data->values[i]);
    }

    return NULL;
}

void *consume(void *arg) {
    int value;
    while (1) {
        int status;
        status = removeItem(&value);
        if (status == 0) {
            break;
        }
        pthread_mutex_lock(&result_mutex);
        total_consumed++;
        total_sum = total_sum + value;
        pthread_mutex_unlock(&result_mutex);
    }

    return NULL;
}

void destroyBuffer() {
    pthread_mutex_destroy(&b.mutex);
    pthread_cond_destroy(&b.not_full);
    pthread_cond_destroy(&b.not_empty);
    free(b.buffer);
    b.buffer = NULL;
}

int main() {
    int N;
    int P;
    int C;
    int S;

    if (scanf("%d %d %d %d", &N, &P, &C, &S) != 4) {
        printf("Invalid input\n");
        return 1;
    }

    if (N < 1 || N > 100000) {
        printf("Invalid number of elements\n");
        return 1;
    }

    if (P < 1 || P > 10) {
        printf("Invalid number of producers\n");
        return 1;
    }

    if (C < 1 || C > 10) {
        printf("Invalid number of consumers\n");
        return 1;
    }

    if (S < 1 || S > 1000) {
        printf("Invalid buffer capacity\n");
        return 1;
    }

    int *values;
    values = (int *)malloc(N * sizeof(int));

    if (values == NULL) {
        printf("Memory allocation failed\n");
        return 1;
    }

    int i;
    for (i = 0; i < N; i++) {
        if (scanf("%d", &values[i]) != 1) {
            printf("Invalid input\n");
            free(values);
            return 1;
        }

        if (values[i] <= 0) {
            printf("Values must be positive\n");
            free(values);
            return 1;
        }
    }

    initializeBuffer(S);
    pthread_t producers[P];
    pthread_t consumers[C];
    ProducerData data[P];
    int base;
    int extra;
    int start;
    base = N / P;
    extra = N % P;

    start = 0;

    for (i = 0; i < C; i++) {
        if (pthread_create(&consumers[i], NULL, consume, NULL) != 0) {
            printf("Consumer thread creation failed\n");
            exit(1);
        }
    }

    for (i = 0; i < P; i++) {
        data[i].values = values;
        data[i].start = start;
        data[i].end = start + base;

        if (i < extra) {
            data[i].end++;
        }

        start = data[i].end;
    }

    for (i = 0; i < P; i++) {
        if (pthread_create(&producers[i], NULL, produce, &data[i]) != 0) {
            printf("Producer thread creation failed\n");
            exit(1);
        }
    }

    for (i = 0; i < P; i++) {
        pthread_join(producers[i], NULL);
    }

    pthread_mutex_lock(&b.mutex);
    b.finished = 1;

    pthread_cond_broadcast(&b.not_empty);

    pthread_mutex_unlock(&b.mutex);

    for (i = 0; i < C; i++) {
        pthread_join(consumers[i], NULL);
    }

    printf("Total elements consumed: %d\n", total_consumed);
    printf("Sum of elements: %lld\n", total_sum);

    destroyBuffer();
    pthread_mutex_destroy(&result_mutex);
    free(values);

    return 0;
}
