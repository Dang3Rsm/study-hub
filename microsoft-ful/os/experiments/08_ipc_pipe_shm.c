// OS 08 — IPC: pipe (kernel-copied byte stream) vs shared memory (zero-copy) throughput, plus a signal handler.
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static volatile sig_atomic_t got_usr1 = 0;
static void on_usr1(int s) { (void)s; got_usr1 = 1; }   // only set a flag: async-signal-safe

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);   // unbuffered: children call _exit(), which would discard buffered output
    enum { TOTAL = 512 << 20, CHUNK = 64 << 10 };
    int fd[2]; if (pipe(fd)) return 1;
    double t0 = now();
    if (fork() == 0) { close(fd[0]); char* b = calloc(1, CHUNK); for (long s = 0; s < TOTAL; s += CHUNK) if (write(fd[1], b, CHUNK) < 0) _exit(1); _exit(0); }
    close(fd[1]); char* b = malloc(CHUNK); long got = 0; ssize_t n; while ((n = read(fd[0], b, CHUNK)) > 0) got += n; wait(NULL);
    double tp = now() - t0;
    printf("pipe: %ld MiB in %.0f ms = %.1f GiB/s (two copies: user->kernel->user)\n", got >> 20, tp * 1e3, got / tp / (1 << 30));

    char* shm = mmap(NULL, TOTAL, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    memset(shm, 0, TOTAL);   // pre-fault so we measure IPC, not page faults
    t0 = now();
    if (fork() == 0) { memset(shm, 7, TOTAL); _exit(0); }
    wait(NULL); long sum = 0; for (long i = 0; i < TOTAL; i += 4096) sum += shm[i];
    double ts = now() - t0;
    printf("shared memory: child wrote %d MiB, parent sees it directly (check=%ld) in %.0f ms; no kernel copy, but YOU must synchronise\n", TOTAL >> 20, sum / 7, ts * 1e3);

    struct sigaction sa = {0}; sa.sa_handler = on_usr1; sigaction(SIGUSR1, &sa, NULL);
    pid_t parent = getpid();
    if (fork() == 0) { kill(parent, SIGUSR1); _exit(0); }
    wait(NULL); while (!got_usr1) pause();
    puts("signal: parent received SIGUSR1 from child (signals = async notifications, not data transfer)");
    puts("Other IPC: message queues, UNIX domain sockets, TCP sockets, files, memory-mapped files.");
    return 0;
}
