import numpy as np

from .events import MarketEvent


class SyntheticData:
    """Generates prices from a regime-switching process: random walk (GBM) mixed
    with mean-reverting Ornstein-Uhlenbeck segments, so that both trend and
    mean-reversion strategies have something to find (and to lose on).

    Bars are revealed ONE AT A TIME through `stream()`; strategies only ever see
    the past. That's how we avoid look-ahead bias.
    """

    def __init__(self, symbol="SYN", n=5000, s0=100.0, vol=0.01, spread_bps=2.0, seed=0):
        rng = np.random.default_rng(seed)
        logp = np.empty(n)
        logp[0] = np.log(s0)
        regime_len = 500
        theta, mu = 0.05, np.log(s0)
        for t in range(1, n):
            mean_reverting = (t // regime_len) % 2 == 1
            if mean_reverting:
                logp[t] = logp[t - 1] + theta * (mu - logp[t - 1]) + vol * rng.standard_normal()
            else:
                logp[t] = logp[t - 1] + 0.0002 + vol * rng.standard_normal()
                mu = logp[t]
        self.symbol = symbol
        self.close = np.exp(logp)
        self.half_spread = self.close * spread_bps / 2e4

    def stream(self):
        for t, c in enumerate(self.close):
            hs = self.half_spread[t]
            yield MarketEvent(t, self.symbol, float(c), float(c - hs), float(c + hs))
