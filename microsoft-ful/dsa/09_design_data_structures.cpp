// DSA 09 — "Design a data structure" problems. Microsoft loves these: they test both DSA and clean class design.
// For each: state the API, pick structures so every op hits its complexity target, then code.
#include <cassert>
#include <cstdio>
#include <list>
#include <map>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

// LRU cache: hash map key -> list iterator; list front = most recent. get/put O(1)
class LRUCache {
    size_t cap; list<pair<int, int>> items; unordered_map<int, list<pair<int, int>>::iterator> pos;
public:
    explicit LRUCache(size_t c) : cap(c) {}
    int get(int k) { auto it = pos.find(k); if (it == pos.end()) return -1; items.splice(items.begin(), items, it->second); return it->second->second; }
    void put(int k, int v) {
        if (auto it = pos.find(k); it != pos.end()) { it->second->second = v; items.splice(items.begin(), items, it->second); return; }
        if (items.size() == cap) { pos.erase(items.back().first); items.pop_back(); }
        items.emplace_front(k, v); pos[k] = items.begin();
    }
};
// LFU cache: freq -> list of keys (LRU within freq), track min_freq. All ops O(1)
class LFUCache {
    struct E { int v, f; list<int>::iterator it; };
    size_t cap; int min_f = 0; unordered_map<int, E> m; unordered_map<int, list<int>> by_f;
    void touch(int k) { E& e = m[k]; by_f[e.f].erase(e.it); if (by_f[e.f].empty()) { by_f.erase(e.f); if (min_f == e.f) ++min_f; } ++e.f; by_f[e.f].push_front(k); e.it = by_f[e.f].begin(); }
public:
    explicit LFUCache(size_t c) : cap(c) {}
    int get(int k) { if (!m.count(k)) return -1; touch(k); return m[k].v; }
    void put(int k, int v) {
        if (!cap) return;
        if (m.count(k)) { m[k].v = v; touch(k); return; }
        if (m.size() == cap) { int victim = by_f[min_f].back(); by_f[min_f].pop_back(); if (by_f[min_f].empty()) by_f.erase(min_f); m.erase(victim); }
        min_f = 1; by_f[1].push_front(k); m[k] = {v, 1, by_f[1].begin()};
    }
};
// Insert / delete / getRandom in O(1): vector + index map, delete by swapping with last
class RandomizedSet {
    vector<int> a; unordered_map<int, int> idx; mt19937 g{42};
public:
    bool insert(int x) { if (idx.count(x)) return false; idx[x] = a.size(); a.push_back(x); return true; }
    bool remove(int x) { auto it = idx.find(x); if (it == idx.end()) return false; int i = it->second; a[i] = a.back(); idx[a[i]] = i; a.pop_back(); idx.erase(x); return true; }
    int get_random() { return a[g() % a.size()]; }
};
// Time-based key-value store: get(key, t) returns value with largest timestamp <= t
class TimeMap {
    unordered_map<string, map<int, string>> m;
public:
    void set(const string& k, const string& v, int t) { m[k][t] = v; }
    string get(const string& k, int t) { auto f = m.find(k); if (f == m.end()) return ""; auto it = f->second.upper_bound(t); return it == f->second.begin() ? "" : prev(it)->second; }
};
// Hit counter: hits in last 300 seconds, O(1) amortised with a queue
class HitCounter {
    queue<int> q;
public:
    void hit(int t) { q.push(t); }
    int get_hits(int t) { while (!q.empty() && q.front() <= t - 300) q.pop(); return q.size(); }
};
// Token-bucket rate limiter (also a system design staple)
class TokenBucket {
    double capacity, tokens, rate; double last;
public:
    TokenBucket(double cap, double per_sec) : capacity(cap), tokens(cap), rate(per_sec), last(0) {}
    bool allow(double now) { tokens = min(capacity, tokens + (now - last) * rate); last = now; if (tokens >= 1) { tokens -= 1; return true; } return false; }
};
// Simplified Twitter: post, follow, unfollow, news feed of 10 most recent (k-way merge with heap)
class Twitter {
    int clock = 0; unordered_map<int, vector<pair<int, int>>> tweets; unordered_map<int, set<int>> follows;
public:
    void post(int user, int id) { tweets[user].push_back({clock++, id}); }
    void follow(int a, int b) { if (a != b) follows[a].insert(b); }
    void unfollow(int a, int b) { follows[a].erase(b); }
    vector<int> feed(int user) {
        priority_queue<tuple<int, int, int, int>> pq;   // (time, tweet id, author, index)
        auto add = [&](int u) { auto& v = tweets[u]; if (!v.empty()) pq.push({v.back().first, v.back().second, u, (int)v.size() - 1}); };
        add(user); for (int f : follows[user]) add(f);
        vector<int> out;
        while (!pq.empty() && out.size() < 10) { auto [t, id, u, i] = pq.top(); pq.pop(); out.push_back(id); if (i > 0) pq.push({tweets[u][i - 1].first, tweets[u][i - 1].second, u, i - 1}); }
        return out;
    }
};
// Flatten nested list iterator ([1,[4,[6]]] -> 1,4,6), lazy with a stack of (list, index)
struct Nested { bool is_int; int v; vector<Nested> list; };
class NestedIterator {
    vector<pair<const vector<Nested>*, size_t>> st;
    void settle() { while (!st.empty()) { auto& [l, i] = st.back(); if (i == l->size()) { st.pop_back(); continue; } if ((*l)[i].is_int) return; const auto* inner = &(*l)[i].list; ++i; st.push_back({inner, 0}); } }
public:
    explicit NestedIterator(const vector<Nested>& l) { st.push_back({&l, 0}); settle(); }
    bool has_next() { settle(); return !st.empty(); }
    int next() { settle(); auto& [l, i] = st.back(); return (*l)[i++].v; }
};
// Snapshot array: set(i,v), snap() -> id, get(i, snap_id). Per-index history + binary search
class SnapshotArray {
    vector<map<int, int>> h; int snap_id = 0;
public:
    explicit SnapshotArray(int n) : h(n) { for (auto& m : h) m[0] = 0; }
    void set(int i, int v) { h[i][snap_id] = v; }
    int snap() { return snap_id++; }
    int get(int i, int s) { return prev(h[i].upper_bound(s))->second; }
};
// Circular buffer (fixed-capacity queue), useful in logging/streaming
template <class T> class RingBuffer {
    vector<T> b; size_t head = 0, n = 0;
public:
    explicit RingBuffer(size_t c) : b(c) {}
    bool push(const T& x) { if (n == b.size()) return false; b[(head + n++) % b.size()] = x; return true; }
    bool pop(T& out) { if (!n) return false; out = b[head]; head = (head + 1) % b.size(); --n; return true; }
    size_t size() const { return n; }
};

int main() {
    LRUCache lru(2); lru.put(1, 1); lru.put(2, 2); assert(lru.get(1) == 1); lru.put(3, 3); assert(lru.get(2) == -1); lru.put(4, 4); assert(lru.get(1) == -1 && lru.get(3) == 3 && lru.get(4) == 4);
    LFUCache lfu(2); lfu.put(1, 1); lfu.put(2, 2); assert(lfu.get(1) == 1); lfu.put(3, 3); assert(lfu.get(2) == -1 && lfu.get(3) == 3); lfu.put(4, 4); assert(lfu.get(1) == -1 && lfu.get(3) == 3 && lfu.get(4) == 4);
    RandomizedSet rs; assert(rs.insert(1) && !rs.insert(1) && rs.insert(2) && rs.remove(1) && rs.get_random() == 2);
    TimeMap tm; tm.set("foo", "bar", 1); assert(tm.get("foo", 1) == "bar" && tm.get("foo", 3) == "bar" && tm.get("foo", 0).empty()); tm.set("foo", "bar2", 4); assert(tm.get("foo", 5) == "bar2");
    HitCounter hc; hc.hit(1); hc.hit(2); hc.hit(300); assert(hc.get_hits(300) == 3 && hc.get_hits(301) == 2);
    TokenBucket tb(2, 1); assert(tb.allow(0) && tb.allow(0) && !tb.allow(0.5) && tb.allow(1.0));
    Twitter tw; tw.post(1, 5); tw.follow(1, 2); tw.post(2, 6); assert((tw.feed(1) == vector<int>{6, 5})); tw.unfollow(1, 2); assert((tw.feed(1) == vector<int>{5}));
    vector<Nested> nl{{true, 1, {}}, {false, 0, {{true, 4, {}}, {false, 0, {{true, 6, {}}}}}}, {false, 0, {}}};
    NestedIterator ni(nl); vector<int> fl; while (ni.has_next()) fl.push_back(ni.next()); assert((fl == vector<int>{1, 4, 6}));
    SnapshotArray sa(3); sa.set(0, 5); int s0 = sa.snap(); sa.set(0, 6); assert(sa.get(0, s0) == 5 && sa.get(0, 1) == 6 && sa.get(1, s0) == 0);
    RingBuffer<int> rb(2); int x; assert(rb.push(1) && rb.push(2) && !rb.push(3) && rb.pop(x) && x == 1 && rb.push(3) && rb.pop(x) && x == 2 && rb.pop(x) && x == 3 && !rb.pop(x));
    puts("09 design data structures: all tests passed");
}
