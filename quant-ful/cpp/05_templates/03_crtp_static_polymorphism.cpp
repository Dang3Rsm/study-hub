// =====================================================================
// 03_crtp_static_polymorphism.cpp — LEVEL: Advanced (very common in HFT)
// CRTP: Curiously Recurring Template Pattern — class Derived : Base<Derived>.
// Base calls static_cast<Derived*>(this)->impl() -> resolved at COMPILE time,
// fully inlinable, no vptr. Used for strategies, feed handlers, mixins.
// =====================================================================
#include <chrono>
#include <cstdio>

template <class Derived> class FeedHandler {
public:
    void on_packet(const char* data, int len) {
        // common logic: sequence check, stats, ...
        ++packets_;
        self().handle(data, len);                     // static dispatch
    }
    long packets() const { return packets_; }
private:
    Derived& self() { return static_cast<Derived&>(*this); }
    long packets_ = 0;
};

class NasdaqHandler : public FeedHandler<NasdaqHandler> {
public:
    void handle(const char* d, int len) { bytes += len + (d[0] == 'A'); }
    long bytes = 0;
};

// Mixin-style CRTP: add comparison operators from a single less-than
template <class D> struct Comparable {
    friend bool operator>(const D& a, const D& b) { return b < a; }
    friend bool operator<=(const D& a, const D& b) { return !(b < a); }
    friend bool operator>=(const D& a, const D& b) { return !(a < b); }
};
struct Px : Comparable<Px> { long t; friend bool operator<(const Px& a, const Px& b) { return a.t < b.t; } };

// C++23 "deducing this" replaces many CRTP uses:
//   struct Base { void on_packet(this auto& self, ...) { self.handle(...); } };

int main() {
    NasdaqHandler h;
    const char pkt[] = "A123456";
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < 100'000'000; ++i) h.on_packet(pkt, i & 7);
    auto ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count();
    std::printf("packets=%ld bytes=%ld  %.3f ns/packet (inlined)\n", h.packets(), h.bytes, ns / 1e8);
    std::printf("Px{2} > Px{1}: %d\n", Px{{}, 2} > Px{{}, 1});
}
