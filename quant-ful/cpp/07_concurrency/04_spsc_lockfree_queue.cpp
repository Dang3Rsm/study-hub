// =====================================================================
// 04_spsc_lockfree_queue.cpp — LEVEL: Advanced (THE classic HFT component)
// Single-Producer Single-Consumer ring buffer. Used between: feed handler
// thread -> strategy thread -> order gateway thread.
// Techniques: power-of-2 capacity & mask, head/tail on separate cache lines
// (avoid false sharing), release/acquire, CACHED copies of the other side's
// index (avoid cache-line ping-pong on every op — the "Rigtorp" trick).
// =====================================================================
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <new>
#include <thread>
#include <vector>
#include <pthread.h>

constexpr std::size_t CL = 64;

template <class T> class SpscQueue {
    static_assert(std::is_trivially_copyable_v<T>);
public:
    explicit SpscQueue(std::size_t cap_pow2) : mask_(cap_pow2 - 1), buf_(new T[cap_pow2]) {}
    bool try_push(const T& v) {
        const auto t = tail_.load(std::memory_order_relaxed);        // only producer writes tail
        if (t - head_cache_ > mask_) {                                // looks full: refresh cache
            head_cache_ = head_.load(std::memory_order_acquire);
            if (t - head_cache_ > mask_) return false;
        }
        buf_[t & mask_] = v;
        tail_.store(t + 1, std::memory_order_release);               // publish element
        return true;
    }
    bool try_pop(T& out) {
        const auto h = head_.load(std::memory_order_relaxed);        // only consumer writes head
        if (h == tail_cache_) {
            tail_cache_ = tail_.load(std::memory_order_acquire);
            if (h == tail_cache_) return false;
        }
        out = buf_[h & mask_];
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
private:
    const std::size_t mask_;
    std::unique_ptr<T[]> buf_;
    alignas(CL) std::atomic<std::size_t> tail_{0};   // producer line
    alignas(CL) std::size_t head_cache_{0};          // producer's private cache of head
    alignas(CL) std::atomic<std::size_t> head_{0};   // consumer line
    alignas(CL) std::size_t tail_cache_{0};          // consumer's private cache of tail
};

void pin(int cpu) {   // pin thread to a core: avoids migrations (Linux only)
    cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu, &s);
    pthread_setaffinity_np(pthread_self(), sizeof s, &s);
}

int main() {
    constexpr long N = 10'000'000;
    SpscQueue<long> q(1 << 12);
    unsigned ncpu = std::max(2u, std::thread::hardware_concurrency());
    auto t0 = std::chrono::steady_clock::now();
    std::thread cons([&] {
        pin(1 % ncpu); long v, expect = 0;
        while (expect < N) if (q.try_pop(v)) { if (v != expect) { std::puts("ORDER BUG"); std::abort(); } ++expect; }
    });
    std::thread prod([&] { pin(0); for (long i = 0; i < N; ++i) while (!q.try_push(i)) {} });
    prod.join(); cons.join();
    double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("SPSC throughput: %.1f M msgs/s (%.1f ns/msg)\n", N / s / 1e6, s * 1e9 / N);

    // Round-trip latency (ping-pong) with two queues
    SpscQueue<long> ping(1024), pong(1024);
    constexpr int R = 200000; std::vector<double> lat; lat.reserve(R);
    std::thread echo([&] { pin(1 % ncpu); long v; for (int i = 0; i < R; ++i) { while (!ping.try_pop(v)) {} while (!pong.try_push(v)) {} } });
    pin(0);
    for (int i = 0; i < R; ++i) {
        auto a = std::chrono::steady_clock::now(); long v;
        while (!ping.try_push(i)) {} while (!pong.try_pop(v)) {}
        lat.push_back(std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - a).count());
    }
    echo.join();
    std::sort(lat.begin(), lat.end());
    std::printf("RTT ns: p50=%.0f p99=%.0f p99.9=%.0f max=%.0f\n", lat[R / 2], lat[R * 99 / 100], lat[R * 999 / 1000], lat.back());
}
// EXERCISES: (1) remove the alignas -> measure. (2) remove the cached indices
// -> measure. (3) Make it MPSC with a CAS on tail. (4) batch pops.
