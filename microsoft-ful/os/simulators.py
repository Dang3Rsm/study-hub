#!/usr/bin/env python3
"""Classic OS algorithms as small, tested simulators. These are favourite numerical questions in Indian campus
interviews and OAs: "compute average waiting time with RR q=2", "page faults with LRU, 3 frames", "is this state safe?".

  python3 simulators.py           # runs self-tests, then prints worked examples
Functions return data so you can check your hand-solutions: write the Gantt chart on paper first, then compare.
"""
from collections import OrderedDict, deque

# ------------------------------------------------------------------ CPU scheduling
# process = (name, arrival, burst, priority). Returns (gantt[(name,start,end)], {name: (completion, turnaround, waiting, response)})
def _metrics(procs, gantt):
    out = {}
    for name, arr, burst, *_ in procs:
        segs = [(s, e) for n, s, e in gantt if n == name]
        ct = max(e for _, e in segs); first = min(s for s, _ in segs)
        out[name] = (ct, ct - arr, ct - arr - burst, first - arr)
    return out

def fcfs(procs):
    t, g = 0, []
    for name, arr, burst, *_ in sorted(procs, key=lambda p: (p[1], p[0])):
        t = max(t, arr); g.append((name, t, t + burst)); t += burst
    return g, _metrics(procs, g)

def sjf(procs, preemptive=False, key=lambda p: p[2]):
    """Non-preemptive SJF, or SRTF when preemptive=True. `key` lets the same code do priority scheduling."""
    rem = {p[0]: p[2] for p in procs}; info = {p[0]: p for p in procs}; t, g = 0, []
    while any(rem.values()):
        ready = [n for n in rem if rem[n] and info[n][1] <= t]
        if not ready: t = min(info[n][1] for n in rem if rem[n]); continue
        if preemptive:
            n = min(ready, key=lambda n: (rem[n], info[n][1], n) if key is None else (key((n, info[n][1], rem[n], *info[n][3:])), info[n][1], n))
            nxt = [info[m][1] for m in rem if rem[m] and info[m][1] > t]
            run = min(rem[n], (min(nxt) - t) if nxt else rem[n])
        else:
            n = min(ready, key=lambda n: (key(info[n]), info[n][1], n)); run = rem[n]
        if g and g[-1][0] == n and g[-1][2] == t: g[-1] = (n, g[-1][1], t + run)
        else: g.append((n, t, t + run))
        t += run; rem[n] -= run
    return g, _metrics(procs, g)

def srtf(procs): return sjf(procs, preemptive=True, key=None)
def priority(procs, preemptive=False):   # lower number = higher priority
    return sjf(procs, preemptive, key=lambda p: p[3])

def round_robin(procs, q):
    procs_sorted = sorted(procs, key=lambda p: (p[1], p[0])); rem = {p[0]: p[2] for p in procs}
    t, i, rq, g = 0, 0, deque(), []
    while i < len(procs_sorted) or rq:
        while i < len(procs_sorted) and procs_sorted[i][1] <= t: rq.append(procs_sorted[i][0]); i += 1
        if not rq: t = procs_sorted[i][1]; continue
        n = rq.popleft(); run = min(q, rem[n]); g.append((n, t, t + run)); t += run; rem[n] -= run
        while i < len(procs_sorted) and procs_sorted[i][1] <= t: rq.append(procs_sorted[i][0]); i += 1   # arrivals enter BEFORE the preempted process
        if rem[n]: rq.append(n)
    return g, _metrics(procs, g)

def avg(metrics, idx):   # idx: 1 turnaround, 2 waiting, 3 response
    return sum(v[idx] for v in metrics.values()) / len(metrics)

# ------------------------------------------------------------------ Page replacement (returns number of faults, frame history)
def fifo_pages(refs, frames):
    mem, q, faults = set(), deque(), 0
    for r in refs:
        if r in mem: continue
        faults += 1
        if len(mem) == frames: mem.discard(q.popleft())
        mem.add(r); q.append(r)
    return faults

def lru_pages(refs, frames):
    mem, faults = OrderedDict(), 0
    for r in refs:
        if r in mem: mem.move_to_end(r); continue
        faults += 1
        if len(mem) == frames: mem.popitem(last=False)
        mem[r] = True
    return faults

def opt_pages(refs, frames):   # Belady's optimal: evict the page used farthest in the future
    mem, faults = [], 0
    for i, r in enumerate(refs):
        if r in mem: continue
        faults += 1
        if len(mem) < frames: mem.append(r); continue
        future = refs[i + 1:]
        victim = max(mem, key=lambda p: future.index(p) if p in future else float("inf"))
        mem[mem.index(victim)] = r
    return faults

def clock_pages(refs, frames):   # second chance
    slots, ref, hand, faults = [None] * frames, [0] * frames, 0, 0
    for r in refs:
        if r in slots: ref[slots.index(r)] = 1; continue
        faults += 1
        while ref[hand]: ref[hand] = 0; hand = (hand + 1) % frames
        slots[hand], ref[hand] = r, 1; hand = (hand + 1) % frames
    return faults

# ------------------------------------------------------------------ Banker's algorithm (deadlock avoidance)
def bankers_safe(available, max_need, allocation):
    """Returns a safe sequence (list of process indices) or None if the state is unsafe."""
    n, m = len(max_need), len(available)
    need = [[max_need[i][j] - allocation[i][j] for j in range(m)] for i in range(n)]
    work, done, seq = list(available), [False] * n, []
    while len(seq) < n:
        for i in range(n):
            if not done[i] and all(need[i][j] <= work[j] for j in range(m)):
                work = [work[j] + allocation[i][j] for j in range(m)]; done[i] = True; seq.append(i); break
        else:
            return None
    return seq

def bankers_request(available, max_need, allocation, i, req):
    """Grant request `req` from process i only if the resulting state is safe."""
    need = [max_need[i][j] - allocation[i][j] for j in range(len(req))]
    if any(r > n for r, n in zip(req, need)): raise ValueError("exceeds declared max")
    if any(r > a for r, a in zip(req, available)): return False   # must wait
    av = [a - r for a, r in zip(available, req)]
    al = [row[:] for row in allocation]; al[i] = [a + r for a, r in zip(al[i], req)]
    return bankers_safe(av, max_need, al) is not None

# ------------------------------------------------------------------ Disk scheduling (returns total head movement, order)
def disk(requests, head, algo, disk_size=200, direction="up"):
    reqs, pos, order = list(requests), head, []
    if algo == "FCFS": order = reqs
    elif algo == "SSTF":
        left = reqs[:]
        while left: nxt = min(left, key=lambda r: (abs(r - pos), r)); order.append(nxt); left.remove(nxt); pos = nxt
    else:
        lo = sorted(r for r in reqs if r < head); hi = sorted(r for r in reqs if r >= head)
        if direction != "up": raise NotImplementedError("mirror the logic for 'down' as an exercise")
        if algo == "SCAN": order = hi + ([disk_size - 1] if lo else []) + lo[::-1]
        elif algo == "LOOK": order = hi + lo[::-1]
        elif algo == "C-SCAN": order = hi + ([disk_size - 1, 0] if lo else []) + lo
        elif algo == "C-LOOK": order = hi + lo
    pos, total = head, 0
    for r in order: total += abs(r - pos); pos = r
    return total, [r for r in order if r in requests or algo in ("FCFS", "SSTF")]

# ------------------------------------------------------------------ tests (textbook examples)
def _tests():
    P = [("P1", 0, 24, 3), ("P2", 0, 3, 1), ("P3", 0, 3, 2)]                     # Silberschatz FCFS example
    assert avg(fcfs(P)[1], 2) == 17
    S = [("P1", 0, 6, 0), ("P2", 0, 8, 0), ("P3", 0, 7, 0), ("P4", 0, 3, 0)]     # SJF example: avg wait 7
    assert avg(sjf(S)[1], 2) == 7
    R = [("P1", 0, 8, 0), ("P2", 1, 4, 0), ("P3", 2, 9, 0), ("P4", 3, 5, 0)]     # SRTF example: avg wait 6.5
    assert avg(srtf(R)[1], 2) == 6.5
    assert avg(round_robin(P, 4)[1], 2) == 17 / 3                                 # RR q=4: 5.66
    PR = [("P1", 0, 10, 3), ("P2", 0, 1, 1), ("P3", 0, 2, 4), ("P4", 0, 1, 5), ("P5", 0, 5, 2)]
    assert avg(priority(PR)[1], 2) == 8.2                                         # priority example: 8.2
    refs = [7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1]           # Silberschatz reference string
    assert (fifo_pages(refs, 3), lru_pages(refs, 3), opt_pages(refs, 3)) == (15, 12, 9)
    belady = [1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5]
    assert fifo_pages(belady, 3) == 9 and fifo_pages(belady, 4) == 10             # Belady's anomaly
    assert lru_pages(belady, 4) <= lru_pages(belady, 3)                           # stack algorithms never show it
    avail = [3, 3, 2]; mx = [[7, 5, 3], [3, 2, 2], [9, 0, 2], [2, 2, 2], [4, 3, 3]]; al = [[0, 1, 0], [2, 0, 0], [3, 0, 2], [2, 1, 1], [0, 0, 2]]
    assert bankers_safe(avail, mx, al) is not None
    assert bankers_request(avail, mx, al, 1, [1, 0, 2]) is True and bankers_request([2, 3, 0], mx, [[0, 1, 0], [3, 0, 2], [3, 0, 2], [2, 1, 1], [0, 0, 2]], 0, [0, 2, 0]) is False
    q = [98, 183, 37, 122, 14, 124, 65, 67]                                       # disk example, head 53
    assert disk(q, 53, "FCFS")[0] == 640 and disk(q, 53, "SSTF")[0] == 236
    assert disk(q, 53, "SCAN")[0] == 331 and disk(q, 53, "LOOK")[0] == 299 and disk(q, 53, "C-LOOK")[0] == 322
    print("all OS simulator tests passed")

if __name__ == "__main__":
    _tests()
    P = [("P1", 0, 5, 2), ("P2", 1, 3, 1), ("P3", 2, 1, 4), ("P4", 3, 2, 3), ("P5", 4, 3, 5)]
    for name, fn in [("FCFS", fcfs), ("SJF", sjf), ("SRTF", srtf), ("Priority (non-preemptive)", priority), ("RR q=2", lambda p: round_robin(p, 2))]:
        g, m = fn(P)
        print(f"\n{name}\n  Gantt: " + " ".join(f"|{n} {s}-{e}" for n, s, e in g) + "|")
        print(f"  avg turnaround {avg(m, 1):.2f}, avg waiting {avg(m, 2):.2f}, avg response {avg(m, 3):.2f}")
    refs = [7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2, 1, 2, 0, 1, 7, 0, 1]
    print("\nPage faults, 3 frames:", {f.__name__: f(refs, 3) for f in (fifo_pages, lru_pages, opt_pages, clock_pages)})
    b = [1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5]
    print("Belady's anomaly (FIFO): 3 frames ->", fifo_pages(b, 3), "faults, 4 frames ->", fifo_pages(b, 4), "faults")
    q = [98, 183, 37, 122, 14, 124, 65, 67]
    print("Disk head movement from 53:", {a: disk(q, 53, a)[0] for a in ("FCFS", "SSTF", "SCAN", "C-SCAN", "LOOK", "C-LOOK")})
