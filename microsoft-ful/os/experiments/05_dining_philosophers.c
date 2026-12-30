// OS 05 — Dining philosophers. Naive (everyone picks left then right) can deadlock.
// Fix used here: resource hierarchy (pick lower-numbered fork first), i.e. the last philosopher reverses order.
#include <pthread.h>
#include <stdio.h>

#define P 5
#define MEALS 20000
static pthread_mutex_t fork_[P]; static int meals[P];
static void* phil(void* arg) {
    int i = (int)(long)arg, l = i, r = (i + 1) % P;
    int first = l < r ? l : r, second = l < r ? r : l;   // hierarchy -> no circular wait
    for (int m = 0; m < MEALS; ++m) {
        pthread_mutex_lock(&fork_[first]); pthread_mutex_lock(&fork_[second]);
        ++meals[i];                                       // eat
        pthread_mutex_unlock(&fork_[second]); pthread_mutex_unlock(&fork_[first]);
    }
    return NULL;
}
int main(void) {
    pthread_t t[P]; for (int i = 0; i < P; ++i) pthread_mutex_init(&fork_[i], NULL);
    for (long i = 0; i < P; ++i) pthread_create(&t[i], NULL, phil, (void*)i);
    for (int i = 0; i < P; ++i) pthread_join(t[i], NULL);
    for (int i = 0; i < P; ++i) printf("philosopher %d ate %d times\n", i, meals[i]);
    puts("No deadlock. Other fixes: allow at most P-1 at the table (semaphore), a waiter/arbitrator, Chandy-Misra.");
    return 0;
}
