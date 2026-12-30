from collections import deque

import numpy as np

from .events import SignalEvent


class Strategy:
    def on_market(self, ev):
        """Return a SignalEvent or None. Must only use data seen so far."""
        raise NotImplementedError


class MovingAverageCross(Strategy):
    """Trend following: long when fast MA > slow MA, short otherwise."""

    def __init__(self, fast=20, slow=100):
        self.fast, self.slow = fast, slow
        self.px = deque(maxlen=slow)

    def on_market(self, ev):
        self.px.append(ev.close)
        if len(self.px) < self.slow:
            return None
        arr = np.fromiter(self.px, float)
        target = 1.0 if arr[-self.fast:].mean() > arr.mean() else -1.0
        return SignalEvent(ev.ts, ev.symbol, target)


class ZScoreMeanReversion(Strategy):
    """Mean reversion: short when price is `entry` std devs above its rolling
    mean, long when below; flatten when |z| < exit."""

    def __init__(self, window=50, entry=1.5, exit=0.25):
        self.window, self.entry, self.exit = window, entry, exit
        self.px = deque(maxlen=window)
        self.target = 0.0

    def on_market(self, ev):
        self.px.append(ev.close)
        if len(self.px) < self.window:
            return None
        arr = np.fromiter(self.px, float)
        sd = arr.std()
        if sd == 0:
            return None
        z = (ev.close - arr.mean()) / sd
        if z > self.entry:
            self.target = -1.0
        elif z < -self.entry:
            self.target = 1.0
        elif abs(z) < self.exit:
            self.target = 0.0
        return SignalEvent(ev.ts, ev.symbol, self.target)
