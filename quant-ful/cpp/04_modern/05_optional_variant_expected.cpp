// =====================================================================
// 05_optional_variant_expected.cpp — LEVEL: Intermediate
// Vocabulary types: optional (maybe value), variant (type-safe union, visited
// with std::visit — a vtable-free alternative to polymorphism for message
// types), expected (C++23: value or error, no exceptions on hot path).
// =====================================================================
#include <cstdio>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#if __has_include(<expected>)
#include <expected>
#endif

struct AddOrder { long id; char side; long px; int qty; };
struct Cancel   { long id; };
struct Trade    { long px; int qty; };
using Msg = std::variant<AddOrder, Cancel, Trade>;

template <class... Fs> struct overloaded : Fs... { using Fs::operator()...; };   // the "overloaded" idiom

std::optional<long> best_bid(const std::vector<long>& bids) {
    if (bids.empty()) return std::nullopt;
    return bids.front();
}

#if defined(__cpp_lib_expected)
enum class ParseErr { Empty, BadChar };
std::expected<int, ParseErr> parse_qty(const std::string& s) {
    if (s.empty()) return std::unexpected(ParseErr::Empty);
    int v = 0;
    for (char c : s) { if (c < '0' || c > '9') return std::unexpected(ParseErr::BadChar); v = v * 10 + (c - '0'); }
    return v;
}
#endif

int main() {
    auto bb = best_bid({});
    std::printf("best bid: %ld\n", bb.value_or(-1));

    std::vector<Msg> feed{AddOrder{1, 'B', 10100, 5}, Trade{10100, 2}, Cancel{1}};
    std::printf("sizeof(Msg)=%zu (largest alternative + index)\n", sizeof(Msg));
    for (const auto& m : feed)
        std::visit(overloaded{
            [](const AddOrder& a) { std::printf("ADD id=%ld %c %ld x %d\n", a.id, a.side, a.px, a.qty); },
            [](const Cancel& c)   { std::printf("CXL id=%ld\n", c.id); },
            [](const Trade& t)    { std::printf("TRD %ld x %d\n", t.px, t.qty); },
        }, m);

#if defined(__cpp_lib_expected)
    for (auto s : {"120", "", "1x"}) {
        auto r = parse_qty(s);
        if (r) std::printf("qty=%d\n", *r);
        else std::printf("parse error %d\n", int(r.error()));
    }
#endif
}
