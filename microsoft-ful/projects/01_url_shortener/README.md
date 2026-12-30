# Project 01: URL shortener service (Python, standard library only)

A small but **production-shaped** service: REST API, persistence, caching, rate limiting, expiry, analytics, and tests,
plus a design document that scales it to millions of users. The most common system design question, built for real.

```bash
python3 -m shortener.server --port 8080 --db links.db
curl -s -XPOST localhost:8080/api/links -d '{"url":"https://learn.microsoft.com","ttl_seconds":3600}'
curl -i localhost:8080/<code>              # 302 redirect
curl -s localhost:8080/api/links/<code>    # stats (clicks)
python3 -m unittest discover -s tests -v   # 10 tests: core units + live HTTP API, concurrency, expiry, rate limit
```

## Milestones (do them yourself first, then compare)
1. `base62_encode/decode` + tests. Why base62 and not base64? (`+` and `/` aren't URL-safe.)
2. In-memory dict version of POST and GET redirect. Choose **302 vs 301** and justify it: 301 is cached by browsers, so you lose analytics.
3. SQLite persistence. Unique codes from an auto-increment id, **scrambled** so codes aren't guessable sequentially.
4. Input validation: only http(s), length limits, alias charset. Status codes 400, 404, 409, 410, 413, 429.
5. LRU cache in front of the DB (reads outnumber writes about 100:1). Invalidate on delete.
6. Token-bucket rate limiter per client IP, with a fake clock in the tests.
7. Concurrency test: 200 parallel creates must produce 200 unique codes.
8. Write DESIGN.md: scale it to 100M links and 10k redirects per second.

## Lessons this project teaches (I hit each one while building it)
* **SQLite `synchronous=FULL` fsyncs every commit.** I measured 47 ms per insert, so about 20 writes/s. `NORMAL` in WAL mode took 0.03 ms and is still corruption-safe.
* **The listen backlog matters.** `socketserver` defaults to a backlog of 5, and 16 concurrent clients got `Connection reset by peer`. It's now 128.
* **A connection per thread breaks with a thread per request.** It caused `database is locked`. SQLite has a single writer, so one shared connection behind a lock is simpler and correct.
* Counter-based codes are **enumerable**: the scramble makes them look random, but it isn't cryptographic. Say so in interviews.
