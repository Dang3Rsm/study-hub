// =====================================================================
// 01_value_categories_move.cpp — LEVEL: Intermediate -> Advanced
// lvalue / prvalue / xvalue; rvalue references T&&; std::move is just a
// cast; forwarding references (T&& in templates) + std::forward;
// reference collapsing; when move is NOT cheaper than copy.
// =====================================================================
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

void f(const std::string&) { std::puts("  f(const&)  <- lvalue"); }
void f(std::string&&)      { std::puts("  f(&&)       <- rvalue"); }

// Forwarding (universal) reference: T&& where T is deduced.
// Reference collapsing: & & -> &, & && -> &, && & -> &, && && -> &&
template <class T> void wrapper(T&& x) {
    f(std::forward<T>(x));     // preserves the value category of the argument
}
template <class T> void bad_wrapper(T&& x) {
    f(x);                      // named rvalue ref is an LVALUE! always calls const&
}

// "Sink" parameter: take by value then move — one overload handles both
struct Order { std::string sym; explicit Order(std::string s) : sym(std::move(s)) {} };

int main() {
    std::string s = "AAPL";
    std::puts("direct:");      f(s); f(std::string("MSFT")); f(std::move(s));
    std::puts("wrapper:");     wrapper(s); wrapper(std::string("X"));
    std::puts("bad_wrapper:"); bad_wrapper(std::string("X"));

    // std::move doesn't move. It's static_cast<T&&>. The move ctor does the work.
    std::string a = "a long string that will definitely be heap allocated, beyond SSO";
    std::string b = std::move(a);
    std::printf("after move: a='%s'(valid but unspecified) b.size=%zu\n", a.c_str(), b.size());

    // Moving a type that only contains ints/doubles == copying. Moving only
    // helps when the object OWNS a resource (heap ptr, fd ...).
    // Don't `return std::move(local);` -> it inhibits NRVO. (-Wpessimizing-move)

    std::vector<Order> v;
    v.reserve(2);
    v.emplace_back("GOOG");          // constructs in place: no temporary Order
    v.push_back(Order("TSLA"));      // constructs temp then moves it
    std::printf("v=%s,%s\n", v[0].sym.c_str(), v[1].sym.c_str());
}
// INTERVIEW: "What does std::move do?" "What is perfect forwarding?" "Why is
// a named rvalue reference an lvalue?" "emplace_back vs push_back?"
