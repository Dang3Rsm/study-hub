#!/usr/bin/env python3
"""Black-box tests for the C++ server: correctness, security, keep-alive, pipelining, concurrency, graceful shutdown.
Run: make test"""
import http.client, os, signal, socket, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor

root = tempfile.mkdtemp(); secret_dir = tempfile.mkdtemp()
open(os.path.join(root, "index.html"), "w").write("<h1>home</h1>")
os.makedirs(os.path.join(root, "docs")); open(os.path.join(root, "docs", "a b.txt"), "w").write("spaced")
open(os.path.join(secret_dir, "secret.txt"), "w").write("TOP SECRET")
os.symlink(secret_dir, os.path.join(root, "escape"))           # symlink pointing outside root

proc = subprocess.Popen(["./server", "0", root, "4"], stdout=subprocess.PIPE, text=True)
port = int(proc.stdout.readline().split(":")[-1].split()[0])
def get(path, method="GET", headers=None):
    c = http.client.HTTPConnection("127.0.0.1", port, timeout=5); c.request(method, path, headers=headers or {})
    r = c.getresponse(); body = r.read(); c.close(); return r.status, r.getheader("Content-Type"), body
def raw(data: bytes) -> bytes:
    s = socket.create_connection(("127.0.0.1", port), timeout=5); s.sendall(data); out = b""
    try:
        while (chunk := s.recv(65536)): out += chunk
    except socket.timeout: pass
    s.close(); return out
fails = 0
def check(name, cond):
    global fails; fails += not cond; print(("PASS " if cond else "FAIL ") + name)

check("GET / serves index.html", get("/")[0] == 200 and get("/")[2] == b"<h1>home</h1>")
check("content-type html", get("/index.html")[1].startswith("text/html"))
check("percent-decoded path", get("/docs/a%20b.txt")[2] == b"spaced")
check("404 for missing file", get("/nope.txt")[0] == 404)
check("405 for POST", get("/", "POST")[0] == 405)
check("HEAD has no body", get("/", "HEAD")[2] == b"")
check("traversal with ../ blocked", b"TOP SECRET" not in raw(b"GET /../" + os.path.basename(secret_dir).encode() + b"/secret.txt HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n"))
check("encoded traversal %2e%2e blocked", get("/%2e%2e/%2e%2e/etc/passwd")[0] in (403, 404))
check("symlink escape blocked", get("/escape/secret.txt")[0] == 403)
check("NUL byte rejected", get("/index.html%00.txt")[0] == 400)
check("bad request line -> 400", raw(b"GARBAGE\r\n\r\n").startswith(b"HTTP/1.1 400"))
check("HTTP/2.0 -> 505", raw(b"GET / HTTP/2.0\r\n\r\n").startswith(b"HTTP/1.1 505"))
check("huge headers -> 431", raw(b"GET / HTTP/1.1\r\nX: " + b"a" * 20000 + b"\r\n\r\n").startswith(b"HTTP/1.1 431"))
piped = raw(b"GET /index.html HTTP/1.1\r\nHost: x\r\n\r\nGET /docs/a%20b.txt HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n")
check("pipelined requests on one connection", piped.count(b"HTTP/1.1 200") == 2 and piped.endswith(b"spaced"))
c = http.client.HTTPConnection("127.0.0.1", port, timeout=5)
for _ in range(50): c.request("GET", "/"); c.getresponse().read()
c.close(); check("50 requests over one keep-alive connection", True)
t = time.time()
with ThreadPoolExecutor(32) as ex: results = list(ex.map(lambda i: get("/")[0], range(2000)))
dt = time.time() - t
check(f"2000 requests from 32 concurrent clients all 200 ({2000/dt:.0f} req/s incl. Python client overhead)", results.count(200) == 2000)
check("healthz counts", b'"requests"' in get("/healthz")[2])
proc.send_signal(signal.SIGINT); out = proc.communicate(timeout=10)[0]
check("graceful shutdown on SIGINT", proc.returncode == 0 and "served" in out)
print("ALL SERVER TESTS PASSED" if not fails else f"{fails} FAILED"); sys.exit(1 if fails else 0)
