# Experiment log: record YOUR numbers

Numbers you measured yourself make excellent interview material ("on my laptop an fsync took 47 ms, so I switched to WAL with synchronous=NORMAL").
Run each experiment, fill in the "mine" column, and write a one-line explanation in your own words.
Reference numbers are from the machine this repo was built on (Linux, x86-64, g++ 13, Python 3.12, SSD/HDD-class disk).

| # | Experiment | Where | Reference | Mine | Why (in my words) |
|---|---|---|---|---|---|
| 1 | Lost updates without synchronisation (4 threads × 2M increments) | os/experiments/02 | 2,473,820 of 8,000,000 | | |
| 2 | Mutex vs atomic increment | os/experiments/02 | 283 ms vs 83 ms | | |
| 3 | rwlock vs mutex, 99% reads | os/experiments/06 | 102 ms vs 172 ms | | |
| 4 | Minor page fault cost | os/experiments/07 | ~1.8 µs per fault | | |
| 5 | Copy-on-write: faults after fork on write | os/experiments/07 | 65,536 faults for 256 MiB | | |
| 6 | Pipe throughput | os/experiments/08 | ~2.7 GiB/s | | |
| 7 | Nagle + delayed ACK vs TCP_NODELAY | python/notebooks/03 | 41 ms vs 0.06 ms | | |
| 8 | Index vs full scan (1M rows) | dbms_sql/internals_demo.py | 50 ms → 1.8 µs | | |
| 9 | SQLite commit: synchronous FULL vs NORMAL | projects/01 README | 47 ms vs 0.03 ms | | |
| 10 | fsync per write (KV store) | projects/02 `make bench` | ~16 writes/s | | |
| 11 | KV store put / get throughput | projects/02 `make bench` | 450k / 920k ops/s | | |
| 12 | HTTP server, 32 concurrent Python clients | projects/04 `make test` | ~5.5k req/s | | |
| 13 | Keys remapped, 10 → 11 servers: modulo vs ring | python/notebooks/01 | 90.9% vs 8.7% | | |
| 14 | Bloom filter false positives at 10 bits/key | python/notebooks/01 | 0.78% (theory 0.82%) | | |
| 15 | Python `x in list` vs `x in set`, 20k lookups | python/notebooks/00 | 2,325 ms vs 1 ms | | |

## Design your own
1. Measure `std::unordered_map` worst single-insert latency with and without `reserve()` (rehash spikes).
2. Measure thread creation cost vs submitting a task to an existing pool.
3. Compare Java `synchronized` vs `ReentrantLock` vs `AtomicLong` under 1, 2, 4, 8 threads.
4. Measure how the HTTP server's throughput changes with 1, 2, 4, 8, 16 worker threads, and explain the curve.
5. Measure SQLite insert throughput with one transaction per row vs 1,000 rows per transaction.
