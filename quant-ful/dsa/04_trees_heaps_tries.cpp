// DSA 04 — Binary trees, BST, traversals, LCA, heaps (top-k, k-way merge), trie,
// segment tree & Fenwick tree (range queries on time series)
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <functional>
#include <memory>
#include <queue>
#include <string>
#include <vector>
using namespace std;

struct TN { int v; TN* l = nullptr; TN* r = nullptr; };
int height(TN* t) { return t ? 1 + max(height(t->l), height(t->r)) : 0; }
bool is_bst(TN* t, long lo = LONG_MIN, long hi = LONG_MAX) { return !t || (t->v > lo && t->v < hi && is_bst(t->l, lo, t->v) && is_bst(t->r, t->v, hi)); }
vector<vector<int>> level_order(TN* t) { vector<vector<int>> r; if (!t) return r; queue<TN*> q; q.push(t);
    while (!q.empty()) { r.emplace_back(); for (int n = q.size(); n--;) { auto x = q.front(); q.pop(); r.back().push_back(x->v); if (x->l) q.push(x->l); if (x->r) q.push(x->r); } } return r; }
void inorder_iter(TN* t, vector<int>& out) { vector<TN*> st; while (t || !st.empty()) { while (t) { st.push_back(t); t = t->l; } t = st.back(); st.pop_back(); out.push_back(t->v); t = t->r; } }
TN* lca(TN* t, TN* p, TN* q) { if (!t || t == p || t == q) return t; auto L = lca(t->l, p, q), R = lca(t->r, p, q); return L && R ? t : (L ? L : R); }

// Top-K most frequent / largest with a min-heap of size k: O(n log k)
vector<int> top_k(const vector<int>& a, int k) { priority_queue<int, vector<int>, greater<>> h; for (int x : a) { h.push(x); if ((int)h.size() > k) h.pop(); }
    vector<int> r; while (!h.empty()) { r.push_back(h.top()); h.pop(); } return r; }
// K-way merge of sorted streams (merging per-venue feeds by timestamp!)
vector<int> kmerge(const vector<vector<int>>& s) { using T = tuple<int, int, int>; priority_queue<T, vector<T>, greater<>> h; vector<int> r;
    for (int i = 0; i < (int)s.size(); ++i) if (!s[i].empty()) h.push({s[i][0], i, 0});
    while (!h.empty()) { auto [v, i, j] = h.top(); h.pop(); r.push_back(v); if (j + 1 < (int)s[i].size()) h.push({s[i][j + 1], i, j + 1}); } return r; }

struct Trie { struct N { unique_ptr<N> c[26]; bool end = false; }; N root;
    void insert(const string& w) { N* n = &root; for (char ch : w) { auto& x = n->c[ch - 'a']; if (!x) x = make_unique<N>(); n = x.get(); } n->end = true; }
    bool starts_with(const string& p) { N* n = &root; for (char ch : p) { n = n->c[ch - 'a'].get(); if (!n) return false; } return true; } };

// Fenwick (BIT): point update, prefix sum O(log n) — e.g. volume at price levels
struct Fenwick { vector<long> t; explicit Fenwick(int n) : t(n + 1) {}
    void add(int i, long v) { for (++i; i < (int)t.size(); i += i & -i) t[i] += v; }
    long sum(int i) { long s = 0; for (++i; i > 0; i -= i & -i) s += t[i]; return s; }   // [0..i]
    long range(int l, int r) { return sum(r) - (l ? sum(l - 1) : 0); } };
// Segment tree: range max query with point update
struct SegTree { int n; vector<int> t; explicit SegTree(const vector<int>& a) : n(a.size()), t(2 * n) { for (int i = 0; i < n; ++i) t[n + i] = a[i]; for (int i = n - 1; i > 0; --i) t[i] = max(t[2 * i], t[2 * i + 1]); }
    void set(int i, int v) { for (t[i += n] = v; i > 1; i >>= 1) t[i >> 1] = max(t[i], t[i ^ 1]); }
    int query(int l, int r) { int res = INT_MIN; for (l += n, r += n + 1; l < r; l >>= 1, r >>= 1) { if (l & 1) res = max(res, t[l++]); if (r & 1) res = max(res, t[--r]); } return res; } };

int main() {
    TN a{1}, c{3}, b{2, &a, &c}, e{6}, d{4, &b, &e};   // BST: 4(2(1,3),6)
    assert(height(&d) == 3 && is_bst(&d));
    assert((level_order(&d) == vector<vector<int>>{{4}, {2, 6}, {1, 3}}));
    vector<int> in; inorder_iter(&d, in); assert((in == vector<int>{1, 2, 3, 4, 6}));
    assert(lca(&d, &a, &c) == &b && lca(&d, &a, &e) == &d);
    auto tk = top_k({5, 1, 9, 3, 7, 2}, 3); sort(tk.begin(), tk.end()); assert((tk == vector<int>{5, 7, 9}));
    assert((kmerge({{1, 4, 7}, {2, 5}, {3, 6, 8}}) == vector<int>{1, 2, 3, 4, 5, 6, 7, 8}));
    Trie tr; tr.insert("aapl"); tr.insert("amzn"); assert(tr.starts_with("aa") && !tr.starts_with("ms"));
    Fenwick f(10); f.add(2, 5); f.add(5, 3); f.add(9, 1); assert(f.range(0, 5) == 8 && f.range(3, 9) == 4);
    SegTree st({1, 5, 2, 8, 3}); assert(st.query(0, 2) == 5); st.set(1, 0); assert(st.query(0, 2) == 2 && st.query(0, 4) == 8);
    puts("04 trees/heaps/tries/fenwick/segtree: all tests passed");
}
