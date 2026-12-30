// =====================================================================
// 01_containers_complexity.cpp — LEVEL: Intermediate
// Know the complexity AND the memory layout of every container:
//
//  container        | layout                    | find      | insert         | notes
//  vector           | contiguous                | O(n)      | amortised O(1) end | cache king
//  deque            | chunked blocks            | O(n)      | O(1) both ends | no full realloc
//  list             | doubly linked nodes       | O(n)      | O(1) w/ iter   | cache hostile
//  map / set        | red-black tree nodes      | O(log n)  | O(log n)       | ordered
//  unordered_map    | buckets + linked nodes    | O(1) avg  | O(1) avg       | rehash spikes!
//  priority_queue   | binary heap over vector   | top O(1)  | O(log n)       |
//  flat_map (C++23) | sorted vectors            | O(log n)  | O(n)           | fast lookups
//
// In HFT: vectors/arrays dominate. std::map is OK for an order book price
// level index in toy systems; real ones use arrays indexed by price tick.
// =====================================================================
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <deque>
#include <list>
#include <map>
#include <numeric>
#include <queue>
#include <random>
#include <set>
#include <unordered_map>
#include <vector>

template <class F> double time_ms(F&& f) {
    auto t0 = std::chrono::steady_clock::now(); f();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

int main() {
    constexpr int N = 1'000'000;
    std::vector<int> vec(N); std::iota(vec.begin(), vec.end(), 0);
    std::list<int> lst(vec.begin(), vec.end());
    std::deque<int> dq(vec.begin(), vec.end());

    long long s = 0;
    std::printf("sum vector: %.2f ms\n", time_ms([&] { for (int x : vec) s += x; }));
    std::printf("sum deque : %.2f ms\n", time_ms([&] { for (int x : dq) s += x; }));
    std::printf("sum list  : %.2f ms  <- pointer chasing, cache misses\n", time_ms([&] { for (int x : lst) s += x; }));

    // map vs unordered_map lookups
    std::map<int, int> m; std::unordered_map<int, int> um; um.reserve(N);
    std::mt19937 rng(42); std::vector<int> keys(N);
    for (auto& k : keys) { k = int(rng()); m[k] = k; um[k] = k; }
    std::printf("map lookups          : %.2f ms\n", time_ms([&] { for (int k : keys) s += m.find(k)->second; }));
    std::printf("unordered_map lookups: %.2f ms\n", time_ms([&] { for (int k : keys) s += um.find(k)->second; }));

    // Sorted vector + binary search often beats map (contiguous!)
    std::vector<int> sorted = keys; std::sort(sorted.begin(), sorted.end());
    std::printf("sorted vec lower_bound: %.2f ms\n", time_ms([&] {
        for (int k : keys) s += *std::lower_bound(sorted.begin(), sorted.end(), k); }));

    // Ordered map API used in order books: bids descending, asks ascending
    std::map<long, long, std::greater<>> bids{{10100, 5}, {10099, 8}, {10102, 1}};
    std::map<long, long> asks{{10105, 3}, {10104, 7}};
    std::printf("best bid %ld x %ld, best ask %ld x %ld\n",
                bids.begin()->first, bids.begin()->second, asks.begin()->first, asks.begin()->second);

    // priority_queue: max-heap by default; min-heap with greater<>
    std::priority_queue<int, std::vector<int>, std::greater<>> minh;
    for (int x : {5, 1, 9, 3}) minh.push(x);
    std::printf("min-heap top=%d\n", minh.top());

    std::set<int> st{3, 1, 2};
    auto it = st.lower_bound(2);   // first >= 2
    std::printf("set lower_bound(2)=%d (s=%lld)\n", *it, s);
}
// EXERCISES: measure unordered_map rehash latency spikes when NOT reserving
// (record max single-insert time). This is why HFT uses open addressing tables.
