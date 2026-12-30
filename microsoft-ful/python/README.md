# Python notebooks

```bash
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
jupyter lab notebooks/
```
All notebooks are saved **with outputs**, so you can read them on GitHub or in VS Code without running anything. Re-run them to experiment.
Python ≥ 3.10. Everything except numpy/matplotlib is standard library; networking uses localhost only.

| Notebook | What you learn |
|---|---|
| 00_python_for_coding_interviews | idioms, collections, heapq, bisect, itertools, measured complexity traps, recursion limit, mutable defaults, dataclasses |
| 01_system_design_building_blocks | estimation, consistent hashing (+ vnodes), Bloom filter, count-min, HyperLogLog, rate limiters, cache policies, power of two choices, queueing/tail latency, base62/Snowflake IDs |
| 02_os_scheduling_and_memory | Gantt charts for 5 schedulers, RR quantum trade-off, faults vs frames, Belady, thrashing, Banker's, disk scheduling |
| 03_computer_networks_hands_on | TCP/UDP sockets, framing, raw HTTP, REST + status codes + idempotency, Nagle vs TCP_NODELAY (~40 ms!), URL/DNS, "type a URL" walkthrough |
| 04_distributed_systems_concepts | quorums, Lamport/vector clocks, LWW vs CRDT, 2PC blocking, backoff + jitter, circuit breaker, CAP/PACELC |
