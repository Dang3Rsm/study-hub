// =====================================================================
// 06_spinlock_backoff.cpp — LEVEL: Advanced
// Spinlock with test-and-test-and-set (TTAS) + _mm_pause.
// Why TTAS: spinning on exchange() writes the line every iteration (cache
// line ping-pong); spinning on a load() keeps it Shared in local cache.
// _mm_pause: hints the CPU we're spinning (saves power, avoids memory-order
// mis-speculation penalty on exit, helps the sibling hyperthread).
// Spinlocks only make sense when critical sections are tiny & threads pinned.
// =====================================================================
#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>
#if defined(__x86_64__)
#include <immintrin.h>
#define CPU_RELAX() _mm_pause()
#else
#define CPU_RELAX() ((void)0)
#endif

class Spinlock {
    std::atomic<bool> locked_{false};
public:
    void lock() {
        for (;;) {
            if (!locked_.exchange(true, std::memory_order_acquire)) return;
            while (locked_.load(std::memory_order_relaxed)) CPU_RELAX();
        }
    }
    void unlock() { locked_.store(false, std::memory_order_release); }
};

template <class L> double bench(int threads) {
    L lk; long counter = 0; constexpr long N = 2'000'000;
    auto t0 = std::chrono::steady_clock::now();
    std::vector<std::thread> ts;
    for (int t = 0; t < threads; ++t) ts.emplace_back([&] { for (long i = 0; i < N / threads; ++i) { std::lock_guard g(lk); ++counter; } });
    for (auto& t : ts) t.join();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

int main() {
    for (int th : {1, 2, 4})
        std::printf("threads=%d  spinlock %.1f ms   std::mutex %.1f ms\n", th, bench<Spinlock>(th), bench<std::mutex>(th));
    std::puts("With more threads than cores, spinlocks collapse (spinning on a descheduled owner).");
}
