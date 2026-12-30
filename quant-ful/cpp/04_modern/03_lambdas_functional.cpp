// =====================================================================
// 03_lambdas_functional.cpp — LEVEL: Intermediate
// Lambdas = compiler-generated closure classes with operator().
// Captures: [=] [&] [x] [&x] [this] [*this] init-capture [p = std::move(p)]
// generic lambdas (auto params), std::function (type erasure, may allocate!)
// vs templates (zero overhead). Callbacks are everywhere in trading engines.
// =====================================================================
#include <chrono>
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

template <class F> double bench(F&& f, int n) {
    auto t0 = std::chrono::steady_clock::now(); double s = 0;
    for (int i = 0; i < n; ++i) s += f(i);
    auto dt = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
    std::printf("    (sum=%g) ", s); return dt / n;
}

int main() {
    int threshold = 10;
    auto above = [threshold](int x) { return x > threshold; };   // copy capture
    threshold = 100;                                               // lambda still sees 10
    std::printf("above(50)=%d\n", above(50));

    int counter = 0;
    auto inc = [&counter] { ++counter; };                          // reference capture
    inc(); inc();
    std::printf("counter=%d\n", counter);

    auto up = std::make_unique<int>(7);
    auto owns = [p = std::move(up)] { return *p * 2; };            // init capture (move-only)
    std::printf("owns()=%d\n", owns());

    auto mutable_l = [n = 0]() mutable { return ++n; };            // mutable: modify own copy
    mutable_l(); std::printf("mutable second call=%d\n", mutable_l());

    auto generic = [](auto a, auto b) { return a + b; };            // template operator()
    std::printf("generic=%g\n", generic(1, 2.5));

    // Immediately-invoked lambda for complex const init
    const int table_size = [] { int s = 1; while (s < 1000) s <<= 1; return s; }();
    std::printf("table_size=%d\n", table_size);

    // std::function vs template: std::function erases the type -> indirect call,
    // and if the closure is bigger than the small buffer (~16B) it HEAP ALLOCATES.
    std::function<double(int)> fn = [](int i) { return i * 0.5; };
    auto lam = [](int i) { return i * 0.5; };
    constexpr int N = 100'000'000;
    std::printf("std::function: %.2f ns\n", bench(fn, N));
    std::printf("lambda       : %.2f ns\n", bench(lam, N));

    // Event handler registry pattern
    std::vector<std::function<void(double)>> on_price;
    on_price.push_back([](double p) { std::printf("  logger: %.2f\n", p); });
    on_price.push_back([&counter](double p) { if (p > 100) ++counter; });
    for (auto& h : on_price) h(101.5);
    std::printf("counter=%d\n", counter);
    // DANGER: [&] capture of locals in a callback that outlives the scope -> dangling.
}
