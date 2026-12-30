// =====================================================================
// 04_hot_path_techniques.cpp — LEVEL: Advanced
// Catalogue of low-latency coding techniques, each with a tiny example:
//  1. Pre-allocate everything; no new/malloc/std::string growth on hot path
//  2. No exceptions / no virtual on hot path; error codes, CRTP, variants
//  3. Avoid syscalls (no logging via write() — use async logger ring buffer)
//  4. Lookup tables instead of computation; integer math instead of double
//  5. Fast-path / slow-path split; [[gnu::cold]] for error handling
//  6. Warm the cache: run the hot path with fake data ("cache warming")
//  7. Avoid division (multiply by reciprocal, power-of-2 masks)
//  8. Prefetch (__builtin_prefetch) when access pattern is known
//  9. Branchless selection; bit tricks
// 10. Busy-polling instead of blocking (no context switch)
// =====================================================================
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

// (3) Async logger: hot thread memcpy's a fixed record into a ring; a
//     background thread formats & writes. Here just the record format.
struct LogRec { std::uint64_t tsc; std::uint16_t fmt_id; std::int64_t args[3]; };

// (5) Cold path out of line
[[gnu::cold, gnu::noinline]] void reject(const char* why) { std::fprintf(stderr, "reject: %s\n", why); }

// (4) Fast integer -> ascii with 2-digit lookup table (used in FIX encoders)
constexpr auto DIGITS = [] { std::array<char, 200> t{}; for (int i = 0; i < 100; ++i) { t[2 * i] = char('0' + i / 10); t[2 * i + 1] = char('0' + i % 10); } return t; }();
int u64_to_str(std::uint64_t v, char* out) {
    char buf[20]; int p = 20;
    while (v >= 100) { auto r = v % 100; v /= 100; p -= 2; std::memcpy(buf + p, &DIGITS[r * 2], 2); }
    if (v >= 10) { p -= 2; std::memcpy(buf + p, &DIGITS[v * 2], 2); } else buf[--p] = char('0' + v);
    std::memcpy(out, buf + p, 20 - p); return 20 - p;
}

// Risk check: branch-light, integer-only, inlined
struct Limits { std::int64_t max_qty, max_notional, pos_limit; };
inline bool risk_ok(const Limits& L, std::int64_t pos, std::int64_t qty, std::int64_t px_ticks) {
    bool ok = (qty <= L.max_qty) & (qty * px_ticks <= L.max_notional) & (pos + qty <= L.pos_limit) & (pos + qty >= -L.pos_limit);
    return ok;   // single branch at the call site instead of 4 (uses & not &&)
}

// (8) prefetch next order node while processing current one
struct Node { Node* next; std::int64_t qty; };
std::int64_t sum_list(Node* n) {
    std::int64_t s = 0;
    while (n) { __builtin_prefetch(n->next); s += n->qty; n = n->next; }
    return s;
}

int main() {
    char out[32]; int len = u64_to_str(1234567890123ULL, out); out[len] = 0;
    std::printf("u64_to_str: %s\n", out);
    Limits L{1000, 50'000'000'000, 5000};
    if (!risk_ok(L, 4900, 200, 1'000'000)) [[unlikely]] reject("position limit");
    Node c{nullptr, 3}, b{&c, 2}, a{&b, 1};
    std::printf("list sum=%lld sizeof(LogRec)=%zu\n", (long long)sum_list(&a), sizeof(LogRec));
    // (7) x % 1024 == x & 1023 for unsigned; x / 10 -> compiler uses multiply-high
}
