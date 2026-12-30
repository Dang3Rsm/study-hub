# Experiment log: record YOUR numbers

Hardware differs, so record what *your* machine does. This table is great interview material ("on my laptop, false sharing cost 3.7×...").
Fill in the "mine" column as you run each experiment. Reference numbers are from the machine this repo was built on
(16 logical CPUs, ~2.9 GHz TSC, Linux, g++ 13, `-O2 -march=native`).

`lscpu` (fill in): CPU model ____ | cores/threads ____ | L1d ____ | L2 ____ | L3 ____ | RAM ____

| # | Experiment | File | Reference | Mine | Explanation in my words |
|---|---|---|---|---|---|
| 1 | L1 / L2 / L3 / DRAM latency | cpp/08_low_latency/01_cache_hierarchy.cpp | 16–32 KB ~1.2–1.6 ns · 256 KB ~3.3 ns · 4 MB ~20 ns · 64 MB+ ~88–94 ns | | |
| 2 | Row vs column traversal | same | 3.4 ms vs 221 ms | | |
| 3 | Branchy unsorted vs sorted vs branchless | cpp/08_low_latency/02 (try -O1 too) | 12.7 / 10.9 / 11.1 ms at -O2 | | |
| 4 | rdtscp / steady_clock overhead | cpp/08_low_latency/03 | ~20 ns each; max 5–70 µs (jitter) | | |
| 5 | Virtual vs direct call | cpp/02_oop/02 | 4.0 vs 2.3 ns | | |
| 6 | std::function vs lambda | cpp/04_modern/03 | 2.35 vs 0.70 ns | | |
| 7 | list vs vector traversal; map vs unordered_map | cpp/03_stl/01 | map 676 ms vs umap 46 ms (1M lookups) | | |
| 8 | AoS vs SoA sum | cpp/06_memory/01 | 15.2 vs 7.5 ms | | |
| 9 | new/delete vs pool | cpp/06_memory/02 | 11.2 vs 1.6 ns | | |
| 10 | False sharing | cpp/07_concurrency/05 | 819 vs 219 ms | | |
| 11 | SPSC throughput / RTT | cpp/07_concurrency/04 | 2.7 ns/msg; RTT p50 61 ns | | |
| 12 | Spinlock vs mutex (1/2/4 threads) | cpp/07_concurrency/06 | see output | | |
| 13 | SIMD dot product | cpp/08_low_latency/05 | 2.7 → 11.4 → 13.9 GFLOP/s | | |
| 14 | Context switch via pipes | os/experiments/02 | ~10 µs per switch | | |
| 15 | Minor page fault cost | os/experiments/03 | ~1.7 µs | | |
| 16 | Seqlock torn reads across processes | os/experiments/04 | 0 torn | | |
| 17 | OS jitter while spinning | os/experiments/06 | 296 interruptions > 5 µs in 2 s, worst 228 µs | | |
| 18 | Loopback TCP RTT | os/experiments/07 | p50 46 µs | | |
| 19 | write() vs fwrite() vs fsync | os/experiments/09 | 307 ms vs 8 ms; fsync ~1 s | | |
| 20 | Order book Simple vs Fast | projects/01_order_book bench | p50 100 vs 40 ns | | |
| 21 | Feed handler throughput | projects/02_feed_handler | 10.5 M msg/s | | |
| 22 | Tick-to-trade | projects/04_tick_to_trade_pipeline | p50 ~0.5 µs | | |

## Experiments to design yourself
1. Measure the cost of `std::shared_ptr` copy in one thread vs contended across 4 threads.
2. Measure `std::unordered_map` worst-case single-insert latency with and without `reserve()` (rehash spikes).
3. Measure huge pages vs 4K pages for random access over 1 GB (TLB effect).
4. Measure NUMA local vs remote memory latency (if you have a multi-socket machine; `numactl`).
5. Measure the latency impact of `printf` on a hot loop vs an async logger.
6. Compare exception throw/catch cost vs error codes (ns per failure).
