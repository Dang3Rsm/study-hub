# Projects

Interviewers at Microsoft ask "tell me about a project you're proud of" in almost every loop, then dig in: design choices,
the hardest bug, how you tested it, what you'd change. Each project here is built to produce **good answers to those questions**:
a clear design, real tests, measured numbers, and documented bugs that were found and fixed.

**Do the milestones yourself before reading the reference.** Then compare, and put *your* version on GitHub.

| # | Project | Lang | What it proves | Tests |
|---|---|---|---|---|
| 01 | [URL shortener service](01_url_shortener/README.md) + [design doc](01_url_shortener/DESIGN.md) | Python stdlib | REST API design, persistence, caching, rate limiting, concurrency, system design at scale | 10 (unit + live HTTP) |
| 02 | [Crash-safe key-value store](02_kv_store/README.md) | C++20 | file I/O, durability, CRC, recovery, compaction, model-based testing | torn-write, bit-rot, 50k random ops (ASan/UBSan) |
| 03 | [Search autocomplete](03_autocomplete/README.md) | Python | tries, top-k caching, fuzzy matching (DP), ranking, a design discussion | 5 incl. randomized vs brute force |
| 04 | [Multithreaded HTTP server](04_http_server/README.md) | C++20 | sockets, thread pool, HTTP parsing, security (path traversal), graceful shutdown | 18 black-box (ASan/UBSan) |

## Build it yourself (specs only)
Pick one or two after the four above. Each takes 1–3 weeks and makes a strong resume line.

### 05. Collaborative text editor (CRDT)
* A web page (or terminal UI) where two clients edit the same document over WebSocket; a server relays operations.
* Implement an RGA or Logoot-style sequence CRDT so concurrent inserts and deletes converge with no central lock.
* **Accept:** a fuzz test with 3 simulated clients and random delays always converges to identical text. Explain why OT is harder.

### 06. Distributed job scheduler
* Workers pull jobs from a queue with leases (visibility timeout), retries with backoff, a dead-letter queue, and idempotent handlers.
* Cron-style scheduling, a priority queue, and a status dashboard (REST).
* **Accept:** kill a worker mid-job and the job is retried exactly once more; there are no duplicates thanks to idempotency keys.

### 07. Mini Raft key-value store
* 3–5 nodes in one process (simulated network) or separate processes over TCP: leader election, log replication, commit index, then a KV state machine.
* **Accept:** a randomized partition-and-crash test never shows two leaders in one term, and committed entries are never lost.

### 08. Chat service (Teams-lite)
* WebSocket server: 1:1 and group chats, presence, delivery and read receipts, message history in SQLite/Postgres, pagination with cursors.
* **Accept:** a load test with 1,000 simulated clients; messages within a chat are always ordered; reconnect resumes from the last seen id.

### 09. Git internals clone
* `init`, `add`, `commit`, `log`, `checkout`: content-addressed objects (blob/tree/commit with SHA-1, zlib), index file, refs.
* **Accept:** real `git` can read your repository (`git log` and `git cat-file` work on it).

### 10. Memory allocator (C)
* `malloc`/`free`/`realloc` on top of `mmap` with segregated free lists, coalescing and thread caches; LD_PRELOAD it under real programs.
* **Accept:** `ls`, `python3` and `gcc` run with your allocator; compare speed and fragmentation against glibc.

### 11. Contribute to open source
Microsoft-adjacent repositories that welcome first-timers: VS Code, PowerToys, Windows Terminal, TypeScript, .NET runtime and docs,
Playwright, vcpkg. A merged pull request with a review discussion is excellent interview material.
