# quant-ful: a complete self-study path to Quant Developer

A structured, **runnable** curriculum for a final-year CSE student targeting quant developer / HFT / electronic-trading
engineering roles. It covers C++ (beginner → low-latency), DSA, OS and systems, networking, probability and statistics,
derivatives, market microstructure, research and backtesting, system design, and interview preparation.

**Open [`index.html`](index.html) in a browser to start** (plain-HTML wiki, no CSS). Then follow the
[24-week roadmap](wiki/roadmap.html).

## Tracking your progress

Every web page has **Read** and **Mark for review** checkboxes at the top (with an optional note), a "review this section" button beside each heading, and a "Next" link at the bottom. Open `progress.html` for the dashboard: progress bars per topic, a review queue that links straight to the page or section, "continue where you left off", and checkboxes for notebooks, code files and project READMEs.

* Marks are saved in your browser (localStorage) on this computer. Use **Export** on the dashboard now and then to back them up.
* If marks don't carry over between pages in your browser, serve the folder instead: `python3 -m http.server 8000`, then open `http://localhost:8000` (always the same port).
* After adding or renaming files, run `python3 progress_build.py` to refresh the list.

## Feeling overwhelmed? Start with the intuition layer

Open `wiki/explained/index.html`: 11 long-form guides (big picture, markets, how computers run code, C++, concurrency, OS and networking, low latency, probability, options, market making, backtesting) that explain *why* before *what*. Then read the short reference pages to revise.

## What's inside
```
index.html                  start here (links to everything)
wiki/                       18 topic pages (HTML only), beginner → advanced, + ~300-term glossary + roadmap
cpp/                        38 C++20 lessons (basics → templates → memory → concurrency → low latency → tooling), `make`
dsa/                        8 pattern files with self-tests + curated ~150-problem list
os/experiments/             9 Linux experiments in C (fork, ctx switch, page faults, shm+seqlock, signals, affinity, epoll, multicast, I/O)
python/notebooks/           12 Jupyter notebooks (probability → stochastic calculus → options → portfolio → microstructure → stat arb → market making → ML → numerics)
projects/                   5 built projects with tests + 7 "build it yourself" specs
  01_order_book             C++ LOB + matching engine (simple vs fast, differential fuzz test, benchmark)
  02_feed_handler           ITCH-like binary feed generator + decoder + L3 book
  03_options_pricer         BS/Greeks/IV/binomial/MC (validated)
  04_tick_to_trade_pipeline threads + SPSC + risk, latency histogram
  05_python_backtester      event-driven backtester with costs, metrics, tests
interview/                  C++ (45), OS/networking (26), probability (41) Q&A, process/resume guide, mental-math drill
experiments/README.md       log your own measurements vs reference numbers
```

## Quick start
```bash
# C++ lessons
cd cpp && make && ./bin/07_concurrency__05_false_sharing

# DSA self-tests
cd dsa && g++ -std=c++20 -O2 06_dynamic_programming.cpp && ./a.out

# OS experiments
cd os/experiments && make && ./03_mmap_page_faults

# Order book project
cd projects/01_order_book && cmake -S . -B build && cmake --build build -j && ./build/test_book && ./build/bench_book

# Python notebooks
cd python && python3 -m venv .venv && source .venv/bin/activate && pip install -r requirements.txt && jupyter lab notebooks/

# Mental maths
python3 interview/mental_math_drill.py
```
Requirements: Linux (or WSL2), g++ ≥ 11 / clang ≥ 14, CMake ≥ 3.16, Python ≥ 3.10.

## Verified
Every C++ lesson, DSA file, OS experiment and project was compiled and run; DSA files and projects contain assertions/tests that pass
(order book also clean under AddressSanitizer + UBSan); all 12 notebooks were executed top-to-bottom and are saved with outputs.

## How to study
1. Follow the roadmap week by week. Daily: 2 DSA problems + 1 probability puzzle + the week's topic.
2. For every lesson, **predict → run → explain → do the exercises → re-implement from memory later**.
3. Do project milestones yourself *before* reading the reference solution.
4. Record your machine's numbers in `experiments/README.md`.
5. `git init` this folder and commit as you go; your GitHub history becomes evidence of work.
