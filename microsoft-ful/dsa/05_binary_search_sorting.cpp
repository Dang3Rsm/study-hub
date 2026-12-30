// DSA 05 — Binary search patterns & sorting algorithms (know merge/quick/heap sort by heart)
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <functional>
#include <queue>
#include <random>
#include <vector>
using namespace std;

// Template: smallest x in [lo, hi] with ok(x) true (ok is monotone false..true)
long first_true(long lo, long hi, const function<bool(long)>& ok) {
    while (lo < hi) { long mid = lo + (hi - lo) / 2; if (ok(mid)) hi = mid; else lo = mid + 1; }
    return lo;
}
vector<int> first_last(const vector<int>& a, int t) {
    int f = lower_bound(a.begin(), a.end(), t) - a.begin();
    if (f == (int)a.size() || a[f] != t) return {-1, -1};
    return {f, int(upper_bound(a.begin(), a.end(), t) - a.begin()) - 1};
}
int search_rotated(const vector<int>& a, int t) {
    int l = 0, r = (int)a.size() - 1;
    while (l <= r) {
        int m = l + (r - l) / 2; if (a[m] == t) return m;
        if (a[l] <= a[m]) { if (a[l] <= t && t < a[m]) r = m - 1; else l = m + 1; }   // left half sorted
        else { if (a[m] < t && t <= a[r]) l = m + 1; else r = m - 1; }                 // right half sorted
    }
    return -1;
}
int find_min_rotated(const vector<int>& a) { int l = 0, r = (int)a.size() - 1; while (l < r) { int m = (l + r) / 2; if (a[m] > a[r]) l = m + 1; else r = m; } return a[l]; }
int find_peak(const vector<int>& a) { int l = 0, r = (int)a.size() - 1; while (l < r) { int m = (l + r) / 2; if (a[m] < a[m + 1]) l = m + 1; else r = m; } return l; }
int isqrt(int x) { return (int)first_true(0, (long)x + 1, [&](long m) { return m * m > x; }) - 1; }
// Median of two sorted arrays: binary search the partition of the smaller array, O(log min(m,n))
double median_two(const vector<int>& A, const vector<int>& B) {
    if (A.size() > B.size()) return median_two(B, A);
    int m = A.size(), n = B.size(), lo = 0, hi = m;
    while (lo <= hi) {
        int i = (lo + hi) / 2, j = (m + n + 1) / 2 - i;
        int al = i ? A[i - 1] : INT_MIN, ar = i < m ? A[i] : INT_MAX, bl = j ? B[j - 1] : INT_MIN, br = j < n ? B[j] : INT_MAX;
        if (al <= br && bl <= ar) return (m + n) % 2 ? max(al, bl) : (max(al, bl) + min(ar, br)) / 2.0;
        if (al > br) hi = i - 1; else lo = i + 1;
    }
    return 0;
}
// Koko eating bananas: binary search on the answer
int min_eating_speed(const vector<int>& piles, int h) {
    return (int)first_true(1, *max_element(piles.begin(), piles.end()), [&](long k) { long t = 0; for (int p : piles) t += (p + k - 1) / k; return t <= h; });
}
// Kth smallest in a sorted matrix: binary search on value, count <= mid
int kth_in_matrix(const vector<vector<int>>& m, int k) {
    int n = m.size();
    return (int)first_true(m[0][0], m[n - 1][n - 1], [&](long v) { int c = 0, j = n - 1; for (int i = 0; i < n; ++i) { while (j >= 0 && m[i][j] > v) --j; c += j + 1; } return c >= k; });
}

// --------- Sorting from scratch
void merge_sort(vector<int>& a, int l, int r, vector<int>& tmp, long& inversions) {   // [l, r)
    if (r - l < 2) return;
    int m = (l + r) / 2; merge_sort(a, l, m, tmp, inversions); merge_sort(a, m, r, tmp, inversions);
    int i = l, j = m, k = l;
    while (i < m && j < r) { if (a[i] <= a[j]) tmp[k++] = a[i++]; else { inversions += m - i; tmp[k++] = a[j++]; } }
    while (i < m) tmp[k++] = a[i++];
    while (j < r) tmp[k++] = a[j++];
    copy(tmp.begin() + l, tmp.begin() + r, a.begin() + l);
}
int lomuto(vector<int>& a, int l, int r) { int p = a[r], i = l; for (int j = l; j < r; ++j) if (a[j] < p) swap(a[i++], a[j]); swap(a[i], a[r]); return i; }
void quick_sort(vector<int>& a, int l, int r, mt19937& g) {   // [l, r], random pivot avoids O(n^2) on sorted input
    if (l >= r) return;
    swap(a[l + g() % (r - l + 1)], a[r]);
    int p = lomuto(a, l, r); quick_sort(a, l, p - 1, g); quick_sort(a, p + 1, r, g);
}
void heap_sort(vector<int>& a) {
    int n = a.size();
    function<void(int, int)> sift = [&](int i, int len) { while (true) { int b = i, L = 2 * i + 1, R = L + 1; if (L < len && a[L] > a[b]) b = L; if (R < len && a[R] > a[b]) b = R; if (b == i) return; swap(a[i], a[b]); i = b; } };
    for (int i = n / 2 - 1; i >= 0; --i) sift(i, n);
    for (int e = n - 1; e > 0; --e) { swap(a[0], a[e]); sift(0, e); }
}
void insertion_sort(vector<int>& a) { for (size_t i = 1; i < a.size(); ++i) { int x = a[i]; size_t j = i; while (j > 0 && a[j - 1] > x) { a[j] = a[j - 1]; --j; } a[j] = x; } }
void counting_sort(vector<int>& a, int maxv) { vector<int> c(maxv + 1); for (int x : a) ++c[x]; size_t k = 0; for (int v = 0; v <= maxv; ++v) while (c[v]--) a[k++] = v; }
int kth_smallest_quickselect(vector<int> a, int k) {   // average O(n)
    mt19937 g(1); int l = 0, r = (int)a.size() - 1;
    while (true) { swap(a[l + g() % (r - l + 1)], a[r]); int p = lomuto(a, l, r); if (p == k) return a[p]; if (p < k) l = p + 1; else r = p - 1; }
}

int main() {
    assert((first_last({5, 7, 7, 8, 8, 10}, 8) == vector<int>{3, 4}) && (first_last({5, 7}, 6) == vector<int>{-1, -1}));
    assert(search_rotated({4, 5, 6, 7, 0, 1, 2}, 0) == 4 && search_rotated({4, 5, 6, 7, 0, 1, 2}, 3) == -1);
    assert(find_min_rotated({3, 4, 5, 1, 2}) == 1);
    int pk = find_peak({1, 2, 1, 3, 5, 6, 4}); assert(pk == 1 || pk == 5);
    assert(isqrt(8) == 2 && isqrt(16) == 4 && isqrt(2147395599) == 46339);
    assert(median_two({1, 3}, {2}) == 2.0 && median_two({1, 2}, {3, 4}) == 2.5);
    assert(min_eating_speed({3, 6, 7, 11}, 8) == 4);
    assert(kth_in_matrix({{1, 5, 9}, {10, 11, 13}, {12, 13, 15}}, 8) == 13);
    mt19937 g(7); vector<int> base(2000); for (auto& x : base) x = g() % 1000;
    auto sorted = base; sort(sorted.begin(), sorted.end());
    auto a = base; vector<int> tmp(a.size()); long inv = 0; merge_sort(a, 0, a.size(), tmp, inv); assert(a == sorted);
    a = base; quick_sort(a, 0, a.size() - 1, g); assert(a == sorted);
    a = base; heap_sort(a); assert(a == sorted);
    a = base; insertion_sort(a); assert(a == sorted);
    a = base; counting_sort(a, 999); assert(a == sorted);
    vector<int> small{2, 4, 1, 3, 5}; long inv2 = 0; vector<int> t2(5); merge_sort(small, 0, 5, t2, inv2); assert(inv2 == 3);
    assert(kth_smallest_quickselect(base, 1000) == sorted[1000]);
    puts("05 binary search & sorting: all tests passed");
}
