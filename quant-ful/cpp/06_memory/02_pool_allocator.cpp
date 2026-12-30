// =====================================================================
// 02_pool_allocator.cpp — LEVEL: Advanced
// malloc/new on the hot path = unpredictable latency (locks, syscalls (brk/
// mmap), page faults). Solution: pre-allocate at startup.
//  * Object pool / free list: O(1) alloc/free of fixed-size objects
//  * Measure the difference vs new/delete.
// =====================================================================
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <new>
#include <vector>

struct Order { std::uint64_t id; std::int64_t px; std::int32_t qty; char side; Order* next; Order* prev; };

template <class T> class ObjectPool {
    union Slot { Slot* next_free; alignas(T) unsigned char storage[sizeof(T)]; };
    std::unique_ptr<Slot[]> slots_;
    Slot* free_ = nullptr;
public:
    explicit ObjectPool(std::size_t n) : slots_(new Slot[n]) {
        for (std::size_t i = 0; i < n; ++i) { slots_[i].next_free = free_; free_ = &slots_[i]; }
        // touch memory now so page faults happen at startup, not in trading
    }
    template <class... Args> T* create(Args&&... args) {
        if (!free_) return nullptr;              // pool exhausted: decide policy (reject/grow)
        Slot* s = free_; free_ = s->next_free;
        return new (s->storage) T{std::forward<Args>(args)...};   // placement new
    }
    void destroy(T* p) {
        p->~T();
        Slot* s = reinterpret_cast<Slot*>(p);
        s->next_free = free_; free_ = s;
    }
};

int main() {
    constexpr int N = 5'000'000, LIVE = 1000;
    ObjectPool<Order> pool(LIVE);
    std::vector<Order*> live(LIVE);

    auto bench = [&](auto alloc, auto dealloc) {
        for (int i = 0; i < LIVE; ++i) live[i] = alloc(i);
        auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < N; ++i) { int k = (i * 7) % LIVE; dealloc(live[k]); live[k] = alloc(i); }
        auto dt = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / N;
        for (auto p : live) dealloc(p);
        return dt;
    };
    double heap = bench([](int i) { return new Order{std::uint64_t(i), 0, 0, 'B', nullptr, nullptr}; },
                        [](Order* o) { delete o; });
    double pooled = bench([&](int i) { return pool.create(std::uint64_t(i), 0, 0, 'B', nullptr, nullptr); },
                          [&](Order* o) { pool.destroy(o); });
    std::printf("new/delete: %.2f ns/op   pool: %.2f ns/op\n", heap, pooled);
    std::puts("Note: glibc malloc has thread caches (tcache) so mean is OK; the real win is the TAIL (p99.9) and determinism.");
}
