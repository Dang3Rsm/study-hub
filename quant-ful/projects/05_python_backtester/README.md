# Project 05 — Event-Driven Backtester (Python)

Quant devs build and maintain research/backtesting infrastructure. This is a compact, *honest* one.

```bash
pip install numpy pandas            # (see python/requirements.txt)
python run_backtest.py
python tests/test_backtester.py     # or: python -m pytest tests
```

## Architecture
`DataHandler → MarketEvent → Strategy → SignalEvent → Portfolio (sizing, risk) → OrderEvent → Execution (latency, spread, slippage, fees) → FillEvent → Portfolio`

## Backtesting sins & how the design prevents them
| Sin | Prevention here |
|---|---|
| Look-ahead bias | bars streamed one at a time; orders fill on the **next** bar (test `Peeker`) |
| Ignoring spread | buys fill at ask, sells at bid |
| Ignoring costs/impact | fee bps + size-proportional impact |
| Survivorship bias | (real data) include delisted symbols |
| Overfitting / data snooping | multiple seeds; walk-forward exercise below; deflated Sharpe |
| Unrealistic fills for limit orders | (extension) queue-position model |

## Milestones
1. Read the code in order: `events → data → strategy → portfolio → execution → engine → metrics`.
2. Add a **walk-forward optimisation**: tune MA windows on bars [0, 2000), test on [2000, 2500), roll forward. Compare in-sample vs out-of-sample Sharpe.
3. Multi-asset: two cointegrated synthetic series + a pairs strategy (see notebook 08).
4. Limit orders with a queue-position fill model (fill only if price trades *through* your level).
5. Load real daily data (e.g. `yfinance`, NSE bhavcopy CSVs) — handle splits/dividends (adjusted prices).
6. Port the hot loop to C++ with pybind11 and compare speed.
