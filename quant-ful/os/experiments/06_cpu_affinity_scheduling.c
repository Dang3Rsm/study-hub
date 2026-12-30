/* OS 06 — CPU affinity & scheduling: sched_setaffinity, SCHED_FIFO (needs root),
 * reading which CPU you're on, measuring scheduler jitter (time gaps while busy-spinning).
 * Build: gcc -O2 06_cpu_affinity_scheduling.c -o aff && ./aff
 * Production HFT box: isolcpus=2-7 nohz_full=2-7 rcu_nocbs=2-7 kernel params,
 * IRQs steered away (/proc/irq/N/smp_affinity), C-states/turbo pinned in BIOS.
 */
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <time.h>

static long long now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000LL + t.tv_nsec; }

int main(void) {
    cpu_set_t set; CPU_ZERO(&set); CPU_SET(0, &set);
    if (sched_setaffinity(0, sizeof set, &set) == 0) printf("pinned to CPU 0, now on CPU %d\n", sched_getcpu());
    struct sched_param sp = { .sched_priority = 50 };
    if (sched_setscheduler(0, SCHED_FIFO, &sp) != 0) printf("SCHED_FIFO needs root/CAP_SYS_NICE (normal: CFS/EEVDF scheduler)\n");

    /* Jitter: spin for 2s, record gaps > 5us between consecutive clock reads */
    long long start = now_ns(), prev = start, maxgap = 0; int gaps = 0;
    while (prev - start < 2000000000LL) {
        long long t = now_ns(), g = t - prev;
        if (g > 5000) { gaps++; if (g > maxgap) maxgap = g; }
        prev = t;
    }
    printf("in 2s of spinning: %d interruptions > 5us, worst %.1f us (timer ticks, IRQs, other tasks)\n", gaps, maxgap / 1e3);
    return 0;
}
