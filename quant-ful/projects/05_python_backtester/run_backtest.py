"""Compare strategies on the same synthetic data, with and without costs.

python run_backtest.py
"""
from backtester import Backtest, SyntheticData
from backtester.execution import SimulatedExecution
from backtester.strategy import MovingAverageCross, ZScoreMeanReversion


def fmt(d):
    return "  ".join(f"{k}={v:.3f}" if isinstance(v, float) else f"{k}={v}" for k, v in d.items())


if __name__ == "__main__":
    for seed in (1, 2, 3):
        data = SyntheticData(seed=seed)
        print(f"--- seed {seed}")
        for name, strat in [("MA cross 20/100", MovingAverageCross()), ("Z-score MR", ZScoreMeanReversion())]:
            gross = Backtest(data, type(strat)(), execution=SimulatedExecution(fee_bps=0, impact_bps_per_1k=0)).run()
            net = Backtest(data, type(strat)()).run()
            print(f"{name:16s} GROSS sharpe={gross['sharpe']:.2f} ret={gross['total_return']:.3f} | NET {fmt(net)}")
    print("\nLesson: costs + one-bar latency turn many 'profitable' signals negative. Always report net of costs,"
          "\nacross several seeds/periods, and beware of tuning parameters on the test data (overfitting).")
