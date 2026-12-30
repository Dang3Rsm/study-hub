// =====================================================================
// 01_cache_hierarchy.cpp — LEVEL: Advanced
// Measure your machine's memory hierarchy with pointer chasing over working
// sets of increasing size. You'll see latency jump at L1 (~32-48KB), L2
// (~256KB-2MB), L3 (several MB), DRAM (~80-100ns).
// Also: row-major vs column-major traversal & prefetcher friendliness.
//
// Numbers every quant dev should know (approx, modern x86):
//   L1 hit ~1ns (4-5 cycles) | L2 ~3-4ns | L3 ~10-20ns | DRAM ~80-100ns
//   branch mispredict ~5ns (15-20 cycles) | syscall ~100ns+ | context switch ~1-5us
//   same-DC network RTT ~10-50us (kernel), ~1-2us (kernel bypass)
// =====================================================================
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <random>
#include <vector>

double chase_ns(std::size_t bytes) {
    std::size_t n = bytes / sizeof(std::size_t);
    std::vector<std::size_t> idx(n); std::iota(idx.begin(), idx.end(), 0);
    std::shuffle(idx.begin() + 1, idx.end(), std::mt19937_64(1));
    std::vector<std::size_t> next(n);
    for (std::size_t i = 0; i < n; ++i) next[idx[i]] = idx[(i + 1) % n];   // single random cycle
    std::size_t p = 0; constexpr std::size_t STEPS = 20'000'000;
    auto t0 = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < STEPS; ++i) p = next[p];                   // dependent loads: no MLP
    double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / STEPS;
    if (p == 12345678901) std::puts("");   // keep p alive
    return ns;
}

int main() {
    std::puts("working set -> ns per dependent load");
    for (std::size_t kb : {16, 32, 64, 128, 256, 512, 1024, 4096, 16384, 65536, 262144})
        std::printf("%8zu KB : %6.2f ns\n", kb, chase_ns(kb * 1024));

    constexpr int R = 4096, C = 4096;
    std::vector<int> m(R * C, 1); long s = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < R; ++i) for (int j = 0; j < C; ++j) s += m[i * C + j];   // row-major: sequential
    auto t1 = std::chrono::steady_clock::now();
    for (int j = 0; j < C; ++j) for (int i = 0; i < R; ++i) s += m[i * C + j];   // column: stride 16KB
    auto t2 = std::chrono::steady_clock::now();
    auto ms = [](auto d) { return std::chrono::duration<double, std::milli>(d).count(); };
    std::printf("row-major %.1f ms, column-major %.1f ms (s=%ld)\n", ms(t1 - t0), ms(t2 - t1), s);
}
