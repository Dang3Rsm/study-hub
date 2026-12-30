// =====================================================================
// 05_type_traits_metaprogramming.cpp — LEVEL: Advanced
// <type_traits>, writing your own traits, compile-time recursion, tag
// dispatch, std::conditional, trivially-copyable checks (critical for
// memcpy-able wire structs & lock-free queues).
// =====================================================================
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>

// Compile-time factorial via template recursion (pre-constexpr style)
template <unsigned N> struct Fact { static constexpr unsigned long long value = N * Fact<N - 1>::value; };
template <> struct Fact<0> { static constexpr unsigned long long value = 1; };

// Choose smallest integer type able to hold N
template <std::uint64_t N> using SmallestUInt =
    std::conditional_t<(N <= 0xFF), std::uint8_t,
    std::conditional_t<(N <= 0xFFFF), std::uint16_t,
    std::conditional_t<(N <= 0xFFFFFFFF), std::uint32_t, std::uint64_t>>>;

// Wire message must be trivially copyable & standard layout to memcpy safely
#pragma pack(push, 1)
struct WireAdd { char type; std::uint64_t ts; std::uint64_t id; char side; std::uint32_t qty; std::int32_t px; };
#pragma pack(pop)
static_assert(std::is_trivially_copyable_v<WireAdd>);
static_assert(std::is_standard_layout_v<WireAdd>);
static_assert(sizeof(WireAdd) == 26, "packed: no padding");

// Generic serialize: memcpy only for trivially copyable types (tag dispatch)
template <class T> std::size_t serialize(const T& v, char* out, std::true_type) { std::memcpy(out, &v, sizeof v); return sizeof v; }
template <class T> std::size_t serialize(const T&, char*, std::false_type) { return 0; /* would need real serialiser */ }
template <class T> std::size_t serialize(const T& v, char* out) { return serialize(v, out, std::is_trivially_copyable<T>{}); }

// Remove cv-ref manually to understand how traits work
template <class T> struct my_remove_ref { using type = T; };
template <class T> struct my_remove_ref<T&> { using type = T; };
template <class T> struct my_remove_ref<T&&> { using type = T; };

int main() {
    std::printf("10! = %llu\n", Fact<10>::value);
    static_assert(std::is_same_v<SmallestUInt<200>, std::uint8_t>);
    static_assert(std::is_same_v<SmallestUInt<70000>, std::uint32_t>);
    static_assert(std::is_same_v<my_remove_ref<int&&>::type, int>);
    char buf[64];
    std::printf("serialize WireAdd -> %zu bytes, std::string -> %zu bytes\n",
                serialize(WireAdd{'A', 1, 2, 'B', 100, 10100}, buf), serialize(std::string("x"), buf));
}
