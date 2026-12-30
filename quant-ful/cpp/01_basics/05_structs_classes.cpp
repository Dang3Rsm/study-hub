// =====================================================================
// 05_structs_classes.cpp — LEVEL: Beginner -> Intermediate
// GOALS: struct vs class, constructors, member init lists, const member
// functions, static members, encapsulation & invariants, friend, this.
// =====================================================================
#include <iostream>
#include <stdexcept>
#include <string>

// struct = class with public default access. Use struct for plain data (POD/aggregate).
struct Quote {
    double bid{0}, ask{0};      // default member initialisers
    int bid_sz{0}, ask_sz{0};
    double mid() const { return (bid + ask) / 2; }       // const: doesn't modify *this
    double spread() const { return ask - bid; }
    // microprice: size-weighted mid, a better short-term fair value estimate
    double microprice() const {
        return (bid * ask_sz + ask * bid_sz) / double(bid_sz + ask_sz);
    }
};

// class: encapsulate invariants. Invariant here: position limit never exceeded.
class Position {
public:
    explicit Position(std::string sym, long limit)   // explicit: no implicit conversion
        : symbol_(std::move(sym)), limit_(limit) {   // member init list (in decl order!)
        ++instances_;
    }
    ~Position() { --instances_; }

    void on_fill(long signed_qty, double px) {
        long newpos = qty_ + signed_qty;
        if (newpos > limit_ || newpos < -limit_)
            throw std::runtime_error("position limit breach");
        // realised PnL when reducing; average price bookkeeping
        if (qty_ == 0 || (qty_ > 0) == (signed_qty > 0)) {
            avg_px_ = (avg_px_ * qty_ + px * signed_qty) / newpos;
        } else {
            long closed = std::min(std::abs(qty_), std::abs(signed_qty));
            realised_ += closed * (px - avg_px_) * (qty_ > 0 ? 1 : -1);
            if (newpos == 0) avg_px_ = 0;
            else if ((newpos > 0) != (qty_ > 0)) avg_px_ = px;  // flipped side
        }
        qty_ = newpos;
    }
    double unrealised(double mark) const { return qty_ * (mark - avg_px_); }
    long qty() const { return qty_; }
    double realised() const { return realised_; }
    static int instances() { return instances_; }

    friend std::ostream& operator<<(std::ostream& os, const Position& p) {
        return os << p.symbol_ << " qty=" << p.qty_ << " avg=" << p.avg_px_
                  << " rPnL=" << p.realised_;
    }

private:
    std::string symbol_;
    long limit_;
    long qty_{0};
    double avg_px_{0};
    double realised_{0};
    inline static int instances_ = 0;   // C++17 inline static member
};

int main() {
    Quote q{100.0, 100.02, 500, 100};   // aggregate initialisation
    std::cout << "mid=" << q.mid() << " spread=" << q.spread()
              << " micro=" << q.microprice() << " (closer to ask: bid side heavier)\n";

    Position p("AAPL", 1000);
    p.on_fill(+100, 150.0);
    p.on_fill(+100, 152.0);
    std::cout << p << '\n';
    p.on_fill(-150, 155.0);
    std::cout << p << " uPnL@155=" << p.unrealised(155) << '\n';
    try { p.on_fill(+5000, 150); } catch (const std::exception& e) {
        std::cout << "caught: " << e.what() << '\n';
    }
    std::cout << "instances=" << Position::instances() << '\n';
}
// EXERCISES
//  1. Add fees to Position (per-share and bps). 2. Make Position work with
//     integer ticks instead of double. 3. Why must member init list order
//     match declaration order? (-Wreorder)
