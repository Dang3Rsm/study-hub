// =====================================================================
// 03_timing_rdtsc_histogram.cpp — LEVEL: Advanced
// How to MEASURE latency properly:
//  * clocks: steady_clock (CLOCK_MONOTONIC via vDSO, ~20ns), rdtsc (~7ns,
//    cycles; needs invariant TSC & calibration), rdtscp (waits for prior insns)
//  * never report the mean only: report p50/p90/p99/p99.9/max (tails!)
//  * warm-up, pin threads, avoid printing inside the measured loop
//  * coordinated omission (Gil Tene): a load generator that waits for slow
//    responses under-reports tail latency.
// =====================================================================
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <vector>
#if defined(__x86_64__)
#include <x86intrin.h>
inline std::uint64_t ticks() { unsigned aux; return __rdtscp(&aux); }
#else
inline std::uint64_t ticks() { return std::chrono::steady_clock::now().time_since_epoch().count(); }
#endif

double calibrate_ghz() {
    auto t0 = std::chrono::steady_clock::now(); auto c0 = ticks();
    while (std::chrono::steady_clock::now() - t0 < std::chrono::milliseconds(200)) {}
    auto c1 = ticks();
    return (c1 - c0) / std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
}

void report(const char* name, std::vector<double>& v) {
    std::sort(v.begin(), v.end()); auto n = v.size();
    std::printf("%-22s p50=%7.1f p90=%7.1f p99=%7.1f p99.9=%8.1f max=%9.1f ns\n", name,
                v[n / 2], v[n * 9 / 10], v[n * 99 / 100], v[n * 999 / 1000], v.back());
}

int main() {
    double ghz = calibrate_ghz();
    std::printf("TSC ~ %.3f GHz\n", ghz);
    constexpr int N = 1'000'000;
    std::vector<double> a(N), b(N), c(N);
    for (int i = 0; i < N; ++i) { auto t0 = ticks(); auto t1 = ticks(); a[i] = (t1 - t0) / ghz; }
    for (int i = 0; i < N; ++i) { auto t0 = std::chrono::steady_clock::now(); auto t1 = std::chrono::steady_clock::now();
        b[i] = std::chrono::duration<double, std::nano>(t1 - t0).count(); }
    for (int i = 0; i < N; ++i) { timespec x, y; clock_gettime(CLOCK_REALTIME, &x); clock_gettime(CLOCK_REALTIME, &y);
        c[i] = (y.tv_sec - x.tv_sec) * 1e9 + (y.tv_nsec - x.tv_nsec); }
    report("rdtscp overhead", a); report("steady_clock overhead", b); report("CLOCK_REALTIME", c);
    std::puts("The max shows OS jitter: interrupts, scheduler ticks, SMIs. Isolate cores (isolcpus, nohz_full) to reduce.");
}
