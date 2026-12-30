#pragma once
// =====================================================================
// SimpleBook — the "obviously correct" reference implementation.
// std::map<price, std::list<order>> per side + hash index id -> iterator.
// O(log L) insert at new level, O(1) cancel, ordered by price then time.
// Use it as the ORACLE in differential tests of the fast book.
// =====================================================================
#include <functional>
#include <list>
#include <map>
#include <unordered_map>
#include "types.hpp"

namespace ob {

class SimpleBook {
    struct Order { OrderId id; Side side; Price px; Qty qty; };
    using Level = std::list<Order>;
    std::map<Price, Level, std::greater<>> bids_;   // highest first
    std::map<Price, Level, std::less<>> asks_;      // lowest first
    struct Loc { Side side; Price px; Level::iterator it; };
    std::unordered_map<OrderId, Loc> index_;

    template <class Book> Qty available(Book& book, Side taker, Price limit, Qty want) const {
        Qty got = 0;
        for (auto& [px, lvl] : book) {
            if (taker == Side::Buy ? px > limit : px < limit) break;
            for (auto& o : lvl) { got += o.qty; if (got >= want) return got; }
        }
        return got;
    }

    template <class Book> Qty match(Book& book, OrderId taker_id, Side taker, Price limit, Qty qty, std::vector<Trade>& out) {
        while (qty > 0 && !book.empty()) {
            auto lvl_it = book.begin();
            Price px = lvl_it->first;
            if (taker == Side::Buy ? px > limit : px < limit) break;   // doesn't cross
            Level& lvl = lvl_it->second;
            while (qty > 0 && !lvl.empty()) {
                Order& m = lvl.front();
                Qty f = std::min(qty, m.qty);
                out.push_back({taker_id, m.id, px, f});
                qty -= f; m.qty -= f;
                if (m.qty == 0) { index_.erase(m.id); lvl.pop_front(); }
            }
            if (lvl.empty()) book.erase(lvl_it);
        }
        return qty;
    }

public:
    Result add(OrderId id, Side side, Price px, Qty qty, std::vector<Trade>& out, TimeInForce tif = TimeInForce::GTC) {
        if (qty <= 0) return Result::InvalidQty;
        if (index_.count(id)) return Result::DuplicateId;
        if (tif == TimeInForce::FOK) {
            Qty avail = side == Side::Buy ? available(asks_, side, px, qty) : available(bids_, side, px, qty);
            if (avail < qty) return Result::Killed;
        }
        Qty rem = side == Side::Buy ? match(asks_, id, side, px, qty, out) : match(bids_, id, side, px, qty, out);
        if (rem > 0 && tif == TimeInForce::GTC) {
            Level& lvl = side == Side::Buy ? bids_[px] : asks_[px];
            lvl.push_back({id, side, px, rem});
            index_[id] = {side, px, std::prev(lvl.end())};
        }
        return Result::Ok;
    }
    // Market order = IOC with an infinitely aggressive price
    Result market(OrderId id, Side side, Qty qty, std::vector<Trade>& out) {
        return add(id, side, side == Side::Buy ? NO_ASK : NO_BID, qty, out, TimeInForce::IOC);
    }
    Result cancel(OrderId id) {
        auto it = index_.find(id);
        if (it == index_.end()) return Result::UnknownId;
        auto [side, px, oit] = it->second;
        if (side == Side::Buy) { auto& l = bids_[px]; l.erase(oit); if (l.empty()) bids_.erase(px); }
        else { auto& l = asks_[px]; l.erase(oit); if (l.empty()) asks_.erase(px); }
        index_.erase(it);
        return Result::Ok;
    }
    // Reduce quantity in place: KEEPS time priority (exchange convention).
    Result reduce(OrderId id, Qty new_qty) {
        auto it = index_.find(id);
        if (it == index_.end()) return Result::UnknownId;
        if (new_qty <= 0) return cancel(id);
        if (new_qty > it->second.it->qty) return Result::InvalidQty;   // increase => cancel/replace
        it->second.it->qty = new_qty;
        return Result::Ok;
    }
    Price best_bid() const { return bids_.empty() ? NO_BID : bids_.begin()->first; }
    Price best_ask() const { return asks_.empty() ? NO_ASK : asks_.begin()->first; }
    Qty depth(Side s, Price px) const {
        Qty q = 0;
        if (s == Side::Buy) { if (auto it = bids_.find(px); it != bids_.end()) for (auto& o : it->second) q += o.qty; }
        else { if (auto it = asks_.find(px); it != asks_.end()) for (auto& o : it->second) q += o.qty; }
        return q;
    }
    std::size_t order_count() const { return index_.size(); }
};

}  // namespace ob
