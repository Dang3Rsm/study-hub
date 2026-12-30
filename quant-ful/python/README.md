# Python track — quant research notebooks

```bash
cd python
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
jupyter lab notebooks/
```
Notebooks are saved **with outputs** so you can read them on GitHub/VS Code first, then re-run and modify.
Every notebook ends with **exercises** — do them; that is where learning happens.

| # | Notebook | Level | Key ideas |
|---|---|---|---|
| 00 | python_numpy_pandas_for_quants | Beginner | vectorisation, views/copies, log vs simple returns, resample, merge_asof, look-ahead via `shift` |
| 01 | probability_puzzles | Beginner→Adv | geometric, HH vs HT, Bayes, coupon collector, gambler's ruin, order stats, optimal stopping, Kelly, reflection principle |
| 02 | statistics_for_trading | Intermediate | fat tails, CLT, Sharpe significance, bootstrap, multiple testing, OLS + SEs, IC |
| 03 | time_series_analysis | Intermediate | stationarity, ACF, ADF from scratch, OU half-life, GARCH MLE, EWMA, variance ratio |
| 04 | stochastic_processes | Int→Adv | Brownian motion, quadratic variation, Itô vs Stratonovich, GBM, Euler/Milstein, Poisson & Hawkes, jumps, Girsanov |
| 05 | options_pricing_and_hedging | Int→Adv | Greeks, IV smile, CRR/American, MC variance reduction, **delta-hedging P&L experiment**, strategy payoffs |
| 06 | portfolio_optimization_risk | Int→Adv | Markowitz, estimation error, Ledoit–Wolf, risk parity, PCA, VaR/ES, Kupiec |
| 07 | market_microstructure | Advanced | LOB simulator, imbalance/microprice, Roll spread, Kyle λ, sqrt impact, Almgren–Chriss, VWAP |
| 08 | stat_arb_pairs_trading | Advanced | cointegration, Engle–Granger, z-score strategy, Kalman filter hedge ratio, breakdowns |
| 09 | market_making_avellaneda_stoikov | Advanced | reservation price, optimal spread, inventory risk, adverse selection |
| 10 | ml_for_alpha_research | Advanced | features, leakage, purged walk-forward CV, ridge, IC, costs & turnover, alpha decay |
| 11 | numerical_methods | Int→Adv | root finding, splines/yield curve, quadrature, **Crank–Nicolson PDE**, Cholesky, RNG, Sobol QMC, autodiff Greeks |

Related Python project: `../projects/05_python_backtester` (event-driven backtester with tests).
