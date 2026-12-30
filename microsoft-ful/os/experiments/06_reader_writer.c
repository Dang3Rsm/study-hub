// OS 06 — Readers-writers with pthread_rwlock: many concurrent readers, exclusive writers.
// Compare read throughput: rwlock vs plain mutex when reads dominate.
#include <pthread.h>
#include <stdio.h>
#include <time.h>

#define READERS 6
#define OPS 300000
static pthread_rwlock_t rw = PTHREAD_RWLOCK_INITIALIZER; static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static volatile long table[64]; static int use_rw;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static void* reader(void* p) { (void)p; long s = 0; for (int i = 0; i < OPS; ++i) {
    if (use_rw) pthread_rwlock_rdlock(&rw); else pthread_mutex_lock(&mu);
    for (int k = 0; k < 64; ++k) s += table[k];        // the "read" work
    if (use_rw) pthread_rwlock_unlock(&rw); else pthread_mutex_unlock(&mu); } return (void*)s; }
static void* writer(void* p) { (void)p; for (int i = 0; i < OPS / 100; ++i) {
    if (use_rw) pthread_rwlock_wrlock(&rw); else pthread_mutex_lock(&mu);
    for (int k = 0; k < 64; ++k) table[k] += 1;
    if (use_rw) pthread_rwlock_unlock(&rw); else pthread_mutex_unlock(&mu); } return NULL; }
static double run(void) { pthread_t r[READERS], w; double s = now(); pthread_create(&w, NULL, writer, NULL);
    for (int i = 0; i < READERS; ++i) pthread_create(&r[i], NULL, reader, NULL);
    for (int i = 0; i < READERS; ++i) pthread_join(r[i], NULL);
    pthread_join(w, NULL); return now() - s; }
int main(void) {
    use_rw = 0; double m = run(); use_rw = 1; double r = run();
    printf("%d readers + 1 writer, 99%% reads: mutex %.0f ms, rwlock %.0f ms\n", READERS, m * 1e3, r * 1e3);
    puts("rwlock lets readers proceed in parallel. Caveats: writer starvation (policy-dependent), and for very short\n"
         "critical sections the rwlock's own atomic bookkeeping can make it no faster than a mutex. Measure.");
    return 0;
}
