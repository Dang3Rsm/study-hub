#pragma once
// =====================================================================
// A simplified ITCH-like binary market-data protocol ("QITCH").
// Real NASDAQ TotalView-ITCH 5.0 is similar: length-prefixed, big-endian,
// fixed-layout messages identified by a 1-byte type.
//
//  'A' AddOrder      : type, seq(u64), ts_ns(u64), order_id(u64), side(char 'B'/'S'), qty(u32), px(u32)
//  'E' OrderExecuted : type, seq, ts, order_id, exec_qty(u32)
//  'X' OrderCancel   : type, seq, ts, order_id, cancel_qty(u32)   (partial cancel)
//  'D' OrderDelete   : type, seq, ts, order_id
//  'U' OrderReplace  : type, seq, ts, old_id, new_id(u64), qty(u32), px(u32)
// Each message on the wire is preceded by a u16 big-endian length.
// =====================================================================
#include <cstdint>
#include <cstring>

namespace qitch {

#pragma pack(push, 1)
struct Header   { char type; std::uint64_t seq; std::uint64_t ts; };
struct AddOrder { Header h; std::uint64_t id; char side; std::uint32_t qty; std::uint32_t px; };
struct Executed { Header h; std::uint64_t id; std::uint32_t qty; };
struct Cancel   { Header h; std::uint64_t id; std::uint32_t qty; };
struct Delete   { Header h; std::uint64_t id; };
struct Replace  { Header h; std::uint64_t old_id; std::uint64_t new_id; std::uint32_t qty; std::uint32_t px; };
#pragma pack(pop)

// Big-endian <-> host. __builtin_bswap compiles to a single BSWAP/MOVBE instruction.
inline std::uint16_t be16(std::uint16_t v) { return __builtin_bswap16(v); }
inline std::uint32_t be32(std::uint32_t v) { return __builtin_bswap32(v); }
inline std::uint64_t be64(std::uint64_t v) { return __builtin_bswap64(v); }

// Read a T from an unaligned buffer (safe: memcpy, no strict-aliasing UB)
template <class T> inline T load(const char* p) { T v; std::memcpy(&v, p, sizeof v); return v; }

}  // namespace qitch
