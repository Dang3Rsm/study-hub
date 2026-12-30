// DSA 07 — Dynamic programming. Recipe: (1) define state in words, (2) recurrence, (3) base cases,
// (4) order of evaluation, (5) answer location, (6) compress space if only previous row is used.
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <string>
#include <unordered_set>
#include <vector>
using namespace std;

int climb_stairs(int n) { int a = 1, b = 1; for (int i = 2; i <= n; ++i) { int c = a + b; a = b; b = c; } return b; }
int house_robber(const vector<int>& a) { int take = 0, skip = 0; for (int x : a) { int t = skip + x; skip = max(skip, take); take = t; } return max(take, skip); }
int house_robber_circular(const vector<int>& a) {
    if (a.size() == 1) return a[0];
    return max(house_robber(vector<int>(a.begin(), a.end() - 1)), house_robber(vector<int>(a.begin() + 1, a.end())));
}
int max_subarray(const vector<int>& a) { int best = a[0], cur = 0; for (int x : a) { cur = max(x, cur + x); best = max(best, cur); } return best; }   // Kadane
int max_product_subarray(const vector<int>& a) { int hi = a[0], lo = a[0], best = a[0];
    for (size_t i = 1; i < a.size(); ++i) { int x = a[i]; if (x < 0) swap(hi, lo); hi = max(x, hi * x); lo = min(x, lo * x); best = max(best, hi); } return best; }
int coin_change_min(const vector<int>& coins, int amt) {   // unbounded knapsack, min count
    vector<int> dp(amt + 1, INT_MAX); dp[0] = 0;
    for (int a = 1; a <= amt; ++a) for (int c : coins) if (c <= a && dp[a - c] != INT_MAX) dp[a] = min(dp[a], dp[a - c] + 1);
    return dp[amt] == INT_MAX ? -1 : dp[amt];
}
int coin_change_ways(const vector<int>& coins, int amt) {   // combinations: coins outer loop
    vector<long> dp(amt + 1); dp[0] = 1; for (int c : coins) for (int a = c; a <= amt; ++a) dp[a] += dp[a - c]; return dp[amt];
}
int knapsack01(const vector<int>& w, const vector<int>& v, int W) {   // iterate capacity downwards
    vector<int> dp(W + 1); for (size_t i = 0; i < w.size(); ++i) for (int c = W; c >= w[i]; --c) dp[c] = max(dp[c], dp[c - w[i]] + v[i]); return dp[W];
}
bool can_partition(const vector<int>& a) { int s = 0; for (int x : a) s += x; if (s % 2) return false;
    vector<bool> dp(s / 2 + 1); dp[0] = true; for (int x : a) for (int c = s / 2; c >= x; --c) dp[c] = dp[c] || dp[c - x]; return dp[s / 2]; }
int lis(const vector<int>& a) { vector<int> tails; for (int x : a) { auto it = lower_bound(tails.begin(), tails.end(), x); if (it == tails.end()) tails.push_back(x); else *it = x; } return tails.size(); }   // O(n log n)
int lcs(const string& a, const string& b) { vector<int> prev(b.size() + 1), cur(b.size() + 1);
    for (size_t i = 1; i <= a.size(); ++i) { for (size_t j = 1; j <= b.size(); ++j) cur[j] = a[i - 1] == b[j - 1] ? prev[j - 1] + 1 : max(prev[j], cur[j - 1]); swap(prev, cur); } return prev[b.size()]; }
int edit_distance(const string& a, const string& b) {
    vector<vector<int>> dp(a.size() + 1, vector<int>(b.size() + 1));
    for (size_t i = 0; i <= a.size(); ++i) dp[i][0] = i;
    for (size_t j = 0; j <= b.size(); ++j) dp[0][j] = j;
    for (size_t i = 1; i <= a.size(); ++i) for (size_t j = 1; j <= b.size(); ++j)
        dp[i][j] = a[i - 1] == b[j - 1] ? dp[i - 1][j - 1] : 1 + min({dp[i - 1][j], dp[i][j - 1], dp[i - 1][j - 1]});
    return dp[a.size()][b.size()];
}
bool word_break(const string& s, const vector<string>& words) { unordered_set<string> d(words.begin(), words.end()); vector<bool> dp(s.size() + 1); dp[0] = true;
    for (size_t i = 1; i <= s.size(); ++i) for (size_t j = 0; j < i && !dp[i]; ++j) dp[i] = dp[j] && d.count(s.substr(j, i - j));
    return dp[s.size()]; }
int decode_ways(const string& s) { int a = 1, b = s[0] != '0';   // a=dp[i-2], b=dp[i-1]
    for (size_t i = 1; i < s.size(); ++i) { int c = 0; if (s[i] != '0') c += b; int two = (s[i - 1] - '0') * 10 + (s[i] - '0'); if (s[i - 1] != '0' && two <= 26) c += a; a = b; b = c; } return b; }
int unique_paths_obstacles(const vector<vector<int>>& g) { vector<long> dp(g[0].size()); dp[0] = 1;
    for (auto& row : g) for (size_t j = 0; j < row.size(); ++j) { if (row[j]) dp[j] = 0; else if (j) dp[j] += dp[j - 1]; }
    return dp.back(); }
int min_path_sum(vector<vector<int>> g) { int R = g.size(), C = g[0].size();
    for (int i = 0; i < R; ++i) for (int j = 0; j < C; ++j) { if (!i && !j) continue; int up = i ? g[i - 1][j] : INT_MAX, lf = j ? g[i][j - 1] : INT_MAX; g[i][j] += min(up, lf); }
    return g[R - 1][C - 1]; }
int maximal_square(const vector<string>& m) { int R = m.size(), C = m[0].size(), best = 0; vector<vector<int>> dp(R + 1, vector<int>(C + 1));
    for (int i = 1; i <= R; ++i) for (int j = 1; j <= C; ++j) if (m[i - 1][j - 1] == '1') { dp[i][j] = 1 + min({dp[i - 1][j], dp[i][j - 1], dp[i - 1][j - 1]}); best = max(best, dp[i][j]); }
    return best * best; }
int longest_palindromic_subseq(const string& s) { int n = s.size(); vector<vector<int>> dp(n, vector<int>(n));
    for (int i = n - 1; i >= 0; --i) { dp[i][i] = 1; for (int j = i + 1; j < n; ++j) dp[i][j] = s[i] == s[j] ? dp[i + 1][j - 1] + 2 : max(dp[i + 1][j], dp[i][j - 1]); } return dp[0][n - 1]; }
int count_palindromic_substrings(const string& s) { int n = s.size(), c = 0; for (int ctr = 0; ctr < 2 * n - 1; ++ctr) { int l = ctr / 2, r = l + ctr % 2; while (l >= 0 && r < n && s[l] == s[r]) { ++c; --l; ++r; } } return c; }
// Interval DP: burst balloons, dp[l][r] = best for open interval (l, r)
int burst_balloons(vector<int> a) { a.insert(a.begin(), 1); a.push_back(1); int n = a.size(); vector<vector<int>> dp(n, vector<int>(n));
    for (int len = 2; len < n; ++len) for (int l = 0; l + len < n; ++l) { int r = l + len; for (int k = l + 1; k < r; ++k) dp[l][r] = max(dp[l][r], dp[l][k] + dp[k][r] + a[l] * a[k] * a[r]); }
    return dp[0][n - 1]; }
// Regex matching with '.' and '*'
bool regex_match(const string& s, const string& p) { int m = s.size(), n = p.size(); vector<vector<bool>> dp(m + 1, vector<bool>(n + 1)); dp[0][0] = true;
    for (int j = 2; j <= n; ++j) dp[0][j] = p[j - 1] == '*' && dp[0][j - 2];
    for (int i = 1; i <= m; ++i) for (int j = 1; j <= n; ++j) {
        if (p[j - 1] == '*') dp[i][j] = dp[i][j - 2] || ((p[j - 2] == '.' || p[j - 2] == s[i - 1]) && dp[i - 1][j]);
        else dp[i][j] = (p[j - 1] == '.' || p[j - 1] == s[i - 1]) && dp[i - 1][j - 1]; }
    return dp[m][n]; }
// Stock with cooldown: state machine DP (hold, sold, rest)
int stock_cooldown(const vector<int>& p) { int hold = INT_MIN / 2, sold = 0, rest = 0;
    for (int x : p) { int h = max(hold, rest - x), s = hold + x, r = max(rest, sold); hold = h; sold = s; rest = r; } return max(sold, rest); }
// Bitmask DP: travelling salesman on a small graph, O(2^n n^2)
int tsp(const vector<vector<int>>& d) { int n = d.size(); vector<vector<int>> dp(1 << n, vector<int>(n, INT_MAX / 2)); dp[1][0] = 0;
    for (int m = 1; m < (1 << n); ++m) for (int u = 0; u < n; ++u) if ((m >> u & 1) && dp[m][u] < INT_MAX / 2)
        for (int v = 0; v < n; ++v) if (!(m >> v & 1)) dp[m | 1 << v][v] = min(dp[m | 1 << v][v], dp[m][u] + d[u][v]);
    int best = INT_MAX; for (int u = 1; u < n; ++u) best = min(best, dp[(1 << n) - 1][u] + d[u][0]); return best; }

int main() {
    assert(climb_stairs(5) == 8 && house_robber({2, 7, 9, 3, 1}) == 12 && house_robber_circular({2, 3, 2}) == 3);
    assert(max_subarray({-2, 1, -3, 4, -1, 2, 1, -5, 4}) == 6 && max_product_subarray({2, 3, -2, 4}) == 6 && max_product_subarray({-2, 3, -4}) == 24);
    assert(coin_change_min({1, 2, 5}, 11) == 3 && coin_change_min({2}, 3) == -1 && coin_change_ways({1, 2, 5}, 5) == 4);
    assert(knapsack01({1, 3, 4, 5}, {1, 4, 5, 7}, 7) == 9 && can_partition({1, 5, 11, 5}) && !can_partition({1, 2, 3, 5}));
    assert(lis({10, 9, 2, 5, 3, 7, 101, 18}) == 4 && lcs("abcde", "ace") == 3 && edit_distance("horse", "ros") == 3);
    assert(word_break("leetcode", {"leet", "code"}) && !word_break("catsandog", {"cats", "dog", "sand", "and", "cat"}));
    assert(decode_ways("226") == 3 && decode_ways("06") == 0);
    assert(unique_paths_obstacles({{0, 0, 0}, {0, 1, 0}, {0, 0, 0}}) == 2 && min_path_sum({{1, 3, 1}, {1, 5, 1}, {4, 2, 1}}) == 7);
    assert(maximal_square({"10100", "10111", "11111", "10010"}) == 4);
    assert(longest_palindromic_subseq("bbbab") == 4 && count_palindromic_substrings("aaa") == 6);
    assert(burst_balloons({3, 1, 5, 8}) == 167);
    assert(regex_match("aab", "c*a*b") && !regex_match("mississippi", "mis*is*p*.") && regex_match("ab", ".*"));
    assert(stock_cooldown({1, 2, 3, 0, 2}) == 3);
    assert(tsp({{0, 10, 15, 20}, {10, 0, 35, 25}, {15, 35, 0, 30}, {20, 25, 30, 0}}) == 80);
    puts("07 dynamic programming: all tests passed");
}
