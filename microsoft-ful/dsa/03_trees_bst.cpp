// DSA 03 — Binary trees & BSTs (Microsoft's other favourite).
// Recursion template: "what do I need from my children, what do I return to my parent?"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <functional>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

struct T { int v; T* l = nullptr; T* r = nullptr; T* next = nullptr; T(int x) : v(x) {} };

// Build from level-order with -1 = null (handy for tests)
T* from_level(const vector<int>& a) {
    if (a.empty() || a[0] == -1) return nullptr;
    T* root = new T(a[0]); queue<T*> q; q.push(root); size_t i = 1;
    while (!q.empty() && i < a.size()) {
        T* n = q.front(); q.pop();
        if (i < a.size() && a[i] != -1) q.push(n->l = new T(a[i]));
        ++i;
        if (i < a.size() && a[i] != -1) q.push(n->r = new T(a[i]));
        ++i;
    }
    return root;
}

// Iterative traversals (asked when recursion is "too easy")
vector<int> inorder(T* t) { vector<int> o; stack<T*> s; while (t || !s.empty()) { while (t) { s.push(t); t = t->l; } t = s.top(); s.pop(); o.push_back(t->v); t = t->r; } return o; }
vector<int> preorder(T* t) { vector<int> o; if (!t) return o; stack<T*> s; s.push(t); while (!s.empty()) { T* n = s.top(); s.pop(); o.push_back(n->v); if (n->r) s.push(n->r); if (n->l) s.push(n->l); } return o; }
vector<int> postorder(T* t) { vector<int> o; if (!t) return o; stack<T*> s; s.push(t);   // reverse of (root, right, left)
    while (!s.empty()) { T* n = s.top(); s.pop(); o.push_back(n->v); if (n->l) s.push(n->l); if (n->r) s.push(n->r); }
    reverse(o.begin(), o.end()); return o; }

vector<vector<int>> zigzag(T* t) {
    vector<vector<int>> out; if (!t) return out; queue<T*> q; q.push(t); bool ltr = true;
    while (!q.empty()) {
        int n = q.size(); vector<int> lvl(n);
        for (int i = 0; i < n; ++i) { T* x = q.front(); q.pop(); lvl[ltr ? i : n - 1 - i] = x->v; if (x->l) q.push(x->l); if (x->r) q.push(x->r); }
        out.push_back(lvl); ltr = !ltr;
    }
    return out;
}
vector<int> right_view(T* t) {
    vector<int> out; function<void(T*, int)> go = [&](T* n, int d) { if (!n) return; if (d == (int)out.size()) out.push_back(n->v); go(n->r, d + 1); go(n->l, d + 1); };
    go(t, 0); return out;
}
int height(T* t) { return t ? 1 + max(height(t->l), height(t->r)) : 0; }
int diameter(T* t) { int best = 0; function<int(T*)> h = [&](T* n) { if (!n) return 0; int a = h(n->l), b = h(n->r); best = max(best, a + b); return 1 + max(a, b); }; h(t); return best; }
int max_path_sum(T* t) { int best = INT_MIN; function<int(T*)> g = [&](T* n) { if (!n) return 0; int a = max(0, g(n->l)), b = max(0, g(n->r)); best = max(best, n->v + a + b); return n->v + max(a, b); }; g(t); return best; }
bool is_balanced(T* t) { function<int(T*)> h = [&](T* n) { if (!n) return 0; int a = h(n->l), b = h(n->r); if (a < 0 || b < 0 || abs(a - b) > 1) return -1; return 1 + max(a, b); }; return h(t) >= 0; }
bool is_symmetric(T* t) { function<bool(T*, T*)> m = [&](T* a, T* b) { if (!a || !b) return a == b; return a->v == b->v && m(a->l, b->r) && m(a->r, b->l); }; return !t || m(t->l, t->r); }
T* mirror(T* t) { if (!t) return t; swap(t->l, t->r); mirror(t->l); mirror(t->r); return t; }
T* lca(T* t, int p, int q) { if (!t || t->v == p || t->v == q) return t; T* a = lca(t->l, p, q); T* b = lca(t->r, p, q); return a && b ? t : (a ? a : b); }
T* lca_bst(T* t, int p, int q) { while (t) { if (p < t->v && q < t->v) t = t->l; else if (p > t->v && q > t->v) t = t->r; else return t; } return nullptr; }
bool valid_bst(T* t, long lo = LONG_MIN, long hi = LONG_MAX) { return !t || (t->v > lo && t->v < hi && valid_bst(t->l, lo, t->v) && valid_bst(t->r, t->v, hi)); }
int kth_smallest(T* t, int k) { stack<T*> s; while (true) { while (t) { s.push(t); t = t->l; } t = s.top(); s.pop(); if (--k == 0) return t->v; t = t->r; } }
T* bst_insert(T* t, int x) { if (!t) return new T(x); if (x < t->v) t->l = bst_insert(t->l, x); else t->r = bst_insert(t->r, x); return t; }
T* bst_delete(T* t, int x) {
    if (!t) return t;
    if (x < t->v) t->l = bst_delete(t->l, x);
    else if (x > t->v) t->r = bst_delete(t->r, x);
    else {
        if (!t->l) return t->r;
        if (!t->r) return t->l;
        T* s = t->r; while (s->l) s = s->l;          // inorder successor
        t->v = s->v; t->r = bst_delete(t->r, s->v);
    }
    return t;
}
// Build from preorder + inorder, O(n) with index map
T* build_pre_in(const vector<int>& pre, const vector<int>& in) {
    unordered_map<int, int> idx; for (int i = 0; i < (int)in.size(); ++i) idx[in[i]] = i; int p = 0;
    function<T*(int, int)> go = [&](int lo, int hi) -> T* { if (lo > hi) return nullptr; T* n = new T(pre[p++]); int m = idx[n->v]; n->l = go(lo, m - 1); n->r = go(m + 1, hi); return n; };
    return go(0, in.size() - 1);
}
// Serialize / deserialize (preorder with '#' for null)
string serialize(T* t) { if (!t) return "#"; return to_string(t->v) + "," + serialize(t->l) + "," + serialize(t->r); }
T* deserialize(const string& s) {
    stringstream ss(s); function<T*()> go = [&]() -> T* { string tok; getline(ss, tok, ','); if (tok == "#") return nullptr; T* n = new T(stoi(tok)); n->l = go(); n->r = go(); return n; };
    return go();
}
// Vertical order traversal (column, then row, then value)
vector<vector<int>> vertical_order(T* t) {
    map<int, map<int, multiset<int>>> cols;
    function<void(T*, int, int)> go = [&](T* n, int r, int c) { if (!n) return; cols[c][r].insert(n->v); go(n->l, r + 1, c - 1); go(n->r, r + 1, c + 1); };
    go(t, 0, 0); vector<vector<int>> out;
    for (auto& [c, rows] : cols) { out.emplace_back(); for (auto& [r, vals] : rows) out.back().insert(out.back().end(), vals.begin(), vals.end()); }
    return out;
}
// Convert BST to sorted circular doubly linked list in place (classic Microsoft question). l = prev, r = next
T* bst_to_dll(T* root) {
    if (!root) return nullptr;
    T *head = nullptr, *prev = nullptr;
    function<void(T*)> in = [&](T* n) { if (!n) return; in(n->l); if (prev) { prev->r = n; n->l = prev; } else head = n; prev = n; in(n->r); };
    in(root); head->l = prev; prev->r = head; return head;
}
// Populate next-right pointers in any binary tree, O(1) extra space
void connect(T* root) {
    T* level = root;
    while (level) {
        T dummy(0); T* tail = &dummy;
        for (T* n = level; n; n = n->next) { if (n->l) tail = tail->next = n->l; if (n->r) tail = tail->next = n->r; }
        level = dummy.next;
    }
}
// BST iterator: O(h) memory, amortised O(1) next()
class BSTIterator { stack<T*> s; void push_left(T* t) { while (t) { s.push(t); t = t->l; } }
public: explicit BSTIterator(T* r) { push_left(r); } bool has_next() const { return !s.empty(); }
    int next() { T* n = s.top(); s.pop(); push_left(n->r); return n->v; } };
// Count paths summing to target (prefix sums on the root-to-node path)
int path_sum_count(T* t, long target) {
    unordered_map<long, int> pre{{0, 1}}; int cnt = 0;
    function<void(T*, long)> go = [&](T* n, long s) { if (!n) return; s += n->v; if (pre.count(s - target)) cnt += pre[s - target]; ++pre[s]; go(n->l, s); go(n->r, s); --pre[s]; };
    go(t, 0); return cnt;
}

int main() {
    T* t = from_level({3, 9, 20, -1, -1, 15, 7});
    assert((inorder(t) == vector<int>{9, 3, 15, 20, 7}) && (preorder(t) == vector<int>{3, 9, 20, 15, 7}) && (postorder(t) == vector<int>{9, 15, 7, 20, 3}));
    assert((zigzag(t) == vector<vector<int>>{{3}, {20, 9}, {15, 7}}));
    assert((right_view(t) == vector<int>{3, 20, 7}) && height(t) == 3 && diameter(t) == 3 && is_balanced(t));
    assert(max_path_sum(from_level({-10, 9, 20, -1, -1, 15, 7})) == 42);
    assert(is_symmetric(from_level({1, 2, 2, 3, 4, 4, 3})) && !is_symmetric(t));
    assert((inorder(mirror(from_level({2, 1, 3}))) == vector<int>{3, 2, 1}));
    T* b = from_level({6, 2, 8, 0, 4, 7, 9, -1, -1, 3, 5});
    assert(lca(b, 3, 5)->v == 4 && lca_bst(b, 2, 8)->v == 6 && valid_bst(b) && !valid_bst(from_level({5, 1, 4, -1, -1, 3, 6})));
    assert(kth_smallest(b, 3) == 3);
    b = bst_delete(bst_insert(b, 10), 6); assert(valid_bst(b) && (inorder(b) == vector<int>{0, 2, 3, 4, 5, 7, 8, 9, 10}));
    T* r = build_pre_in({3, 9, 20, 15, 7}, {9, 3, 15, 20, 7}); assert(serialize(r) == serialize(t));
    assert(serialize(deserialize(serialize(t))) == serialize(t));
    assert((vertical_order(t) == vector<vector<int>>{{9}, {3, 15}, {20}, {7}}));
    T* dll = bst_to_dll(from_level({4, 2, 5, 1, 3})); vector<int> seq; T* p = dll; do { seq.push_back(p->v); p = p->r; } while (p != dll);
    assert((seq == vector<int>{1, 2, 3, 4, 5}) && dll->l->v == 5);
    T* c = from_level({1, 2, 3, 4, 5, -1, 7}); connect(c); assert(c->l->next == c->r && c->l->l->next->v == 5 && c->l->r->next->v == 7);
    BSTIterator it(from_level({7, 3, 15, -1, -1, 9, 20})); vector<int> iv; while (it.has_next()) iv.push_back(it.next()); assert((iv == vector<int>{3, 7, 9, 15, 20}));
    assert(path_sum_count(from_level({10, 5, -3, 3, 2, -1, 11, 3, -2, -1, 1}), 8) == 3);
    puts("03 trees & BST: all tests passed");
}
