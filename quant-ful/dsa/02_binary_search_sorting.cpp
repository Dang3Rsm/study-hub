// DSA 02 — Binary search (incl. "search on answer"), sorting algorithms from scratch
#include <cassert>
#include <cstdio>
#include <functional>
#include <random>
#include <vector>
using namespace std;

// Template: first index where pred is true (pred monotone F..FT..T). Avoid overflow: lo + (hi-lo)/2
int first_true(int lo, int hi, const function<bool(int)>& pred) {   // search in [lo, hi)
    while (lo < hi) { int mid = lo + (hi - lo) / 2; if (pred(mid)) hi = mid; else lo = mid + 1; }
    return lo;
}
int lower_bound_idx(const vector<int>& a, int x) { return first_true(0, a.size(), [&](int i) { return a[i] >= x; }); }
// Rotated sorted array search
int search_rotated(const vector<int>& a, int t) {
    int l = 0, r = (int)a.size() - 1;
    while (l <= r) { int m = l + (r - l) / 2; if (a[m] == t) return m;
        if (a[l] <= a[m]) { if (a[l] <= t && t < a[m]) r = m - 1; else l = m + 1; }
        else { if (a[m] < t && t <= a[r]) l = m + 1; else r = m - 1; } }
    return -1;
}
// Binary search on the answer: min capacity to ship within D days
int ship_within_days(const vector<int>& w, int D) {
    int lo = 0, hi = 0; for (int x : w) { lo = max(lo, x); hi += x; }
    return first_true(lo, hi + 1, [&](int cap) { int d = 1, cur = 0; for (int x : w) { if (cur + x > cap) { ++d; cur = 0; } cur += x; } return d <= D; });
}
// Real-valued bisection: implied volatility style root finding
double bisect(function<double(double)> f, double lo, double hi) { for (int i = 0; i < 100; ++i) { double m = (lo + hi) / 2; (f(lo) * f(m) <= 0 ? hi : lo) = m; } return (lo + hi) / 2; }

void merge_sort(vector<int>& a, vector<int>& tmp, int l, int r) {   // [l, r) stable O(n log n), O(n) extra
    if (r - l < 2) return; int m = (l + r) / 2; merge_sort(a, tmp, l, m); merge_sort(a, tmp, m, r);
    int i = l, j = m, k = l; while (i < m || j < r) tmp[k++] = (j >= r || (i < m && a[i] <= a[j])) ? a[i++] : a[j++];
    for (int t = l; t < r; ++t) a[t] = tmp[t];
}
void quick_sort(vector<int>& a, int l, int r, mt19937& rng) {   // [l, r] random pivot, Hoare-ish; avg O(n log n), worst O(n^2)
    if (l >= r) return; int p = a[l + rng() % (r - l + 1)], i = l, j = r;
    while (i <= j) { while (a[i] < p) ++i; while (a[j] > p) --j; if (i <= j) swap(a[i++], a[j--]); }
    quick_sort(a, l, j, rng); quick_sort(a, i, r, rng);
}
void heap_sort(vector<int>& a) {
    int n = a.size(); auto sift = [&](int i, int n) { while (true) { int b = i, L = 2 * i + 1, R = L + 1;
        if (L < n && a[L] > a[b]) b = L; if (R < n && a[R] > a[b]) b = R; if (b == i) return; swap(a[i], a[b]); i = b; } };
    for (int i = n / 2 - 1; i >= 0; --i) sift(i, n);
    for (int e = n - 1; e > 0; --e) { swap(a[0], a[e]); sift(0, e); }
}
void counting_sort(vector<int>& a, int maxv) { vector<int> c(maxv + 1); for (int x : a) ++c[x]; int k = 0; for (int v = 0; v <= maxv; ++v) while (c[v]--) a[k++] = v; }
// Quickselect: k-th smallest in O(n) average
int quickselect(vector<int> a, int k) { mt19937 rng(1); int l = 0, r = a.size() - 1;
    while (true) { if (l == r) return a[l]; int p = a[l + rng() % (r - l + 1)], i = l, j = r;
        while (i <= j) { while (a[i] < p) ++i; while (a[j] > p) --j; if (i <= j) swap(a[i++], a[j--]); }
        if (k <= j) r = j; else if (k >= i) l = i; else return a[k]; } }

int main() {
    vector<int> s{1, 3, 3, 5, 8};
    assert(lower_bound_idx(s, 3) == 1 && lower_bound_idx(s, 9) == 5);
    assert(search_rotated({4, 5, 6, 7, 0, 1, 2}, 0) == 4);
    assert(ship_within_days({1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, 5) == 15);
    assert(abs(bisect([](double x) { return x * x - 2; }, 0, 2) - 1.41421356) < 1e-6);
    mt19937 rng(3); vector<int> base(1000); for (auto& x : base) x = rng() % 500;
    auto sorted = base; sort(sorted.begin(), sorted.end());
    auto a = base, tmp = base; merge_sort(a, tmp, 0, a.size()); assert(a == sorted);
    a = base; quick_sort(a, 0, a.size() - 1, rng); assert(a == sorted);
    a = base; heap_sort(a); assert(a == sorted);
    a = base; counting_sort(a, 499); assert(a == sorted);
    assert(quickselect(base, 500) == sorted[500]);
    puts("02 binary search & sorting: all tests passed");
}
