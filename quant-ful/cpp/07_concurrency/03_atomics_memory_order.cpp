// =====================================================================
// 03_atomics_memory_order.cpp — LEVEL: Advanced (top interview topic)
//
// std::atomic<T>: indivisible ops. memory_order controls REORDERING:
//  relaxed  : atomicity only, no ordering. (counters, stats)
//  acquire  : on load — later reads/writes can't move BEFORE it
//  release  : on store — earlier reads/writes can't move AFTER it
//  acq_rel  : both (read-modify-write ops)
//  seq_cst  : default; single total order across all seq_cst ops (costs an
//             MFENCE / XCHG on x86 for stores)
//
// Release/acquire pairing = "message passing": if thread B's acquire-load
// sees the value written by A's release-store, B sees everything A wrote
// before that store.
//
// x86 is TSO (total store order): only store->load reordering happens in HW,
// so acquire/release are ~free there. ARM/POWER are weaker -> real fences.
// The COMPILER can reorder too, on every arch — so you still need them.
// =====================================================================
#include <atomic>
#include <cassert>
#include <cstdio>
#include <thread>

std::atomic<bool> ready{false};
int payload = 0;                       // plain non-atomic data

void producer() {
    payload = 42;                                   // (1)
    ready.store(true, std::memory_order_release);   // (2) publishes (1)
}
void consumer() {
    while (!ready.load(std::memory_order_acquire)) { /* spin */ }   // (3)
    assert(payload == 42);                                           // (4) guaranteed
}

// Store-buffer litmus test: can both r1 and r2 be 0? With relaxed (and even
// acq/rel) YES — even on x86 (store->load reordering). With seq_cst: NO.
std::atomic<int> X{0}, Y{0}; int r1, r2;

int main() {
    std::thread c(consumer), p(producer); p.join(); c.join();
    std::puts("message passing with release/acquire: OK");

    int both_zero = 0;
    for (int i = 0; i < 20000; ++i) {
        X = 0; Y = 0;
        std::thread a([] { X.store(1, std::memory_order_relaxed); r1 = Y.load(std::memory_order_relaxed); });
        std::thread b([] { Y.store(1, std::memory_order_relaxed); r2 = X.load(std::memory_order_relaxed); });
        a.join(); b.join();
        both_zero += (r1 == 0 && r2 == 0);
    }
    std::printf("store-buffer litmus (relaxed): r1==r2==0 observed %d / 20000 times\n", both_zero);
    std::puts("(may be 0 here because thread start-up serialises; the outcome is still ALLOWED)");

    // Compare-and-swap (CAS) loop: the building block of lock-free algorithms
    std::atomic<long> best_bid{100};
    auto try_improve = [&](long px) {
        long cur = best_bid.load(std::memory_order_relaxed);
        while (px > cur && !best_bid.compare_exchange_weak(cur, px, std::memory_order_acq_rel, std::memory_order_relaxed)) {
            // cur reloaded by CAS on failure; loop
        }
    };
    std::thread t1([&] { for (long i = 0; i < 1000; ++i) try_improve(100 + i); });
    std::thread t2([&] { for (long i = 0; i < 1000; ++i) try_improve(500 + i); });
    t1.join(); t2.join();
    std::printf("best_bid=%ld (expect 1499)  lock_free=%d\n", best_bid.load(), best_bid.is_lock_free());
    // ABA problem: CAS sees A, another thread changes A->B->A, CAS succeeds wrongly.
    // Fixes: tagged pointers (version counter), hazard pointers, epoch-based reclamation.
}
