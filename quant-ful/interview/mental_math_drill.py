#!/usr/bin/env python3
"""Mental maths drill in the style of market-making firm tests (Optiver/IMC/Flow-style
80-in-8 tests and zetamac). Pure stdlib.

Usage:
    python3 mental_math_drill.py            # 8 minutes, mixed
    python3 mental_math_drill.py --minutes 2 --mode fractions

Modes: mixed (default), arithmetic, fractions, percent, estimation
Tracks your history in ~/.mental_math_history.csv so you can see progress.
"""
import argparse
import csv
import os
import random
import time
from fractions import Fraction

HIST = os.path.expanduser("~/.mental_math_history.csv")


def q_arith(r):
    op = r.choice("+-*/")
    if op == "+":
        a, b = r.randint(10, 999), r.randint(10, 999)
        return f"{a} + {b}", a + b
    if op == "-":
        a, b = r.randint(100, 999), r.randint(10, 999)
        return f"{a} - {b}", a - b
    if op == "*":
        a, b = r.randint(2, 99), r.randint(2, 30)
        return f"{a} * {b}", a * b
    b, c = r.randint(2, 30), r.randint(2, 99)
    return f"{b * c} / {b}", c


def q_fraction(r):
    d = r.choice([3, 4, 5, 6, 7, 8, 9, 11, 12, 16, 20, 25])
    n = r.randint(1, d - 1)
    return f"{n}/{d} as decimal (3 dp)", round(n / d, 3)


def q_percent(r):
    p = r.choice([5, 10, 12.5, 15, 20, 25, 33, 40, 60, 75, 120])
    x = r.choice([40, 80, 120, 250, 360, 480, 640, 900, 1200])
    return f"{p}% of {x}", round(p * x / 100, 2)


def q_estimate(r):
    a, b = r.uniform(10, 99), r.uniform(10, 99)
    return f"{a:.1f} * {b:.1f} (within 2%)", a * b


GEN = {"arithmetic": [q_arith], "fractions": [q_fraction], "percent": [q_percent],
       "estimation": [q_estimate], "mixed": [q_arith, q_arith, q_fraction, q_percent, q_estimate]}


def correct(ans, truth, q):
    try:
        v = float(Fraction(ans.strip())) if "/" in ans else float(ans)
    except ValueError:
        return False
    if "within 2%" in q:
        return abs(v - truth) <= 0.02 * abs(truth)
    return abs(v - truth) < 1e-3 + 1e-9 * abs(truth)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--minutes", type=float, default=8)
    ap.add_argument("--mode", default="mixed", choices=GEN)
    ap.add_argument("--seed", type=int, default=None)
    a = ap.parse_args()
    r = random.Random(a.seed)
    end = time.time() + a.minutes * 60
    right = wrong = 0
    print(f"{a.minutes} minutes, mode={a.mode}. Type answers; 's' skips. Go!\n")
    while time.time() < end:
        q, truth = r.choice(GEN[a.mode])(r)
        try:
            ans = input(f"[{int(end - time.time()):3d}s] {q} = ")
        except (EOFError, KeyboardInterrupt):   # Ctrl-D / Ctrl-C ends the session early
            print()
            break
        if time.time() > end:
            break
        if ans.strip().lower() == "s":
            wrong += 1
            print(f"   skipped, answer {truth:g}")
            continue
        if correct(ans, truth, q):
            right += 1
        else:
            wrong += 1
            print(f"   ✗ answer {truth:g}")
    score = right - wrong  # typical tests penalise wrong answers
    print(f"\nright={right} wrong={wrong} score={score} ({right / a.minutes:.1f} correct/min)")
    new = not os.path.exists(HIST)
    with open(HIST, "a", newline="") as f:
        w = csv.writer(f)
        if new:
            w.writerow(["date", "mode", "minutes", "right", "wrong"])
        w.writerow([time.strftime("%Y-%m-%d %H:%M"), a.mode, a.minutes, right, wrong])
    print(f"history saved to {HIST}. Target: 80 correct in 8 minutes with <5% errors.")


if __name__ == "__main__":
    main()
