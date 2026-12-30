/* OS 02 — Context switch cost: ping-pong a byte between two processes over
 * pipes. Each round trip = 2 context switches + 4 syscalls.
 * Build: gcc -O2 02_threads_vs_processes_ctxswitch.c -o cs && ./cs
 * Pin both to the SAME core (taskset -c 0 ./cs) to force real switches;
 * different cores measure cross-core wakeup latency instead.
 */
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

static double now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e9 + t.tv_nsec; }

int main(void) {
    int p2c[2], c2p[2]; pipe(p2c); pipe(c2p);
    const int N = 100000; char b = 'x';
    if (fork() == 0) { for (int i = 0; i < N; ++i) { read(p2c[0], &b, 1); write(c2p[1], &b, 1); } _exit(0); }
    double t0 = now_ns();
    for (int i = 0; i < N; ++i) { write(p2c[1], &b, 1); read(c2p[0], &b, 1); }
    double dt = now_ns() - t0;
    wait(NULL);
    printf("pipe round trip: %.0f ns  (~%.0f ns per switch incl. syscalls)\n", dt / N, dt / N / 2);
    printf("Compare with SPSC queue busy-poll RTT (~60-200ns) in cpp/07_concurrency/04 -> why HFT busy-polls.\n");
    return 0;
}
