// Generates a synthetic QITCH binary file with a consistent order lifecycle.
// Usage: ./gen_feed out.bin 5000000
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>
#include "protocol.hpp"
using namespace qitch;

struct Live { std::uint64_t id; std::uint32_t qty; std::uint32_t px; bool buy; };

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "feed.bin";
    long n = argc > 2 ? std::atol(argv[2]) : 2'000'000;
    FILE* f = std::fopen(path, "wb");
    std::mt19937_64 rng(2024);
    std::vector<Live> live; std::uint64_t seq = 0, next_id = 1, ts = 34'200'000'000'000ULL;   // 09:30:00 in ns
    std::uint32_t mid = 100000;   // $10.0000 in 1e-4
    auto hdr = [&](char t) { Header h{t, be64(++seq), be64(ts += 1 + rng() % 2000)}; return h; };
    auto emit = [&](const void* m, std::uint16_t len) { std::uint16_t L = be16(len); std::fwrite(&L, 2, 1, f); std::fwrite(m, len, 1, f); };
    while ((long)seq < n) {
        if (rng() % 1000 == 0) {                                // slow random-walk drift of the "fair" mid
            mid += (rng() & 1) ? 5 : -5;
            // keep the book uncrossed: orders now on the wrong side of mid get deleted
            // (in reality they'd trade; we keep the generator simple)
            for (std::size_t k = 0; k < live.size();) {
                Live& o = live[k];
                if (o.buy ? o.px >= mid : o.px <= mid) { Delete m{hdr('D'), be64(o.id)}; emit(&m, sizeof m); live[k] = live.back(); live.pop_back(); }
                else ++k;
            }
        }
        int r = rng() % 100;
        if ((r < 45 && live.size() < 20000) || live.size() < 50) {   // cap keeps the book size stationary
            bool buy = rng() & 1; std::uint32_t px = buy ? mid - 1 - rng() % 20 : mid + 1 + rng() % 20;
            std::uint32_t q = 100 * (1 + rng() % 10);
            AddOrder m{hdr('A'), be64(next_id), buy ? 'B' : 'S', be32(q), be32(px)}; emit(&m, sizeof m);
            live.push_back({next_id++, q, px, buy});
        } else {
            std::size_t k = rng() % live.size(); Live& o = live[k];
            if (r < 60) {                       // execution (partial or full)
                std::uint32_t q = std::min<std::uint32_t>(o.qty, 100 * (1 + rng() % 3));
                Executed m{hdr('E'), be64(o.id), be32(q)}; emit(&m, sizeof m); o.qty -= q;
            } else if (r < 70) {                // partial cancel
                std::uint32_t q = o.qty > 100 ? 100 : o.qty;
                Cancel m{hdr('X'), be64(o.id), be32(q)}; emit(&m, sizeof m); o.qty -= q;
            } else if (r < 92) {                // delete
                Delete m{hdr('D'), be64(o.id)}; emit(&m, sizeof m); o.qty = 0;
            } else {                            // replace (new id, new price)
                std::uint32_t px = o.buy ? mid - 1 - rng() % 20 : mid + 1 + rng() % 20;   // stays on its side
                Replace m{hdr('U'), be64(o.id), be64(next_id), be32(o.qty), be32(px)}; emit(&m, sizeof m);
                o.id = next_id++; o.px = px;
            }
            if (o.qty == 0) { live[k] = live.back(); live.pop_back(); }
        }
    }
    std::fclose(f);
    std::printf("wrote %lu messages to %s\n", (unsigned long)seq, path);
}
