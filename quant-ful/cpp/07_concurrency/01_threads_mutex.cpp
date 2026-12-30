// =====================================================================
// 01_threads_mutex.cpp — LEVEL: Intermediate
// std::thread, join/detach, data races (UB!), mutex, lock_guard,
// unique_lock, scoped_lock (deadlock-free multi-lock), shared_mutex
// (readers/writer), std::jthread (auto-join + stop_token, C++20).
// Build with -pthread. Run with -fsanitize=thread to detect races.
// =====================================================================
#include <atomic>
#include <cstdio>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>

int racy = 0;
int safe = 0; std::mutex m;

struct Account { std::mutex mu; long bal = 1000; };
void transfer(Account& a, Account& b, long amt) {
    std::scoped_lock lk(a.mu, b.mu);   // locks both with deadlock avoidance (std::lock)
    a.bal -= amt; b.bal += amt;
}

int main() {
    std::vector<std::thread> ts;
    for (int t = 0; t < 4; ++t)
        ts.emplace_back([] {
            for (int i = 0; i < 100000; ++i) {
                ++racy;                                   // DATA RACE: UB, lost updates
                std::lock_guard<std::mutex> g(m); ++safe; // protected
            }
        });
    for (auto& t : ts) t.join();
    std::printf("racy=%d (expected 400000)  safe=%d\n", racy, safe);

    // Deadlock: T1 locks A then B, T2 locks B then A. scoped_lock fixes ordering.
    Account A, B;
    std::thread t1([&] { for (int i = 0; i < 10000; ++i) transfer(A, B, 1); });
    std::thread t2([&] { for (int i = 0; i < 10000; ++i) transfer(B, A, 1); });
    t1.join(); t2.join();
    std::printf("A=%ld B=%ld total=%ld\n", A.bal, B.bal, A.bal + B.bal);

    // Readers-writer lock: many readers of a config/ref-data, rare writer
    std::shared_mutex rw; int config = 1;
    std::thread reader([&] { std::shared_lock r(rw); std::printf("read config=%d\n", config); });
    std::thread writer([&] { std::unique_lock w(rw); config = 2; });
    reader.join(); writer.join();

    // jthread with cooperative cancellation
    std::atomic<long> spins{0};
    {
        std::jthread worker([&](std::stop_token st) { while (!st.stop_requested()) spins.fetch_add(1, std::memory_order_relaxed); });
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }   // destructor: request_stop() + join()
    std::printf("worker spun %ld times then stopped\n", spins.load());
    std::printf("hardware_concurrency=%u\n", std::thread::hardware_concurrency());
}
