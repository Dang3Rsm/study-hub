from .events import OrderEvent


class Portfolio:
    """Tracks cash, position, equity curve. Converts target-position signals
    into orders. Sizing is in NOTIONAL: |position * price| <= leverage * equity.
    (A fixed share count would silently increase risk as the price rises —
    an early version of this file did exactly that and went bankrupt on seed 3.)"""

    def __init__(self, cash=1_000_000.0, leverage=1.0):
        self.cash = cash
        self.position = 0
        self.leverage = leverage
        self.equity = []
        self.positions = []
        self.trades = 0
        self.fees = 0.0
        self.pending_qty = 0

    def on_signal(self, sig, price):
        equity = self.cash + self.position * price
        max_qty = max(0.0, equity) * self.leverage / price
        target_qty = int(round(sig.target * max_qty))
        if abs(target_qty - self.position - self.pending_qty) < 0.05 * max_qty:
            return None   # no-trade band: don't churn for tiny rebalances
        qty = target_qty - self.position - self.pending_qty
        if qty == 0:
            return None
        self.pending_qty += qty
        return OrderEvent(sig.ts, sig.symbol, qty)

    def on_fill(self, f):
        self.position += f.qty
        self.pending_qty -= f.qty
        self.cash -= f.qty * f.price + f.fee
        self.fees += f.fee
        self.trades += 1

    def mark(self, ev):
        self.equity.append(self.cash + self.position * ev.close)
        self.positions.append(self.position)
