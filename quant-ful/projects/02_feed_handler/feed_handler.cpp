// =====================================================================
// Feed handler: mmap the capture file, decode each message (big-endian),
// check sequence numbers, maintain an order-level (L3) book keyed by order
// id, and derive top-of-book (BBO) per message. Reports throughput and
// per-message decode+apply latency.
//
// Note the feed gives us *other people's* orders: we don't match, we just
// apply Add/Execute/Cancel/Delete/Replace to reconstruct the book.
// =====================================================================
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fcntl.h>
#include <map>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>
#include "protocol.hpp"
using namespace qitch;

struct OrderInfo { std::uint32_t px; std::uint32_t qty; char side; };

class L3Book {
    std::unordered_map<std::uint64_t, OrderInfo> orders_;
    std::map<std::uint32_t, std::uint64_t, std::greater<>> bids_;   // px -> aggregate qty (L2 view)
    std::map<std::uint32_t, std::uint64_t> asks_;
    void level_add(char side, std::uint32_t px, std::int64_t dq) {
        if (side == 'B') { auto& v = bids_[px]; v += dq; if (!v) bids_.erase(px); }
        else { auto& v = asks_[px]; v += dq; if (!v) asks_.erase(px); }
    }
public:
    L3Book() { orders_.reserve(1 << 20); }
    void add(std::uint64_t id, char side, std::uint32_t qty, std::uint32_t px) { orders_[id] = {px, qty, side}; level_add(side, px, qty); }
    void reduce(std::uint64_t id, std::uint32_t q) {
        auto it = orders_.find(id); if (it == orders_.end()) return;
        level_add(it->second.side, it->second.px, -std::int64_t(q));
        if ((it->second.qty -= q) == 0) orders_.erase(it);
    }
    void remove(std::uint64_t id) { auto it = orders_.find(id); if (it == orders_.end()) return; reduce(id, it->second.qty); }
    void replace(std::uint64_t old_id, std::uint64_t new_id, std::uint32_t qty, std::uint32_t px) {
        auto it = orders_.find(old_id); if (it == orders_.end()) return; char s = it->second.side; remove(old_id); add(new_id, s, qty, px);
    }
    std::uint32_t bid() const { return bids_.empty() ? 0 : bids_.begin()->first; }
    std::uint32_t ask() const { return asks_.empty() ? 0 : asks_.begin()->first; }
    std::size_t size() const { return orders_.size(); }
};

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "feed.bin";
    int fd = open(path, O_RDONLY); if (fd < 0) { std::perror("open"); return 1; }
    struct stat st; fstat(fd, &st);
    const char* p = static_cast<const char*>(mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0));
    const char* end = p + st.st_size;

    L3Book book; std::uint64_t expect_seq = 1, msgs = 0, gaps = 0, bbo_changes = 0, counts[256] = {};
    std::uint32_t last_bid = 0, last_ask = 0;
    std::vector<std::uint32_t> lat; lat.reserve(st.st_size / 20);
    auto t0 = std::chrono::steady_clock::now();
    while (p + 2 <= end) {
        auto a = std::chrono::steady_clock::now();
        std::uint16_t len = be16(load<std::uint16_t>(p)); p += 2;
        Header h = load<Header>(p);
        std::uint64_t seq = be64(h.seq);
        if (seq != expect_seq) [[unlikely]] { ++gaps; }
        expect_seq = seq + 1;
        switch (h.type) {   // dense switch -> jump table
            case 'A': { auto m = load<AddOrder>(p); book.add(be64(m.id), m.side, be32(m.qty), be32(m.px)); break; }
            case 'E': { auto m = load<Executed>(p); book.reduce(be64(m.id), be32(m.qty)); break; }
            case 'X': { auto m = load<Cancel>(p); book.reduce(be64(m.id), be32(m.qty)); break; }
            case 'D': { auto m = load<Delete>(p); book.remove(be64(m.id)); break; }
            case 'U': { auto m = load<Replace>(p); book.replace(be64(m.old_id), be64(m.new_id), be32(m.qty), be32(m.px)); break; }
            default: break;   // unknown types must be skipped using len, never crash
        }
        ++counts[(unsigned char)h.type];
        p += len; ++msgs;
        if (book.bid() != last_bid || book.ask() != last_ask) { ++bbo_changes; last_bid = book.bid(); last_ask = book.ask(); }
        lat.push_back(std::uint32_t(std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - a).count()));
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::sort(lat.begin(), lat.end()); auto n = lat.size();
    std::printf("messages=%lu gaps=%lu bbo_changes=%lu live_orders=%zu\n", (unsigned long)msgs, (unsigned long)gaps, (unsigned long)bbo_changes, book.size());
    std::printf("A=%lu E=%lu X=%lu D=%lu U=%lu\n", (unsigned long)counts['A'], (unsigned long)counts['E'], (unsigned long)counts['X'], (unsigned long)counts['D'], (unsigned long)counts['U']);
    std::printf("throughput %.1f M msg/s | latency p50=%u p99=%u p99.9=%u ns\n", msgs / secs / 1e6, lat[n / 2], lat[n * 99 / 100], lat[n * 999 / 1000]);
    std::printf("final BBO: %.4f / %.4f\n", last_bid / 1e4, last_ask / 1e4);
}
