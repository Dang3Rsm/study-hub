// DSA 03 — Linked lists, stacks, monotonic stack, queues, LRU cache (VERY common), min-stack
#include <cassert>
#include <cstdio>
#include <list>
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

struct ListNode { int v; ListNode* next; };
ListNode* reverse(ListNode* h) { ListNode* p = nullptr; while (h) { auto n = h->next; h->next = p; p = h; h = n; } return p; }
bool has_cycle(ListNode* h) { auto s = h, f = h; while (f && f->next) { s = s->next; f = f->next->next; if (s == f) return true; } return false; }  // Floyd
ListNode* merge(ListNode* a, ListNode* b) { ListNode d{0, nullptr}; auto t = &d;
    while (a && b) { if (a->v <= b->v) { t->next = a; a = a->next; } else { t->next = b; b = b->next; } t = t->next; } t->next = a ? a : b; return d.next; }

bool valid_parens(const string& s) { stack<char> st; for (char c : s) { if (c == '(' || c == '[' || c == '{') st.push(c);
    else { if (st.empty()) return false; char o = st.top(); st.pop(); if ((c == ')' && o != '(') || (c == ']' && o != '[') || (c == '}' && o != '{')) return false; } } return st.empty(); }

// Monotonic stack: next greater element / "daily temperatures" / stock span
vector<int> days_until_higher(const vector<int>& p) { vector<int> r(p.size()); stack<int> st;
    for (int i = 0; i < (int)p.size(); ++i) { while (!st.empty() && p[st.top()] < p[i]) { r[st.top()] = i - st.top(); st.pop(); } st.push(i); } return r; }
// Largest rectangle in histogram O(n)
long largest_rect(vector<int> h) { h.push_back(0); stack<int> st; long best = 0;
    for (int i = 0; i < (int)h.size(); ++i) { while (!st.empty() && h[st.top()] >= h[i]) { int H = h[st.top()]; st.pop(); int L = st.empty() ? -1 : st.top(); best = max(best, (long)H * (i - L - 1)); } st.push(i); } return best; }

class MinStack { stack<pair<int, int>> s; public:
    void push(int x) { s.push({x, s.empty() ? x : min(x, s.top().second)}); } void pop() { s.pop(); }
    int top() { return s.top().first; } int get_min() { return s.top().second; } };

// LRU cache: hash map -> list iterator. O(1) get/put.
class LRU { int cap; list<pair<int, int>> l; unordered_map<int, list<pair<int, int>>::iterator> m; public:
    explicit LRU(int c) : cap(c) {}
    int get(int k) { auto it = m.find(k); if (it == m.end()) return -1; l.splice(l.begin(), l, it->second); return it->second->second; }
    void put(int k, int v) { if (auto it = m.find(k); it != m.end()) { it->second->second = v; l.splice(l.begin(), l, it->second); return; }
        if ((int)l.size() == cap) { m.erase(l.back().first); l.pop_back(); } l.emplace_front(k, v); m[k] = l.begin(); } };

int main() {
    ListNode n3{3, nullptr}, n2{2, &n3}, n1{1, &n2}; auto r = reverse(&n1); assert(r->v == 3 && r->next->v == 2);
    assert(!has_cycle(r));
    ListNode a2{5, nullptr}, a1{1, &a2}, b2{4, nullptr}, b1{2, &b2}; auto m = merge(&a1, &b1); assert(m->v == 1 && m->next->v == 2 && m->next->next->v == 4);
    assert(valid_parens("{[()]}") && !valid_parens("(]"));
    assert((days_until_higher({73, 74, 75, 71, 69, 72, 76, 73}) == vector<int>{1, 1, 4, 2, 1, 1, 0, 0}));
    assert(largest_rect({2, 1, 5, 6, 2, 3}) == 10);
    MinStack ms; ms.push(3); ms.push(1); ms.push(2); assert(ms.get_min() == 1); ms.pop(); ms.pop(); assert(ms.get_min() == 3);
    LRU c(2); c.put(1, 1); c.put(2, 2); assert(c.get(1) == 1); c.put(3, 3); assert(c.get(2) == -1); assert(c.get(3) == 3);
    puts("03 lists/stacks/queues/LRU: all tests passed");
}
