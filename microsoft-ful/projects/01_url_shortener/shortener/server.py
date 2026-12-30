"""HTTP layer. API:
  POST   /api/links          {"url": "...", "alias": "optional", "ttl_seconds": optional}  -> 201 {"code", "short_url"}
  GET    /<code>             -> 302 redirect (404 unknown, 410 expired)
  GET    /api/links/<code>   -> 200 stats
  DELETE /api/links/<code>   -> 204
  GET    /healthz            -> 200
Run: python3 -m shortener.server --port 8080 --db links.db
"""
import argparse, json, re, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from .core import LRUCache, RateLimiter, Store, valid_url

ALIAS_RE = re.compile(r"^[A-Za-z0-9_-]{3,32}$")

def make_handler(store: Store, cache: LRUCache, limiter: RateLimiter, base_url: str):
    class H(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"
        def log_message(self, *a): pass
        def _json(self, code, obj=None, headers=()):
            body = b"" if obj is None else json.dumps(obj).encode()
            self.send_response(code)
            for k, v in headers: self.send_header(k, v)
            if obj is not None: self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body))); self.end_headers(); self.wfile.write(body)
        def _client(self): return self.headers.get("X-Forwarded-For", self.client_address[0]).split(",")[0].strip()

        def do_POST(self):
            if self.path != "/api/links": return self._json(404, {"error": "not found"})
            if not limiter.allow(self._client()): return self._json(429, {"error": "rate limited"}, [("Retry-After", "1")])
            try:
                n = int(self.headers.get("Content-Length", "0"))
                if n > 10_000: return self._json(413, {"error": "body too large"})
                req = json.loads(self.rfile.read(n) or b"{}")
            except (ValueError, json.JSONDecodeError):
                return self._json(400, {"error": "invalid JSON"})
            url, alias, ttl = req.get("url", ""), req.get("alias"), req.get("ttl_seconds")
            if not valid_url(url): return self._json(400, {"error": "url must be http(s) with a host"})
            if alias is not None and not ALIAS_RE.match(str(alias)): return self._json(400, {"error": "alias must be 3-32 chars [A-Za-z0-9_-]"})
            if ttl is not None and (not isinstance(ttl, (int, float)) or ttl <= 0): return self._json(400, {"error": "ttl_seconds must be > 0"})
            try: code = store.create(url, alias, ttl)
            except KeyError: return self._json(409, {"error": "alias already taken"})
            return self._json(201, {"code": code, "short_url": f"{base_url}/{code}"})

        def do_GET(self):
            if self.path == "/healthz": return self._json(200, {"ok": True, "cache_hits": cache.hits, "cache_misses": cache.misses})
            if self.path.startswith("/api/links/"):
                st = store.stats(self.path[len("/api/links/"):])
                return self._json(200, st) if st else self._json(404, {"error": "not found"})
            code = self.path.lstrip("/")
            hit = cache.get(code)
            if hit and (hit[1] is None or hit[1] > time.time()): url = hit[0]
            else:
                if hit: cache.delete(code)
                res = store.resolve(code)
                if res is None: return self._json(410 if store.stats(code) else 404, {"error": "expired" if store.stats(code) else "not found"})
                cache.put(code, res); url = res[0]
            store.click(code)   # at scale: send to a queue / batch counter instead of a write per redirect
            # 302 (not 301) so browsers don't cache permanently and we keep counting clicks
            return self._json(302, None, [("Location", url), ("Cache-Control", "no-store")])

        def do_DELETE(self):
            if not self.path.startswith("/api/links/"): return self._json(404, {"error": "not found"})
            code = self.path[len("/api/links/"):]; cache.delete(code)
            return self._json(204) if store.delete(code) else self._json(404, {"error": "not found"})
    return H

class Server(ThreadingHTTPServer):
    request_queue_size = 128   # listen() backlog. socketserver's default is 5: bursts of connections get RESET
    daemon_threads = True

def build_server(port=8080, db="links.db", host="127.0.0.1", rate=(20, 5.0), cache_size=10_000):
    store = Store(db); cache = LRUCache(cache_size); limiter = RateLimiter(*rate)
    srv = Server((host, port), None)
    srv.RequestHandlerClass = make_handler(store, cache, limiter, f"http://{host}:{srv.server_address[1]}")
    return srv

if __name__ == "__main__":
    ap = argparse.ArgumentParser(); ap.add_argument("--port", type=int, default=8080); ap.add_argument("--db", default="links.db")
    a = ap.parse_args(); s = build_server(a.port, a.db); print(f"listening on http://127.0.0.1:{s.server_address[1]}"); s.serve_forever()
