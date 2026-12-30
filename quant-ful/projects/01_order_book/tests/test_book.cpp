// Unit tests (hand-written scenarios) + randomized DIFFERENTIAL test:
// run the same random stream through SimpleBook (oracle) and FastBook and
// assert identical trades, top of book and depth after every operation.
// This technique catches bugs no hand-written test would.
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include "ob/fast_book.hpp"
#include "ob/simple_book.hpp"

using namespace ob;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

template <class B> void scenario_tests(B& b, const char* name) {
    std::vector<Trade> t;
    // resting orders
    CHECK(b.add(1, Side::Sell, 101, 10, t) == Result::Ok);
    CHECK(b.add(2, Side::Sell, 101, 5, t) == Result::Ok);     // same level, later in time
    CHECK(b.add(3, Side::Sell, 102, 7, t) == Result::Ok);
    CHECK(b.add(4, Side::Buy, 99, 8, t) == Result::Ok);
    CHECK(t.empty());
    CHECK(b.best_bid() == 99 && b.best_ask() == 101);
    CHECK(b.depth(Side::Sell, 101) == 15);
    CHECK(b.add(1, Side::Buy, 50, 1, t) == Result::DuplicateId);

    // aggressive buy crosses two levels: price-time priority
    CHECK(b.add(10, Side::Buy, 102, 17, t) == Result::Ok);
    CHECK(t.size() == 3);
    CHECK((t[0] == Trade{10, 1, 101, 10}));   // oldest at best price first
    CHECK((t[1] == Trade{10, 2, 101, 5}));
    CHECK((t[2] == Trade{10, 3, 102, 2}));     // executes at MAKER price 102
    CHECK(b.best_ask() == 102 && b.depth(Side::Sell, 102) == 5);
    t.clear();

    // limit buy that doesn't cross rests on the book
    CHECK(b.add(11, Side::Buy, 100, 4, t) == Result::Ok && t.empty() && b.best_bid() == 100);
    // cancel restores the previous best
    CHECK(b.cancel(11) == Result::Ok && b.best_bid() == 99);
    CHECK(b.cancel(11) == Result::UnknownId);

    // reduce keeps priority
    CHECK(b.add(12, Side::Buy, 99, 3, t) == Result::Ok);     // behind order 4
    CHECK(b.reduce(4, 2) == Result::Ok && b.depth(Side::Buy, 99) == 5);
    CHECK(b.market(13, Side::Sell, 3, t) == Result::Ok);
    CHECK(t.size() == 2 && t[0].maker == 4 && t[0].qty == 2 && t[1].maker == 12 && t[1].qty == 1);
    t.clear();

    // IOC: unfilled remainder is NOT placed
    CHECK(b.add(14, Side::Buy, 102, 100, t, TimeInForce::IOC) == Result::Ok);
    CHECK(t.size() == 1 && t[0].qty == 5 && b.best_ask() == NO_ASK && b.best_bid() == 99);
    t.clear();
    // FOK: killed if not fully fillable
    CHECK(b.add(15, Side::Sell, 99, 3, t, TimeInForce::FOK) == Result::Killed && t.empty());
    CHECK(b.add(16, Side::Sell, 99, 2, t, TimeInForce::FOK) == Result::Ok && t.size() == 1);
    CHECK(b.order_count() == 0);
    std::printf("scenario tests on %s done\n", name);
}

int main() {
    { SimpleBook s; scenario_tests(s, "SimpleBook"); }
    { FastBook f(1, 1000, 1 << 16); scenario_tests(f, "FastBook"); }

    // ---------------- differential fuzz test
    std::mt19937_64 rng(12345);
    SimpleBook s; FastBook f(900, 1100, 1 << 20);
    std::vector<OrderId> live; OrderId next = 1;
    std::vector<Trade> ts, tf;
    const int OPS = 300000;
    for (int op = 0; op < OPS && failures == 0; ++op) {
        ts.clear(); tf.clear();
        int r = rng() % 100;
        if (r < 55 || live.empty()) {                                    // add limit
            Side side = rng() & 1 ? Side::Buy : Side::Sell;
            Price px = 1000 + (side == Side::Buy ? -1 : 1) * int(rng() % 12) + int(rng() % 5) - 2;   // overlapping -> crosses
            Qty q = 1 + rng() % 50;
            TimeInForce tif = (rng() % 10 == 0) ? TimeInForce::IOC : (rng() % 20 == 0 ? TimeInForce::FOK : TimeInForce::GTC);
            OrderId id = next++;
            auto a = s.add(id, side, px, q, ts, tif), b = f.add(id, side, px, q, tf, tif);
            CHECK(a == b);
            live.push_back(id);
        } else if (r < 85) {                                             // cancel (maybe already filled)
            std::size_t k = rng() % live.size(); OrderId id = live[k];
            CHECK(s.cancel(id) == f.cancel(id));
            live[k] = live.back(); live.pop_back();
        } else if (r < 95) {                                             // reduce
            OrderId id = live[rng() % live.size()]; Qty q = rng() % 20;
            CHECK(s.reduce(id, q) == f.reduce(id, q));
        } else {                                                         // market
            Side side = rng() & 1 ? Side::Buy : Side::Sell; Qty q = 1 + rng() % 80; OrderId id = next++;
            CHECK(s.market(id, side, q, ts) == f.market(id, side, q, tf));
        }
        CHECK(ts == tf);
        CHECK(s.best_bid() == f.best_bid());
        CHECK(s.best_ask() == f.best_ask());
        CHECK(s.order_count() == f.order_count());
        CHECK(s.best_bid() == NO_BID || s.best_ask() == NO_ASK || s.best_bid() < s.best_ask());   // book never crossed
        for (Price p = 985; p <= 1015; p += 3) { CHECK(s.depth(Side::Buy, p) == f.depth(Side::Buy, p)); CHECK(s.depth(Side::Sell, p) == f.depth(Side::Sell, p)); }
        if (failures) std::printf("first failure at op %d\n", op);
    }
    std::printf("differential test: %d ops, %zu live orders at end, failures=%d\n", OPS, s.order_count(), failures);
    return failures ? 1 : 0;
}
