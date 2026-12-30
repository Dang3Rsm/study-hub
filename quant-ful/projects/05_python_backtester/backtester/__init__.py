"""A small but honest event-driven backtester.

Design: Event queue -> DataHandler emits MarketEvent -> Strategy emits SignalEvent
-> Portfolio sizes it into OrderEvent (with risk limits) -> ExecutionHandler
simulates fills (latency, spread, slippage, fees) -> FillEvent -> Portfolio.

Event-driven (vs vectorised) backtests are slower but avoid look-ahead bias by
construction and share code with live trading.
"""
from .events import MarketEvent, SignalEvent, OrderEvent, FillEvent
from .data import SyntheticData
from .engine import Backtest
from . import metrics
