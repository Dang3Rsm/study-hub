# 09 — Tooling: compile, debug, profile, measure

A quant dev is judged on whether they can *find* performance problems, not just write code.

## Compiler flags (GCC/Clang)
| Flag | Meaning |
|---|---|
| `-std=c++20` | language standard |
| `-O0 / -O1 / -O2 / -O3 / -Os` | optimisation levels. Production HFT: `-O2`/`-O3` + `-march=native` (or exact target CPU) |
| `-march=native -mtune=native` | use all instructions of this CPU (AVX2/AVX-512). Binary may not run on older CPUs! |
| `-flto` | link-time optimisation: inline across translation units |
| `-fno-exceptions -fno-rtti` | sometimes used in hot libraries |
| `-ffast-math` | allows FP reassociation → vectorises reductions; breaks IEEE (NaN/Inf, order) — be careful |
| `-g` | debug symbols (fine in release too; doesn't change codegen) |
| `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion` | warnings are free bug reports |
| `-fsanitize=address,undefined` | ASan + UBSan. `-fsanitize=thread` for TSan (separate build) |
| `-D_GLIBCXX_ASSERTIONS` | bounds checks in libstdc++ containers (debug builds) |
| `-fprofile-generate / -fprofile-use` | PGO: profile-guided optimisation, often 5–15% win |
| `-fopt-info-vec-missed` | why didn't my loop vectorise? |

## Debugging — gdb cheat-sheet
```
gdb ./prog            run args...     bt (backtrace)    frame N    info locals
break file.cpp:42     break func if x>5    watch var (hardware watchpoint)
next / step / finish / continue    p expr    p *ptr@10 (array)    x/16xb addr (raw bytes)
thread apply all bt   (where is every thread stuck? -> deadlocks)
gdb -p PID            attach to running process;   core files: ulimit -c unlimited; gdb ./prog core
```

## Profiling
* `perf stat -e cycles,instructions,cache-misses,branch-misses ./prog` — counters (IPC = instructions/cycles)
* `perf record -g ./prog && perf report` — sampling profiler with call graphs
* `perf c2c` — false sharing detection; `perf sched` — scheduling latency
* Flame graphs: `perf script | stackcollapse-perf.pl | flamegraph.pl > out.svg`
* `valgrind --tool=callgrind` + kcachegrind; `valgrind --tool=cachegrind` (cache simulation); `valgrind --leak-check=full`
* `strace -c ./prog` — count syscalls (there should be ~0 on the hot path!), `ltrace` for library calls
* Google Benchmark library for micro-benchmarks (`benchmark::DoNotOptimize`, `ClobberMemory`)
* Intel VTune, `uftrace`, `bpftrace` (eBPF) for advanced tracing

## Reading assembly
* `g++ -O2 -S -masm=intel file.cpp` or **Compiler Explorer (godbolt.org)** — the #1 tool for low-latency devs.
* `objdump -d -C --no-show-raw-insn prog | less`
* Learn: `mov, lea, add, imul, cmp, test, jcc, cmov, call, ret, push/pop`, SIMD `vmovupd, vfmadd231pd`.

## Build systems
* `make` (see `../Makefile`), **CMake** (industry standard; see `projects/01_order_book/CMakeLists.txt`), Bazel (big shops)
* Package managers: Conan, vcpkg. Testing: GoogleTest, Catch2. Benchmarks: Google Benchmark.

## Exercises
1. Run each case in `01_undefined_behaviour_zoo.cpp` under ASan/UBSan/TSan. Read each report fully.
2. `perf stat` the branch-prediction lesson sorted vs unsorted; record branch-miss %.
3. Put `08_low_latency/05_simd_intro.cpp` on godbolt with `-O3 -march=haswell`. Find the `vfmadd` instructions.
4. Use `gdb` to break inside `ObjectPool::create` and print the free list.
