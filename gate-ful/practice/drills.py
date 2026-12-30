#!/usr/bin/env python3
"""Random GATE numerical drills with worked solutions.

    python3 practice/drills.py              # menu: pick a topic, answer, see the solution
    python3 practice/drills.py cache 5      # 5 cache questions
    python3 practice/drills.py mix 20       # 20 questions from all topics
    python3 practice/drills.py --list       # list topics
    python3 practice/drills.py --self-test  # check every generator (for maintenance)

Each question has one numerical answer (or a short string such as an IP address or a bit string).
Type your answer; it's marked right if it matches within the stated rounding. Press Enter to skip.
No third-party packages needed: plain Python 3.
"""
import ipaddress
import math
import random
import struct
import sys


def q(text, answer, solution, tol=0.0):
    return {"text": text, "answer": answer, "solution": solution, "tol": tol}


# ---------------------------------------------------------------- COA
def cache():
    addr = random.choice([16, 24, 32])
    # keep the cache much smaller than the address space (at least 4 tag bits)
    size_kb = random.choice([s for s in [1, 2, 4, 8, 16, 32, 64, 128] if s * 1024 <= 2 ** (addr - 4)])
    block = random.choice([16, 32, 64, 128])
    ways = random.choice([1, 2, 4, 8])
    lines = size_kb * 1024 // block
    sets = lines // ways
    off, idx = int(math.log2(block)), int(math.log2(sets))
    tag = addr - idx - off
    kind = "direct-mapped" if ways == 1 else f"{ways}-way set-associative"
    ask = random.choice(["tag", "index", "dir"])
    base = f"{addr}-bit byte addresses, {size_kb} KB {kind} cache, {block} B blocks."
    sol = (f"lines = {size_kb}K/{block} = {lines}; sets = {lines}/{ways} = {sets}; offset = log2({block}) = {off}; "
           f"index = log2({sets}) = {idx}; tag = {addr} - {idx} - {off} = {tag}.")
    if ask == "tag":
        return q(base + " How many tag bits?", tag, sol)
    if ask == "index":
        return q(base + " How many index (set) bits?", idx, sol)
    bits = lines * (tag + 2)
    return q(base + " Each line has a valid and a dirty bit. Tag directory size in bits?", bits,
             sol + f" Directory = lines x (tag + 2) = {lines} x {tag + 2} = {bits}.")


def pipeline():
    k = random.randint(4, 6)
    stages = [random.choice(range(100, 210, 10)) for _ in range(k)]
    latch = random.choice([0, 5, 10])
    n = random.choice([100, 500, 1000])
    tau = max(stages) + latch
    pipe = (k + n - 1) * tau
    nonpipe = n * sum(stages)
    sp = nonpipe / pipe
    return q(f"A {k}-stage pipeline has stage delays {stages} ps and latch delay {latch} ps. For {n} instructions "
             f"with no stalls, what is the speedup over the non-pipelined design (sum of stage delays per instruction)? (2 decimals)",
             round(sp, 2),
             f"cycle = max stage + latch = {tau} ps. Pipelined = (k + n - 1) x cycle = {k + n - 1} x {tau} = {pipe}. "
             f"Non-pipelined = {n} x {sum(stages)} = {nonpipe}. Speedup = {sp:.4f}.", tol=0.011)


def amat():
    h = random.choice([0.8, 0.85, 0.9, 0.95, 0.98])
    t1 = random.choice([1, 2, 5, 10])
    t2 = random.choice([50, 100, 120, 200])
    if random.random() < 0.5:
        v = t1 + (1 - h) * t2
        return q(f"Cache access {t1} ns, hit ratio {h}, memory {t2} ns. On a miss the cache is checked first, then memory "
                 f"(hierarchical). Average access time in ns? (2 decimals)", round(v, 2),
                 f"T = t1 + (1 - h) t2 = {t1} + {1 - h:.2f} x {t2} = {v:.2f}.", tol=0.011)
    v = h * t1 + (1 - h) * t2
    return q(f"Cache access {t1} ns, hit ratio {h}, memory {t2} ns, both searched simultaneously. Average access time in ns? (2 decimals)",
             round(v, 2), f"T = h t1 + (1 - h) t2 = {h} x {t1} + {1 - h:.2f} x {t2} = {v:.2f}.", tol=0.011)


# ---------------------------------------------------------------- Digital logic
def base_conv():
    n = random.randint(20, 4000)
    kind = random.choice(["hex", "oct", "bin"])
    if kind == "hex":
        return q(f"Convert hexadecimal {n:X} to decimal.", n, f"{n:X} = " + " + ".join(
            f"{int(d, 16)}x16^{i}" for i, d in enumerate(reversed(f"{n:X}"))) + f" = {n}.")
    if kind == "oct":
        return q(f"Convert octal {n:o} to decimal.", n, f"{n:o} = " + " + ".join(
            f"{d}x8^{i}" for i, d in enumerate(reversed(f"{n:o}"))) + f" = {n}.")
    n = random.randint(5, 255)
    return q(f"Convert binary {n:b} to decimal.", n, f"Sum of the powers of 2 at the 1 bits = {n}.")


def twos():
    bits = random.choice([8, 16])
    v = random.randint(-(2 ** (bits - 1)), -1)
    pattern = format(v & (2 ** bits - 1), f"0{bits}b")
    if random.random() < 0.5:
        return q(f"What is the decimal value of the {bits}-bit two's complement number {pattern}?", v,
                 f"MSB is 1, so negative: value = {int(pattern, 2)} - 2^{bits} = {v}.")
    return q(f"Write {v} as an {bits}-bit two's complement bit string.", pattern,
             f"{-v} = {format(-v, f'0{bits}b')}; invert and add 1 → {pattern}.")


def ieee754():
    mant = random.choice([1.0, 1.5, 1.25, 1.75, 1.125, 1.625, 1.375])
    e = random.randint(-6, 8)
    sign = random.choice([1, -1])
    x = sign * mant * 2 ** e
    hexs = struct.pack(">f", x).hex().upper()
    if random.random() < 0.5:
        return q(f"IEEE 754 single precision bits are {hexs} (hex). What decimal number is it? (exact)", x,
                 f"sign {0 if sign > 0 else 1}, exponent {e + 127} - 127 = {e}, mantissa 1.f = {mant}: value = {x}.")
    return q(f"Write {x} in IEEE 754 single precision as 8 hex digits.", hexs,
             f"{x} = {'-' if sign < 0 else ''}{mant} x 2^{e}; sign {0 if sign > 0 else 1}, biased exponent {e + 127}, "
             f"fraction {mant - 1}: {hexs}.")


# ---------------------------------------------------------------- OS
def _procs():
    n = random.randint(3, 5)
    arr = sorted(random.sample(range(0, 8), n))
    arr[0] = 0
    return [(f"P{i + 1}", a, random.randint(1, 9)) for i, a in enumerate(arr)]


def _fcfs(P):
    t, w = 0, {}
    for name, a, b in P:
        t = max(t, a); w[name] = t - a; t += b
    return w


def _sjf(P):
    t, w, left = 0, {}, list(P)
    while left:
        ready = [p for p in left if p[1] <= t]
        if not ready:
            t = min(p[1] for p in left); continue
        p = min(ready, key=lambda x: (x[2], x[1]))
        w[p[0]] = t - p[1]; t += p[2]; left.remove(p)
    return w


def _srtf(P):
    rem = {n: b for n, a, b in P}; arr = {n: a for n, a, b in P}; burst = dict(rem); t = 0; fin = {}
    while rem:
        ready = [n for n in rem if arr[n] <= t]
        if not ready:
            t += 1; continue
        n = min(ready, key=lambda x: (rem[x], arr[x]))
        rem[n] -= 1; t += 1
        if rem[n] == 0:
            del rem[n]; fin[n] = t
    return {n: fin[n] - arr[n] - burst[n] for n in fin}


def scheduling():
    P = _procs()
    alg, fn = random.choice([("FCFS", _fcfs), ("non-preemptive SJF", _sjf), ("SRTF (preemptive SJF)", _srtf)])
    w = fn(P)
    avg = sum(w.values()) / len(w)
    table = ", ".join(f"{n} (arrival {a}, burst {b})" for n, a, b in P)
    return q(f"Processes: {table}. Average waiting time under {alg}? (2 decimals)", round(avg, 2),
             "Waiting times: " + ", ".join(f"{n} = {w[n]}" for n, _, _ in P) + f"; average = {avg:.2f}. "
             "(Ties broken by earlier arrival.)", tol=0.011)


def _faults(ref, frames, policy):
    mem, c = [], 0
    for i, r in enumerate(ref):
        if r in mem:
            if policy == "LRU":
                mem.remove(r); mem.append(r)
            continue
        c += 1
        if len(mem) < frames:
            mem.append(r); continue
        if policy == "OPT":
            fut = ref[i + 1:]
            victim = max(mem, key=lambda x: fut.index(x) if x in fut else 10 ** 9)
            mem[mem.index(victim)] = r
        else:
            mem.pop(0); mem.append(r)
    return c


def paging_faults():
    ref = [random.randint(0, 6) for _ in range(random.randint(12, 16))]
    frames = random.choice([3, 4])
    pol = random.choice(["FIFO", "LRU", "OPT"])
    c = _faults(ref, frames, pol)
    return q(f"Reference string {' '.join(map(str, ref))}, {frames} frames initially empty. Page faults with {pol}?", c,
             f"Simulate with a column per reference (initial loads count): {pol} gives {c} faults. "
             f"(For comparison FIFO {_faults(ref, frames, 'FIFO')}, LRU {_faults(ref, frames, 'LRU')}, OPT {_faults(ref, frames, 'OPT')}.)")


def page_table():
    va = random.choice([32, 36, 40, 48])
    page_kb = random.choice([1, 2, 4, 8, 16])
    pte = random.choice([4, 8])
    off = int(math.log2(page_kb * 1024))
    pages = 2 ** (va - off)
    size = pages * pte
    unit, div = ("MB", 2 ** 20) if size < 2 ** 30 else ("GB", 2 ** 30)
    return q(f"{va}-bit virtual addresses, {page_kb} KB pages, {pte}-byte PTEs. Single-level page table size in {unit}?",
             size / div, f"offset = {off} bits, pages = 2^({va}-{off}) = 2^{va - off}; size = 2^{va - off} x {pte} B = {size / div:g} {unit}.",
             tol=1e-9)


def tlb():
    t = random.choice([5, 10, 20])
    m = random.choice([50, 100, 150, 200])
    h = random.choice([0.75, 0.8, 0.9, 0.95, 0.98])
    v = h * (t + m) + (1 - h) * (t + 2 * m)
    return q(f"TLB lookup {t} ns, memory {m} ns, TLB hit ratio {h}, single-level page table. Effective access time (ns)? (2 decimals)",
             round(v, 2), f"EAT = h(t + m) + (1 - h)(t + 2m) = {h} x {t + m} + {1 - h:.2f} x {t + 2 * m} = {v:.2f}.", tol=0.011)


def disk():
    head = random.randint(20, 180)
    reqs = random.sample(range(0, 200), 7)
    alg = random.choice(["FCFS", "SSTF"])
    h, tot, left, order = head, 0, list(reqs), []
    while left:
        x = left[0] if alg == "FCFS" else min(left, key=lambda y: abs(y - h))
        tot += abs(x - h); h = x; left.remove(x); order.append(x)
    return q(f"Disk requests (in arrival order): {reqs}; head at {head}. Total head movement with {alg}?", tot,
             f"Service order {order}; sum of distances = {tot}.")


# ---------------------------------------------------------------- CN
def subnet():
    prefix = random.choice([18, 20, 22, 24, 26, 27, 28, 29])
    ip = ipaddress.IPv4Address(random.randint(0x0A000000, 0xDFFFFFFF))
    net = ipaddress.ip_interface(f"{ip}/{prefix}").network
    ask = random.choice(["network", "broadcast", "hosts"])
    if ask == "hosts":
        h = 2 ** (32 - prefix) - 2
        return q(f"How many usable host addresses are in a /{prefix} network?", h, f"2^(32-{prefix}) - 2 = {h}.")
    sol = f"mask = {net.netmask}; network = address AND mask = {net.network_address}; broadcast = {net.broadcast_address}."
    if ask == "network":
        return q(f"Network address of {ip}/{prefix}?", str(net.network_address), sol)
    return q(f"Broadcast address of the subnet containing {ip}/{prefix}?", str(net.broadcast_address), sol)


def _crc(msg, gen):
    m = [int(c) for c in msg + "0" * (len(gen) - 1)]; g = [int(c) for c in gen]
    for i in range(len(msg)):
        if m[i]:
            for j in range(len(g)):
                m[i + j] ^= g[j]
    return "".join(map(str, m[-(len(gen) - 1):]))


def crc():
    gen = random.choice(["1011", "1101", "10011", "11001", "100101"])
    msg = "1" + "".join(random.choice("01") for _ in range(random.randint(6, 9)))
    r = _crc(msg, gen)
    return q(f"Message {msg}, generator {gen}. What CRC bits are appended ({len(gen) - 1} bits)?", r,
             f"Append {len(gen) - 1} zeros, divide mod 2 (XOR) by {gen}; the remainder is {r}. Transmitted: {msg}{r}.")


def window():
    L = random.choice([500, 1000, 1500, 2000]) * 8
    B = random.choice([1e6, 4e6, 10e6, 100e6])
    d = random.choice([0.005, 0.01, 0.02, 0.05])
    Tt = L / B; a = d / Tt
    if random.random() < 0.5:
        e = 100 / (1 + 2 * a)
        return q(f"{L // 8}-byte frames on a {B / 1e6:g} Mbps link, one-way propagation {d * 1000:g} ms, stop-and-wait. Efficiency in %? (2 decimals)",
                 round(e, 2), f"Tt = {Tt * 1000:g} ms, a = Tp/Tt = {a:g}; efficiency = 1/(1 + 2a) = {e:.2f}%.", tol=0.011)
    w = math.ceil(1 + 2 * a)
    return q(f"{L // 8}-byte frames on a {B / 1e6:g} Mbps link, one-way propagation {d * 1000:g} ms. Minimum window (frames) for full utilisation?",
             w, f"a = {a:g}; window = ceil(1 + 2a) = {w}.")


def congestion():
    th = random.choice([8, 12, 16, 20, 32])
    n = random.randint(4, 10)
    cw, seq = 1, []
    for _ in range(n):
        seq.append(cw)
        cw = min(cw * 2, th) if cw < th else cw + 1
    return q(f"TCP starts with cwnd = 1 MSS, ssthresh = {th} MSS, no losses. cwnd (in MSS) at the start of RTT number {n}?",
             seq[-1], f"Double up to ssthresh, then +1 per RTT: {seq}.")


# ---------------------------------------------------------------- maths / algorithms
def master():
    a = random.choice([1, 2, 3, 4, 7, 8, 9])
    b = random.choice([2, 3, 4])
    k = random.choice([0, 1, 2, 3])
    crit = math.log(a, b)
    if abs(crit - k) < 1e-9:
        ans = f"n^{k} log n" if k else "log n"
    elif crit > k:
        ans = f"n^{crit:.3g}"
    else:
        ans = f"n^{k}" if k else "1"
    fn = "1" if k == 0 else ("n" if k == 1 else f"n^{k}")
    return q(f"T(n) = {a}T(n/{b}) + {fn}. Enter the exponent e with T(n) = Theta(n^e (log n)^j) as 'e,j' (e to 2 decimals).",
             f"{max(crit, k):.2f},{1 if abs(crit - k) < 1e-9 else 0}",
             f"log_{b} {a} = {crit:.3f} vs f(n) = n^{k}: T = Theta({ans}).")


TOPICS = {
    "cache": ("Cache address split and tag directory", cache),
    "pipeline": ("Pipeline speedup", pipeline),
    "amat": ("Cache average access time", amat),
    "base": ("Base conversion", base_conv),
    "twos": ("Two's complement", twos),
    "ieee": ("IEEE 754 single precision", ieee754),
    "sched": ("CPU scheduling waiting time", scheduling),
    "faults": ("Page replacement faults", paging_faults),
    "pagetable": ("Page table size", page_table),
    "tlb": ("TLB effective access time", tlb),
    "disk": ("Disk scheduling head movement", disk),
    "subnet": ("IPv4 subnetting", subnet),
    "crc": ("CRC remainder", crc),
    "window": ("Stop-and-wait / sliding window", window),
    "tcp": ("TCP congestion window", congestion),
    "master": ("Master theorem", master),
}


def check(user, item):
    a = item["answer"]
    user = user.strip().replace(" ", "")
    if isinstance(a, str):
        return user.upper() == a.upper().replace(" ", "")
    try:
        v = float(user)
    except ValueError:
        return False
    return abs(v - a) <= max(item["tol"], 1e-9 * max(1, abs(a)))


def run(topic, count):
    right = 0
    for i in range(count):
        key = random.choice(list(TOPICS)) if topic == "mix" else topic
        item = TOPICS[key][1]()
        print(f"\n[{i + 1}/{count}] ({TOPICS[key][0]})\n{item['text']}")
        try:
            user = input("your answer> ")
        except EOFError:
            print(); break
        if user.strip() and check(user, item):
            right += 1
            print("✓ correct.")
        else:
            print(f"✗ answer: {item['answer']}")
        print("  " + item["solution"])
    print(f"\nScore: {right}/{count}")


def self_test():
    random.seed(1)
    for key, (_, fn) in TOPICS.items():
        for _ in range(300):
            item = fn()
            assert check(str(item["answer"]), item), (key, item)
    print(f"ok: {len(TOPICS)} generators x 300 questions, every answer checks")


def main(argv):
    if "--self-test" in argv:
        return self_test()
    if "--list" in argv or (argv and argv[0] not in TOPICS and argv[0] != "mix"):
        print("topics: mix, " + ", ".join(f"{k} ({v[0]})" for k, v in TOPICS.items()))
        return
    if argv:
        return run(argv[0], int(argv[1]) if len(argv) > 1 else 10)
    keys = ["mix"] + list(TOPICS)
    for i, k in enumerate(keys):
        print(f"{i:2}. {k:10} {TOPICS[k][0] if k in TOPICS else 'all topics, mixed'}")
    try:
        choice = input("topic number (Enter = mix)> ").strip()
        n = input("how many questions (Enter = 10)> ").strip()
    except EOFError:
        return
    run(keys[int(choice)] if choice.isdigit() and int(choice) < len(keys) else "mix", int(n) if n.isdigit() else 10)


if __name__ == "__main__":
    main(sys.argv[1:])
