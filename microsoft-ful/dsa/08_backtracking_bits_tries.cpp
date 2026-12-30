// DSA 08 — Backtracking, bit manipulation, tries, intervals, greedy
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>
using namespace std;

vector<vector<int>> subsets(const vector<int>& a) { vector<vector<int>> out; vector<int> cur;
    function<void(size_t)> go = [&](size_t i) { if (i == a.size()) { out.push_back(cur); return; } go(i + 1); cur.push_back(a[i]); go(i + 1); cur.pop_back(); };
    go(0); return out; }
vector<vector<int>> permutations(vector<int> a) { vector<vector<int>> out;
    function<void(size_t)> go = [&](size_t i) { if (i == a.size()) { out.push_back(a); return; } for (size_t j = i; j < a.size(); ++j) { swap(a[i], a[j]); go(i + 1); swap(a[i], a[j]); } };
    go(0); return out; }
vector<vector<int>> combination_sum(vector<int> c, int target) { sort(c.begin(), c.end()); vector<vector<int>> out; vector<int> cur;
    function<void(size_t, int)> go = [&](size_t i, int rem) { if (!rem) { out.push_back(cur); return; }
        for (size_t j = i; j < c.size() && c[j] <= rem; ++j) { cur.push_back(c[j]); go(j, rem - c[j]); cur.pop_back(); } };
    go(0, target); return out; }
vector<string> generate_parens(int n) { vector<string> out; string cur;
    function<void(int, int)> go = [&](int open, int close) { if ((int)cur.size() == 2 * n) { out.push_back(cur); return; }
        if (open < n) { cur += '('; go(open + 1, close); cur.pop_back(); } if (close < open) { cur += ')'; go(open, close + 1); cur.pop_back(); } };
    go(0, 0); return out; }
vector<string> letter_combinations(const string& d) { if (d.empty()) return {}; const string m[] = {"", "", "abc", "def", "ghi", "jkl", "mno", "pqrs", "tuv", "wxyz"};
    vector<string> out; string cur; function<void(size_t)> go = [&](size_t i) { if (i == d.size()) { out.push_back(cur); return; } for (char c : m[d[i] - '0']) { cur += c; go(i + 1); cur.pop_back(); } };
    go(0); return out; }
int n_queens(int n) { int count = 0; function<void(int, unsigned, unsigned, unsigned)> go = [&](int r, unsigned cols, unsigned d1, unsigned d2) {
        if (r == n) { ++count; return; } unsigned avail = ~(cols | d1 | d2) & ((1u << n) - 1);
        while (avail) { unsigned bit = avail & -avail; avail -= bit; go(r + 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1); } };
    go(0, 0, 0, 0); return count; }
bool word_search(vector<string> b, const string& w) { int R = b.size(), C = b[0].size();
    function<bool(int, int, size_t)> go = [&](int r, int c, size_t i) { if (i == w.size()) return true; if (r < 0 || c < 0 || r >= R || c >= C || b[r][c] != w[i]) return false;
        char t = b[r][c]; b[r][c] = '#'; bool ok = go(r + 1, c, i + 1) || go(r - 1, c, i + 1) || go(r, c + 1, i + 1) || go(r, c - 1, i + 1); b[r][c] = t; return ok; };
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) if (go(r, c, 0)) return true;
    return false; }
bool solve_sudoku(vector<string>& b) {
    for (int r = 0; r < 9; ++r) for (int c = 0; c < 9; ++c) if (b[r][c] == '.') {
        for (char d = '1'; d <= '9'; ++d) { bool ok = true; for (int k = 0; k < 9 && ok; ++k) ok = b[r][k] != d && b[k][c] != d && b[r / 3 * 3 + k / 3][c / 3 * 3 + k % 3] != d;
            if (ok) { b[r][c] = d; if (solve_sudoku(b)) return true; b[r][c] = '.'; } }
        return false; }
    return true; }

// ------------- Bits
int popcount_kernighan(uint32_t x) { int c = 0; while (x) { x &= x - 1; ++c; } return c; }
bool is_power_of_two(uint32_t x) { return x && !(x & (x - 1)); }
int single_number(const vector<int>& a) { int r = 0; for (int x : a) r ^= x; return r; }
uint32_t reverse_bits(uint32_t x) { uint32_t r = 0; for (int i = 0; i < 32; ++i) { r = r << 1 | (x & 1); x >>= 1; } return r; }
int missing_number(const vector<int>& a) { int r = a.size(); for (int i = 0; i < (int)a.size(); ++i) r ^= i ^ a[i]; return r; }
int add_without_plus(int a, int b) { while (b) { unsigned carry = (unsigned)(a & b) << 1; a ^= b; b = (int)carry; } return a; }
vector<int> counting_bits(int n) { vector<int> r(n + 1); for (int i = 1; i <= n; ++i) r[i] = r[i >> 1] + (i & 1); return r; }

// ------------- Trie with wildcard search
struct Trie {
    struct N { unique_ptr<N> c[26]; bool end = false; }; N root;
    void insert(const string& w) { N* n = &root; for (char ch : w) { auto& k = n->c[ch - 'a']; if (!k) k = make_unique<N>(); n = k.get(); } n->end = true; }
    bool search(const string& w, size_t i = 0, const N* n = nullptr) const { if (!n) n = &root; if (i == w.size()) return n->end;
        if (w[i] == '.') { for (auto& k : n->c) if (k && search(w, i + 1, k.get())) return true; return false; }
        auto& k = n->c[w[i] - 'a']; return k && search(w, i + 1, k.get()); }
    bool starts_with(const string& p) const { const N* n = &root; for (char ch : p) { n = n->c[ch - 'a'].get(); if (!n) return false; } return true; }
};

// ------------- Intervals & greedy
vector<pair<int, int>> merge_intervals(vector<pair<int, int>> v) { sort(v.begin(), v.end()); vector<pair<int, int>> out;
    for (auto& x : v) { if (!out.empty() && x.first <= out.back().second) out.back().second = max(out.back().second, x.second); else out.push_back(x); } return out; }
int min_meeting_rooms(vector<pair<int, int>> v) { vector<int> s, e; for (auto& [a, b] : v) { s.push_back(a); e.push_back(b); } sort(s.begin(), s.end()); sort(e.begin(), e.end());
    int rooms = 0, best = 0; size_t j = 0; for (size_t i = 0; i < s.size(); ++i) { while (e[j] <= s[i]) { --rooms; ++j; } best = max(best, ++rooms); } return best; }
int erase_overlap(vector<pair<int, int>> v) { sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second < b.second; }); int end = INT32_MIN, kept = 0;
    for (auto& [a, b] : v) if (a >= end) { ++kept; end = b; }
    return v.size() - kept; }
bool can_jump(const vector<int>& a) { int reach = 0; for (int i = 0; i < (int)a.size(); ++i) { if (i > reach) return false; reach = max(reach, i + a[i]); } return true; }
int gas_station(const vector<int>& gas, const vector<int>& cost) { int total = 0, tank = 0, start = 0;
    for (size_t i = 0; i < gas.size(); ++i) { int d = gas[i] - cost[i]; total += d; tank += d; if (tank < 0) { tank = 0; start = i + 1; } } return total < 0 ? -1 : start; }
int candy(const vector<int>& r) { int n = r.size(); vector<int> c(n, 1); for (int i = 1; i < n; ++i) if (r[i] > r[i - 1]) c[i] = c[i - 1] + 1;
    for (int i = n - 2; i >= 0; --i) if (r[i] > r[i + 1]) c[i] = max(c[i], c[i + 1] + 1);
    int s = 0; for (int x : c) s += x; return s; }

int main() {
    assert(subsets({1, 2, 3}).size() == 8 && permutations({1, 2, 3}).size() == 6);
    assert((combination_sum({2, 3, 6, 7}, 7) == vector<vector<int>>{{2, 2, 3}, {7}}));
    assert(generate_parens(3).size() == 5 && letter_combinations("23").size() == 9);
    assert(n_queens(4) == 2 && n_queens(8) == 92);
    assert(word_search({"ABCE", "SFCS", "ADEE"}, "ABCCED") && !word_search({"ABCE", "SFCS", "ADEE"}, "ABCB"));
    vector<string> sd{"53..7....", "6..195...", ".98....6.", "8...6...3", "4..8.3..1", "7...2...6", ".6....28.", "...419..5", "....8..79"};
    assert(solve_sudoku(sd) && sd[0] == "534678912");
    assert(popcount_kernighan(0b1011) == 3 && is_power_of_two(64) && !is_power_of_two(6));
    assert(single_number({4, 1, 2, 1, 2}) == 4 && reverse_bits(1) == 0x80000000u && missing_number({3, 0, 1}) == 2);
    assert(add_without_plus(17, 25) == 42 && add_without_plus(-5, 3) == -2 && (counting_bits(5) == vector<int>{0, 1, 1, 2, 1, 2}));
    Trie t; t.insert("bad"); t.insert("dad"); assert(t.search("bad") && !t.search("ba") && t.search(".ad") && t.search("b..") && t.starts_with("da"));
    assert((merge_intervals({{1, 3}, {2, 6}, {8, 10}, {15, 18}}) == vector<pair<int, int>>{{1, 6}, {8, 10}, {15, 18}}));
    assert(min_meeting_rooms({{0, 30}, {5, 10}, {15, 20}}) == 2 && erase_overlap({{1, 2}, {2, 3}, {3, 4}, {1, 3}}) == 1);
    assert(can_jump({2, 3, 1, 1, 4}) && !can_jump({3, 2, 1, 0, 4}));
    assert(gas_station({1, 2, 3, 4, 5}, {3, 4, 5, 1, 2}) == 3 && candy({1, 0, 2}) == 5);
    puts("08 backtracking/bits/tries/intervals: all tests passed");
}
