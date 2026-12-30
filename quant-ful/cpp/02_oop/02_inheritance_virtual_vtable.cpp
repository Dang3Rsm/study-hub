// =====================================================================
// 02_inheritance_virtual_vtable.cpp — LEVEL: Intermediate
// GOALS: inheritance, virtual functions, vtable/vptr, pure virtual / abstract,
// virtual destructor, override/final, object slicing, cost of virtual calls,
// and the low-latency alternative (CRTP — see 05_templates/03).
// =====================================================================
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>

struct Strategy {                          // abstract interface
    virtual ~Strategy() = default;         // VIRTUAL DTOR: required if deleting via base ptr
    virtual double on_tick(double px) = 0; // pure virtual
    virtual const char* name() const { return "base"; }
};

struct Momentum final : Strategy {         // final: no further derivation (enables devirtualisation)
    double last{0};
    double on_tick(double px) override { double s = px - last; last = px; return s; }
    const char* name() const override { return "momentum"; }
};

struct MeanRev : Strategy {
    double ema{0}, alpha{0.1};
    double on_tick(double px) override { ema += alpha * (px - ema); return ema - px; }
    const char* name() const override { return "meanrev"; }
};

// Every polymorphic object has a hidden vptr (8 bytes) -> points to its class's vtable.
struct NoVirt { double x; };
struct WithVirt { double x; virtual ~WithVirt() = default; };


int main() {
    std::printf("sizeof(NoVirt)=%zu sizeof(WithVirt)=%zu (+vptr)\n", sizeof(NoVirt), sizeof(WithVirt));

    std::vector<std::unique_ptr<Strategy>> strats;
    strats.push_back(std::make_unique<Momentum>());
    strats.push_back(std::make_unique<MeanRev>());
    for (auto& s : strats) std::printf("%s -> %.3f\n", s->name(), s->on_tick(100.0));

    // Cost of virtual dispatch: indirect call through vtable, blocks inlining,
    // possible branch-target mispredict. Usually ~1-3ns, but the real cost is
    // lost inlining/optimisation. Measure:
    constexpr int N = 50'000'000;
    Strategy* sp = strats[1].get();
    MeanRev direct;
    double acc = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; ++i) acc += sp->on_tick(i & 1023);
    auto t1 = std::chrono::steady_clock::now();
    for (int i = 0; i < N; ++i) acc += direct.on_tick(i & 1023);   // static call, inlinable
    auto t2 = std::chrono::steady_clock::now();
    auto ns = [](auto d) { return std::chrono::duration<double, std::nano>(d).count(); };
    std::printf("virtual: %.2f ns/call   direct: %.2f ns/call   (acc=%g)\n",
                ns(t1 - t0) / N, ns(t2 - t1) / N, acc);
    // NOTE: compilers can devirtualise when the dynamic type is provable.

    // Object slicing: copying Derived into Base by value drops derived part.
    struct B { int a = 1; virtual int f() { return a; } };
    struct D : B { int b = 2; int f() override { return a + b; } };
    D d; B sliced = d;     // sliced is a pure B now
    std::printf("d.f()=%d sliced.f()=%d\n", d.f(), sliced.f());
}
// INTERVIEW Qs
//  * Can you call a virtual function in a constructor? (yes, but it dispatches
//    to the class being constructed, not the derived one)
//  * Diamond problem & virtual inheritance.  * Where does vtable live? (rodata,
//    one per class)  * Why is virtual dtor needed?  * What is devirtualisation?
