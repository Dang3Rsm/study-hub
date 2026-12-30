# microsoft-ful: a complete self-study path to a Microsoft SDE role

A structured, **runnable** curriculum for a final-year CSE student targeting Software Engineer roles at Microsoft
(and similar product companies). It covers DSA, OOP and low-level design, OS, DBMS/SQL, computer networks, system design,
distributed systems, cloud/Azure, engineering practices and interview preparation. Every code file compiles or runs and carries its own tests.

**Start here: open [`index.html`](index.html) in a browser**, then follow the [20-week roadmap](wiki/roadmap.html).

## Tracking your progress

Every web page has **Read** and **Mark for review** checkboxes at the top (with an optional note), a "review this section" button beside each heading, and a "Next" link at the bottom. Open `progress.html` for the dashboard: progress bars per topic, a review queue that links straight to the page or section, "continue where you left off", and checkboxes for notebooks, code files and project READMEs.

* Marks are saved in your browser (localStorage) on this computer. Use **Export** on the dashboard now and then to back them up.
* If marks don't carry over between pages in your browser, serve the folder instead: `python3 -m http.server 8000`, then open `http://localhost:8000` (always the same port).
* After adding or renaming files, run `python3 progress_build.py` to refresh the list.

## Feeling overwhelmed? Start with the intuition layer

Open `wiki/explained/index.html`: 12 long-form guides (big picture, complexity, recursion and trees, DSA patterns, graphs, dynamic programming, OOP and design, operating systems, databases, networking, system design, distributed systems) that explain *why* before *what*. Then read the short reference pages to revise.

## What's inside
```
index.html               start here (links to everything)
wiki/                    14 topic pages (plain HTML) + 288-term glossary + roadmap + how Microsoft hires
dsa/                     9 C++20 pattern files (~150 problems implemented, each with assert tests) + 170-problem Microsoft-frequent list
oop_lld/java/            OOP pillars, SOLID, 11 design patterns, concurrency, 6 LLD case studies (parking lot, elevator, vending machine...)
os/                      8 Linux C experiments + simulators.py (scheduling, page replacement, Banker's, disk), textbook-verified
dbms_sql/                30 SQL exercises with auto-checking practice mode + DBMS internals demo (indexes, ACID, isolation, lost update)
python/notebooks/        5 executed notebooks: Python for interviews, system design building blocks, OS visualised, networks hands-on, distributed systems
projects/                4 built projects with tests + 7 build-it-yourself specs
  01_url_shortener       Python REST service: SQLite, LRU cache, rate limiting, expiry + DESIGN.md at scale
  02_kv_store            C++ crash-safe Bitcask KV store: CRC, recovery, compaction, model-based tests
  03_autocomplete        trie with top-k caching + fuzzy search
  04_http_server         C++ multithreaded HTTP/1.1 server: thread pool, keep-alive, path-traversal defence
interview/               coding playbook, 76 CS-fundamentals Q&A, 26 design prompts, behavioural + resume, mock_oa.py timer
experiments/README.md    log your measurements next to the reference numbers
```

## Quick start
```bash
# DSA (each file self-tests)
cd dsa && for f in *.cpp; do g++ -std=c++20 -O2 $f -o /tmp/t && /tmp/t; done

# OOP & LLD (JDK 17+)
./oop_lld/run_all.sh

# OS
cd os/experiments && make run ; cd .. && python3 simulators.py

# SQL
cd dbms_sql && python3 exercises.py --practice && python3 internals_demo.py

# Projects
cd projects/01_url_shortener && python3 -m unittest discover -s tests
cd projects/02_kv_store && make test bench
cd projects/03_autocomplete && python3 -m unittest test_autocomplete
cd projects/04_http_server && make test

# Notebooks
cd python && python3 -m venv .venv && source .venv/bin/activate && pip install -r requirements.txt && jupyter lab notebooks/

# Timed mock OA
python3 interview/mock_oa.py
```
Requirements: Linux, macOS (most parts) or WSL2 on Windows; g++ ≥ 11 or clang ≥ 14; JDK ≥ 17; Python ≥ 3.10.

## Verified
Everything was run on Linux:
- All 9 DSA files and both C++ projects pass under AddressSanitizer + UBSan.
- All 10 Java programs pass with assertions enabled.
- The 8 OS experiments run, and the simulators match textbook answers.
- The 30 SQL solutions run.
- The Python test suites pass: URL shortener 10, autocomplete 5, HTTP server 18 black-box checks.
- All 5 notebooks executed top to bottom.

## How to study
1. Follow the roadmap weekly. Daily: 2 DSA problems + 45 minutes of the week's topic + 10 minutes of glossary/Q&A.
2. For every file: **predict, then run, then explain, then do the exercises, then re-implement from memory a week later.**
3. Build the projects yourself before reading the reference, and put your versions on GitHub.
4. Every project README documents real bugs found while building it. Learn to tell those stories; they are your behavioural and technical interview material.
