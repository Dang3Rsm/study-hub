// DSA 06 — Graphs: BFS/DFS, grids, topological sort, union-find, shortest paths, MST, bridges
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <functional>
#include <map>
#include <numeric>
#include <queue>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
using namespace std;

int num_islands(vector<string> g) {
    int R = g.size(), C = g[0].size(), n = 0;
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) {
        if (g[r][c] != '1') continue;
        ++n; queue<pair<int, int>> q; q.push({r, c}); g[r][c] = '0';   // BFS avoids deep recursion on big grids
        while (!q.empty()) {
            auto [x, y] = q.front(); q.pop();
            int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
            for (int d = 0; d < 4; ++d) { int nx = x + dx[d], ny = y + dy[d]; if (nx >= 0 && ny >= 0 && nx < R && ny < C && g[nx][ny] == '1') { g[nx][ny] = '0'; q.push({nx, ny}); } }
        }
    }
    return n;
}
// Multi-source BFS: minutes until all oranges rot
int oranges_rotting(vector<vector<int>> g) {
    int R = g.size(), C = g[0].size(), fresh = 0, mins = 0; queue<pair<int, int>> q;
    for (int r = 0; r < R; ++r) for (int c = 0; c < C; ++c) { if (g[r][c] == 2) q.push({r, c}); else if (g[r][c] == 1) ++fresh; }
    int dx[] = {1, -1, 0, 0}, dy[] = {0, 0, 1, -1};
    while (!q.empty() && fresh) {
        for (int k = q.size(); k--;) { auto [x, y] = q.front(); q.pop();
            for (int d = 0; d < 4; ++d) { int nx = x + dx[d], ny = y + dy[d]; if (nx >= 0 && ny >= 0 && nx < R && ny < C && g[nx][ny] == 1) { g[nx][ny] = 2; --fresh; q.push({nx, ny}); } } }
        ++mins;
    }
    return fresh ? -1 : mins;
}
// Course schedule (Kahn's topological sort). Empty result => cycle
vector<int> course_order(int n, const vector<pair<int, int>>& prereq) {   // (course, needs)
    vector<vector<int>> adj(n); vector<int> indeg(n), order;
    for (auto [c, p] : prereq) { adj[p].push_back(c); ++indeg[c]; }
    queue<int> q; for (int i = 0; i < n; ++i) if (!indeg[i]) q.push(i);
    while (!q.empty()) { int u = q.front(); q.pop(); order.push_back(u); for (int v : adj[u]) if (!--indeg[v]) q.push(v); }
    return (int)order.size() == n ? order : vector<int>{};
}
// Cycle detection in a directed graph with DFS colours (0 white, 1 grey, 2 black)
bool has_cycle_directed(int n, const vector<pair<int, int>>& edges) {
    vector<vector<int>> adj(n); for (auto [u, v] : edges) adj[u].push_back(v);
    vector<int> col(n);
    function<bool(int)> dfs = [&](int u) { col[u] = 1; for (int v : adj[u]) { if (col[v] == 1 || (col[v] == 0 && dfs(v))) return true; } col[u] = 2; return false; };
    for (int i = 0; i < n; ++i) if (!col[i] && dfs(i)) return true;
    return false;
}
// Word ladder: BFS over implicit graph
int ladder_length(const string& b, const string& e, const vector<string>& words) {
    unordered_set<string> dict(words.begin(), words.end()); if (!dict.count(e)) return 0;
    queue<pair<string, int>> q; q.push({b, 1}); dict.erase(b);
    while (!q.empty()) {
        auto [w, d] = q.front(); q.pop(); if (w == e) return d;
        for (size_t i = 0; i < w.size(); ++i) { string x = w; for (char c = 'a'; c <= 'z'; ++c) { x[i] = c; if (dict.erase(x)) q.push({x, d + 1}); } }
    }
    return 0;
}
// Clone graph (adjacency-list nodes) with hash map old->new
struct GNode { int val; vector<GNode*> nbrs; };
GNode* clone(GNode* n, unordered_map<GNode*, GNode*>& seen) {
    if (!n) return nullptr;
    if (seen.count(n)) return seen[n];
    GNode* c = new GNode{n->val, {}}; seen[n] = c;
    for (GNode* x : n->nbrs) c->nbrs.push_back(clone(x, seen));
    return c;
}
bool is_bipartite(const vector<vector<int>>& g) {
    vector<int> col(g.size(), -1);
    for (int s = 0; s < (int)g.size(); ++s) { if (col[s] != -1) continue; col[s] = 0; queue<int> q; q.push(s);
        while (!q.empty()) { int u = q.front(); q.pop(); for (int v : g[u]) { if (col[v] == -1) { col[v] = col[u] ^ 1; q.push(v); } else if (col[v] == col[u]) return false; } } }
    return true;
}
struct DSU {
    vector<int> p, r;
    explicit DSU(int n) : p(n), r(n) { iota(p.begin(), p.end(), 0); }
    int find(int x) { return p[x] == x ? x : p[x] = find(p[x]); }   // path compression
    bool unite(int a, int b) { a = find(a); b = find(b); if (a == b) return false; if (r[a] < r[b]) swap(a, b); p[b] = a; if (r[a] == r[b]) ++r[a]; return true; }
};
vector<int> redundant_connection(const vector<vector<int>>& edges) { DSU d(edges.size() + 1); for (auto& e : edges) if (!d.unite(e[0], e[1])) return e; return {}; }
// Dijkstra: network delay time (all nodes reached from k)
int network_delay(const vector<vector<int>>& times, int n, int k) {
    vector<vector<pair<int, int>>> adj(n + 1); for (auto& t : times) adj[t[0]].push_back({t[1], t[2]});
    vector<int> dist(n + 1, INT_MAX); dist[k] = 0; priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq; pq.push({0, k});
    while (!pq.empty()) { auto [d, u] = pq.top(); pq.pop(); if (d > dist[u]) continue; for (auto [v, w] : adj[u]) if (d + w < dist[v]) { dist[v] = d + w; pq.push({dist[v], v}); } }
    int m = *max_element(dist.begin() + 1, dist.end()); return m == INT_MAX ? -1 : m;
}
// Cheapest flights within K stops: Bellman-Ford limited to K+1 rounds
int cheapest_flight(int n, const vector<vector<int>>& flights, int src, int dst, int k) {
    vector<int> d(n, INT_MAX); d[src] = 0;
    for (int i = 0; i <= k; ++i) { auto nd = d; for (auto& f : flights) if (d[f[0]] != INT_MAX) nd[f[1]] = min(nd[f[1]], d[f[0]] + f[2]); d = nd; }
    return d[dst] == INT_MAX ? -1 : d[dst];
}
// Alien dictionary: derive order from adjacent words, topo sort
string alien_order(const vector<string>& words) {
    map<char, set<char>> adj; map<char, int> indeg; for (auto& w : words) for (char c : w) indeg[c];
    for (size_t i = 0; i + 1 < words.size(); ++i) {
        const string &a = words[i], &b = words[i + 1]; size_t j = 0;
        while (j < a.size() && j < b.size() && a[j] == b[j]) ++j;
        if (j == b.size() && a.size() > b.size()) return "";   // invalid: prefix after longer word
        if (j < a.size() && j < b.size() && adj[a[j]].insert(b[j]).second) ++indeg[b[j]];
    }
    queue<char> q; for (auto [c, d] : indeg) if (!d) q.push(c);
    string out; while (!q.empty()) { char c = q.front(); q.pop(); out += c; for (char x : adj[c]) if (!--indeg[x]) q.push(x); }
    return out.size() == indeg.size() ? out : "";
}
// Prim's MST: min cost to connect points (Manhattan distance), O(n^2)
int min_cost_connect(const vector<pair<int, int>>& p) {
    int n = p.size(), cost = 0; vector<int> d(n, INT_MAX); vector<bool> in(n); d[0] = 0;
    for (int it = 0; it < n; ++it) { int u = -1; for (int i = 0; i < n; ++i) if (!in[i] && (u < 0 || d[i] < d[u])) u = i;
        in[u] = true; cost += d[u]; for (int v = 0; v < n; ++v) if (!in[v]) d[v] = min(d[v], abs(p[u].first - p[v].first) + abs(p[u].second - p[v].second)); }
    return cost;
}
// Tarjan's bridges (critical connections in a network)
vector<pair<int, int>> bridges(int n, const vector<pair<int, int>>& edges) {
    vector<vector<int>> adj(n); for (auto [u, v] : edges) { adj[u].push_back(v); adj[v].push_back(u); }
    vector<int> tin(n, -1), low(n); int timer = 0; vector<pair<int, int>> out;
    function<void(int, int)> dfs = [&](int u, int parent) { tin[u] = low[u] = timer++;
        for (int v : adj[u]) { if (v == parent) continue; if (tin[v] != -1) low[u] = min(low[u], tin[v]); else { dfs(v, u); low[u] = min(low[u], low[v]); if (low[v] > tin[u]) out.push_back({min(u, v), max(u, v)}); } } };
    for (int i = 0; i < n; ++i) if (tin[i] == -1) dfs(i, -1);
    return out;
}

int main() {
    assert(num_islands({"11000", "11000", "00100", "00011"}) == 3);
    assert(oranges_rotting({{2, 1, 1}, {1, 1, 0}, {0, 1, 1}}) == 4 && oranges_rotting({{2, 1, 1}, {0, 1, 1}, {1, 0, 1}}) == -1);
    auto ord = course_order(4, {{1, 0}, {2, 0}, {3, 1}, {3, 2}}); assert(ord.size() == 4 && ord[0] == 0 && ord[3] == 3);
    assert(course_order(2, {{1, 0}, {0, 1}}).empty());
    assert(has_cycle_directed(3, {{0, 1}, {1, 2}, {2, 0}}) && !has_cycle_directed(3, {{0, 1}, {1, 2}}));
    assert(ladder_length("hit", "cog", {"hot", "dot", "dog", "lot", "log", "cog"}) == 5);
    GNode a{1, {}}, b{2, {}}; a.nbrs = {&b}; b.nbrs = {&a}; unordered_map<GNode*, GNode*> seen; GNode* c = clone(&a, seen);
    assert(c != &a && c->nbrs[0]->val == 2 && c->nbrs[0]->nbrs[0] == c);
    assert(is_bipartite({{1, 3}, {0, 2}, {1, 3}, {0, 2}}) && !is_bipartite({{1, 2, 3}, {0, 2}, {0, 1, 3}, {0, 2}}));
    assert((redundant_connection({{1, 2}, {1, 3}, {2, 3}}) == vector<int>{2, 3}));
    assert(network_delay({{2, 1, 1}, {2, 3, 1}, {3, 4, 1}}, 4, 2) == 2);
    assert(cheapest_flight(4, {{0, 1, 100}, {1, 2, 100}, {2, 0, 100}, {1, 3, 600}, {2, 3, 200}}, 0, 3, 1) == 700);
    assert(alien_order({"wrt", "wrf", "er", "ett", "rftt"}) == "wertf");
    assert(min_cost_connect({{0, 0}, {2, 2}, {3, 10}, {5, 2}, {7, 0}}) == 20);
    assert((bridges(4, {{0, 1}, {1, 2}, {2, 0}, {1, 3}}) == vector<pair<int, int>>{{1, 3}}));
    puts("06 graphs: all tests passed");
}
