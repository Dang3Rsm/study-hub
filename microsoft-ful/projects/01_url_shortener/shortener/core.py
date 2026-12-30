"""Core logic, independent of HTTP: encoding, storage, cache, rate limiting. Easy to unit test."""
import sqlite3, threading, time
from collections import OrderedDict
from urllib.parse import urlsplit

ALPHABET = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"

def base62_encode(n: int) -> str:
    if n < 0: raise ValueError("negative")
    s = []
    while True:
        n, r = divmod(n, 62); s.append(ALPHABET[r])
        if n == 0: return "".join(reversed(s))

def base62_decode(s: str) -> int:
    n = 0
    for ch in s: n = n * 62 + ALPHABET.index(ch)
    return n

# Counter-based IDs are dense and predictable: anyone can enumerate links. Scramble with a bijection (multiplicative inverse mod 62^7)
# so codes look random but stay collision-free. (Use a real block cipher / Feistel network if unpredictability matters.)
SPACE = 62 ** 7
MULT = 1_580_030_173          # coprime with 62^7 (odd, not divisible by 31)
def scramble(n: int) -> int: return (n * MULT + 12_345) % SPACE

def valid_url(url: str) -> bool:
    try: p = urlsplit(url)
    except ValueError: return False
    return p.scheme in ("http", "https") and bool(p.netloc) and len(url) <= 2048

class LRUCache:
    def __init__(self, capacity: int):
        self.cap, self.d, self.lock = capacity, OrderedDict(), threading.Lock()
        self.hits = self.misses = 0
    def get(self, k):
        with self.lock:
            if k in self.d: self.d.move_to_end(k); self.hits += 1; return self.d[k]
            self.misses += 1; return None
    def put(self, k, v):
        with self.lock:
            self.d[k] = v; self.d.move_to_end(k)
            if len(self.d) > self.cap: self.d.popitem(last=False)
    def delete(self, k):
        with self.lock: self.d.pop(k, None)

class RateLimiter:
    """Token bucket per client key. Thread-safe. In production this state lives in Redis so all app servers share it."""
    def __init__(self, capacity: float, per_second: float, clock=time.monotonic):
        self.cap, self.rate, self.clock, self.b, self.lock = capacity, per_second, clock, {}, threading.Lock()
    def allow(self, key: str) -> bool:
        now = self.clock()
        with self.lock:
            tokens, last = self.b.get(key, (self.cap, now))
            tokens = min(self.cap, tokens + (now - last) * self.rate)
            ok = tokens >= 1
            self.b[key] = (tokens - 1 if ok else tokens, now)
            return ok

class Store:
    """SQLite persistence. ThreadingHTTPServer spawns a thread per request, so a connection per thread would mean a new
    connection per request. SQLite allows one writer at a time anyway, so we share ONE connection behind a lock.
    In production: Postgres/Cosmos DB/DynamoDB with a connection pool (see DESIGN.md)."""
    def __init__(self, path: str):
        self.db = sqlite3.connect(path, timeout=5, isolation_level=None, check_same_thread=False)
        self.lock = threading.Lock()
        self.db.executescript("""
            PRAGMA journal_mode=WAL;
            -- FULL fsyncs the WAL on every commit (~50 ms on a slow disk -> 20 writes/s!). NORMAL fsyncs at checkpoints:
            -- still corruption-safe in WAL mode; a power cut may lose only the last few commits. Measured: 47 ms -> 0.03 ms.
            PRAGMA synchronous=NORMAL;
            CREATE TABLE IF NOT EXISTS links(
                id INTEGER PRIMARY KEY AUTOINCREMENT, code TEXT UNIQUE, url TEXT NOT NULL,
                created REAL NOT NULL, expires REAL, clicks INTEGER NOT NULL DEFAULT 0);""")
    def create(self, url, custom=None, ttl=None):
        now = time.time(); exp = now + ttl if ttl else None
        with self.lock:
            if custom:
                try:
                    self.db.execute("INSERT INTO links(code, url, created, expires) VALUES (?,?,?,?)", (custom, url, now, exp)); return custom
                except sqlite3.IntegrityError:
                    raise KeyError("alias taken")
            self.db.execute("BEGIN")   # reserve an id and derive the code from it, atomically
            try:
                rowid = self.db.execute("INSERT INTO links(url, created, expires) VALUES (?,?,?)", (url, now, exp)).lastrowid
                code = base62_encode(scramble(rowid))
                self.db.execute("UPDATE links SET code=? WHERE id=?", (code, rowid)); self.db.execute("COMMIT"); return code
            except Exception:
                self.db.execute("ROLLBACK"); raise
    def resolve(self, code):
        with self.lock: row = self.db.execute("SELECT url, expires FROM links WHERE code=?", (code,)).fetchone()
        if not row: return None
        url, exp = row
        return None if exp is not None and exp < time.time() else (url, exp)
    def click(self, code):
        with self.lock: self.db.execute("UPDATE links SET clicks = clicks + 1 WHERE code=?", (code,))
    def stats(self, code):
        with self.lock: row = self.db.execute("SELECT url, created, expires, clicks FROM links WHERE code=?", (code,)).fetchone()
        return None if not row else dict(zip(("url", "created", "expires", "clicks"), row))
    def delete(self, code):
        with self.lock: return self.db.execute("DELETE FROM links WHERE code=?", (code,)).rowcount == 1
    def close(self):
        with self.lock: self.db.close()
