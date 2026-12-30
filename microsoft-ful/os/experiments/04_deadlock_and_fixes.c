// OS 04 — Deadlock: the four Coffman conditions (mutual exclusion, hold-and-wait, no preemption, circular wait).
// Demo: two threads lock A,B in opposite order -> deadlock (detected with a timed lock). Fixes: lock ordering, trylock+backoff.
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER, B = PTHREAD_MUTEX_INITIALIZER;
static int deadlocks = 0;
static int timed_lock(pthread_mutex_t* m) { struct timespec t; clock_gettime(CLOCK_REALTIME, &t); t.tv_nsec += 200000000; if (t.tv_nsec >= 1000000000) { t.tv_sec++; t.tv_nsec -= 1000000000; } return pthread_mutex_timedlock(m, &t); }

static void* t1_bad(void* p) { (void)p; pthread_mutex_lock(&A); usleep(50000); if (timed_lock(&B) == ETIMEDOUT) { __sync_fetch_and_add(&deadlocks, 1); pthread_mutex_unlock(&A); return NULL; } pthread_mutex_unlock(&B); pthread_mutex_unlock(&A); return NULL; }
static void* t2_bad(void* p) { (void)p; pthread_mutex_lock(&B); usleep(50000); if (timed_lock(&A) == ETIMEDOUT) { __sync_fetch_and_add(&deadlocks, 1); pthread_mutex_unlock(&B); return NULL; } pthread_mutex_unlock(&A); pthread_mutex_unlock(&B); return NULL; }
// Fix 1: global order (always A before B) breaks circular wait
static void* ordered(void* p) { (void)p; for (int i = 0; i < 100000; ++i) { pthread_mutex_lock(&A); pthread_mutex_lock(&B); pthread_mutex_unlock(&B); pthread_mutex_unlock(&A); } return NULL; }
// Fix 2: trylock + release + retry breaks hold-and-wait (risk: livelock; add backoff)
static long retries = 0;
static void* trylock_style(void* p) { int rev = (int)(long)p; pthread_mutex_t *x = rev ? &B : &A, *y = rev ? &A : &B;
    for (int i = 0; i < 100000; ++i) { for (;;) { pthread_mutex_lock(x); if (pthread_mutex_trylock(y) == 0) break; pthread_mutex_unlock(x); __sync_fetch_and_add(&retries, 1); sched_yield(); }
        pthread_mutex_unlock(y); pthread_mutex_unlock(x); } return NULL; }

int main(void) {
    pthread_t a, b;
    pthread_create(&a, NULL, t1_bad, NULL); pthread_create(&b, NULL, t2_bad, NULL); pthread_join(a, NULL); pthread_join(b, NULL);
    printf("opposite lock order : %d thread(s) timed out waiting -> that was a deadlock (we only escaped thanks to the timeout)\n", deadlocks);
    pthread_create(&a, NULL, ordered, NULL); pthread_create(&b, NULL, ordered, NULL); pthread_join(a, NULL); pthread_join(b, NULL);
    puts("fix 1, lock ordering: 2 x 100000 iterations completed, no deadlock");
    pthread_create(&a, NULL, trylock_style, (void*)0); pthread_create(&b, NULL, trylock_style, (void*)1); pthread_join(a, NULL); pthread_join(b, NULL);
    printf("fix 2, trylock+back off: completed, %ld retries (wasted work; can livelock without backoff)\n", retries);
    puts("Other strategies: prevention (break a Coffman condition), avoidance (Banker's algorithm, see os/simulators.py),\n"
         "detection + recovery (wait-for graph cycle, kill/rollback), ostrich (ignore; most general-purpose OSes).");
    return 0;
}
