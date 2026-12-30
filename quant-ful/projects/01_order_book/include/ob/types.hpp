#pragma once
// Common types for both order book implementations.
#include <cstdint>
#include <vector>

namespace ob {

using OrderId = std::uint64_t;
using Price   = std::int64_t;   // integer ticks (never double!)
using Qty     = std::int64_t;

enum class Side : std::uint8_t { Buy, Sell };
enum class TimeInForce : std::uint8_t {
    GTC,   // Good-Till-Cancel: rest remainder on the book
    IOC,   // Immediate-Or-Cancel: match what you can, cancel the rest
    FOK    // Fill-Or-Kill: fill completely immediately or do nothing
};

struct Trade {
    OrderId taker, maker;
    Price px;          // trades execute at the MAKER's (resting) price
    Qty qty;
    bool operator==(const Trade&) const = default;
};

enum class Result : std::uint8_t { Ok, DuplicateId, UnknownId, InvalidQty, InvalidPrice, Killed };

inline constexpr Price NO_BID = INT64_MIN;
inline constexpr Price NO_ASK = INT64_MAX;

}  // namespace ob
