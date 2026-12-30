// =====================================================================
// 06_fixed_point_and_numerics.cpp — LEVEL: Intermediate -> Advanced
// Floating point in finance: representation error, catastrophic
// cancellation, Kahan summation, comparing with epsilon/ULPs, rounding to
// tick size, decimal fixed point, overflow-safe 128-bit multiply.
// =====================================================================
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>

// Kahan compensated summation: keeps track of lost low-order bits
double kahan(const double* x, int n) {
    double s = 0, c = 0;
    for (int i = 0; i < n; ++i) { double y = x[i] - c; double t = s + y; c = (t - s) - y; s = t; }
    return s;
}

bool almost_equal(double a, double b, double rel = 1e-9, double abs_eps = 1e-12) {
    return std::fabs(a - b) <= std::max(abs_eps, rel * std::max(std::fabs(a), std::fabs(b)));
}

// Round price to tick size (e.g. 0.05) — do it in integer ticks
std::int64_t to_ticks(double px, double tick) { return std::llround(px / tick); }

// notional = qty * px_ticks may overflow int64 for big values -> __int128
std::int64_t mul_div(std::int64_t a, std::int64_t b, std::int64_t d) {
    __int128 r = (__int128)a * b; return (std::int64_t)(r / d);
}

int main() {
    static double xs[1'000'000];
    for (auto& x : xs) x = 0.1;
    double naive = 0; for (double x : xs) naive += x;
    std::printf("naive sum=%.10f kahan=%.10f exact=100000\n", naive, kahan(xs, 1'000'000));

    std::printf("almost_equal(0.1+0.2,0.3)=%d\n", almost_equal(0.1 + 0.2, 0.3));
    std::printf("eps=%g  nextafter(1.0)-1=%g\n", std::numeric_limits<double>::epsilon(), std::nextafter(1.0, 2.0) - 1.0);
    std::printf("101.37 on 0.05 tick -> %lld ticks -> %.2f\n", (long long)to_ticks(101.37, 0.05), to_ticks(101.37, 0.05) * 0.05);
    // Catastrophic cancellation: variance via E[x^2]-E[x]^2 on large values
    double a = 1e9 + 1, b = 1e9 + 2, c = 1e9 + 3;
    double m = (a + b + c) / 3, ex2 = (a * a + b * b + c * c) / 3;
    double var_bad = ex2 - m * m, var_good = ((a - m) * (a - m) + (b - m) * (b - m) + (c - m) * (c - m)) / 3;
    std::printf("variance naive=%g two-pass=%g (true 0.6667) -> use Welford online algorithm\n", var_bad, var_good);
    std::printf("mul_div(3e12, 4e9, 1e6) = %lld\n", (long long)mul_div(3'000'000'000'000LL, 4'000'000'000LL, 1'000'000));
    std::printf("NaN != NaN: %d   (use std::isnan)\n", std::nan("") != std::nan(""));
}
