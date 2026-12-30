"""Run: python -m pytest tests  (or python tests/test_backtester.py)"""
import os
import sys

import numpy as np

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from backtester import Backtest, SyntheticData, metrics  # noqa: E402
from backtester.events import SignalEvent  # noqa: E402
from backtester.execution import SimulatedExecution  # noqa: E402
from backtester.strategy import Strategy  # noqa: E402


class AlwaysFlat(Strategy):
    def on_market(self, ev):
        return SignalEvent(ev.ts, ev.symbol, 0.0)


class Peeker(Strategy):
    """Cheats by reading the future. The engine's next-bar fill must not let it
    earn the full future return."""

    def __init__(self, closes):
        self.c = closes

    def on_market(self, ev):
        t = ev.ts
        if t + 1 >= len(self.c):
            return None
        return SignalEvent(t, ev.symbol, 1.0 if self.c[t + 1] > self.c[t] else -1.0)


def test_flat_strategy_keeps_cash():
    d = SyntheticData(n=500, seed=0)
    res = Backtest(d, AlwaysFlat()).run()
    assert abs(res["total_return"]) < 1e-12 and res["trades"] == 0


def test_max_drawdown():
    assert np.isclose(metrics.max_drawdown([100, 120, 60, 130]), -0.5)


def test_sharpe_scale_invariant():
    r = np.random.default_rng(0).normal(0.001, 0.01, 1000)
    assert np.isclose(metrics.sharpe(r), metrics.sharpe(r * 3))


def test_costs_reduce_pnl():
    d = SyntheticData(n=2000, seed=5)
    from backtester.strategy import ZScoreMeanReversion
    gross = Backtest(d, ZScoreMeanReversion(), execution=SimulatedExecution(0, 0)).run()
    net = Backtest(d, ZScoreMeanReversion()).run()
    assert net["total_return"] < gross["total_return"]


def test_next_bar_fill_blunts_lookahead():
    # Peeker decides at bar t using close[t+1] but is filled at bar t+1's ask/bid,
    # i.e. AFTER the move it peeked at -> its edge mostly vanishes.
    d = SyntheticData(n=2000, seed=7)
    res = Backtest(d, Peeker(d.close), execution=SimulatedExecution(0, 0)).run()
    assert res["sharpe"] < 3, res


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
