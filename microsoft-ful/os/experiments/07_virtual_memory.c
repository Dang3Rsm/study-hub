// OS 07 — Virtual memory you can observe: lazy allocation (page faults on first touch), copy-on-write after fork,
// and page size. Uses getrusage() fault counters.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static long minflt(void) { struct rusage u; getrusage(RUSAGE_SELF, &u); return u.ru_minflt; }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);   // unbuffered: children call _exit(), which would discard buffered output
    long page = sysconf(_SC_PAGESIZE); size_t sz = 256UL << 20;   // 256 MiB
    printf("page size: %ld bytes; mapping %zu MiB = %zu pages\n", page, sz >> 20, sz / page);
    char* p = mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) { perror("mmap"); return 1; }
    long f0 = minflt(); double t0 = now();
    printf("after mmap: %ld new faults (virtual space reserved, no physical memory yet)\n", minflt() - f0);
    for (size_t i = 0; i < sz; i += page) p[i] = 1;                 // first touch of each page -> minor fault
    double t1 = now(); long f1 = minflt();
    printf("touching every page: %ld faults, %.0f ms (%.2f µs per fault: kernel zeroes a page and maps it)\n", f1 - f0, (t1 - t0) * 1e3, (t1 - t0) * 1e6 / (f1 - f0));
    t0 = now(); for (size_t i = 0; i < sz; i += page) p[i] = 2; t1 = now();
    printf("touching again: %ld faults, %.0f ms (already mapped: TLB/page-table hit)\n", minflt() - f1, (t1 - t0) * 1e3);

    pid_t c = fork();   // child shares pages read-only; a write triggers copy-on-write
    if (c == 0) {
        long g0 = minflt(); volatile long s = 0; for (size_t i = 0; i < sz; i += page) s += p[i];
        long g1 = minflt(); for (size_t i = 0; i < sz; i += page) p[i] = 3;
        printf("child after fork: reading all pages -> %ld faults, writing all pages -> %ld faults (copy-on-write copies)\n", g1 - g0, minflt() - g1);
        _exit(0);
    }
    waitpid(c, NULL, 0);
    printf("parent still sees p[0]=%d (child's writes went to private copies)\n", p[0]);
    munmap(p, sz);
    puts("Related: major faults need disk I/O (swap/file-backed); thrashing = working set > RAM; TLB caches translations; huge pages cut TLB misses.");
    return 0;
}
