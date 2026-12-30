// OS 03 — Bounded buffer with counting semaphores (empty/full) + mutex: the textbook solution.
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>

#define N 8
#define ITEMS 100000
#define PRODUCERS 2
#define CONSUMERS 3
static int buf[N], in = 0, out = 0;
static sem_t empty, full; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static long consumed_sum = 0, consumed_n = 0;

static void* producer(void* arg) {
    long base = (long)arg;
    for (int i = 1; i <= ITEMS; ++i) {
        sem_wait(&empty);                         // wait for a free slot (order matters: semaphore BEFORE mutex, else deadlock)
        pthread_mutex_lock(&mu); buf[in] = (int)(base + i); in = (in + 1) % N; pthread_mutex_unlock(&mu);
        sem_post(&full);
    }
    return NULL;
}
static void* consumer(void* arg) {
    (void)arg;
    for (;;) {
        sem_wait(&full);
        pthread_mutex_lock(&mu); int v = buf[out]; out = (out + 1) % N;
        if (v < 0) { pthread_mutex_unlock(&mu); return NULL; }   // poison pill
        consumed_sum += v; ++consumed_n; pthread_mutex_unlock(&mu);
        sem_post(&empty);
    }
}
int main(void) {
    sem_init(&empty, 0, N); sem_init(&full, 0, 0);
    pthread_t p[PRODUCERS], c[CONSUMERS];
    for (long i = 0; i < PRODUCERS; ++i) pthread_create(&p[i], NULL, producer, (void*)(i * 1000000));
    for (int i = 0; i < CONSUMERS; ++i) pthread_create(&c[i], NULL, consumer, NULL);
    for (int i = 0; i < PRODUCERS; ++i) pthread_join(p[i], NULL);
    for (int i = 0; i < CONSUMERS; ++i) { sem_wait(&empty); pthread_mutex_lock(&mu); buf[in] = -1; in = (in + 1) % N; pthread_mutex_unlock(&mu); sem_post(&full); }
    for (int i = 0; i < CONSUMERS; ++i) pthread_join(c[i], NULL);
    long expect = 0; for (long b = 0; b < PRODUCERS; ++b) expect += b * 1000000L * ITEMS + (long)ITEMS * (ITEMS + 1) / 2;
    printf("consumed %ld items, sum %ld, expected sum %ld -> %s\n", consumed_n, consumed_sum, expect, consumed_sum == expect ? "OK" : "MISMATCH");
    return consumed_sum != expect;
}
