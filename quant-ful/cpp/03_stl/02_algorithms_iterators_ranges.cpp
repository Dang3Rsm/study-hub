// =====================================================================
// 02_algorithms_iterators_ranges.cpp — LEVEL: Intermediate
// <algorithm>/<numeric>/<ranges>: never hand-write what the STL gives you.
// Iterator categories: input < forward < bidirectional < random-access < contiguous
// =====================================================================
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <ranges>
#include <string>
#include <vector>

struct Trade { std::string sym; double px; int qty; long ts; };

int main() {
    std::vector<Trade> t{{"AAPL", 190.1, 100, 3}, {"MSFT", 410.2, 50, 1},
                         {"AAPL", 190.3, 200, 2}, {"GOOG", 140.0, 10, 4}};

    std::sort(t.begin(), t.end(), [](auto& a, auto& b) { return a.ts < b.ts; });
    // stable_sort keeps equal elements in order: needed for time priority!
    std::stable_sort(t.begin(), t.end(), [](auto& a, auto& b) { return a.sym < b.sym; });
    for (auto& x : t) std::printf("%s %.1f %d ts=%ld\n", x.sym.c_str(), x.px, x.qty, x.ts);

    auto notional = std::accumulate(t.begin(), t.end(), 0.0,
                                    [](double acc, const Trade& x) { return acc + x.px * x.qty; });
    std::printf("total notional %.1f\n", notional);

    auto n_aapl = std::count_if(t.begin(), t.end(), [](auto& x) { return x.sym == "AAPL"; });
    auto big = std::find_if(t.begin(), t.end(), [](auto& x) { return x.qty > 150; });
    auto [mn, mx] = std::minmax_element(t.begin(), t.end(), [](auto& a, auto& b) { return a.px < b.px; });
    std::printf("aapl trades=%td big=%s min=%.1f max=%.1f\n", n_aapl, big->sym.c_str(), mn->px, mx->px);

    // nth_element: O(n) selection — median / percentiles of latencies
    std::vector<int> lat{50, 12, 99, 33, 41, 7, 64, 28, 80};
    auto mid = lat.begin() + lat.size() / 2;
    std::nth_element(lat.begin(), mid, lat.end());
    std::printf("median latency=%d\n", *mid);

    // partial_sum = prefix sums (cumulative volume); adjacent_difference = returns
    std::vector<double> px{100, 101, 99, 102}, ret(px.size());
    std::adjacent_difference(px.begin(), px.end(), ret.begin());
    std::printf("diffs: "); for (size_t i = 1; i < ret.size(); ++i) std::printf("%.0f ", ret[i]); std::puts("");

    // C++20 ranges: lazy pipelines, no temporaries
    auto aapl_qty = t | std::views::filter([](auto& x) { return x.sym == "AAPL"; })
                      | std::views::transform([](auto& x) { return x.qty; });
    int tot = 0; for (int q : aapl_qty) tot += q;
    std::printf("aapl qty via ranges = %d\n", tot);

    std::ranges::sort(lat);
    auto it = std::ranges::lower_bound(lat, 40);
    std::printf("first latency >= 40: %d (binary search on sorted range)\n", *it);
}
