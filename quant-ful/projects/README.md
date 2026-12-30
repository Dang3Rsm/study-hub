# Projects

Projects are where knowledge turns into **resume lines and interview stories**. Each built project has a spec, milestones,
a reference implementation, tests, and measured numbers. **Do the milestones yourself first**, and look at the reference only when stuck or to compare.

## Built (with reference solutions)
| # | Project | Lang | Skills | Status |
|---|---|---|---|---|
| 01 | [Limit order book & matching engine](01_order_book/README.md) | C++20 | data structures, pools, hashing, cache locality, differential testing, CMake | tests + ASan/UBSan clean; 40 ns p50 |
| 02 | [Binary market data feed handler](02_feed_handler/README.md) | C++20 | binary protocols, endianness, mmap, L3→L1, sequence gaps | ~10M msgs/s |
| 03 | [Options pricing library](03_options_pricer/README.md) | C++20 | BS + Greeks, IV, binomial (American), MC + variance reduction | validated vs textbook, parity, FD Greeks |
| 04 | [Tick-to-trade pipeline](04_tick_to_trade_pipeline/README.md) | C++20 | threads, pinning, SPSC, pre-trade risk, latency histograms | sub-µs median |
| 05 | [Event-driven backtester](05_python_backtester/README.md) | Python | backtest design, biases, costs, metrics, tests | 5 tests passing |

## Build it yourself (specs only; these make your GitHub stand out)
Each has acceptance criteria. Pick 1–2 after finishing the built ones.

### 06. FIX engine (C++)
* Parse and build FIX 4.4 messages with zero heap allocation (string_view over the receive buffer), body length and checksum.
* Session layer: Logon/Heartbeat/TestRequest/ResendRequest/SequenceReset, sequence number persistence.
* **Accept:** interoperates with QuickFIX acceptor; parses 1M NewOrderSingle/s on one core; fuzz test of the parser (libFuzzer).

### 07. Async low-latency logger (C++)
* Hot thread enqueues `{timestamp, format_id, args...}` binary records (templates capture arg types) into an SPSC ring; background thread formats.
* **Accept:** < 30 ns p99 on the hot thread for a 3-argument log call; no allocation; survives queue full (drop + counter).

### 08. Live crypto market data recorder & book builder (C++ or Python + C++)
* Connect to a public exchange WebSocket (L2 diff stream), maintain the book, validate against periodic snapshots/checksums, record to a compact binary file, replay tool.
* **Accept:** runs 24h unattended with reconnects; book checksum always matches; replay is deterministic.

### 09. Order-book backtester with queue position (C++ core + Python API via pybind11)
* Replay L3 data (from project 02's generator or LOBSTER samples) through the matching engine; strategies place limit orders; model queue position and latency.
* **Accept:** a market-making strategy's P&L in replay is explained by spread capture, inventory P&L and adverse selection (markouts).

### 10. Implied volatility surface service (C++/Python)
* Ingest an options chain, compute IVs (fast solver), fit SVI per expiry with no-arbitrage checks (butterfly/calendar), serve queries.
* **Accept:** 100k IVs/sec; fitted surface free of static arbitrage on test data; plots.

### 11. Shared-memory market data bus (C++)
* One publisher process, N subscriber processes; lock-free broadcast ring (seqlock per slot or Disruptor-style sequences) over `shm_open`.
* **Accept:** subscribers detect overruns; < 200 ns publish→receive p50 cross-core; crash of a subscriber never blocks the publisher.

### 12. Mini exchange (C++), the capstone of capstones
* TCP order entry (binary protocol), matching engine (project 01), UDP multicast market data (project 02 format), journal + deterministic replay, drop copy.
* **Accept:** two clients trade with each other; restart from the journal reproduces identical state; load test at 100k orders/s.
