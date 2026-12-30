// DSA 04 — Stacks, queues, monotonic structures, heaps
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <queue>
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

bool valid_parens(const string& s) {
    stack<char> st; const string open = "([{", close = ")]}";
    for (char c : s) {
        if (open.find(c) != string::npos) st.push(c);
        else { if (st.empty() || open[close.find(c)] != st.top()) return false; st.pop(); }
    }
    return st.empty();
}
class MinStack {   // O(1) getMin: store (value, min so far)
    stack<pair<int, int>> s;
public:
    void push(int x) { s.push({x, s.empty() ? x : min(x, s.top().second)}); }
    void pop() { s.pop(); }
    int top() const { return s.top().first; }
    int get_min() const { return s.top().second; }
};
class QueueViaStacks {   // amortised O(1)
    stack<int> in, out;
    void move() { if (out.empty()) while (!in.empty()) { out.push(in.top()); in.pop(); } }
public:
    void push(int x) { in.push(x); }
    int pop() { move(); int v = out.top(); out.pop(); return v; }
    int peek() { move(); return out.top(); }
    bool empty() const { return in.empty() && out.empty(); }
};
int eval_rpn(const vector<string>& tokens) {
    stack<long> st;
    for (auto& t : tokens) {
        if (t.size() == 1 && string("+-*/").find(t[0]) != string::npos) {
            long b = st.top(); st.pop(); long a = st.top(); st.pop();
            st.push(t[0] == '+' ? a + b : t[0] == '-' ? a - b : t[0] == '*' ? a * b : a / b);
        } else st.push(stol(t));
    }
    return st.top();
}
// Basic calculator with + - * / and spaces (no parentheses), one pass with a stack
int calculate(const string& s) {
    stack<int> st; long num = 0; char op = '+';
    for (size_t i = 0; i <= s.size(); ++i) {
        char c = i < s.size() ? s[i] : '+';
        if (isdigit((unsigned char)c)) { num = num * 10 + (c - '0'); continue; }
        if (c == ' ') continue;
        if (op == '+') st.push(num); else if (op == '-') st.push(-num);
        else if (op == '*') { int t = st.top(); st.pop(); st.push(t * num); }
        else { int t = st.top(); st.pop(); st.push(t / num); }
        op = c; num = 0;
    }
    int r = 0; while (!st.empty()) { r += st.top(); st.pop(); } return r;
}
// Decode string "3[a2[c]]" -> "accaccacc"
string decode_string(const string& s) {
    stack<pair<string, int>> st; string cur; int k = 0;
    for (char c : s) {
        if (isdigit((unsigned char)c)) k = k * 10 + (c - '0');
        else if (c == '[') { st.push({cur, k}); cur.clear(); k = 0; }
        else if (c == ']') { auto [prev, times] = st.top(); st.pop(); string rep; while (times--) rep += cur; cur = prev + rep; }
        else cur += c;
    }
    return cur;
}
vector<int> next_greater(const vector<int>& a) {   // monotonic decreasing stack
    vector<int> r(a.size(), -1); stack<int> st;
    for (int i = 0; i < (int)a.size(); ++i) { while (!st.empty() && a[st.top()] < a[i]) { r[st.top()] = a[i]; st.pop(); } st.push(i); }
    return r;
}
// Stock span: days (including today) price was <= today
vector<int> stock_span(const vector<int>& p) {
    vector<int> r; stack<pair<int, int>> st;
    for (int x : p) { int span = 1; while (!st.empty() && st.top().first <= x) { span += st.top().second; st.pop(); } st.push({x, span}); r.push_back(span); }
    return r;
}
long largest_rectangle(vector<int> h) {
    h.push_back(0); stack<int> st; long best = 0;
    for (int i = 0; i < (int)h.size(); ++i) {
        while (!st.empty() && h[st.top()] >= h[i]) { long H = h[st.top()]; st.pop(); long W = st.empty() ? i : i - st.top() - 1; best = max(best, H * W); }
        st.push(i);
    }
    return best;
}
vector<int> sliding_max(const vector<int>& a, int k) {
    deque<int> dq; vector<int> r;
    for (int i = 0; i < (int)a.size(); ++i) {
        while (!dq.empty() && a[dq.back()] <= a[i]) dq.pop_back();
        dq.push_back(i);
        if (dq.front() <= i - k) dq.pop_front();
        if (i >= k - 1) r.push_back(a[dq.front()]);
    }
    return r;
}
int kth_largest(const vector<int>& a, int k) {   // min-heap of size k: O(n log k)
    priority_queue<int, vector<int>, greater<>> h;
    for (int x : a) { h.push(x); if ((int)h.size() > k) h.pop(); }
    return h.top();
}
vector<string> top_k_frequent_words(const vector<string>& words, int k) {
    unordered_map<string, int> c; for (auto& w : words) ++c[w];
    auto worse = [&](const string& a, const string& b) { return c[a] != c[b] ? c[a] > c[b] : a < b; };   // heap top = worst
    priority_queue<string, vector<string>, decltype(worse)> h(worse);
    for (auto& [w, n] : c) { h.push(w); if ((int)h.size() > k) h.pop(); }
    vector<string> r; while (!h.empty()) { r.push_back(h.top()); h.pop(); }
    reverse(r.begin(), r.end()); return r;
}
class MedianFinder {
    priority_queue<int> lo; priority_queue<int, vector<int>, greater<>> hi;
public:
    void add(int x) { lo.push(x); hi.push(lo.top()); lo.pop(); if (hi.size() > lo.size()) { lo.push(hi.top()); hi.pop(); } }
    double median() const { return lo.size() > hi.size() ? lo.top() : (lo.top() + hi.top()) / 2.0; }
};
int task_scheduler(const vector<char>& tasks, int n) {   // greedy formula
    int cnt[26] = {}; for (char t : tasks) ++cnt[t - 'A'];
    int mx = *max_element(cnt, cnt + 26), num_mx = count(cnt, cnt + 26, mx);
    return max<int>(tasks.size(), (mx - 1) * (n + 1) + num_mx);
}
// Reorganize string so no two adjacent chars are equal (max-heap greedy)
string reorganize(const string& s) {
    int cnt[26] = {}; for (char c : s) ++cnt[c - 'a'];
    priority_queue<pair<int, char>> h; for (int i = 0; i < 26; ++i) if (cnt[i]) h.push({cnt[i], char('a' + i)});
    string r; pair<int, char> held{0, 0};
    while (!h.empty()) {
        auto [n, c] = h.top(); h.pop(); r += c;
        if (held.first > 0) h.push(held);
        held = {n - 1, c};
    }
    return r.size() == s.size() ? r : "";
}
// K closest points to origin
vector<pair<int, int>> k_closest(vector<pair<int, int>> pts, int k) {
    nth_element(pts.begin(), pts.begin() + k, pts.end(), [](auto& a, auto& b) { return a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second; });
    pts.resize(k); return pts;
}

int main() {
    assert(valid_parens("()[]{}") && valid_parens("{[]}") && !valid_parens("(]") && !valid_parens("(("));
    MinStack ms; ms.push(-2); ms.push(0); ms.push(-3); assert(ms.get_min() == -3); ms.pop(); assert(ms.top() == 0 && ms.get_min() == -2);
    QueueViaStacks q; q.push(1); q.push(2); assert(q.peek() == 1 && q.pop() == 1 && !q.empty());
    assert(eval_rpn({"2", "1", "+", "3", "*"}) == 9 && eval_rpn({"4", "13", "5", "/", "+"}) == 6);
    assert(calculate(" 3+5 / 2 ") == 5 && calculate("14-3*2") == 8);
    assert(decode_string("3[a2[c]]") == "accaccacc" && decode_string("2[abc]3[cd]ef") == "abcabccdcdcdef");
    assert((next_greater({2, 1, 2, 4, 3}) == vector<int>{4, 2, 4, -1, -1}));
    assert((stock_span({100, 80, 60, 70, 60, 75, 85}) == vector<int>{1, 1, 1, 2, 1, 4, 6}));
    assert(largest_rectangle({2, 1, 5, 6, 2, 3}) == 10);
    assert((sliding_max({1, 3, -1, -3, 5, 3, 6, 7}, 3) == vector<int>{3, 3, 5, 5, 6, 7}));
    assert(kth_largest({3, 2, 1, 5, 6, 4}, 2) == 5);
    assert((top_k_frequent_words({"i", "love", "leetcode", "i", "love", "coding"}, 2) == vector<string>{"i", "love"}));
    MedianFinder mf; for (int x : {5, 15, 1, 3}) mf.add(x); assert(mf.median() == 4);
    assert(task_scheduler({'A', 'A', 'A', 'B', 'B', 'B'}, 2) == 8);
    string ro = reorganize("aab"); assert(ro == "aba" && reorganize("aaab").empty());
    assert(k_closest({{1, 3}, {-2, 2}, {5, 8}}, 1)[0] == make_pair(-2, 2));
    puts("04 stacks/queues/heaps: all tests passed");
}
