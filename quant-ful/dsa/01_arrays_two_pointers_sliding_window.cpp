// DSA 01 — Arrays, prefix sums, two pointers, sliding window, Kadane
// Patterns you must recognise in < 1 minute in an interview.
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <deque>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

// Two Sum (hash map) O(n)
vector<int> two_sum(const vector<int>& a, int t) {
    unordered_map<int, int> seen;
    for (int i = 0; i < (int)a.size(); ++i) { if (auto it = seen.find(t - a[i]); it != seen.end()) return {it->second, i}; seen[a[i]] = i; }
    return {};
}
// Two pointers on sorted array: 3Sum O(n^2)
vector<vector<int>> three_sum(vector<int> a) {
    sort(a.begin(), a.end()); vector<vector<int>> r;
    for (int i = 0; i < (int)a.size(); ++i) {
        if (i && a[i] == a[i - 1]) continue;
        int l = i + 1, h = (int)a.size() - 1;
        while (l < h) { int s = a[i] + a[l] + a[h];
            if (s < 0) ++l; else if (s > 0) --h;
            else { r.push_back({a[i], a[l], a[h]}); while (l < h && a[l] == a[l + 1]) ++l; ++l; --h; } }
    }
    return r;
}
// Kadane: max subarray sum O(n)  == best single trade on returns series
long kadane(const vector<long>& a) { long best = LONG_MIN, cur = 0; for (long x : a) { cur = max(x, cur + x); best = max(best, cur); } return best; }
// Best time to buy/sell stock once: track min so far
int max_profit(const vector<int>& p) { int mn = INT_MAX, best = 0; for (int x : p) { mn = min(mn, x); best = max(best, x - mn); } return best; }
// Unlimited transactions: sum of positive diffs
int max_profit_unlimited(const vector<int>& p) { int s = 0; for (size_t i = 1; i < p.size(); ++i) s += max(0, p[i] - p[i - 1]); return s; }
// Sliding window: longest substring without repeating chars
int longest_unique(const string& s) { int last[256]; fill(begin(last), end(last), -1); int l = 0, best = 0;
    for (int r = 0; r < (int)s.size(); ++r) { l = max(l, last[(unsigned char)s[r]] + 1); last[(unsigned char)s[r]] = r; best = max(best, r - l + 1); } return best; }
// Monotonic deque: sliding window maximum O(n)  (rolling max high of price)
vector<int> window_max(const vector<int>& a, int k) {
    deque<int> dq; vector<int> r;
    for (int i = 0; i < (int)a.size(); ++i) {
        while (!dq.empty() && a[dq.back()] <= a[i]) dq.pop_back();
        dq.push_back(i);
        if (dq.front() <= i - k) dq.pop_front();
        if (i >= k - 1) r.push_back(a[dq.front()]);
    }
    return r;
}
// Prefix sums + hashmap: count subarrays with sum k
int subarray_sum_k(const vector<int>& a, int k) { unordered_map<long, int> c{{0, 1}}; long s = 0; int r = 0;
    for (int x : a) { s += x; if (auto it = c.find(s - k); it != c.end()) r += it->second; ++c[s]; } return r; }
// Dutch national flag (3-way partition) — basis of 3-way quicksort
void sort_colors(vector<int>& a) { int lo = 0, mid = 0, hi = (int)a.size() - 1;
    while (mid <= hi) { if (a[mid] == 0) swap(a[lo++], a[mid++]); else if (a[mid] == 1) ++mid; else swap(a[mid], a[hi--]); } }
// Product except self without division
vector<int> product_except_self(const vector<int>& a) { int n = a.size(); vector<int> r(n, 1); int p = 1;
    for (int i = 0; i < n; ++i) { r[i] = p; p *= a[i]; } p = 1; for (int i = n - 1; i >= 0; --i) { r[i] *= p; p *= a[i]; } return r; }
// Boyer-Moore majority vote
int majority(const vector<int>& a) { int c = 0, cand = 0; for (int x : a) { if (!c) cand = x; c += x == cand ? 1 : -1; } return cand; }

int main() {
    assert((two_sum({2, 7, 11, 15}, 9) == vector<int>{0, 1}));
    assert(three_sum({-1, 0, 1, 2, -1, -4}).size() == 2);
    assert(kadane({-2, 1, -3, 4, -1, 2, 1, -5, 4}) == 6);
    assert(max_profit({7, 1, 5, 3, 6, 4}) == 5 && max_profit_unlimited({7, 1, 5, 3, 6, 4}) == 7);
    assert(longest_unique("abcabcbb") == 3);
    assert((window_max({1, 3, -1, -3, 5, 3, 6, 7}, 3) == vector<int>{3, 3, 5, 5, 6, 7}));
    assert(subarray_sum_k({1, 1, 1}, 2) == 2);
    vector<int> c{2, 0, 2, 1, 1, 0}; sort_colors(c); assert((c == vector<int>{0, 0, 1, 1, 2, 2}));
    assert((product_except_self({1, 2, 3, 4}) == vector<int>{24, 12, 8, 6}));
    assert(majority({2, 2, 1, 1, 1, 2, 2}) == 2);
    puts("01 arrays: all tests passed");
}
