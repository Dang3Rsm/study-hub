// =====================================================================
// 02_branch_prediction.cpp — LEVEL: Advanced
// The famous "why is processing a sorted array faster" experiment +
// branchless techniques + [[likely]]/[[unlikely]] (C++20) + __builtin_expect.
// Note: at -O2/-O3 the compiler may already emit cmov/SIMD for the simple
// loop; compile with -O1 to see the effect clearly, then compare.
// =====================================================================
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

__attribute__((noinline)) long branchy(const std::vector<int>& v) {
    long s = 0;
    for (int x : v) if (x >= 128) s += x;
    return s;
}
__attribute__((noinline)) long branchless(const std::vector<int>& v) {
    long s = 0;
    for (int x : v) { int mask = -(x >= 128); s += x & mask; }   // no jump: mask is 0 or all-ones
    return s;
}

int process(int msg_type) {
    if (msg_type == 0) [[likely]] return 1;          // hot path laid out as fall-through
    else [[unlikely]] return 2;                        // cold code moved away
}

int main() {
    std::vector<int> v(1 << 24);
    std::mt19937 rng(7); for (auto& x : v) x = rng() % 256;
    auto time = [](auto f) { auto t0 = std::chrono::steady_clock::now(); long r = f();
        return std::make_pair(r, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); };

    auto [r1, t_unsorted] = time([&] { return branchy(v); });
    auto [r2, t_less] = time([&] { return branchless(v); });
    std::sort(v.begin(), v.end());
    auto [r3, t_sorted] = time([&] { return branchy(v); });
    std::printf("branchy unsorted %.1f ms | branchless %.1f ms | branchy sorted %.1f ms (%ld %ld %ld)\n",
                t_unsorted, t_less, t_sorted, r1, r2, r3);
    std::printf("process=%d\n", process(0));
    std::puts("Measure mispredicts: perf stat -e branches,branch-misses ./prog");
}
