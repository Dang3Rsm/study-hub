// =====================================================================
// 02_condvar_producer_consumer.cpp — LEVEL: Intermediate
// Blocking bounded queue with mutex + 2 condition variables.
// Key rules: always wait with a predicate (spurious wakeups!), notify after
// changing state, understand lost-wakeup. This is the "slow but simple" queue;
// compare its latency with the lock-free SPSC in 04.
// =====================================================================
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <optional>
#include <thread>

template <class T> class BlockingQueue {
    std::mutex m_; std::condition_variable not_empty_, not_full_;
    std::deque<T> q_; std::size_t cap_; bool closed_ = false;
public:
    explicit BlockingQueue(std::size_t cap) : cap_(cap) {}
    void push(T v) {
        std::unique_lock lk(m_);
        not_full_.wait(lk, [&] { return q_.size() < cap_; });   // predicate handles spurious wakeups
        q_.push_back(std::move(v));
        lk.unlock();                 // unlock before notify: woken thread can grab lock immediately
        not_empty_.notify_one();
    }
    std::optional<T> pop() {
        std::unique_lock lk(m_);
        not_empty_.wait(lk, [&] { return !q_.empty() || closed_; });
        if (q_.empty()) return std::nullopt;
        T v = std::move(q_.front()); q_.pop_front();
        lk.unlock(); not_full_.notify_one();
        return v;
    }
    void close() { { std::lock_guard g(m_); closed_ = true; } not_empty_.notify_all(); }
};

int main() {
    BlockingQueue<int> q(16);
    long sum = 0;
    std::thread consumer([&] { while (auto v = q.pop()) sum += *v; });
    std::thread producer([&] { for (int i = 1; i <= 100000; ++i) q.push(i); q.close(); });
    producer.join(); consumer.join();
    std::printf("sum=%ld expected=%ld\n", sum, 100000L * 100001 / 2);
}
