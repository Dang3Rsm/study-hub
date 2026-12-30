/* OS 04 — IPC via POSIX shared memory (shm_open + mmap) + a seqlock.
 * The fastest IPC: no syscalls per message after setup. Market data is often
 * distributed to strategies on the same box this way.
 * SEQLOCK: writer increments seq (odd = writing), writes, increments (even).
 * Reader retries if seq odd or changed. Readers never block the writer.
 * Build: gcc -O2 04_shared_memory_ipc.c -o shm && ./shm
 */
#include <fcntl.h>
#include <stdatomic.h>
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct { _Atomic unsigned seq; long bid, ask, bid_sz, ask_sz; } Quote;

static void write_quote(Quote* q, long b, long a) {
    unsigned s = atomic_load_explicit(&q->seq, memory_order_relaxed);
    atomic_store_explicit(&q->seq, s + 1, memory_order_relaxed);
    atomic_thread_fence(memory_order_release);
    q->bid = b; q->ask = a; q->bid_sz = b - 10000; q->ask_sz = a - 10000;   /* invariants for checking */
    atomic_store_explicit(&q->seq, s + 2, memory_order_release);
}
static int read_quote(Quote* q, long* b, long* a, long* bs) {
    unsigned s1, s2; int retries = 0;
    do {
        s1 = atomic_load_explicit(&q->seq, memory_order_acquire);
        *b = q->bid; *a = q->ask; *bs = q->bid_sz;
        atomic_thread_fence(memory_order_acquire);
        s2 = atomic_load_explicit(&q->seq, memory_order_relaxed);
        retries++;
    } while ((s1 & 1) || s1 != s2);
    return retries - 1;
}

int main(void) {
    int fd = shm_open("/quant_demo", O_CREAT | O_RDWR, 0600);
    ftruncate(fd, sizeof(Quote));
    Quote* q = mmap(NULL, sizeof(Quote), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    write_quote(q, 10000, 10001);
    if (fork() == 0) {                       /* writer process */
        for (long i = 0; i < 5000000; ++i) write_quote(q, 10000 + i, 10001 + i);
        _exit(0);
    }
    long torn = 0, retries = 0, b, a, bs;
    for (int i = 0; i < 2000000; ++i) {
        retries += read_quote(q, &b, &a, &bs);
        if (a != b + 1 || bs != b - 10000) torn++;
    }
    wait(NULL);
    printf("reads=2000000 torn=%ld (must be 0) retries=%ld\n", torn, retries);
    shm_unlink("/quant_demo");
    return 0;
}
