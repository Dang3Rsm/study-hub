#pragma once
// Lock-free SPSC ring buffer (see cpp/07_concurrency/04 for the annotated lesson)
#include <atomic>
#include <cstddef>
#include <memory>
#include <type_traits>

template <class T> class Spsc {
    static_assert(std::is_trivially_copyable_v<T>);
    const std::size_t mask_; std::unique_ptr<T[]> buf_;
    alignas(64) std::atomic<std::size_t> tail_{0}; alignas(64) std::size_t head_cache_{0};
    alignas(64) std::atomic<std::size_t> head_{0}; alignas(64) std::size_t tail_cache_{0};
public:
    explicit Spsc(std::size_t pow2) : mask_(pow2 - 1), buf_(new T[pow2]) {}
    bool push(const T& v) {
        auto t = tail_.load(std::memory_order_relaxed);
        if (t - head_cache_ > mask_) { head_cache_ = head_.load(std::memory_order_acquire); if (t - head_cache_ > mask_) return false; }
        buf_[t & mask_] = v; tail_.store(t + 1, std::memory_order_release); return true;
    }
    bool pop(T& out) {
        auto h = head_.load(std::memory_order_relaxed);
        if (h == tail_cache_) { tail_cache_ = tail_.load(std::memory_order_acquire); if (h == tail_cache_) return false; }
        out = buf_[h & mask_]; head_.store(h + 1, std::memory_order_release); return true;
    }
};
