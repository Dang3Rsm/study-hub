from dataclasses import dataclass


@dataclass(frozen=True)
class MarketEvent:
    ts: int            # bar index (or ns timestamp in a tick backtester)
    symbol: str
    close: float
    bid: float
    ask: float


@dataclass(frozen=True)
class SignalEvent:
    ts: int
    symbol: str
    target: float      # desired position as a fraction of max position in [-1, 1]


@dataclass(frozen=True)
class OrderEvent:
    ts: int
    symbol: str
    qty: int           # signed: + buy, - sell


@dataclass(frozen=True)
class FillEvent:
    ts: int
    symbol: str
    qty: int
    price: float
    fee: float
