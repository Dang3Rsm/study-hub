// =====================================================================
// Tick-to-trade pipeline — the skeleton of every HFT system.
//
//   [MD thread]  --Spsc<Tick>-->  [Strategy+Risk thread]  --Spsc<OrderMsg>-->  [Gateway thread]
//   decode feed                   update book state,                          encode wire msg,
//   timestamp t0                  signal, risk checks                         "send", timestamp t1
//
// Metric: tick-to-trade = t1 - t0 for ticks that produced an order.
// Each thread is pinned to its own core and BUSY-POLLS (never sleeps).
// Strategy: microprice-imbalance taker — if order-book imbalance strongly
// predicts the next move, cross the spread. (Toy signal! Real alpha is the
// hard part; the infra is what you're learning here.)
// =====================================================================
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <thread>
#include <vector>
#include <pthread.h>
#include "spsc.hpp"

using Clock = std::chrono::steady_clock;
inline std::int64_t now_ns() { return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count(); }

struct Tick { std::int64_t t0; std::uint64_t seq; std::int32_t bid, ask, bid_sz, ask_sz; };
struct OrderMsg { std::int64_t t0; std::uint64_t cl_ord_id; std::int32_t px, qty; char side; };

void pin(unsigned cpu) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(cpu % std::max(1u, std::thread::hardware_concurrency()), &s); pthread_setaffinity_np(pthread_self(), sizeof s, &s); }

struct RiskLimits { std::int32_t max_order_qty = 500, max_position = 2000; std::int64_t max_orders_per_sec = 100000; };

int main() {
    constexpr std::uint64_t N_TICKS = 2'000'000;
    Spsc<Tick> md_q(1 << 14);
    Spsc<OrderMsg> ord_q(1 << 14);
    std::atomic<bool> md_done{false}, strat_done{false};
    std::vector<std::int64_t> t2t; t2t.reserve(N_TICKS);
    std::uint64_t orders_sent = 0, risk_rejects = 0; std::int64_t final_pos = 0;

    // ---------------- Gateway: encode a FIX-like NewOrderSingle and "send"
    std::thread gw([&] {
        pin(3); char wire[128]; OrderMsg o;
        for (;;) {
            if (ord_q.pop(o)) {
                int n = std::snprintf(wire, sizeof wire, "35=D|11=%lu|54=%c|38=%d|44=%d|", (unsigned long)o.cl_ord_id, o.side, o.qty, o.px);
                (void)n;   // real system: write to a kernel-bypass TCP socket here
                t2t.push_back(now_ns() - o.t0);
                ++orders_sent;
            } else if (strat_done.load(std::memory_order_acquire)) { while (ord_q.pop(o)) { t2t.push_back(now_ns() - o.t0); ++orders_sent; } break; }
        }
    });

    // ---------------- Strategy + pre-trade risk
    std::thread strat([&] {
        pin(2); Tick t; std::int64_t pos = 0; std::uint64_t id = 1;
        RiskLimits L; double ema_imb = 0;
        auto handle = [&](const Tick& t) {
            double imb = double(t.bid_sz - t.ask_sz) / (t.bid_sz + t.ask_sz);   // order book imbalance in [-1,1]
            ema_imb = 0.8 * ema_imb + 0.2 * imb;
            char side = 0; std::int32_t px = 0, qty = 100;
            if (ema_imb > 0.3) { side = 'B'; px = t.ask; } else if (ema_imb < -0.3) { side = 'S'; px = t.bid; }
            if (!side) return;
            std::int64_t new_pos = pos + (side == 'B' ? qty : -qty);
            if (qty > L.max_order_qty || new_pos > L.max_position || new_pos < -L.max_position) { ++risk_rejects; return; }   // pre-trade risk
            pos = new_pos;
            while (!ord_q.push({t.t0, id++, px, qty, side})) {}
        };
        for (;;) {
            if (md_q.pop(t)) handle(t);
            else if (md_done.load(std::memory_order_acquire)) { while (md_q.pop(t)) handle(t); break; }
        }
        final_pos = pos;
        strat_done.store(true, std::memory_order_release);
    });

    // ---------------- Market data: synthetic feed, stamped on "arrival"
    std::thread md([&] {
        pin(1); std::mt19937 rng(9); std::int32_t mid = 100000;
        std::uint64_t dropped = 0;
        for (std::uint64_t s = 1; s <= N_TICKS; ++s) {
            if (rng() % 50 == 0) mid += (rng() & 1) ? 1 : -1;
            Tick t{now_ns(), s, mid - 1, mid + 1, std::int32_t(1 + rng() % 1000), std::int32_t(1 + rng() % 1000)};
            if (!md_q.push(t)) ++dropped;   // real feed can't apply back-pressure: you drop & must resync
            for (int spin = 0; spin < 50; ++spin) asm volatile("");   // inter-arrival gap (asm stops the loop being optimised away)
        }
        if (dropped) std::printf("md: dropped %lu ticks (consumer too slow!)\n", (unsigned long)dropped);
        md_done.store(true, std::memory_order_release);
    });

    md.join(); strat.join(); gw.join();
    std::sort(t2t.begin(), t2t.end()); auto n = t2t.size();
    std::printf("ticks=%lu orders=%lu risk_rejects=%lu final_position=%ld\n", (unsigned long)N_TICKS, (unsigned long)orders_sent, (unsigned long)risk_rejects, (long)final_pos);
    if (n) std::printf("tick-to-trade ns: min=%ld p50=%ld p90=%ld p99=%ld p99.9=%ld max=%ld\n",
                       (long)t2t[0], (long)t2t[n / 2], (long)t2t[n * 9 / 10], (long)t2t[n * 99 / 100], (long)t2t[n * 999 / 1000], (long)t2t.back());
}
