// =====================================================================
// 03_operator_overloading_value_types.cpp — LEVEL: Intermediate
// Build a strong-typed Price (fixed-point integer ticks) & Qty so you can't
// accidentally add a price to a quantity. Shows: operator overloading,
// spaceship operator <=> (C++20), user-defined literals, hashing.
// Strong types are standard practice in trading codebases.
// =====================================================================
#include <compare>
#include <cstdint>
#include <iostream>
#include <unordered_map>

class Price {
public:
    static constexpr std::int64_t SCALE = 10'000;   // 4 decimal places
    constexpr Price() = default;
    static constexpr Price from_ticks(std::int64_t t) { Price p; p.t_ = t; return p; }
    static constexpr Price from_double(double d) {
        return from_ticks(static_cast<std::int64_t>(d * SCALE + (d >= 0 ? 0.5 : -0.5)));
    }
    constexpr std::int64_t ticks() const { return t_; }
    constexpr double to_double() const { return double(t_) / SCALE; }

    constexpr Price& operator+=(Price o) { t_ += o.t_; return *this; }
    friend constexpr Price operator+(Price a, Price b) { return a += b; }
    friend constexpr Price operator-(Price a, Price b) { return from_ticks(a.t_ - b.t_); }
    friend constexpr auto operator<=>(Price, Price) = default;   // generates <,<=,>,>=,==,!=
    friend std::ostream& operator<<(std::ostream& os, Price p) { return os << p.to_double(); }
private:
    std::int64_t t_{0};
};

constexpr Price operator""_px(long double d) { return Price::from_double(double(d)); }

struct Qty {
    std::int64_t v{0};
    friend constexpr auto operator<=>(Qty, Qty) = default;
    Qty& operator-=(Qty o) { v -= o.v; return *this; }
};

template <> struct std::hash<Price> {
    std::size_t operator()(Price p) const noexcept { return std::hash<std::int64_t>{}(p.ticks()); }
};

int main() {
    constexpr Price bid = 101.25_px, ask = 101.27_px;
    static_assert(bid < ask);                         // compile-time comparison
    std::cout << "spread ticks = " << (ask - bid).ticks() << '\n';
    std::cout << "bid+ask = " << bid + ask << '\n';
    // bid + Qty{5};   // compile error — that's the point of strong types

    std::unordered_map<Price, Qty> level_qty;
    level_qty[bid] = Qty{500};
    level_qty[bid] -= Qty{200};
    std::cout << "qty at " << bid << " = " << level_qty[bid].v << '\n';
}
// EXERCISES: add operator* (Price * Qty -> Notional type). Make division by
// int round half-even (banker's rounding). Add tick-size validation.
