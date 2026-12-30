# OS & systems experiments (C, Linux)

```bash
cd experiments && make && ./03_mmap_page_faults
```
| # | Experiment | Concept |
|---|---|---|
| 01 | fork/exec/wait | processes, COW, zombies |
| 02 | pipe ping-pong | context switch cost vs busy-polling |
| 03 | mmap page faults | demand paging, MAP_POPULATE, huge pages |
| 04 | shared memory + seqlock | fastest IPC, lock-free readers |
| 05 | signals | graceful shutdown, async-signal safety |
| 06 | affinity & jitter | pinning, SCHED_FIFO, OS noise |
| 07 | epoll TCP echo | non-blocking I/O, TCP_NODELAY, RTT percentiles |
| 08 | UDP multicast | market-data distribution, gap detection |
| 09 | file I/O | syscalls vs buffering, page cache, fsync |

Theory, interview questions and book list: [`../wiki/os.html`](../wiki/os.html). Note: 08 needs a multicast route on loopback on some systems (`sudo ip route add 239.0.0.0/8 dev lo`).
