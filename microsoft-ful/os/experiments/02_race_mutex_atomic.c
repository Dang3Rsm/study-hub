// OS 02 — Race condition, critical section, mutex, atomic, and their costs.
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

#define THREADS 4
#define ITERS 2000000
static volatile long plain = 0;   // volatile stops the compiler merging the loop into one add; it does NOT make ++ atomic
static long locked = 0; static atomic_long atom = 0;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static void* racy(void* p) { (void)p; for (int i = 0; i < ITERS; ++i) { long v = plain; plain = v + 1; } return NULL; }   // load; add; store: not atomic
static void* with_mutex(void* p) { (void)p; for (int i = 0; i < ITERS; ++i) { pthread_mutex_lock(&mu); ++locked; pthread_mutex_unlock(&mu); } return NULL; }
static void* with_atomic(void* p) { (void)p; for (int i = 0; i < ITERS; ++i) atomic_fetch_add_explicit(&atom, 1, memory_order_relaxed); return NULL; }
static double run(void* (*f)(void*)) { pthread_t t[THREADS]; double s = now(); for (int i = 0; i < THREADS; ++i) pthread_create(&t[i], NULL, f, NULL); for (int i = 0; i < THREADS; ++i) pthread_join(t[i], NULL); return now() - s; }

int main(void) {
    long expect = (long)THREADS * ITERS;
    double t1 = run(racy), t2 = run(with_mutex), t3 = run(with_atomic);
    printf("expected %ld\n", expect);
    printf("no sync : %9ld  (%.0f ms)  <- lost updates: race condition\n", plain, t1 * 1e3);
    printf("mutex   : %9ld  (%.0f ms)  correct, but contended lock is slow\n", locked, t2 * 1e3);
    printf("atomic  : %9ld  (%.0f ms)  correct, a single lock-prefixed instruction\n", (long)atom, t3 * 1e3);
    puts("Takeaway: shared mutable state needs synchronisation. Better still: don't share (per-thread counters, then sum).");
    return 0;
}
