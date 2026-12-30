#!/usr/bin/env python3
"""Mock online assessment: picks random problems from dsa/README.md's curated list and runs a countdown.

  python3 interview/mock_oa.py                 # 2 problems, 75 minutes
  python3 interview/mock_oa.py -n 3 -m 90 --topic graphs
  python3 interview/mock_oa.py --log           # show your history

Solve on LeetCode (search the number) in a plain editor. When done, record what happened: it goes into
~/.mock_oa_history.csv so you can see your progress and re-attempt failures.
"""
import argparse, csv, datetime, os, random, re, sys, time
from pathlib import Path

README = Path(__file__).resolve().parent.parent / "dsa" / "README.md"
HIST = Path.home() / ".mock_oa_history.csv"

def load_problems():
    probs = []
    for line in README.read_text().splitlines():
        m = re.match(r"\*\*(.+?) \(\d+\):\*\*\s*(.*)", line)
        if not m: continue
        topic = m.group(1).strip().lower()
        for item in m.group(2).split(", "):
            mm = re.match(r"([\d/]+)\s+(.*)", item.strip().rstrip("."))
            if mm: probs.append((topic, mm.group(1), mm.group(2)))
    return probs

def ask(prompt, default=""):
    try: return input(prompt).strip() or default
    except EOFError: return default

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-n", type=int, default=2); ap.add_argument("-m", "--minutes", type=int, default=75)
    ap.add_argument("--topic", default=""); ap.add_argument("--log", action="store_true"); ap.add_argument("--seed", type=int)
    a = ap.parse_args()
    if a.log:
        if not HIST.exists(): print("no history yet"); return
        rows = list(csv.reader(HIST.open())); solved = sum(r[4] == "y" for r in rows)
        for r in rows[-20:]: print(" | ".join(r))
        print(f"\n{solved}/{len(rows)} solved in time"); return
    probs = [p for p in load_problems() if a.topic.lower() in p[0]]
    if not probs: sys.exit(f"no problems match topic '{a.topic}'. Topics: " + ", ".join(sorted({p[0] for p in load_problems()})))
    rng = random.Random(a.seed); picked = rng.sample(probs, min(a.n, len(probs)))
    print(f"MOCK OA: {len(picked)} problems, {a.minutes} minutes. Use a plain editor; write your own tests.\n")
    for i, (topic, num, name) in enumerate(picked, 1): print(f"  {i}. LeetCode {num}: {name}   [{topic}]")
    if ask("\nPress Enter to start the timer (q to quit) ") == "q": return
    end = time.time() + a.minutes * 60
    print("Timer running. Press Enter when you finish (Ctrl-C also stops).")
    try:
        import select
        while time.time() < end:
            left = int(end - time.time()); print(f"\r  {left // 60:02d}:{left % 60:02d} left ", end="", flush=True)
            if select.select([sys.stdin], [], [], 1.0)[0]: sys.stdin.readline(); break
        else:
            print("\nTIME UP")
    except (KeyboardInterrupt, ImportError, ValueError):
        pass
    used = a.minutes * 60 - max(0, int(end - time.time()))
    print(f"\nTime used: {used // 60} min {used % 60} s")
    with HIST.open("a", newline="") as f:
        w = csv.writer(f)
        for topic, num, name in picked:
            ok = ask(f"Solved LC {num} ({name}) fully, with tests passing? [y/n] ", "n").lower()[:1]
            note = ask("  one-line lesson / what you missed: ")
            w.writerow([datetime.date.today().isoformat(), num, name, topic, ok, used // 60, note])
    print(f"Logged to {HIST}. Re-attempt every 'n' within 3 days.")

if __name__ == "__main__":
    main()
