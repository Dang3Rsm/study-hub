# Project 01 — Limit Order Book & Matching Engine (C++20)

**The single most common quant-dev take-home / interview design question.**
"Design an order book that supports add, cancel, modify and matching. Make it fast."

## What you will learn
price-time priority (FIFO) matching, order types (GTC/IOC/FOK/market), maker/taker, integer prices,
intrusive linked lists, object pools, open-addressing hash maps, cache locality, differential testing,
latency benchmarking with percentiles, CMake.

## Layout
```
include/ob/types.hpp        shared types (Side, Trade, Result, TimeInForce)
include/ob/simple_book.hpp  reference implementation: std::map + std::list (easy to verify)
include/ob/fast_book.hpp    low-latency implementation: price array + pool + intrusive FIFO + flat hash
tests/test_book.cpp         scenario tests + 300k-op randomized DIFFERENTIAL test (Simple vs Fast)
bench/bench_book.cpp        per-op latency percentiles on a 2M-op synthetic stream
```

## Build & run
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/test_book && ./build/bench_book
# sanitizers:
g++ -std=c++20 -O1 -g -fsanitize=address,undefined -Iinclude tests/test_book.cpp -o t && ./t
```

## Matching rules implemented
1. Incoming order matches against the **best opposite price** first; within a level, the **oldest** order first (FIFO).
2. Trades print at the **resting (maker) order's price** — the aggressor gets price improvement.
3. GTC remainder rests on the book; IOC remainder is cancelled; FOK executes fully or not at all; market = IOC at infinite price.
4. `reduce` (qty down) keeps time priority; qty *up* or price change = cancel/replace (loses priority) — the convention on most exchanges.
5. Invariant: the book is never crossed (best bid < best ask) after any operation.

## Measured on the author's machine (your numbers will differ)
| impl | mean | p50 | p99 | p99.9 |
|---|---|---|---|---|
| SimpleBook (map+list+unordered_map) | 169 ns | 100 ns | 671 ns | 1683 ns |
| FastBook, `USE_MIX = true` (random hash) | 122 ns | 120 ns | 420 ns | 561 ns |
| FastBook, `USE_MIX = false` (identity hash on sequential ids) | **62 ns** | **40 ns** | **251 ns** | **491 ns** |

**Lesson from building it:** the first FastBook was *slower* at p50 than the std::map one. Breaking latency down by
operation showed every `add` paid ~1 DRAM miss in the id→order hash table (random hash of sequential ids scatters
recent orders across 8 MB). Switching to an identity hash on (mostly sequential) exchange ids made recent orders
neighbours in memory → 3× faster. *Measure, break down, explain, fix* — that's the job, and a great interview story.

## Milestones (do them yourself before reading `fast_book.hpp`!)
1. **M1** Write SimpleBook from scratch from the spec above. Hand-write 10 scenario tests.
2. **M2** Add a randomized test that checks invariants (never crossed, total qty conserved: added = resting + traded + cancelled).
3. **M3** Write the FastBook: flat price array, order pool, intrusive list. Differential-test against M1.
4. **M4** Benchmark with percentiles. Try: `std::unordered_map` vs your hash map, `USE_MIX` on/off, pool size, `-O2` vs `-O3 -march=native`, `perf stat` cache-misses.
5. **M5 (stretch)** self-trade prevention, iceberg orders (display qty), stop orders, market-by-order L3 snapshots, multiple symbols, emit L2 updates (price-level deltas) for a market-data publisher, auction (opening cross: maximise executable volume).

## Interview questions this project prepares you for
* Why not `double` prices? Why not `std::map` in production? What if prices are unbounded (use a map/tree of arrays, or hash of levels + heap of best)?
* How do you find the next best level after the top empties? (scan, bitmap of non-empty levels with `ctz`, or a heap)
* Complexity of add/cancel/match? Memory per order? What happens at pool exhaustion?
* How would you make it multi-threaded? (usually *don't*: one thread per symbol/partition, single-writer principle; LMAX Disruptor)
* How would you recover after a crash? (event sourcing: journal inputs, replay deterministically)
