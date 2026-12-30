// =====================================================================
// 04_arrays_strings_vectors.cpp — LEVEL: Beginner
// GOALS: C arrays vs std::array vs std::vector; std::string vs string_view;
// reserve() vs resize(); iterator invalidation; parsing text (CSV ticks).
// =====================================================================
#include <array>
#include <charconv>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

// string_view: non-owning (pointer,len) view. Zero-copy parsing. Must not outlive data.
std::vector<std::string_view> split(std::string_view s, char delim) {
    std::vector<std::string_view> out;
    std::size_t start = 0;
    while (true) {
        auto pos = s.find(delim, start);
        out.push_back(s.substr(start, pos - start));
        if (pos == std::string_view::npos) break;
        start = pos + 1;
    }
    return out;
}

// from_chars: fastest, locale-independent, non-throwing number parse (C++17)
long long to_ll(std::string_view sv) {
    long long v = 0;
    std::from_chars(sv.data(), sv.data() + sv.size(), v);
    return v;
}

int main() {
    // C array: fixed size, decays to pointer, no bounds checking
    int c[3] = {1, 2, 3};
    // std::array: same layout/speed, but a real value type (copyable, .size())
    std::array<int, 3> a{1, 2, 3};
    std::cout << "sizeof c=" << sizeof c << " a.size()=" << a.size() << '\n';

    // vector: contiguous dynamic array. Growth is geometric (amortised O(1) push).
    std::vector<int> v;
    std::size_t last_cap = 0;
    for (int i = 0; i < 100; ++i) {
        v.push_back(i);
        if (v.capacity() != last_cap) {           // reallocation happened!
            std::cout << "realloc: size=" << v.size() << " cap=" << v.capacity() << '\n';
            last_cap = v.capacity();
        }
    }
    // Pre-size to avoid reallocations on hot path:
    std::vector<int> w;
    w.reserve(1000);   // capacity=1000, size=0
    std::vector<int> z(1000); // size=1000, value-initialised to 0 (resize)

    // ITERATOR INVALIDATION: push_back may reallocate -> old pointers dangle.
    std::vector<int> vv{1, 2, 3};
    int* first = &vv[0];
    vv.push_back(4); // may reallocate
    (void)first;     // *first is now potentially dangling — UB to read.

    // Erase-remove idiom (C++20 has std::erase_if)
    std::vector<int> e{1, 2, 3, 4, 5, 6};
    std::erase_if(e, [](int x) { return x % 2 == 0; });
    for (int x : e) std::cout << x << ' ';
    std::cout << '\n';

    // strings: SSO (small string optimisation) — short strings (<=15 chars in
    // libstdc++) live inside the object, no heap allocation.
    std::string sym = "AAPL";
    sym += ".O";
    std::cout << sym << " len=" << sym.size() << " find('.')=" << sym.find('.') << '\n';

    // Parse a tick line: "ts,symbol,price_ticks,qty"
    std::string line = "1700000000123,MSFT,3301250,200";
    auto f = split(line, ',');
    std::cout << "ts=" << to_ll(f[0]) << " sym=" << f[1]
              << " px=" << to_ll(f[2]) / 1e4 << " qty=" << to_ll(f[3]) << '\n';

    (void)c; (void)w; (void)z;
}
// EXERCISES
//  1. Parse a 1M-line CSV with getline+stringstream vs string_view+from_chars;
//     time both (std::chrono). Expect 5-20x difference.
//  2. Why is returning string_view to a local std::string a bug?
