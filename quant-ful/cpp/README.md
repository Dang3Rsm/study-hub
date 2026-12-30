# C++ track: 38 lessons, beginner → advanced

```bash
make            # builds every lesson into bin/ (-O2 -march=native)
make debug      # rebuild with -O0 -g + AddressSanitizer + UBSan
make run F=07_concurrency/04_spsc_lockfree_queue.cpp
```
Every file is self-contained: header comment = goals, code = runnable demo with printed results, bottom = exercises.
Topic guide with "you must be able to explain" notes: [`../wiki/cpp.html`](../wiki/cpp.html).

| Dir | Level | Content |
|---|---|---|
| 01_basics | Beginner | types/overflow/FP/endianness, functions, pointers & memory, strings/vectors/parsing, classes |
| 02_oop | Intermediate | RAII & rule of 5, virtual/vtable cost, strong types & operator overloading |
| 03_stl | Intermediate | container complexity measured, algorithms & ranges, custom hashing & flat map |
| 04_modern | Intermediate | move semantics, smart pointers, lambdas vs std::function, constexpr, optional/variant/expected |
| 05_templates | Advanced | templates/NTTP, SFINAE vs concepts, CRTP, variadics/folds, type traits |
| 06_memory | Advanced | layout/alignment/AoS-SoA, pool allocator, arena & pmr |
| 07_concurrency | Advanced | threads/mutex, condvar queue, atomics & memory order, SPSC lock-free queue, false sharing, spinlock |
| 08_low_latency | Advanced | cache hierarchy, branch prediction, rdtsc timing & percentiles, hot-path catalogue, SIMD, fixed point, streaming stats |
| 09_tooling | All | UB zoo for sanitizers; flags, gdb, perf, valgrind, godbolt cheat-sheet |

Requires g++ ≥ 11 or clang ≥ 14 (C++20). Tested with g++ 13.3 on Linux x86-64.
