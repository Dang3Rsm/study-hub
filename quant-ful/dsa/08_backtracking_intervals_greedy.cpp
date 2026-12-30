// DSA 08 — Backtracking (permutations, combinations, N-Queens, word search),
// intervals (merge, insert, meeting rooms), greedy (jump game, gas station)
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <functional>
#include <queue>
#include <string>
#include <vector>
using namespace std;

vector<vector<int>> permutations(vector<int> a) { vector<vector<int>> r; function<void(int)> go = [&](int i) { if (i == (int)a.size()) { r.push_back(a); return; }
    for (int j = i; j < (int)a.size(); ++j) { swap(a[i], a[j]); go(i + 1); swap(a[i], a[j]); } }; go(0); return r; }
vector<vector<int>> combination_sum(const vector<int>& c, int t) { vector<vector<int>> r; vector<int> cur;
    function<void(int, int)> go = [&](int i, int rem) { if (!rem) { r.push_back(cur); return; } for (int j = i; j < (int)c.size(); ++j) if (c[j] <= rem) { cur.push_back(c[j]); go(j, rem - c[j]); cur.pop_back(); } };
    go(0, t); return r; }
int n_queens(int n) { int cnt = 0; function<void(int, int, int, int)> go = [&](int row, int cols, int d1, int d2) { if (row == n) { ++cnt; return; }
    for (int avail = ~(cols | d1 | d2) & ((1 << n) - 1); avail; avail &= avail - 1) { int b = avail & -avail; go(row + 1, cols | b, (d1 | b) << 1, (d2 | b) >> 1); } };
    go(0, 0, 0, 0); return cnt; }   // bitmask backtracking

vector<pair<int, int>> merge_intervals(vector<pair<int, int>> v) { sort(v.begin(), v.end()); vector<pair<int, int>> r;
    for (auto& x : v) { if (r.empty() || r.back().second < x.first) r.push_back(x); else r.back().second = max(r.back().second, x.second); } return r; }
int min_rooms(vector<pair<int, int>> v) { sort(v.begin(), v.end()); priority_queue<int, vector<int>, greater<>> ends;
    for (auto& [s, e] : v) { if (!ends.empty() && ends.top() <= s) ends.pop(); ends.push(e); } return ends.size(); }
bool can_jump(const vector<int>& a) { int reach = 0; for (int i = 0; i < (int)a.size() && i <= reach; ++i) reach = max(reach, i + a[i]); return reach >= (int)a.size() - 1; }
int gas_station(const vector<int>& g, const vector<int>& c) { int tot = 0, cur = 0, start = 0; for (int i = 0; i < (int)g.size(); ++i) { tot += g[i] - c[i]; cur += g[i] - c[i]; if (cur < 0) { start = i + 1; cur = 0; } } return tot < 0 ? -1 : start; }

int main() {
    assert(permutations({1, 2, 3}).size() == 6);
    assert(combination_sum({2, 3, 6, 7}, 7).size() == 2);
    assert(n_queens(8) == 92);
    assert((merge_intervals({{1, 3}, {2, 6}, {8, 10}, {15, 18}}) == vector<pair<int, int>>{{1, 6}, {8, 10}, {15, 18}}));
    assert(min_rooms({{0, 30}, {5, 10}, {15, 20}}) == 2);
    assert(can_jump({2, 3, 1, 1, 4}) && !can_jump({3, 2, 1, 0, 4}));
    assert(gas_station({1, 2, 3, 4, 5}, {3, 4, 5, 1, 2}) == 3);
    puts("08 backtracking/intervals/greedy: all tests passed");
}
