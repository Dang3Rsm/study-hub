// DSA 01 — Arrays, strings, matrices (Microsoft asks MANY string/matrix questions)
// Build & test: g++ -std=c++20 -O2 -Wall 01_arrays_strings_matrix.cpp && ./a.out
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

// atoi — the Microsoft classic: whitespace, sign, overflow clamping, stop at non-digit
int my_atoi(const string& s) {
    size_t i = 0;
    while (i < s.size() && s[i] == ' ') ++i;
    int sign = 1;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) { sign = s[i] == '-' ? -1 : 1; ++i; }
    long long v = 0;
    while (i < s.size() && isdigit((unsigned char)s[i])) {
        v = v * 10 + (s[i++] - '0');
        if (v * sign > INT_MAX) return INT_MAX;
        if (v * sign < INT_MIN) return INT_MIN;
    }
    return int(v * sign);
}

// Reverse words in a string ("  the sky  is blue " -> "blue is sky the"), O(n)
string reverse_words(string s) {
    reverse(s.begin(), s.end());
    string out; size_t i = 0;
    while (i < s.size()) {
        while (i < s.size() && s[i] == ' ') ++i;
        size_t j = i;
        while (j < s.size() && s[j] != ' ') ++j;
        if (i < j) { string w = s.substr(i, j - i); reverse(w.begin(), w.end()); if (!out.empty()) out += ' '; out += w; }
        i = j;
    }
    return out;
}

// Longest palindromic substring: expand around centre, O(n^2) time O(1) space
string longest_palindrome(const string& s) {
    int best_l = 0, best_len = s.empty() ? 0 : 1;
    for (int c = 0; c < (int)s.size(); ++c)
        for (int odd = 0; odd < 2; ++odd) {
            int l = c, r = c + odd;
            while (l >= 0 && r < (int)s.size() && s[l] == s[r]) { --l; ++r; }
            if (r - l - 1 > best_len) { best_len = r - l - 1; best_l = l + 1; }
        }
    return s.substr(best_l, best_len);
}

// Group anagrams: key = sorted word (or 26-count signature)
vector<vector<string>> group_anagrams(const vector<string>& words) {
    unordered_map<string, vector<string>> g;
    for (auto& w : words) { string k = w; sort(k.begin(), k.end()); g[k].push_back(w); }
    vector<vector<string>> out;
    for (auto& [k, v] : g) out.push_back(v);
    return out;
}

// First non-repeating character index
int first_unique(const string& s) {
    int cnt[256] = {};
    for (unsigned char c : s) ++cnt[c];
    for (int i = 0; i < (int)s.size(); ++i) if (cnt[(unsigned char)s[i]] == 1) return i;
    return -1;
}

// String compression in place: "aabcccccaaa" -> "a2b1c5a3" style (LeetCode 443 variant: omit 1s)
string compress(const string& s) {
    string out;
    for (size_t i = 0; i < s.size();) {
        size_t j = i; while (j < s.size() && s[j] == s[i]) ++j;
        out += s[i]; if (j - i > 1) out += to_string(j - i);
        i = j;
    }
    return out;
}

int roman_to_int(const string& s) {
    unordered_map<char, int> v{{'I', 1}, {'V', 5}, {'X', 10}, {'L', 50}, {'C', 100}, {'D', 500}, {'M', 1000}};
    int total = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        int cur = v[s[i]];
        if (i + 1 < s.size() && cur < v[s[i + 1]]) total -= cur; else total += cur;
    }
    return total;
}

// Next permutation in place (lexicographic), O(n)
void next_permutation_manual(vector<int>& a) {
    int i = (int)a.size() - 2;
    while (i >= 0 && a[i] >= a[i + 1]) --i;
    if (i >= 0) { int j = (int)a.size() - 1; while (a[j] <= a[i]) --j; swap(a[i], a[j]); }
    reverse(a.begin() + i + 1, a.end());
}

// Rotate array right by k using three reversals, O(1) extra space
void rotate_array(vector<int>& a, int k) {
    int n = a.size(); if (!n) return; k %= n;
    reverse(a.begin(), a.end()); reverse(a.begin(), a.begin() + k); reverse(a.begin() + k, a.end());
}

// ---------------- Matrix problems
vector<int> spiral(const vector<vector<int>>& m) {
    vector<int> out; if (m.empty()) return out;
    int top = 0, bot = m.size() - 1, left = 0, right = m[0].size() - 1;
    while (top <= bot && left <= right) {
        for (int j = left; j <= right; ++j) out.push_back(m[top][j]);
        ++top;
        for (int i = top; i <= bot; ++i) out.push_back(m[i][right]);
        --right;
        if (top <= bot) { for (int j = right; j >= left; --j) out.push_back(m[bot][j]); --bot; }
        if (left <= right) { for (int i = bot; i >= top; --i) out.push_back(m[i][left]); ++left; }
    }
    return out;
}
// Rotate image 90° clockwise in place: transpose, then reverse each row
void rotate_image(vector<vector<int>>& m) {
    int n = m.size();
    for (int i = 0; i < n; ++i) for (int j = i + 1; j < n; ++j) swap(m[i][j], m[j][i]);
    for (auto& row : m) reverse(row.begin(), row.end());
}
// Set matrix zeroes with O(1) extra space: use first row/col as markers
void set_zeroes(vector<vector<int>>& m) {
    int R = m.size(), C = m[0].size(); bool row0 = false, col0 = false;
    for (int j = 0; j < C; ++j) if (!m[0][j]) row0 = true;
    for (int i = 0; i < R; ++i) if (!m[i][0]) col0 = true;
    for (int i = 1; i < R; ++i) for (int j = 1; j < C; ++j) if (!m[i][j]) m[i][0] = m[0][j] = 0;
    for (int i = 1; i < R; ++i) for (int j = 1; j < C; ++j) if (!m[i][0] || !m[0][j]) m[i][j] = 0;
    if (row0) for (int j = 0; j < C; ++j) m[0][j] = 0;
    if (col0) for (int i = 0; i < R; ++i) m[i][0] = 0;
}
// Search a row-and-column-sorted matrix: start top-right, O(R+C)
bool search_sorted_matrix(const vector<vector<int>>& m, int t) {
    int i = 0, j = (int)m[0].size() - 1;
    while (i < (int)m.size() && j >= 0) { if (m[i][j] == t) return true; if (m[i][j] > t) --j; else ++i; }
    return false;
}
// Trapping rain water, two pointers O(n) O(1)
int trap(const vector<int>& h) {
    int l = 0, r = (int)h.size() - 1, lmax = 0, rmax = 0, w = 0;
    while (l < r) {
        if (h[l] < h[r]) { lmax = max(lmax, h[l]); w += lmax - h[l++]; }
        else { rmax = max(rmax, h[r]); w += rmax - h[r--]; }
    }
    return w;
}
// Longest substring with at most k distinct chars (sliding window)
int longest_k_distinct(const string& s, int k) {
    unordered_map<char, int> c; int l = 0, best = 0;
    for (int r = 0; r < (int)s.size(); ++r) {
        ++c[s[r]];
        while ((int)c.size() > k) { if (--c[s[l]] == 0) c.erase(s[l]); ++l; }
        best = max(best, r - l + 1);
    }
    return best;
}
// Minimum window substring (classic hard)
string min_window(const string& s, const string& t) {
    int need[128] = {}, missing = t.size(), l = 0, best_l = 0, best = INT_MAX;
    for (char c : t) ++need[(int)c];
    for (int r = 0; r < (int)s.size(); ++r) {
        if (need[(int)s[r]]-- > 0) --missing;
        while (missing == 0) {
            if (r - l + 1 < best) { best = r - l + 1; best_l = l; }
            if (++need[(int)s[l++]] > 0) ++missing;
        }
    }
    return best == INT_MAX ? "" : s.substr(best_l, best);
}

int main() {
    assert(my_atoi("   -42abc") == -42 && my_atoi("91283472332") == INT_MAX && my_atoi("words 1") == 0);
    assert(reverse_words("  the sky  is blue ") == "blue is sky the");
    assert(longest_palindrome("babad").size() == 3 && longest_palindrome("cbbd") == "bb");
    assert(group_anagrams({"eat", "tea", "tan", "ate", "nat", "bat"}).size() == 3);
    assert(first_unique("leetcode") == 0 && first_unique("aabb") == -1);
    assert(compress("aabcccccaaa") == "a2bc5a3");
    assert(roman_to_int("MCMXCIV") == 1994);
    vector<int> p{1, 2, 3}; next_permutation_manual(p); assert((p == vector<int>{1, 3, 2}));
    p = {3, 2, 1}; next_permutation_manual(p); assert((p == vector<int>{1, 2, 3}));
    vector<int> r{1, 2, 3, 4, 5, 6, 7}; rotate_array(r, 3); assert((r == vector<int>{5, 6, 7, 1, 2, 3, 4}));
    assert((spiral({{1, 2, 3}, {4, 5, 6}, {7, 8, 9}}) == vector<int>{1, 2, 3, 6, 9, 8, 7, 4, 5}));
    vector<vector<int>> img{{1, 2}, {3, 4}}; rotate_image(img); assert((img == vector<vector<int>>{{3, 1}, {4, 2}}));
    vector<vector<int>> z{{1, 1, 1}, {1, 0, 1}, {1, 1, 1}}; set_zeroes(z); assert((z == vector<vector<int>>{{1, 0, 1}, {0, 0, 0}, {1, 0, 1}}));
    assert(search_sorted_matrix({{1, 4, 7}, {2, 5, 8}, {3, 6, 9}}, 6) && !search_sorted_matrix({{1, 4}, {2, 5}}, 3));
    assert(trap({0, 1, 0, 2, 1, 0, 1, 3, 2, 1, 2, 1}) == 6);
    assert(longest_k_distinct("eceba", 2) == 3);
    assert(min_window("ADOBECODEBANC", "ABC") == "BANC");
    puts("01 arrays/strings/matrix: all tests passed");
}
