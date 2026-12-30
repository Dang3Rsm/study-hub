// =====================================================================
// 05_false_sharing.cpp — LEVEL: Advanced
// Two threads write DIFFERENT variables that sit on the SAME cache line.
// MESI coherence protocol bounces the line between cores (Modified ->
// Invalid -> ...). Result: massive slowdown with no logical sharing.
// =====================================================================
#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

struct Packed { std::atomic<long> a{0}; std::atomic<long> b{0}; };                 // same line
struct Padded { alignas(64) std::atomic<long> a{0}; alignas(64) std::atomic<long> b{0}; };  // separate lines

template <class S> double run() {
    S s; constexpr long N = 50'000'000;
    auto t0 = std::chrono::steady_clock::now();
    std::thread t1([&] { for (long i = 0; i < N; ++i) s.a.fetch_add(1, std::memory_order_relaxed); });
    std::thread t2([&] { for (long i = 0; i < N; ++i) s.b.fetch_add(1, std::memory_order_relaxed); });
    t1.join(); t2.join();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

int main() {
    std::printf("same cache line : %.0f ms\n", run<Packed>());
    std::printf("padded (64B)    : %.0f ms\n", run<Padded>());
    std::puts("Tip: perf c2c record/report finds false sharing in real programs.");
}
