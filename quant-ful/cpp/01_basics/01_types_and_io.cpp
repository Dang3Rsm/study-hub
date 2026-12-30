// =====================================================================
// 01_types_and_io.cpp  —  LEVEL: Beginner
// Build: g++ -std=c++20 -Wall -Wextra -O0 -g 01_types_and_io.cpp -o t && ./t
//
// GOALS
//  * Fundamental types and their sizes (they are PLATFORM dependent!)
//  * Fixed-width integers (<cstdint>) — what every trading system uses
//  * Signed overflow = Undefined Behaviour (UB); unsigned wraps (mod 2^N)
//  * Floating point is NOT exact -> why prices are often stored as integers
//  * Implicit conversions & narrowing, brace-initialisation catches them
//
// QUANT-DEV NOTE
//  Exchange protocols (ITCH, OUCH, FIX/SBE) define fields as uint32/uint64/
//  int64 "price in 1e-4 units". You must know exact widths and endianness.
// =====================================================================
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <iomanip>
#include <limits>

int main() {
    // ---- 1. Sizes. sizeof gives bytes. On x86-64 Linux (LP64 model):
    //      char=1 short=2 int=4 long=8 long long=8 pointer=8
    std::cout << "sizeof(char)      = " << sizeof(char) << '\n'
              << "sizeof(short)     = " << sizeof(short) << '\n'
              << "sizeof(int)       = " << sizeof(int) << '\n'
              << "sizeof(long)      = " << sizeof(long) << "   (4 on Windows! LLP64)\n"
              << "sizeof(long long) = " << sizeof(long long) << '\n'
              << "sizeof(void*)     = " << sizeof(void*) << '\n'
              << "sizeof(float)     = " << sizeof(float) << '\n'
              << "sizeof(double)    = " << sizeof(double) << '\n'
              << "sizeof(bool)      = " << sizeof(bool) << "\n\n";

    // ---- 2. Fixed width. Prefer these in protocol structs.
    std::int8_t   a = -5;
    std::uint16_t b = 65535;
    std::int64_t  qty = 1'000'000;          // digit separators (C++14)
    std::uint64_t order_id = 0xDEADBEEFULL; // hex literal + ULL suffix
    std::cout << "int8 a=" << int(a)        // cast: int8_t prints as a char otherwise!
              << " uint16 b=" << b << " qty=" << qty
              << " order_id=" << order_id << "\n";

    // ---- 3. Limits
    std::cout << "int max = " << std::numeric_limits<int>::max()
              << ", int min = " << std::numeric_limits<int>::min() << '\n';

    // ---- 4. Unsigned wrap-around is DEFINED (modulo 2^N)
    std::uint32_t u = 0;
    u -= 1;
    std::cout << "0u - 1 = " << u << "  (wraps to 2^32-1)\n";
    // Classic bug: for (size_t i = v.size()-1; i >= 0; --i)  -> infinite loop!

    // Signed overflow is UNDEFINED BEHAVIOUR. The compiler may assume it
    // never happens and optimise accordingly. Never rely on it.
    // int x = INT_MAX; x + 1;   // UB  -> run with -fsanitize=undefined to catch

    // ---- 5. Floating point
    double p = 0.1 + 0.2;
    std::cout << std::setprecision(17) << "0.1 + 0.2 = " << p
              << "  == 0.3 ? " << std::boolalpha << (p == 0.3) << '\n';
    // Compare with tolerance, or avoid: store price as integer ticks.
    std::int64_t px_ticks = 1012345;   // 101.2345 with 4 implied decimals
    std::cout << "price ticks " << px_ticks << " => "
              << px_ticks / 10000 << '.' << std::setw(4) << std::setfill('0')
              << px_ticks % 10000 << '\n' << std::setfill(' ');

    // ---- 6. Narrowing conversions
    double d = 3.99;
    int truncated = static_cast<int>(d);     // explicit: 3 (truncation toward 0)
    // int bad{d};                           // ERROR: brace-init forbids narrowing
    std::cout << "static_cast<int>(3.99) = " << truncated << '\n';

    // Mixed signed/unsigned comparison trap:
    int neg = -1; unsigned pos = 1;
    std::cout << "(-1 < 1u) = " << (neg < pos)
              << "  <- -1 converted to unsigned 4294967295! (-Wsign-compare warns)\n";

    // ---- 7. printf is still common in low-latency logging (no iostream state)
    std::printf("printf: %d %lld %.4f %s\n", 42, (long long)qty, 101.2345, "ok");

    // ---- 8. Endianness: x86 is little-endian. Network byte order = big-endian.
    std::uint32_t x = 0x01020304;
    auto* bytes = reinterpret_cast<unsigned char*>(&x);
    std::printf("first byte in memory: %02x (%s-endian)\n", bytes[0],
                bytes[0] == 0x04 ? "little" : "big");
    return 0;
}
// EXERCISES
//  1. Write a function that safely adds two int64_t and reports overflow
//     (hint: __builtin_add_overflow or check against limits first).
//  2. Print a price stored as int64 ticks with variable number of decimals.
//  3. Compile with -fsanitize=undefined and trigger signed overflow. Read the msg.
