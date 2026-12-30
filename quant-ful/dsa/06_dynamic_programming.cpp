// DSA 06 — Dynamic programming. Recipe: (1) define state, (2) recurrence,
// (3) base cases, (4) order of evaluation, (5) optimise memory.
// Includes the stock-trading DP family (k transactions, cooldown, fee) — asked
// by quant firms constantly.
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <string>
#include <vector>
using namespace std;

long climb(int n) { long a = 1, b = 1; while (n--) { long c = a + b; a = b; b = c; } return a; }
int coin_change(const vector<int>& coins, int amt) { vector<int> dp(amt + 1, INT_MAX); dp[0] = 0;
    for (int a = 1; a <= amt; ++a) for (int c : coins) if (c <= a && dp[a - c] != INT_MAX) dp[a] = min(dp[a], dp[a - c] + 1); return dp[amt] == INT_MAX ? -1 : dp[amt]; }
int knapsack(const vector<int>& w, const vector<int>& v, int W) { vector<int> dp(W + 1); for (size_t i = 0; i < w.size(); ++i) for (int c = W; c >= w[i]; --c) dp[c] = max(dp[c], dp[c - w[i]] + v[i]); return dp[W]; }
int lis(const vector<int>& a) { vector<int> t; for (int x : a) { auto it = lower_bound(t.begin(), t.end(), x); if (it == t.end()) t.push_back(x); else *it = x; } return t.size(); }  // O(n log n) patience
int lcs(const string& a, const string& b) { vector<vector<int>> d(a.size() + 1, vector<int>(b.size() + 1));
    for (size_t i = 1; i <= a.size(); ++i) for (size_t j = 1; j <= b.size(); ++j) d[i][j] = a[i - 1] == b[j - 1] ? d[i - 1][j - 1] + 1 : max(d[i - 1][j], d[i][j - 1]); return d[a.size()][b.size()]; }
int edit_distance(const string& a, const string& b) { vector<int> d(b.size() + 1); for (size_t j = 0; j <= b.size(); ++j) d[j] = j;
    for (size_t i = 1; i <= a.size(); ++i) { int prev = d[0]; d[0] = i; for (size_t j = 1; j <= b.size(); ++j) { int t = d[j]; d[j] = a[i - 1] == b[j - 1] ? prev : 1 + min({prev, d[j], d[j - 1]}); prev = t; } } return d[b.size()]; }
long unique_paths(int r, int c) { vector<long> d(c, 1); for (int i = 1; i < r; ++i) for (int j = 1; j < c; ++j) d[j] += d[j - 1]; return d[c - 1]; }
int house_robber(const vector<int>& a) { int take = 0, skip = 0; for (int x : a) { int t = skip + x; skip = max(skip, take); take = t; } return max(take, skip); }

// ---- Stock DP family. State machine: hold / not hold.
int stock_k(int k, const vector<int>& p) {   // at most k transactions
    vector<int> buy(k + 1, INT_MIN / 2), sell(k + 1, 0);
    for (int x : p) for (int j = 1; j <= k; ++j) { buy[j] = max(buy[j], sell[j - 1] - x); sell[j] = max(sell[j], buy[j] + x); }
    return sell[k];
}
int stock_cooldown(const vector<int>& p) { int hold = INT_MIN / 2, sold = 0, rest = 0;
    for (int x : p) { int ph = hold, ps = sold; hold = max(hold, rest - x); sold = ph + x; rest = max(rest, ps); } return max(sold, rest); }
int stock_fee(const vector<int>& p, int fee) { int cash = 0, hold = -p[0]; for (int x : p) { cash = max(cash, hold + x - fee); hold = max(hold, cash - x); } return cash; }

// Interval DP: burst balloons / matrix chain — O(n^3)
int matrix_chain(const vector<int>& d) { int n = d.size() - 1; vector<vector<int>> m(n, vector<int>(n));
    for (int len = 2; len <= n; ++len) for (int i = 0; i + len - 1 < n; ++i) { int j = i + len - 1; m[i][j] = INT_MAX; for (int k = i; k < j; ++k) m[i][j] = min(m[i][j], m[i][k] + m[k + 1][j] + d[i] * d[k + 1] * d[j + 1]); }
    return m[0][n - 1]; }
// Bitmask DP: TSP on small n
int tsp(const vector<vector<int>>& c) { int n = c.size(); vector<vector<int>> dp(1 << n, vector<int>(n, INT_MAX / 2)); dp[1][0] = 0;
    for (int m = 1; m < (1 << n); ++m) for (int u = 0; u < n; ++u) if (m >> u & 1) for (int v = 0; v < n; ++v) if (!(m >> v & 1)) dp[m | 1 << v][v] = min(dp[m | 1 << v][v], dp[m][u] + c[u][v]);
    int best = INT_MAX; for (int u = 0; u < n; ++u) best = min(best, dp[(1 << n) - 1][u] + c[u][0]); return best; }

int main() {
    assert(climb(5) == 8);
    assert(coin_change({1, 2, 5}, 11) == 3 && coin_change({2}, 3) == -1);
    assert(knapsack({1, 3, 4, 5}, {1, 4, 5, 7}, 7) == 9);
    assert(lis({10, 9, 2, 5, 3, 7, 101, 18}) == 4);
    assert(lcs("abcde", "ace") == 3 && edit_distance("horse", "ros") == 3);
    assert(unique_paths(3, 7) == 28 && house_robber({2, 7, 9, 3, 1}) == 12);
    assert(stock_k(2, {3, 3, 5, 0, 0, 3, 1, 4}) == 6);
    assert(stock_cooldown({1, 2, 3, 0, 2}) == 3 && stock_fee({1, 3, 2, 8, 4, 9}, 2) == 8);
    assert(matrix_chain({10, 30, 5, 60}) == 4500);
    assert(tsp({{0, 10, 15, 20}, {10, 0, 35, 25}, {15, 35, 0, 30}, {20, 25, 30, 0}}) == 80);
    puts("06 dynamic programming: all tests passed");
}
