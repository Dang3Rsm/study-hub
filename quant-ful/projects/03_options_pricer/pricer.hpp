#pragma once
// =====================================================================
// Options pricing library — header only.
//   * Black-Scholes-Merton (with continuous dividend yield q) + all Greeks
//   * Implied volatility: Newton-Raphson on vega with bisection fallback
//   * Cox-Ross-Rubinstein binomial tree (European & AMERICAN exercise)
//   * Monte Carlo: GBM terminal sampling, antithetic variates, control variate,
//     standard error; path-dependent Asian option
// Conventions: S spot, K strike, T years, r risk-free (cont. comp.), q div yield, v vol
// =====================================================================
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace opt {

enum class Type { Call, Put };

inline double norm_pdf(double x) { return 0.3989422804014327 * std::exp(-0.5 * x * x); }
inline double norm_cdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

struct Greeks { double price, delta, gamma, vega, theta, rho; };

inline Greeks black_scholes(Type t, double S, double K, double T, double r, double q, double v) {
    if (T <= 0 || v <= 0) {   // expiry / zero vol: intrinsic on the forward
        double intrinsic = t == Type::Call ? std::max(0.0, S - K) : std::max(0.0, K - S);
        return {intrinsic, 0, 0, 0, 0, 0};
    }
    double sqT = std::sqrt(T);
    double d1 = (std::log(S / K) + (r - q + 0.5 * v * v) * T) / (v * sqT);
    double d2 = d1 - v * sqT;
    double dfq = std::exp(-q * T), dfr = std::exp(-r * T);
    Greeks g{};
    if (t == Type::Call) {
        g.price = S * dfq * norm_cdf(d1) - K * dfr * norm_cdf(d2);
        g.delta = dfq * norm_cdf(d1);
        g.theta = -S * dfq * norm_pdf(d1) * v / (2 * sqT) - r * K * dfr * norm_cdf(d2) + q * S * dfq * norm_cdf(d1);
        g.rho = K * T * dfr * norm_cdf(d2);
    } else {
        g.price = K * dfr * norm_cdf(-d2) - S * dfq * norm_cdf(-d1);
        g.delta = -dfq * norm_cdf(-d1);
        g.theta = -S * dfq * norm_pdf(d1) * v / (2 * sqT) + r * K * dfr * norm_cdf(-d2) - q * S * dfq * norm_cdf(-d1);
        g.rho = -K * T * dfr * norm_cdf(-d2);
    }
    g.gamma = dfq * norm_pdf(d1) / (S * v * sqT);
    g.vega = S * dfq * norm_pdf(d1) * sqT;     // per 1.00 vol (divide by 100 for per vol-point)
    return g;                                   // theta per year (divide by 365 for per day)
}

// Implied vol: Newton (quadratic convergence) guarded by a bracket [lo, hi]
inline double implied_vol(Type t, double price, double S, double K, double T, double r, double q,
                          double tol = 1e-10, int max_iter = 100) {
    double lo = 1e-6, hi = 5.0, v = 0.2;
    double intrinsic = t == Type::Call ? std::max(0.0, S * std::exp(-q * T) - K * std::exp(-r * T))
                                       : std::max(0.0, K * std::exp(-r * T) - S * std::exp(-q * T));
    if (price < intrinsic - 1e-12) return NAN;   // arbitrage: below intrinsic
    for (int i = 0; i < max_iter; ++i) {
        Greeks g = black_scholes(t, S, K, T, r, q, v);
        double diff = g.price - price;
        if (std::fabs(diff) < tol) return v;
        if (diff > 0) hi = v; else lo = v;          // price increasing in vol -> maintain bracket
        double nv = g.vega > 1e-12 ? v - diff / g.vega : 0.5 * (lo + hi);
        v = (nv <= lo || nv >= hi) ? 0.5 * (lo + hi) : nv;   // fallback to bisection if Newton leaves bracket
    }
    return v;
}

// CRR binomial tree. u = e^{v sqrt(dt)}, d = 1/u, p = (e^{(r-q)dt} - d)/(u - d)
inline double binomial(Type t, double S, double K, double T, double r, double q, double v, int steps, bool american) {
    double dt = T / steps, u = std::exp(v * std::sqrt(dt)), d = 1 / u;
    double p = (std::exp((r - q) * dt) - d) / (u - d), disc = std::exp(-r * dt);
    std::vector<double> V(steps + 1);
    for (int i = 0; i <= steps; ++i) {
        double ST = S * std::pow(u, steps - i) * std::pow(d, i);
        V[i] = t == Type::Call ? std::max(0.0, ST - K) : std::max(0.0, K - ST);
    }
    for (int n = steps - 1; n >= 0; --n)
        for (int i = 0; i <= n; ++i) {
            double cont = disc * (p * V[i] + (1 - p) * V[i + 1]);
            if (american) {
                double ST = S * std::pow(u, n - i) * std::pow(d, i);
                double ex = t == Type::Call ? ST - K : K - ST;
                V[i] = std::max(cont, ex);
            } else V[i] = cont;
        }
    return V[0];
}

struct McResult { double price, stderr_; };

// European MC with antithetic variates (+ optional control variate using S_T, E[S_T] known)
inline McResult monte_carlo(Type t, double S, double K, double T, double r, double q, double v,
                            long paths, unsigned seed, bool antithetic, bool control) {
    std::mt19937_64 rng(seed); std::normal_distribution<double> N(0, 1);
    double drift = (r - q - 0.5 * v * v) * T, vol = v * std::sqrt(T), disc = std::exp(-r * T);
    double EST = S * std::exp((r - q) * T);
    auto payoff = [&](double ST) { return t == Type::Call ? std::max(0.0, ST - K) : std::max(0.0, K - ST); };
    std::vector<double> X, Y; X.reserve(paths); Y.reserve(paths);
    for (long i = 0; i < paths; ++i) {
        double z = N(rng);
        double s1 = S * std::exp(drift + vol * z);
        if (antithetic) { double s2 = S * std::exp(drift - vol * z); X.push_back(0.5 * (payoff(s1) + payoff(s2))); Y.push_back(0.5 * (s1 + s2)); }
        else { X.push_back(payoff(s1)); Y.push_back(s1); }
    }
    double mx = 0, my = 0; for (long i = 0; i < paths; ++i) { mx += X[i]; my += Y[i]; } mx /= paths; my /= paths;
    double beta = 0;
    if (control) { double cov = 0, vy = 0; for (long i = 0; i < paths; ++i) { cov += (X[i] - mx) * (Y[i] - my); vy += (Y[i] - my) * (Y[i] - my); } beta = cov / vy; }
    double m = 0, m2 = 0;
    for (long i = 0; i < paths; ++i) { double z = X[i] - beta * (Y[i] - EST); m += z; m2 += z * z; }
    m /= paths; double var = m2 / paths - m * m;
    return {disc * m, disc * std::sqrt(var / paths)};
}

// Arithmetic-average Asian call (no closed form) — path simulation
inline McResult asian_call_mc(double S, double K, double T, double r, double v, int steps, long paths, unsigned seed) {
    std::mt19937_64 rng(seed); std::normal_distribution<double> N(0, 1);
    double dt = T / steps, a = (r - 0.5 * v * v) * dt, b = v * std::sqrt(dt), s = 0, s2 = 0;
    for (long p = 0; p < paths; ++p) {
        double x = S, avg = 0;
        for (int i = 0; i < steps; ++i) { x *= std::exp(a + b * N(rng)); avg += x; }
        double pay = std::max(0.0, avg / steps - K); s += pay; s2 += pay * pay;
    }
    double m = s / paths, var = s2 / paths - m * m;
    return {std::exp(-r * T) * m, std::exp(-r * T) * std::sqrt(var / paths)};
}

}  // namespace opt
