import numpy as np


def returns(equity):
    e = np.asarray(equity, float)
    return np.diff(e) / e[:-1]


def sharpe(rets, periods_per_year=252):
    """Annualised Sharpe ratio (risk-free assumed 0). sqrt(T) scaling assumes iid returns."""
    rets = np.asarray(rets)
    sd = rets.std(ddof=1)
    return 0.0 if sd == 0 else rets.mean() / sd * np.sqrt(periods_per_year)


def sortino(rets, periods_per_year=252):
    rets = np.asarray(rets)
    downside = rets[rets < 0]
    dd = np.sqrt((downside ** 2).mean()) if len(downside) else 0.0
    return 0.0 if dd == 0 else rets.mean() / dd * np.sqrt(periods_per_year)


def max_drawdown(equity):
    e = np.asarray(equity, float)
    peak = np.maximum.accumulate(e)
    return float(((e - peak) / peak).min())


def summary(equity, positions, trades, fees, periods_per_year=252):
    r = returns(equity)
    pos = np.asarray(positions)
    years = len(r) / periods_per_year
    total = equity[-1] / equity[0] - 1
    return {
        "total_return": total,
        "cagr": (1 + total) ** (1 / years) - 1 if years > 0 and total > -1 else -1.0,
        "ann_vol": float(r.std(ddof=1) * np.sqrt(periods_per_year)),
        "sharpe": sharpe(r, periods_per_year),
        "sortino": sortino(r, periods_per_year),
        "max_drawdown": max_drawdown(equity),
        "trades": trades,
        "fees_paid": fees,
        "turnover_per_bar": float(np.abs(np.diff(pos)).sum() / max(1, len(pos))),
    }
