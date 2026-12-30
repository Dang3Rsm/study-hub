// =====================================================================
// 02_control_and_functions.cpp — LEVEL: Beginner
// Build: g++ -std=c++20 -Wall -Wextra -O2 02_control_and_functions.cpp -o t && ./t
//
// GOALS: if/switch/loops, functions, pass-by-value vs reference vs const&,
// overloading, default args, recursion, inline, static locals,
// header/source split concept (declaration vs definition, ODR).
// =====================================================================
#include <iostream>
#include <string>
#include <vector>

// Declaration (prototype). Usually in a .h file.
double vwap(const std::vector<double>& px, const std::vector<double>& qty);

// Pass by value: copy. Fine for small types (int, double, pointers, string_view).
int square(int x) { return x * x; }

// Pass by reference: modify caller's object.
void increment(int& x) { ++x; }

// Pass by const reference: read large objects without copying.
std::size_t total_len(const std::vector<std::string>& v) {
    std::size_t n = 0;
    for (const auto& s : v) n += s.size();   // range-for, const& avoids copies
    return n;
}

// Overloading: same name, different parameter lists.
double mid(double bid, double ask) { return (bid + ask) / 2.0; }
long long mid(long long bid, long long ask) { return bid + (ask - bid) / 2; } // avoids overflow

// Default arguments
double fee(double notional, double bps = 0.5) { return notional * bps / 1e4; }

// Recursion
unsigned long long factorial(unsigned n) { return n <= 1 ? 1ULL : n * factorial(n - 1); }

// static local: initialised once (thread-safe since C++11, "magic statics")
int next_order_id() { static int id = 0; return ++id; }

// enum class: scoped, strongly typed. Prefer over plain enum.
enum class Side : char { Buy = 'B', Sell = 'S' };

const char* to_string(Side s) {
    switch (s) {                       // switch on enum: compiler warns on missing cases
        case Side::Buy:  return "BUY";
        case Side::Sell: return "SELL";
    }
    return "?";
}

int main() {
    int a = 5;
    increment(a);
    std::cout << "square(6)=" << square(a) << '\n';

    std::cout << "total_len=" << total_len({"AAPL", "MSFT", "GOOG"}) << '\n';
    std::cout << "mid(double)=" << mid(100.0, 100.5)
              << " mid(ll)=" << mid(1000LL, 1005LL) << '\n';
    std::cout << "fee=" << fee(1e6) << " fee(2bps)=" << fee(1e6, 2) << '\n';
    std::cout << "20!=" << factorial(20) << '\n';
    for (int i = 0; i < 3; ++i) std::cout << "order id " << next_order_id() << '\n';

    std::cout << to_string(Side::Buy) << ' ' << static_cast<char>(Side::Sell) << '\n';

    // Loops: while / do-while / for / range-for, break & continue
    std::vector<double> px{100.1, 100.2, 99.9, 100.4}, q{10, 20, 5, 15};
    std::cout << "vwap=" << vwap(px, q) << '\n';

    int i = 0;
    while (true) { if (++i > 3) break; if (i == 2) continue; std::cout << "i=" << i << '\n'; }

    // if with initialiser (C++17)
    if (auto v = vwap(px, q); v > 100.0) std::cout << "vwap above 100\n";
}

// Definition: Volume Weighted Average Price = sum(p*q)/sum(q)
double vwap(const std::vector<double>& px, const std::vector<double>& qty) {
    double pq = 0, qs = 0;
    for (std::size_t i = 0; i < px.size(); ++i) { pq += px[i] * qty[i]; qs += qty[i]; }
    return qs == 0 ? 0 : pq / qs;
}
// ODR (One Definition Rule): a non-inline function may be DEFINED once across
// the whole program. Putting a definition in a header included twice -> linker
// "multiple definition" error unless it is `inline` (or a template).
//
// EXERCISES
//  1. Write TWAP (time weighted) given timestamps + prices.
//  2. Make factorial constexpr and use it in a static_assert.
//  3. Split vwap into vwap.h / vwap.cpp and link them: g++ main.cpp vwap.cpp
