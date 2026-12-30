// =====================================================================
// 01_object_layout_alignment.cpp — LEVEL: Intermediate -> Advanced
// Padding, alignment, alignas, offsetof, cache lines (64B on x86),
// field ordering to shrink structs, hot/cold splitting, AoS vs SoA.
// Every byte in a hot struct costs cache capacity.
// =====================================================================
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <new>
#include <vector>

struct Bad  { char a; double b; char c; int d; char e; };   // lots of padding
struct Good { double b; int d; char a; char c; char e; };   // sorted by size desc

struct alignas(64) CacheLineAligned { std::uint64_t counter; };

// Hot/cold split: keep frequently-touched fields together
struct OrderHot  { std::int64_t px; std::int32_t qty; std::uint32_t next_idx; };  // 16B: 4 per cache line
struct OrderCold { char account[16]; char client_tag[32]; std::uint64_t create_ts; };

// AoS (array of structs) vs SoA (struct of arrays)
struct TickAoS { double px; double qty; std::int64_t ts; std::int32_t venue; std::int32_t flags; };
struct TicksSoA { std::vector<double> px, qty; std::vector<std::int64_t> ts; };

int main() {
    std::printf("sizeof(Bad)=%zu sizeof(Good)=%zu\n", sizeof(Bad), sizeof(Good));
    std::printf("offsetof(Bad,b)=%zu offsetof(Bad,c)=%zu offsetof(Bad,d)=%zu\n",
                offsetof(Bad, b), offsetof(Bad, c), offsetof(Bad, d));
    std::printf("alignof(double)=%zu alignof(CacheLineAligned)=%zu sizeof=%zu\n",
                alignof(double), alignof(CacheLineAligned), sizeof(CacheLineAligned));
#ifdef __cpp_lib_hardware_interference_size
    std::printf("hardware_destructive_interference_size=%zu\n", std::hardware_destructive_interference_size);
#endif
    std::printf("sizeof(OrderHot)=%zu\n", sizeof(OrderHot));

    // AoS vs SoA: summing ONLY prices. AoS loads 32B per tick, uses 8.
    constexpr int N = 10'000'000;
    std::vector<TickAoS> aos(N, TickAoS{1.0, 2.0, 3, 4, 5});
    TicksSoA soa{std::vector<double>(N, 1.0), std::vector<double>(N, 2.0), std::vector<std::int64_t>(N, 3)};
    double s = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (auto& t : aos) s += t.px;
    auto t1 = std::chrono::steady_clock::now();
    for (double p : soa.px) s += p;
    auto t2 = std::chrono::steady_clock::now();
    auto ms = [](auto d) { return std::chrono::duration<double, std::milli>(d).count(); };
    std::printf("AoS sum: %.2f ms   SoA sum: %.2f ms  (s=%g) -> SoA is vectorisable & bandwidth-efficient\n",
                ms(t1 - t0), ms(t2 - t1), s);
}
// Tools: `pahole` (dwarves package) shows struct holes. -Wpadded warns.
