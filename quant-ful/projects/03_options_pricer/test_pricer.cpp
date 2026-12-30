// Validation = the most important skill in quant dev. Every pricer is checked
// against: known textbook values, put-call parity, finite-difference Greeks,
// convergence of numerical methods to closed form, IV round-trip.
#include <cmath>
#include <cstdio>
#include "pricer.hpp"
using namespace opt;
static int fails = 0;
#define NEAR(a, b, tol) do { double _a = (a), _b = (b); bool ok = std::fabs(_a - _b) <= (tol); \
    std::printf("%-58s %12.6f vs %12.6f %s\n", #a, _a, _b, ok ? "ok" : "FAIL"); fails += !ok; } while (0)

int main() {
    double S = 100, K = 100, T = 1, r = 0.05, q = 0.0, v = 0.2;
    auto c = black_scholes(Type::Call, S, K, T, r, q, v), p = black_scholes(Type::Put, S, K, T, r, q, v);
    NEAR(c.price, 10.450583572185565, 1e-9);                        // Hull's textbook value
    NEAR(p.price, 5.573526022256971, 1e-9);
    NEAR(c.price - p.price, S * std::exp(-q * T) - K * std::exp(-r * T), 1e-12);   // put-call parity
    // finite-difference Greeks
    double h = 1e-3;
    auto P = [&](double s, double vol, double t, double rr) { return black_scholes(Type::Call, s, K, t, rr, q, vol).price; };
    NEAR(c.delta, (P(S + h, v, T, r) - P(S - h, v, T, r)) / (2 * h), 1e-6);
    NEAR(c.gamma, (P(S + h, v, T, r) - 2 * c.price + P(S - h, v, T, r)) / (h * h), 1e-4);
    NEAR(c.vega, (P(S, v + h, T, r) - P(S, v - h, T, r)) / (2 * h), 1e-4);   // central diff error is O(h^2)
    NEAR(c.theta, -(P(S, v, T + h, r) - P(S, v, T - h, r)) / (2 * h), 1e-5);
    NEAR(c.rho, (P(S, v, T, r + h) - P(S, v, T, r - h)) / (2 * h), 1e-4);
    // implied vol round trip, deep ITM/OTM too
    for (double k : {60.0, 100.0, 150.0}) {
        double px = black_scholes(Type::Call, S, k, T, r, q, 0.35).price;
        NEAR(implied_vol(Type::Call, px, S, k, T, r, q), 0.35, 1e-7);
    }
    // binomial converges to BS for European; American put > European put; American call (q=0) == European
    NEAR(binomial(Type::Call, S, K, T, r, q, v, 2000, false), c.price, 5e-3);
    double am_put = binomial(Type::Put, S, K, T, r, q, v, 2000, true);
    NEAR(am_put - p.price, 0.5, 0.5);   // early exercise premium positive (~0.47)
    NEAR(binomial(Type::Call, S, K, T, r, q, v, 2000, true), binomial(Type::Call, S, K, T, r, q, v, 2000, false), 1e-9);
    // Monte Carlo: variance reduction should shrink the standard error
    auto plain = monte_carlo(Type::Call, S, K, T, r, q, v, 200000, 1, false, false);
    auto anti = monte_carlo(Type::Call, S, K, T, r, q, v, 200000, 1, true, false);
    auto cv = monte_carlo(Type::Call, S, K, T, r, q, v, 200000, 1, true, true);
    std::printf("MC plain %.4f±%.4f | antithetic %.4f±%.4f | +control variate %.4f±%.4f | BS %.4f\n",
                plain.price, plain.stderr_, anti.price, anti.stderr_, cv.price, cv.stderr_, c.price);
    NEAR(cv.price, c.price, 4 * cv.stderr_ + 1e-3);
    fails += !(cv.stderr_ < anti.stderr_ && anti.stderr_ < plain.stderr_);
    auto asian = asian_call_mc(S, K, T, r, v, 252, 50000, 7);
    std::printf("Asian arithmetic call %.4f ± %.4f (cheaper than vanilla: averaging lowers vol)\n", asian.price, asian.stderr_);
    std::printf("%s (%d failures)\n", fails ? "SOME TESTS FAILED" : "ALL PRICER TESTS PASSED", fails);
    return fails != 0;
}
