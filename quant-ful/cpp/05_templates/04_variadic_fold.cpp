// =====================================================================
// 04_variadic_fold.cpp — LEVEL: Advanced
// Parameter packs, sizeof..., fold expressions (C++17), recursive
// unpacking, tuple & index_sequence. Used for: type-safe logging, message
// builders, compile-time dispatch tables.
// =====================================================================
#include <cstdio>
#include <tuple>
#include <utility>

template <class... Ts> auto sum(Ts... xs) { return (xs + ... + 0); }           // right fold
template <class... Ts> constexpr std::size_t count(Ts...) { return sizeof...(Ts); }
template <class... Ts> bool all_positive(Ts... xs) { return ((xs > 0) && ...); }

void print_one(int x);
void print_one(double x);
void print_one(const char* s);
// Print each with a comma: fold over comma operator
template <class... Ts> void log(const Ts&... xs) {
    int i = 0;
    ((std::printf(i++ ? ", " : "[LOG] "), print_one(xs)), ...);
    std::puts("");
}
void print_one(int x) { std::printf("%d", x); }
void print_one(double x) { std::printf("%.4f", x); }
void print_one(const char* s) { std::printf("%s", s); }

// Iterate a tuple at compile time
template <class Tuple, std::size_t... I>
void print_tuple_impl(const Tuple& t, std::index_sequence<I...>) { log(std::get<I>(t)...); }
template <class... Ts> void print_tuple(const std::tuple<Ts...>& t) {
    print_tuple_impl(t, std::index_sequence_for<Ts...>{});
}

// Type list size & membership
template <class T, class... Ts> constexpr bool contains = (std::is_same_v<T, Ts> || ...);

int main() {
    std::printf("sum=%d count=%zu\n", sum(1, 2, 3, 4), count(1, 2, 3, 4));
    std::printf("all_positive=%d\n", all_positive(1, 2.0, 3L));
    log("order", 42, 101.25);
    print_tuple(std::make_tuple("tuple", 7, 3.14));
    static_assert(contains<int, char, int, double>);
}
