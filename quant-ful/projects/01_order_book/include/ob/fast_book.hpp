#pragma once
// =====================================================================
// FastBook — a low-latency order book in the style used by real systems.
//
// Design decisions (each is an interview talking point):
//  1. Prices are integer ticks within a known band [min_px, max_px] ->
//     price levels live in a flat ARRAY indexed by (px - min_px). O(1) level
//     lookup, no tree, no allocation. (Bands come from exchange price limits.)
//  2. Orders live in a pre-allocated POOL (vector + free list): zero malloc
//     on the hot path. Orders reference each other by 32-bit INDEX, not
//     pointers (smaller, relocatable, cache-friendlier).
//  3. Each level is an intrusive doubly-linked FIFO of orders: O(1) append,
//     O(1) cancel from the middle (time priority preserved).
//  4. id -> order index via an open-addressing hash map (linear probing,
//     backward-shift deletion, no tombstones).
//  5. best bid/ask cached; when a level empties we scan toward the far side.
//     Scans are short in practice since activity clusters near the touch.
//  6. Level aggregate qty maintained incrementally -> depth() is O(1).
// =====================================================================
#include <cassert>
#include <cstdint>
#include <memory>
#include <vector>
#include "types.hpp"

namespace ob {

class IdMap {   // OrderId -> uint32 index; open addressing, capacity power of 2
    struct Slot { OrderId key; std::uint32_t val; bool used; };
    std::vector<Slot> s_; std::size_t mask_;
    static std::uint64_t mix(std::uint64_t x) { x ^= x >> 33; x *= 0xff51afd7ed558ccdULL; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ULL; return x ^ (x >> 33); }
    // Exchange order ids are (mostly) SEQUENTIAL. An identity hash maps recent
    // orders to neighbouring slots -> the hot part of the table stays in cache.
    // mix() scatters them randomly (robust vs adversarial ids, but ~1 cache miss
    // per lookup). Flip USE_MIX and re-run bench_book to see the difference.
    static constexpr bool USE_MIX = false;
    std::size_t home(OrderId k) const { return (USE_MIX ? mix(k) : k) & mask_; }
public:
    explicit IdMap(std::size_t max_items) {
        std::size_t cap = 16; while (cap < max_items * 2) cap <<= 1;   // load factor <= 0.5
        s_.assign(cap, Slot{0, 0, false}); mask_ = cap - 1;
    }
    std::uint32_t* find(OrderId k) {
        for (std::size_t i = home(k);; i = (i + 1) & mask_) {
            if (!s_[i].used) return nullptr;
            if (s_[i].key == k) return &s_[i].val;
        }
    }
    void insert(OrderId k, std::uint32_t v) {
        std::size_t i = home(k);
        while (s_[i].used) i = (i + 1) & mask_;
        s_[i] = {k, v, true};
    }
    void erase(OrderId k) {
        std::size_t i = home(k);
        while (s_[i].key != k || !s_[i].used) { if (!s_[i].used) return; i = (i + 1) & mask_; }
        // backward-shift: pull later entries of the same probe run into the hole
        std::size_t j = i;
        for (;;) {
            s_[i].used = false;
            for (;;) {
                j = (j + 1) & mask_;
                if (!s_[j].used) return;
                std::size_t k2 = home(s_[j].key);
                // can s_[j] move to i? only if its home is NOT cyclically in (i, j]
                bool in_range = (i <= j) ? (i < k2 && k2 <= j) : (i < k2 || k2 <= j);
                if (!in_range) break;
            }
            s_[i] = s_[j];
            i = j;
        }
    }
};

class FastBook {
    static constexpr std::uint32_t NIL = UINT32_MAX;
    struct Order { OrderId id; Qty qty; Price px; std::uint32_t prev, next; Side side; };
    struct Level { std::uint32_t head = NIL, tail = NIL; Qty total = 0; };

    Price min_px_, max_px_;
    std::vector<Level> bid_lv_, ask_lv_;
    std::vector<Order> pool_;
    std::uint32_t free_head_ = NIL;
    IdMap ids_;
    Price best_bid_ = NO_BID, best_ask_ = NO_ASK;
    std::size_t live_ = 0;

    Level& lvl(Side s, Price px) { return (s == Side::Buy ? bid_lv_ : ask_lv_)[px - min_px_]; }

    std::uint32_t alloc() { std::uint32_t i = free_head_; assert(i != NIL && "order pool exhausted"); free_head_ = pool_[i].next; return i; }
    void release(std::uint32_t i) { pool_[i].next = free_head_; free_head_ = i; }

    void push_back(Level& L, std::uint32_t i) {
        pool_[i].prev = L.tail; pool_[i].next = NIL;
        if (L.tail != NIL) pool_[L.tail].next = i; else L.head = i;
        L.tail = i; L.total += pool_[i].qty;
    }
    void unlink(Level& L, std::uint32_t i) {
        Order& o = pool_[i];
        if (o.prev != NIL) pool_[o.prev].next = o.next; else L.head = o.next;
        if (o.next != NIL) pool_[o.next].prev = o.prev; else L.tail = o.prev;
        L.total -= o.qty;
    }
    void fix_best_after_empty(Side s) {   // walk away from the touch to the next non-empty level
        if (s == Side::Buy) { Price p = best_bid_; while (p >= min_px_ && bid_lv_[p - min_px_].head == NIL) --p; best_bid_ = p < min_px_ ? NO_BID : p; }
        else { Price p = best_ask_; while (p <= max_px_ && ask_lv_[p - min_px_].head == NIL) ++p; best_ask_ = p > max_px_ ? NO_ASK : p; }
    }
    void remove_order(std::uint32_t i) {
        Order& o = pool_[i]; Level& L = lvl(o.side, o.px);
        unlink(L, i); ids_.erase(o.id); --live_;
        bool emptied = L.head == NIL; Side s = o.side; Price px = o.px;
        release(i);
        if (emptied && px == (s == Side::Buy ? best_bid_ : best_ask_)) fix_best_after_empty(s);
    }

    Qty match(OrderId taker, Side side, Price limit, Qty qty, std::vector<Trade>& out) {
        const Side opp = side == Side::Buy ? Side::Sell : Side::Buy;
        while (qty > 0) {
            Price best = side == Side::Buy ? best_ask_ : best_bid_;
            if (best == NO_ASK || best == NO_BID) break;
            if (side == Side::Buy ? best > limit : best < limit) break;
            Level& L = lvl(opp, best);
            while (qty > 0 && L.head != NIL) {
                std::uint32_t mi = L.head; Order& m = pool_[mi];
                Qty f = qty < m.qty ? qty : m.qty;
                out.push_back({taker, m.id, best, f});
                qty -= f; m.qty -= f; L.total -= f;
                if (m.qty == 0) { L.total += 0; unlink_and_free_head(L, mi); }
            }
            if (L.head == NIL) fix_best_after_empty(opp);
        }
        return qty;
    }
    void unlink_and_free_head(Level& L, std::uint32_t i) {   // qty already zero so total unaffected
        unlink(L, i); ids_.erase(pool_[i].id); --live_; release(i);
    }
    Qty available(Side side, Price limit, Qty want) const {
        Qty got = 0;
        if (side == Side::Buy) { for (Price p = best_ask_; p != NO_ASK && p <= max_px_ && p <= limit; ++p) if ((got += ask_lv_[p - min_px_].total) >= want) break; }
        else { for (Price p = best_bid_; p != NO_BID && p >= min_px_ && p >= limit; --p) if ((got += bid_lv_[p - min_px_].total) >= want) break; }
        return got;
    }

public:
    FastBook(Price min_px, Price max_px, std::size_t max_orders)
        : min_px_(min_px), max_px_(max_px), bid_lv_(max_px - min_px + 1), ask_lv_(max_px - min_px + 1),
          pool_(max_orders), ids_(max_orders) {
        for (std::uint32_t i = 0; i < max_orders; ++i) pool_[i].next = i + 1 < max_orders ? i + 1 : NIL;   // pre-touch + free list
        free_head_ = max_orders ? 0 : NIL;
    }

    Result add(OrderId id, Side side, Price px, Qty qty, std::vector<Trade>& out, TimeInForce tif = TimeInForce::GTC) {
        if (qty <= 0) [[unlikely]] return Result::InvalidQty;
        bool is_market = px == NO_ASK || px == NO_BID;
        if (!is_market && (px < min_px_ || px > max_px_)) [[unlikely]] return Result::InvalidPrice;
        if (ids_.find(id)) [[unlikely]] return Result::DuplicateId;
        if (tif == TimeInForce::FOK && available(side, px, qty) < qty) return Result::Killed;
        Qty rem = match(id, side, px, qty, out);
        if (rem > 0 && tif == TimeInForce::GTC && !is_market) {
            std::uint32_t i = alloc();
            pool_[i].id = id; pool_[i].qty = rem; pool_[i].px = px; pool_[i].side = side;
            push_back(lvl(side, px), i); ids_.insert(id, i); ++live_;
            if (side == Side::Buy) { if (px > best_bid_ || best_bid_ == NO_BID) best_bid_ = px; }
            else { if (px < best_ask_ || best_ask_ == NO_ASK) best_ask_ = px; }
        }
        return Result::Ok;
    }
    Result market(OrderId id, Side side, Qty qty, std::vector<Trade>& out) {
        return add(id, side, side == Side::Buy ? NO_ASK : NO_BID, qty, out, TimeInForce::IOC);
    }
    Result cancel(OrderId id) {
        std::uint32_t* p = ids_.find(id);
        if (!p) return Result::UnknownId;
        remove_order(*p);
        return Result::Ok;
    }
    Result reduce(OrderId id, Qty new_qty) {
        std::uint32_t* p = ids_.find(id);
        if (!p) return Result::UnknownId;
        if (new_qty <= 0) return cancel(id);
        Order& o = pool_[*p];
        if (new_qty > o.qty) return Result::InvalidQty;
        lvl(o.side, o.px).total -= o.qty - new_qty;
        o.qty = new_qty;
        return Result::Ok;
    }
    Price best_bid() const { return best_bid_; }
    Price best_ask() const { return best_ask_; }
    Qty depth(Side s, Price px) const { return (px < min_px_ || px > max_px_) ? 0 : (s == Side::Buy ? bid_lv_ : ask_lv_)[px - min_px_].total; }
    std::size_t order_count() const { return live_; }
};

}  // namespace ob
