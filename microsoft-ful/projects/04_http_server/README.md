# Project 04: multithreaded HTTP/1.1 server (C++20, POSIX sockets)

```bash
make && ./server 8080 ../../wiki 8      # then open http://127.0.0.1:8080/ : it serves this repo's wiki!
make test                               # 18 black-box tests (Python client)
make asan && python3 test_server.py     # same tests under AddressSanitizer + UBSan
```

## Architecture
```
acceptor thread: poll(listen fd, 200 ms) → accept → BlockingQueue<int fd> (bounded 1024 → backpressure)
worker pool (N threads): pop fd → loop { read until \r\n\r\n → parse → route → respond } while keep-alive
```
* Parsing handles pipelining (several requests in one buffer) and enforces limits: 16 KB of headers (431), no request bodies (413), versions (505).
* Security: percent-decoding rejects NUL bytes; `weakly_canonical` plus a prefix check blocks `../`, `%2e%2e` and **symlink escapes**.
* Keep-alive with an idle timeout (`SO_RCVTIMEO` 5 s), `TCP_NODELAY`, `MSG_NOSIGNAL` (a dead client shouldn't SIGPIPE the server).
* Graceful shutdown: SIGINT sets an atomic flag, the acceptor stops, the queue closes, workers drain, the process exits with code 0.
* `/healthz` returns request, connection and error counters (atomics).

## Bugs I hit while building it (each one is an interview story)
1. **The 431 response never arrived.** Two causes. The size limit only applied to *incomplete* headers, so a 20 KB header that arrived in full passed the check. And closing a socket with unread input makes the kernel send **RST**, which can wipe the response. Fixes: check the limit on complete requests, and use a **lingering close** (`shutdown(SHUT_WR)`, then drain, then close), as Apache and nginx do.
2. A `-Wmisleading-indentation` warning in one-line `if (...) break; continue;`: it did what it said, but it was easy to misread. Compiler warnings are code review.

## Why thread-per-connection doesn't scale, and what does
A blocked worker per idle keep-alive connection means 10k idle clients need 10k threads (C10k). Production servers use
**event loops** (epoll/kqueue/IOCP) with non-blocking sockets, plus a small worker pool per core (nginx, Envoy, Kestrel/ASP.NET on IOCP).
`sendfile()` avoids copying file bytes through user space.

## Extensions
epoll edge-triggered event loop and a benchmark against this version (use `wrk`/`ab` if installed) · `sendfile` · an LRU file cache ·
range requests (206) · gzip · access log with an async logger · HTTP/1.1 chunked request bodies with a POST upload endpoint.
