// Bitcask-style log-structured key-value store.
// On disk: an append-only log of records  [crc32 u32][key_len u32][val_len u32][flags u8][key][value]   (little-endian)
// In memory: hash index key -> (offset of value, length). Reads = 1 pread. Writes = 1 append (+ optional fsync).
// Recovery: scan the log, verify CRC per record, truncate a torn/corrupt tail. Compaction: rewrite live keys, atomic rename.
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>

namespace kv {

inline uint32_t crc32(const void* data, size_t n, uint32_t crc = 0) {   // table-driven CRC-32 (IEEE), same as zlib
    static const auto table = [] { std::array<uint32_t, 256> t{}; for (uint32_t i = 0; i < 256; ++i) { uint32_t c = i; for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[i] = c; } return t; }();
    crc = ~crc; auto p = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < n; ++i) crc = table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class Sync { None, EveryWrite };
struct Stats { uint64_t live_keys = 0, log_bytes = 0, dead_bytes = 0, recovered_truncated_bytes = 0; };

class Store {
    static constexpr size_t HDR = 13;   // crc(4) + klen(4) + vlen(4) + flags(1)
    static constexpr uint8_t TOMBSTONE = 1;
    struct Loc { uint64_t off; uint32_t len; uint32_t rec_size; };
    std::string path_; int fd_ = -1; uint64_t end_ = 0; Sync sync_; Stats st_;
    std::unordered_map<std::string, Loc> index_;

    static void put_u32(char* p, uint32_t v) { std::memcpy(p, &v, 4); }
    static uint32_t get_u32(const char* p) { uint32_t v; std::memcpy(&v, p, 4); return v; }
    void write_all(const char* p, size_t n, uint64_t off) {
        while (n) { ssize_t w = ::pwrite(fd_, p, n, (off_t)off); if (w < 0) throw std::runtime_error("pwrite failed"); p += w; n -= w; off += w; }
    }
    bool read_all(char* p, size_t n, uint64_t off) const {
        while (n) { ssize_t r = ::pread(fd_, p, n, (off_t)off); if (r <= 0) return false; p += r; n -= r; off += r; }
        return true;
    }
    std::vector<char> encode(std::string_view k, std::string_view v, uint8_t flags) const {
        std::vector<char> rec(HDR + k.size() + v.size());
        put_u32(&rec[4], (uint32_t)k.size()); put_u32(&rec[8], (uint32_t)v.size()); rec[12] = (char)flags;
        std::memcpy(&rec[HDR], k.data(), k.size());
        if (!v.empty()) std::memcpy(&rec[HDR + k.size()], v.data(), v.size());   // memcpy(dst, nullptr, 0) is UB: empty string_view has data()==nullptr
        put_u32(&rec[0], crc32(&rec[4], rec.size() - 4));
        return rec;
    }
    uint64_t append(std::string_view k, std::string_view v, uint8_t flags) {
        auto rec = encode(k, v, flags); uint64_t off = end_;
        write_all(rec.data(), rec.size(), off); end_ += rec.size(); st_.log_bytes = end_;
        if (sync_ == Sync::EveryWrite) ::fdatasync(fd_);
        return off;
    }
    void recover() {
        uint64_t off = 0; char h[HDR]; std::vector<char> buf;
        struct stat sb; ::fstat(fd_, &sb); const uint64_t size = (uint64_t)sb.st_size;
        while (off + HDR <= size && read_all(h, HDR, off)) {
            uint32_t crc = get_u32(h), kl = get_u32(h + 4), vl = get_u32(h + 8); uint8_t fl = (uint8_t)h[12];
            if ((uint64_t)kl + vl > size - off - HDR) break;                  // torn tail: lengths point past EOF
            buf.resize(HDR - 4 + kl + vl); std::memcpy(buf.data(), h + 4, HDR - 4);
            if (!read_all(buf.data() + HDR - 4, kl + vl, off + HDR)) break;
            if (crc32(buf.data(), buf.size()) != crc) break;                  // corrupt record: stop, everything after is suspect
            std::string key(buf.data() + HDR - 4, kl); uint32_t rs = HDR + kl + vl;
            if (auto it = index_.find(key); it != index_.end()) st_.dead_bytes += it->second.rec_size;
            if (fl & TOMBSTONE) { index_.erase(key); st_.dead_bytes += rs; }
            else index_[key] = Loc{off + HDR + kl, vl, rs};
            off += rs;
        }
        if (off < size) { st_.recovered_truncated_bytes = size - off; if (::ftruncate(fd_, (off_t)off) != 0) throw std::runtime_error("truncate failed"); }
        end_ = off; st_.log_bytes = end_;
    }
public:
    explicit Store(std::string path, Sync s = Sync::None) : path_(std::move(path)), sync_(s) {
        fd_ = ::open(path_.c_str(), O_RDWR | O_CREAT, 0644);
        if (fd_ < 0) throw std::runtime_error("open failed: " + path_);
        recover();
    }
    ~Store() { if (fd_ >= 0) ::close(fd_); }
    Store(const Store&) = delete; Store& operator=(const Store&) = delete;

    void put(std::string_view k, std::string_view v) {
        if (k.empty()) throw std::invalid_argument("empty key");
        uint64_t off = append(k, v, 0); uint32_t rs = HDR + k.size() + v.size();
        auto [it, inserted] = index_.try_emplace(std::string(k), Loc{off + HDR + k.size(), (uint32_t)v.size(), rs});
        if (!inserted) { st_.dead_bytes += it->second.rec_size; it->second = Loc{off + HDR + k.size(), (uint32_t)v.size(), rs}; }
    }
    std::optional<std::string> get(std::string_view k) const {
        auto it = index_.find(std::string(k)); if (it == index_.end()) return std::nullopt;
        std::string v(it->second.len, '\0');
        if (!read_all(v.data(), v.size(), it->second.off)) throw std::runtime_error("read failed");
        return v;
    }
    bool del(std::string_view k) {
        auto it = index_.find(std::string(k)); if (it == index_.end()) return false;
        st_.dead_bytes += it->second.rec_size; index_.erase(it);
        append(k, {}, TOMBSTONE); st_.dead_bytes += HDR + k.size();   // tombstone itself becomes garbage after compaction
        return true;
    }
    // Rewrite only live records into a new file, fsync it, then atomically rename over the old one (crash-safe:
    // at any instant either the old complete file or the new complete file is at `path_`).
    void compact() {
        std::string tmp = path_ + ".compact";
        int nfd = ::open(tmp.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0644); if (nfd < 0) throw std::runtime_error("open tmp failed");
        std::unordered_map<std::string, Loc> nidx; uint64_t noff = 0;
        for (auto& [k, loc] : index_) {
            std::string v = *get(k); auto rec = encode(k, v, 0);
            for (size_t done = 0; done < rec.size();) { ssize_t w = ::pwrite(nfd, rec.data() + done, rec.size() - done, (off_t)(noff + done)); if (w < 0) { ::close(nfd); throw std::runtime_error("compact write"); } done += w; }
            nidx[k] = Loc{noff + HDR + k.size(), (uint32_t)v.size(), (uint32_t)rec.size()}; noff += rec.size();
        }
        ::fsync(nfd);
        if (::rename(tmp.c_str(), path_.c_str()) != 0) { ::close(nfd); throw std::runtime_error("rename failed"); }
        ::close(fd_); fd_ = nfd; index_.swap(nidx); end_ = noff; st_.log_bytes = end_; st_.dead_bytes = 0;
    }
    void sync() { ::fdatasync(fd_); }
    Stats stats() const { Stats s = st_; s.live_keys = index_.size(); return s; }
    size_t size() const { return index_.size(); }
};

}  // namespace kv
