// =====================================================================
// 02_sfinae_concepts.cpp — LEVEL: Advanced
// Constraining templates. Old way: SFINAE (Substitution Failure Is Not An
// Error) via enable_if / void_t. New way (C++20): concepts & requires.
// Interviewers love asking you to explain both.
// =====================================================================
#include <concepts>
#include <cstdio>
#include <string>
#include <type_traits>
#include <vector>

// ---- SFINAE (C++11/14 style)
template <class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
const char* kind(T) { return "integral (SFINAE)"; }
template <class T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
const char* kind(T) { return "floating (SFINAE)"; }

// Detection idiom with void_t: does T have .size()?
template <class, class = void> struct has_size : std::false_type {};
template <class T> struct has_size<T, std::void_t<decltype(std::declval<T>().size())>> : std::true_type {};

// ---- Concepts (C++20)
template <class T> concept Numeric = std::integral<T> || std::floating_point<T>;

template <class T>
concept MarketDataHandler = requires(T h, double px, int qty) {
    { h.on_trade(px, qty) } -> std::same_as<void>;
    { h.name() } -> std::convertible_to<std::string>;
};

template <Numeric T> T twice(T x) { return x * 2; }
auto half(std::floating_point auto x) { return x / 2; }   // abbreviated template

struct Printer {
    void on_trade(double px, int q) { std::printf("  trade %.2f x %d\n", px, q); }
    std::string name() const { return "printer"; }
};
struct Bad { void on_trade(double) {} };

template <MarketDataHandler H> void dispatch(H& h) { std::printf("%s:\n", h.name().c_str()); h.on_trade(10.5, 3); }

int main() {
    std::printf("%s, %s\n", kind(1), kind(1.0));
    std::printf("has_size<vector>=%d has_size<int>=%d\n", has_size<std::vector<int>>::value, has_size<int>::value);
    std::printf("twice=%d half=%g\n", twice(21), half(5.0));
    Printer p; dispatch(p);
    static_assert(!MarketDataHandler<Bad>);
    // dispatch(Bad{});  // try it: concept error message is readable, SFINAE ones are not
}
