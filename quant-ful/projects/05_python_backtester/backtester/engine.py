from .execution import SimulatedExecution
from .metrics import summary
from .portfolio import Portfolio


class Backtest:
    """The event loop. Order of operations on each bar matters:
      1. pending orders from the previous bar get filled at THIS bar's prices
      2. portfolio is marked to market
      3. strategy sees this bar, emits signal -> order (filled next bar)
    """

    def __init__(self, data, strategy, portfolio=None, execution=None):
        self.data = data
        self.strategy = strategy
        self.portfolio = portfolio or Portfolio()
        self.execution = execution or SimulatedExecution()

    def run(self):
        p, x = self.portfolio, self.execution
        for ev in self.data.stream():
            for fill in x.on_market(ev):
                p.on_fill(fill)
            p.mark(ev)
            sig = self.strategy.on_market(ev)
            if sig is not None:
                order = p.on_signal(sig, ev.close)
                if order is not None:
                    x.submit(order)
        return summary(p.equity, p.positions, p.trades, p.fees)
