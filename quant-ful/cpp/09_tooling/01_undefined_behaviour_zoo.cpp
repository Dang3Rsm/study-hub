// =====================================================================
// 01_undefined_behaviour_zoo.cpp — LEVEL: Intermediate -> Advanced
// Run each case under sanitizers:
//   g++ -std=c++20 -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer 01_*.cpp -o ub
//   ./ub 1   ./ub 2 ...
// Data races need a separate build: -fsanitize=thread (can't combine with ASan)
// =====================================================================
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>

int main(int argc, char** argv) {
    int c = argc > 1 ? std::atoi(argv[1]) : 0;
    volatile int big = INT_MAX;
    switch (c) {
    case 1: { int x = big + 1; std::printf("signed overflow %d\n", x); break; }             // UBSan
    case 2: { int* p = new int[4]; p[4] = 1; delete[] p; break; }                         // ASan heap-buffer-overflow
    case 3: { int* p = new int(1); delete p; std::printf("%d\n", *p); break; }            // ASan heap-use-after-free
    case 4: { std::vector<int> v(3); std::printf("%d\n", v[10]); break; }                 // ASan (or _GLIBCXX_ASSERTIONS)
    case 5: { int* p = nullptr; std::printf("%d\n", *p); break; }                         // null deref -> SEGV
    case 6: { int s = 40; std::printf("%d\n", 1 << s); break; }                           // UBSan shift exponent
    case 7: { int counter = 0; std::thread a([&] { for (int i = 0; i < 1e5; ++i) ++counter; });
              std::thread b([&] { for (int i = 0; i < 1e5; ++i) ++counter; }); a.join(); b.join();
              std::printf("race %d (use -fsanitize=thread)\n", counter); break; }
    case 8: { std::vector<int> v{1, 2, 3}; for (int& x : v) if (x == 2) v.push_back(4); break; } // iterator invalidation
    default: std::puts("usage: ./ub N   (1..8)");
    }
}
