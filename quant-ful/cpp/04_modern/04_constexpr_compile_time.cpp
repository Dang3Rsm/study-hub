// =====================================================================
// 04_constexpr_compile_time.cpp — LEVEL: Intermediate -> Advanced
// Move work from run time to compile time: constexpr, consteval, constinit,
// static_assert, if constexpr, lookup tables generated at compile time.
// =====================================================================
#include <array>
#include <cstdint>
#include <cstdio>

constexpr std::uint64_t pow10(int n) { std::uint64_t r = 1; while (n--) r *= 10; return r; }

// Compile-time table: powers of 10 for decimal formatting / price scaling
constexpr auto POW10 = [] {
    std::array<std::uint64_t, 19> t{};
    for (int i = 0; i < 19; ++i) t[i] = pow10(i);
    return t;
}();
static_assert(POW10[18] == 1'000'000'000'000'000'000ULL);

consteval int must_be_compile_time(int x) { return x * x; }  // C++20: ONLY at compile time
constinit int g_counter = must_be_compile_time(4);            // static init, no init-order fiasco

// CRC-like hash of string literal at compile time — e.g. switch on message type names
constexpr std::uint32_t fnv1a(const char* s) {
    std::uint32_t h = 2166136261u;
    while (*s) { h ^= static_cast<unsigned char>(*s++); h *= 16777619u; }
    return h;
}

template <class T> const char* describe(T) {
    if constexpr (sizeof(T) <= 4) return "small (branch removed at compile time)";
    else return "large";
}

const char* msg_kind(const char* tag) {
    switch (fnv1a(tag)) {
        case fnv1a("ADD"):    return "add order";
        case fnv1a("CANCEL"): return "cancel order";
        case fnv1a("TRADE"):  return "trade";
        default:              return "unknown";
    }
}

int main() {
    std::printf("POW10[6]=%llu g_counter=%d\n", (unsigned long long)POW10[6], g_counter);
    std::printf("%s / %s\n", describe(1), describe(1.0));
    std::printf("%s, %s\n", msg_kind("CANCEL"), msg_kind("FOO"));
    // Check the assembly: g++ -O2 -S -> the table is in .rodata, no loop at runtime.
}
