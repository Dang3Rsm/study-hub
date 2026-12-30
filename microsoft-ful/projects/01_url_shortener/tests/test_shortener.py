"""Run: python3 -m unittest discover -s tests -v   (from the project directory)"""
import http.client, json, os, sys, tempfile, threading, time, unittest
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from shortener.core import base62_encode, base62_decode, scramble, SPACE, valid_url, LRUCache, RateLimiter
from shortener.server import build_server

class CoreTests(unittest.TestCase):
    def test_base62_roundtrip(self):
        for n in [0, 1, 61, 62, 3843, 10**12, SPACE - 1]: self.assertEqual(base62_decode(base62_encode(n)), n)
    def test_scramble_is_injective_on_sample(self):
        sample = range(1, 200_000); self.assertEqual(len({scramble(n) for n in sample}), len(sample))
        self.assertTrue(all(len(base62_encode(scramble(n))) <= 7 for n in range(1, 1000)))
    def test_valid_url(self):
        self.assertTrue(valid_url("https://example.com/a?b=c")); self.assertFalse(valid_url("javascript:alert(1)")); self.assertFalse(valid_url("http://"))
    def test_lru(self):
        c = LRUCache(2); c.put("a", 1); c.put("b", 2); c.get("a"); c.put("c", 3); self.assertIsNone(c.get("b")); self.assertEqual(c.get("a"), 1)
    def test_rate_limiter_with_fake_clock(self):
        t = [0.0]; rl = RateLimiter(3, 1.0, clock=lambda: t[0])
        self.assertEqual([rl.allow("ip") for _ in range(4)], [True, True, True, False])
        t[0] = 1.0; self.assertTrue(rl.allow("ip")); self.assertFalse(rl.allow("ip")); self.assertTrue(rl.allow("other"))

class ApiTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(); self.srv = build_server(0, os.path.join(self.tmp, "t.db"), rate=(1000, 1000))
        self.port = self.srv.server_address[1]; threading.Thread(target=self.srv.serve_forever, daemon=True).start()
    def tearDown(self): self.srv.shutdown(); self.srv.server_close()
    def req(self, method, path, body=None, headers=None):
        c = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        c.request(method, path, body=None if body is None else json.dumps(body), headers=headers or {})
        r = c.getresponse(); data = r.read(); c.close()
        return r.status, dict(r.getheaders()), (json.loads(data) if data else None)
    def test_create_redirect_stats_delete(self):
        s, _, b = self.req("POST", "/api/links", {"url": "https://learn.microsoft.com"}); self.assertEqual(s, 201)
        code = b["code"]
        for _ in range(3):
            s, h, _ = self.req("GET", f"/{code}"); self.assertEqual(s, 302); self.assertEqual(h["Location"], "https://learn.microsoft.com")
        self.assertEqual(self.req("GET", f"/api/links/{code}")[2]["clicks"], 3)
        self.assertEqual(self.req("DELETE", f"/api/links/{code}")[0], 204); self.assertEqual(self.req("GET", f"/{code}")[0], 404)
    def test_alias_conflict_and_validation(self):
        self.assertEqual(self.req("POST", "/api/links", {"url": "https://a.com", "alias": "my-link"})[0], 201)
        self.assertEqual(self.req("POST", "/api/links", {"url": "https://b.com", "alias": "my-link"})[0], 409)
        self.assertEqual(self.req("POST", "/api/links", {"url": "ftp://x"})[0], 400)
        self.assertEqual(self.req("POST", "/api/links", {"url": "https://a.com", "alias": "a/b"})[0], 400)
        self.assertEqual(self.req("GET", "/nope")[0], 404)
    def test_expiry(self):
        code = self.req("POST", "/api/links", {"url": "https://a.com", "ttl_seconds": 0.3})[2]["code"]
        self.assertEqual(self.req("GET", f"/{code}")[0], 302); time.sleep(0.4); self.assertEqual(self.req("GET", f"/{code}")[0], 410)
    def test_concurrent_creates_unique(self):
        with ThreadPoolExecutor(16) as ex: codes = list(ex.map(lambda i: self.req("POST", "/api/links", {"url": f"https://x.com/{i}"})[2]["code"], range(200)))
        self.assertEqual(len(set(codes)), 200)
    def test_rate_limit(self):
        self.srv.shutdown(); self.srv.server_close()
        self.srv = build_server(0, os.path.join(self.tmp, "r.db"), rate=(5, 0.001)); self.port = self.srv.server_address[1]
        threading.Thread(target=self.srv.serve_forever, daemon=True).start()
        statuses = [self.req("POST", "/api/links", {"url": "https://a.com"})[0] for _ in range(8)]
        self.assertEqual(statuses.count(201), 5); self.assertEqual(statuses.count(429), 3)

if __name__ == "__main__": unittest.main()
