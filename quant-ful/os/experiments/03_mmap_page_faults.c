/* OS 03 — Virtual memory: mmap, page faults, demand paging, huge pages, mlock.
 * Build: gcc -O2 03_mmap_page_faults.c -o pf && ./pf
 * Observe: first touch of each 4KB page = minor page fault (kernel zeroes a
 * page & maps it). Second pass = no faults. HFT apps pre-fault (touch or
 * MAP_POPULATE) and mlockall() at startup so trading never faults.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <time.h>

static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static long minflt(void) { struct rusage u; getrusage(RUSAGE_SELF, &u); return u.ru_minflt; }

int main(void) {
    size_t sz = 512UL << 20;   /* 512 MB */
    char* p = mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    long f0 = minflt(); double t0 = now_ms();
    for (size_t i = 0; i < sz; i += 4096) p[i] = 1;     /* first touch */
    double t1 = now_ms(); long f1 = minflt();
    for (size_t i = 0; i < sz; i += 4096) p[i] = 2;     /* second touch */
    double t2 = now_ms(); long f2 = minflt();
    printf("first touch : %.1f ms, %ld minor faults (~%.0f ns/fault)\n", t1 - t0, f1 - f0, (t1 - t0) * 1e6 / (f1 - f0 + 1));
    printf("second touch: %.1f ms, %ld faults\n", t2 - t1, f2 - f1);
    munmap(p, sz);

    /* MAP_POPULATE pre-faults at mmap time */
    t0 = now_ms(); f0 = minflt();
    p = mmap(NULL, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
    printf("MAP_POPULATE mmap: %.1f ms (faults paid up front: %ld)\n", now_ms() - t0, minflt() - f0);
    /* Transparent Huge Pages hint: 2MB pages -> fewer TLB misses */
    if (madvise(p, sz, MADV_HUGEPAGE) == 0) printf("madvise(MADV_HUGEPAGE) ok (check /sys/kernel/mm/transparent_hugepage/enabled)\n");
    munmap(p, sz);
    /* mlockall(MCL_CURRENT|MCL_FUTURE) prevents swapping; needs RLIMIT_MEMLOCK / CAP_IPC_LOCK */
    return 0;
}
