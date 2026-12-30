// DSA 05 — Graphs: BFS, DFS, topo sort (Kahn), union-find, Dijkstra, Bellman-Ford
// (negative cycle == CURRENCY ARBITRAGE detection: weights = -log(rate)),
// Floyd-Warshall, MST (Kruskal), grid BFS / islands.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <numeric>
#include <queue>
#include <string>
#include <vector>
using namespace std;
using G = vector<vector<pair<int, double>>>;

vector<int> bfs_dist(const vector<vector<int>>& g, int s) { vector<int> d(g.size(), -1); queue<int> q; q.push(s); d[s] = 0;
    while (!q.empty()) { int u = q.front(); q.pop(); for (int v : g[u]) if (d[v] < 0) { d[v] = d[u] + 1; q.push(v); } } return d; }
vector<int> topo(const vector<vector<int>>& g) { vector<int> in(g.size()), r; for (auto& e : g) for (int v : e) ++in[v]; queue<int> q;
    for (int i = 0; i < (int)g.size(); ++i) if (!in[i]) q.push(i);
    while (!q.empty()) { int u = q.front(); q.pop(); r.push_back(u); for (int v : g[u]) if (!--in[v]) q.push(v); }
    return r.size() == g.size() ? r : vector<int>{};   // empty => cycle
}
struct DSU { vector<int> p, sz; explicit DSU(int n) : p(n), sz(n, 1) { iota(p.begin(), p.end(), 0); }
    int find(int x) { while (p[x] != x) x = p[x] = p[p[x]]; return x; }   // path halving
    bool unite(int a, int b) { a = find(a); b = find(b); if (a == b) return false; if (sz[a] < sz[b]) swap(a, b); p[b] = a; sz[a] += sz[b]; return true; } };
vector<double> dijkstra(const G& g, int s) { vector<double> d(g.size(), 1e18); using P = pair<double, int>; priority_queue<P, vector<P>, greater<>> pq; d[s] = 0; pq.push({0, s});
    while (!pq.empty()) { auto [du, u] = pq.top(); pq.pop(); if (du > d[u]) continue; for (auto [v, w] : g[u]) if (d[u] + w < d[v]) { d[v] = d[u] + w; pq.push({d[v], v}); } } return d; }
// Arbitrage: rates[i][j] = units of j per unit of i. Cycle with product > 1 <=> negative cycle in -log
bool has_arbitrage(const vector<vector<double>>& rates) { int n = rates.size(); vector<double> d(n, 0);
    for (int it = 0; it < n; ++it) { bool ch = false; for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v) if (u != v && rates[u][v] > 0) { double w = -log(rates[u][v]); if (d[u] + w < d[v] - 1e-12) { d[v] = d[u] + w; ch = true; } } if (!ch) return false; }
    return true; }
int num_islands(vector<string> g) { int R = g.size(), C = g[0].size(), n = 0; function<void(int, int)> dfs = [&](int r, int c) { if (r < 0 || c < 0 || r >= R || c >= C || g[r][c] != '1') return; g[r][c] = '0'; dfs(r + 1, c); dfs(r - 1, c); dfs(r, c + 1); dfs(r, c - 1); };
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) if (g[r][c] == '1') { ++n; dfs(r, c); } return n; }
double kruskal(int n, vector<tuple<double, int, int>> e) { sort(e.begin(), e.end()); DSU d(n); double w = 0; for (auto [c, a, b] : e) if (d.unite(a, b)) w += c; return w; }

int main() {
    vector<vector<int>> g{{1, 2}, {3}, {3}, {}}; auto d = bfs_dist(g, 0); assert(d[3] == 2);
    auto t = topo(g); assert(t.size() == 4 && t[0] == 0 && t[3] == 3);
    assert(topo({{1}, {0}}).empty());
    DSU u(5); u.unite(0, 1); u.unite(3, 4); assert(u.find(1) == u.find(0) && u.find(2) != u.find(3));
    G w(3); w[0] = {{1, 4}, {2, 1}}; w[2] = {{1, 2}}; assert(dijkstra(w, 0)[1] == 3);
    // USD, EUR, GBP
    vector<vector<double>> fair{{1, 0.9, 0.8}, {1 / 0.9, 1, 0.8 / 0.9}, {1 / 0.8, 0.9 / 0.8, 1}};
    auto arb = fair; arb[2][0] = 1.3;   // mispriced GBP->USD
    assert(!has_arbitrage(fair) && has_arbitrage(arb));
    assert(num_islands({"11000", "11000", "00100", "00011"}) == 3);
    assert(kruskal(4, {{1, 0, 1}, {2, 1, 2}, {5, 0, 2}, {1, 2, 3}}) == 4);
    puts("05 graphs (incl. FX arbitrage via Bellman-Ford): all tests passed");
}
