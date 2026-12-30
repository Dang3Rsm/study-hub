// Latency benchmark: per-operation latency distribution of both books on the
// same realistic-ish stream (most activity near the touch, many cancels —
// real feeds are ~90%+ adds/cancels, few trades).
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
#include "ob/fast_book.hpp"
#include "ob/simple_book.hpp"
using namespace ob;

struct Op { char type; OrderId id; Side side; Price px; Qty qty; };

std::vector<Op> make_stream(int n) {
    std::mt19937_64 rng(7); std::vector<Op> ops; ops.reserve(n);
    std::vector<OrderId> live; OrderId next = 1;
    std::normal_distribution<double> off(0, 4);
    for (int i = 0; i < n; ++i) {
        int r = rng() % 100;
        if (r < 50 || live.size() < 100) { Side s = rng() & 1 ? Side::Buy : Side::Sell;
            Price px = 10000 + (s == Side::Buy ? -1 : 1) * (1 + std::abs((int)off(rng)));
            if (rng() % 20 == 0) px += s == Side::Buy ? 3 : -3;   // occasional crossing order
            ops.push_back({'A', next, s, px, Qty(1 + rng() % 100)}); live.push_back(next++); }
        else if (r < 95) { std::size_t k = rng() % live.size(); ops.push_back({'C', live[k], Side::Buy, 0, 0}); live[k] = live.back(); live.pop_back(); }
        else ops.push_back({'M', next++, rng() & 1 ? Side::Buy : Side::Sell, 0, Qty(1 + rng() % 50)});
    }
    return ops;
}

template <class B> void run(const char* name, B& b, const std::vector<Op>& ops) {
    std::vector<double> lat; lat.reserve(ops.size()); std::vector<Trade> t; t.reserve(1024); std::size_t trades = 0;
    for (auto& o : ops) {
        auto t0 = std::chrono::steady_clock::now();
        if (o.type == 'A') b.add(o.id, o.side, o.px, o.qty, t); else if (o.type == 'C') b.cancel(o.id); else b.market(o.id, o.side, o.qty, t);
        lat.push_back(std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count());
        trades += t.size(); t.clear();
    }
    std::sort(lat.begin(), lat.end()); auto n = lat.size();
    double sum = 0; for (double x : lat) sum += x;
    std::printf("%-10s mean=%6.1f p50=%6.1f p99=%7.1f p99.9=%8.1f max=%9.1f ns  (trades=%zu)\n", name, sum / n, lat[n / 2], lat[n * 99 / 100], lat[n * 999 / 1000], lat.back(), trades);
}

int main() {
    auto ops = make_stream(2'000'000);
    SimpleBook s; FastBook f(9000, 11000, 1 << 18);   // size the pool to the real max live count: smaller = more cache hits
    run("SimpleBook", s, ops);
    run("FastBook", f, ops);
    std::printf("live orders at end: %zu\n", f.order_count());
    std::puts("(includes ~20ns clock overhead per sample; see cpp/08_low_latency/03)");
}
