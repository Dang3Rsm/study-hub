// =====================================================================
// 03_custom_hash_comparators.cpp — LEVEL: Intermediate -> Advanced
// * Custom hash & equality for unordered containers
// * Strict weak ordering: comparator rules (irreflexive, transitive) — breaking
//   them in std::sort is UB and can crash!
// * Transparent comparators (heterogeneous lookup: find string_view in set<string>)
// * Writing a tiny open-addressing hash map (what HFT shops actually do)
// =====================================================================
#include <cstdint>
#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Key { std::uint32_t venue; std::uint64_t order_id; bool operator==(const Key&) const = default; };
struct KeyHash {
    std::size_t operator()(const Key& k) const noexcept {
        // combine: boost-style hash_combine
        std::size_t h = std::hash<std::uint64_t>{}(k.order_id);
        h ^= std::hash<std::uint32_t>{}(k.venue) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        return h;
    }
};

// Linear-probing open addressing map with power-of-two capacity, no deletion
// (tombstones omitted for brevity). Contiguous, no per-node allocation.
template <class V> class FlatMap {
    struct Slot { std::uint64_t key; V val; bool used; };
    std::vector<Slot> s_; std::size_t mask_, n_ = 0;
    static std::uint64_t mix(std::uint64_t x) {   // splitmix64 finaliser: good bit diffusion
        x ^= x >> 30; x *= 0xbf58476d1ce4e5b9ULL; x ^= x >> 27; x *= 0x94d049bb133111ebULL; return x ^ (x >> 31);
    }
public:
    explicit FlatMap(std::size_t pow2cap) : s_(pow2cap), mask_(pow2cap - 1) {}
    V* find(std::uint64_t k) {
        for (std::size_t i = mix(k) & mask_;; i = (i + 1) & mask_) {
            if (!s_[i].used) return nullptr;
            if (s_[i].key == k) return &s_[i].val;
        }
    }
    bool insert(std::uint64_t k, V v) {
        if ((n_ + 1) * 2 > s_.size()) return false;   // keep load factor <= 0.5, no rehash on hot path
        for (std::size_t i = mix(k) & mask_;; i = (i + 1) & mask_) {
            if (!s_[i].used) { s_[i] = {k, v, true}; ++n_; return true; }
            if (s_[i].key == k) { s_[i].val = v; return true; }
        }
    }
};

int main() {
    std::unordered_map<Key, double, KeyHash> live;
    live[{1, 1001}] = 99.5;
    std::printf("found=%g\n", live.at({1, 1001}));

    // Transparent comparator: std::less<> enables find(string_view) w/o constructing std::string
    std::set<std::string, std::less<>> syms{"AAPL", "MSFT"};
    std::string_view probe = "MSFT";
    std::printf("has MSFT: %d\n", syms.find(probe) != syms.end());

    // BAD comparator: a <= b (not irreflexive). std::sort may read out of bounds.
    // std::sort(v.begin(), v.end(), [](int a, int b){ return a <= b; });  // NEVER

    FlatMap<int> fm(1024);
    for (std::uint64_t i = 0; i < 300; ++i) fm.insert(i * 7919, int(i));
    std::printf("flatmap find(7919*42)=%d, find(1)=%p\n", *fm.find(7919 * 42), (void*)fm.find(1));
}
// EXERCISE: add erase with backward-shift deletion (no tombstones). Benchmark
// vs std::unordered_map for 1M random lookups.
