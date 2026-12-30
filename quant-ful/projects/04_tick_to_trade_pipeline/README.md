# Project 04 — Tick-to-Trade Pipeline (C++, multi-threaded)

The skeleton of a real HFT system: **market data → strategy → pre-trade risk → order gateway**, each stage on its
own pinned core, connected by lock-free SPSC queues, measuring **tick-to-trade latency** percentiles.

```bash
g++ -std=c++20 -O3 -march=native -pthread pipeline.cpp -o pipeline && ./pipeline
```

## Concepts exercised
thread pinning, busy-polling, SPSC queues, back-pressure vs dropping, single-writer principle, pre-trade risk checks
(max order size, position limits, rate limits — regulators require them: SEBI / SEC Rule 15c3-5), latency histograms,
clean shutdown ordering (`done` flags with release/acquire).

## Milestones
1. Run it; record p50/p99. Then: remove `pin()`; replace Spsc with the mutex `BlockingQueue` from
   `cpp/07_concurrency/02`; run with more threads than cores. Explain each change in the numbers.
2. Replace `snprintf` in the gateway with a hand-written integer encoder (`cpp/08_low_latency/04`). Measure.
3. Feed the strategy from `projects/02_feed_handler` (real L3 book) instead of synthetic ticks.
4. Add an **async logger**: strategy pushes fixed-size binary log records into a third SPSC queue, a logger thread formats them to a file.
5. Add a **simulated exchange** thread that matches orders with `projects/01_order_book` and sends fills back on a return queue; the strategy updates position from fills (not from orders sent!) — that's how real systems work.
6. Add a kill switch: if PnL < −X or reject rate > Y, cancel all and stop trading.
7. Stretch: move MD → strategy across *processes* with shared memory (`os/experiments/04_shared_memory_ipc.c`).

## Where real latency goes (rough, colocated, software system)
| stage | typical |
|---|---|
| NIC → user space (kernel bypass, ef_vi/DPDK) | 0.5–1 µs |
| decode + book update | 50–300 ns |
| strategy + risk | 50–500 ns |
| encode + NIC send | 0.5–1 µs |
| **software tick-to-trade** | **~1–3 µs** (FPGA: tens–hundreds of ns) |
