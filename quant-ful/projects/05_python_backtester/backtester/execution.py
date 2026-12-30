from .events import FillEvent


class SimulatedExecution:
    """Fills market orders on the NEXT bar (latency of one bar) at the far side
    of the spread plus slippage proportional to size, and charges fees.

    Common backtest sins this avoids:
      * filling at the same bar's close that generated the signal (look-ahead)
      * filling at mid (ignores the spread you pay as a taker)
      * ignoring fees / market impact
    """

    def __init__(self, fee_bps=0.5, impact_bps_per_1k=1.0):
        self.fee_bps = fee_bps
        self.impact = impact_bps_per_1k
        self.pending = []

    def submit(self, order):
        self.pending.append(order)

    def on_market(self, ev):
        fills = []
        for o in self.pending:
            base = ev.ask if o.qty > 0 else ev.bid
            slip = base * self.impact * abs(o.qty) / 1000 / 1e4
            px = base + slip if o.qty > 0 else base - slip
            fee = abs(o.qty) * px * self.fee_bps / 1e4
            fills.append(FillEvent(ev.ts, o.symbol, o.qty, px, fee))
        self.pending.clear()
        return fills
