# Project 03 — Options Pricing Library (C++)

Banks (strats/quant dev), options market makers (Optiver, IMC, SIG, Jane Street, Akuna) and
vol desks all need fast, *correct* pricers. Interviewers ask you to derive and code these.

## Run
```bash
g++ -std=c++20 -O2 test_pricer.cpp -o test_pricer && ./test_pricer
```

## Contents of `pricer.hpp`
| Method | Use | Complexity |
|---|---|---|
| Black–Scholes–Merton + Greeks | European options, closed form | O(1) |
| Implied vol (Newton + bisection guard) | quote → vol; vol surface building | ~3–6 iterations |
| CRR binomial tree | American exercise | O(N²) |
| Monte Carlo (antithetic, control variate) | path-dependent / high-dim payoffs | O(paths) , error ∝ 1/√paths |
| Asian MC | arithmetic average, no closed form | O(paths·steps) |

## Theory you must be able to explain on a whiteboard
* BS PDE: ∂V/∂t + ½σ²S²∂²V/∂S² + rS∂V/∂S − rV = 0; risk-neutral pricing V = e^{−rT} E^Q[payoff].
* d1, d2 meaning: N(d2) = risk-neutral P(exercise); N(d1) = delta (q=0).
* Put–call parity: C − P = S e^{−qT} − K e^{−rT} (model-free!).
* Greeks: delta (hedge ratio), gamma (convexity; long options = long gamma), vega, theta (time decay; gamma-theta trade-off: Θ ≈ −½Γσ²S²), rho.
* Why American call on non-dividend stock is never early-exercised.
* Vol smile/skew, why BS is "wrong but useful", local vol (Dupire), stochastic vol (Heston), SABR.

## Milestones / extensions
1. Re-derive BS price & Greeks; implement from scratch without looking.
2. Add **Bachelier (normal) model** and **Black-76** (futures options).
3. Price a whole **chain** (100 strikes × 10 expiries) and fit a **SVI** smile per expiry (Python is fine for fitting).
4. Vectorise BS with SIMD / compute IV for 1M quotes; measure ns/option. Replace `erfc` with a fast rational approximation & quantify error.
5. Heston semi-closed form via characteristic function (Gil-Pelaez / Carr–Madan FFT).
6. Expose to Python with **pybind11** and compare speed vs numpy/scipy implementation in `python/notebooks/05_options_pricing.ipynb`.
