#!/usr/bin/env python3
"""DBMS internals you can SEE with sqlite3 (stdlib only):
 1. Index vs full table scan: EXPLAIN QUERY PLAN + timing on 1M rows
 2. Composite index and the leftmost-prefix rule; covering index
 3. Transactions: atomicity via ROLLBACK, constraint failure mid-transaction
 4. Isolation: a reader does not see uncommitted writes; WAL mode lets readers run during a write
 5. Lost update anomaly and the fix (atomic UPDATE ... SET x = x - ?, or optimistic version column)
Run: python3 internals_demo.py
"""
import os, sqlite3, tempfile, time

def plan(db, sql):
    return " | ".join(r[3] for r in db.execute("EXPLAIN QUERY PLAN " + sql))

def timed(db, sql, reps=200):
    t = time.perf_counter()
    for _ in range(reps): db.execute(sql).fetchall()
    return (time.perf_counter() - t) / reps * 1e3

db = sqlite3.connect(":memory:")
db.execute("CREATE TABLE users(id INTEGER PRIMARY KEY, email TEXT, city TEXT, age INTEGER)")
db.executemany("INSERT INTO users(email, city, age) VALUES (?,?,?)",
               ((f"user{i}@mail.com", f"city{i % 500}", 18 + i % 60) for i in range(1_000_000)))
q = "SELECT id FROM users WHERE email = 'user765432@mail.com'"
print("1) Point lookup on 1M rows")
print("   plan without index:", plan(db, q)); t1 = timed(db, q, 20)
db.execute("CREATE INDEX idx_email ON users(email)")
print("   plan with index   :", plan(db, q)); t2 = timed(db, q, 2000)
print(f"   time: {t1:.2f} ms -> {t2 * 1000:.1f} µs  (~{t1 / t2:.0f}x faster; B-tree O(log n) vs O(n) scan)")

print("\n2) Composite index (city, age): leftmost-prefix rule")
db.execute("CREATE INDEX idx_city_age ON users(city, age)")
for sql in ["SELECT id FROM users WHERE city='city7' AND age=30",
            "SELECT id FROM users WHERE city='city7'",
            "SELECT id FROM users WHERE age=30"]:
    print(f"   WHERE {sql.split('WHERE ')[1]:<24} -> {plan(db, sql)}")
print("   age alone -> SCAN = reads the whole index (no seek). Like a phone book sorted by surname: useless for first names.")
print("   covering:", plan(db, "SELECT age FROM users WHERE city='city7'"), "(no table lookup needed)")

print("\n3) Atomicity")
db.execute("CREATE TABLE acct(id INTEGER PRIMARY KEY, bal INTEGER CHECK (bal >= 0))")
db.executemany("INSERT INTO acct VALUES (?,?)", [(1, 100), (2, 50)]); db.commit()
try:
    with db:   # context manager: COMMIT on success, ROLLBACK on exception
        db.execute("UPDATE acct SET bal = bal + 80 WHERE id = 2")   # credit first...
        db.execute("UPDATE acct SET bal = bal - 80 WHERE id = 1")   # ...debit ok (100 -> 20)
        db.execute("UPDATE acct SET bal = bal - 80 WHERE id = 1")   # violates CHECK -> exception
except sqlite3.IntegrityError as e:
    print("   transfer failed:", e)
print("   balances after rollback:", db.execute("SELECT id, bal FROM acct").fetchall(), "(unchanged: all or nothing)")

print("\n4) Isolation between two connections (file DB, WAL mode)")
path = os.path.join(tempfile.mkdtemp(), "iso.db")
w = sqlite3.connect(path, isolation_level=None); w.execute("PRAGMA journal_mode=WAL")
w.execute("CREATE TABLE t(x INTEGER)"); w.execute("INSERT INTO t VALUES (1)")
r = sqlite3.connect(path, isolation_level=None)
w.execute("BEGIN"); w.execute("UPDATE t SET x = 2")
print("   reader during uncommitted write sees:", r.execute("SELECT x FROM t").fetchone()[0], "(no dirty read; WAL lets it read the last committed snapshot)")
w.execute("COMMIT")
print("   reader after commit sees:", r.execute("SELECT x FROM t").fetchone()[0])

print("\n5) Lost update: two clients read-modify-write the same stock")
w.execute("CREATE TABLE stock(id INTEGER PRIMARY KEY, qty INTEGER, version INTEGER)"); w.execute("INSERT INTO stock VALUES (1, 10, 0)")
a = r.execute("SELECT qty FROM stock").fetchone()[0]; b = w.execute("SELECT qty FROM stock").fetchone()[0]
r.execute("UPDATE stock SET qty = ?", (a - 1,)); w.execute("UPDATE stock SET qty = ?", (b - 1,))
print("   naive: two sales, qty =", w.execute("SELECT qty FROM stock").fetchone()[0], "(should be 8: one update lost)")
w.execute("UPDATE stock SET qty = 10, version = 0")
for conn in (r, w):   # optimistic concurrency: update only if version unchanged, else retry
    while True:
        qty, ver = conn.execute("SELECT qty, version FROM stock").fetchone()
        if conn.execute("UPDATE stock SET qty=?, version=? WHERE id=1 AND version=?", (qty - 1, ver + 1, ver)).rowcount == 1: break
print("   optimistic locking (version column): qty =", w.execute("SELECT qty FROM stock").fetchone()[0])
print("   or simply: UPDATE stock SET qty = qty - 1 WHERE id = 1 AND qty > 0  (atomic in one statement)")
