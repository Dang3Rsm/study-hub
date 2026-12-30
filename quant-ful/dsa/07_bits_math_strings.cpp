// DSA 07 — Bit manipulation, math (gcd, fast pow, modular, primes, reservoir
// sampling, random shuffle), strings (KMP, rolling hash). Quant firms love bits.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>
using namespace std;

int popcount(uint32_t x) { int c = 0; while (x) { x &= x - 1; ++c; } return c; }      // Kernighan: clears lowest set bit
bool is_pow2(uint64_t x) { return x && !(x & (x - 1)); }
uint64_t next_pow2(uint64_t x) { --x; x |= x >> 1; x |= x >> 2; x |= x >> 4; x |= x >> 8; x |= x >> 16; x |= x >> 32; return x + 1; }
int single_number(const vector<int>& a) { int r = 0; for (int x : a) r ^= x; return r; }   // every other appears twice
uint32_t reverse_bits(uint32_t x) { uint32_t r = 0; for (int i = 0; i < 32; ++i) { r = (r << 1) | (x & 1); x >>= 1; } return r; }
int lowest_bit_index(uint64_t x) { return __builtin_ctzll(x); }   // count trailing zeros (bitboard scanning)
vector<vector<int>> subsets(const vector<int>& a) { vector<vector<int>> r; for (int m = 0; m < (1 << a.size()); ++m) { r.emplace_back(); for (size_t i = 0; i < a.size(); ++i) if (m >> i & 1) r.back().push_back(a[i]); } return r; }

long gcd(long a, long b) { return b ? gcd(b, a % b) : a; }
uint64_t powmod(uint64_t b, uint64_t e, uint64_t m) { uint64_t r = 1; b %= m; while (e) { if (e & 1) r = (__uint128_t)r * b % m; b = (__uint128_t)b * b % m; e >>= 1; } return r; }
vector<int> sieve(int n) { vector<bool> c(n + 1); vector<int> p; for (int i = 2; i <= n; ++i) if (!c[i]) { p.push_back(i); for (long j = (long)i * i; j <= n; j += i) c[j] = true; } return p; }
int isqrt(long x) { long l = 0, h = x; while (l < h) { long m = (l + h + 1) / 2; if (m <= x / m) l = m; else h = m - 1; } return l; }

// Reservoir sampling: uniform k samples from a stream of unknown length
vector<int> reservoir(const vector<int>& stream, int k, mt19937& g) { vector<int> r; for (int i = 0; i < (int)stream.size(); ++i) {
    if (i < k) r.push_back(stream[i]); else { int j = uniform_int_distribution<int>(0, i)(g); if (j < k) r[j] = stream[i]; } } return r; }
// Fisher-Yates shuffle (the ONLY correct simple shuffle)
void shuffle_fy(vector<int>& a, mt19937& g) { for (int i = a.size() - 1; i > 0; --i) swap(a[i], a[uniform_int_distribution<int>(0, i)(g)]); }

vector<int> kmp_prefix(const string& p) { vector<int> pi(p.size()); for (size_t i = 1, k = 0; i < p.size(); ++i) { while (k && p[i] != p[k]) k = pi[k - 1]; if (p[i] == p[k]) ++k; pi[i] = k; } return pi; }
int kmp_find(const string& s, const string& p) { auto pi = kmp_prefix(p); for (size_t i = 0, k = 0; i < s.size(); ++i) { while (k && s[i] != p[k]) k = pi[k - 1]; if (s[i] == p[k]) ++k; if (k == p.size()) return i - k + 1; } return -1; }
bool is_palindrome(const string& s) { int i = 0, j = s.size() - 1; while (i < j) if (s[i++] != s[j--]) return false; return true; }

int main() {
    assert(popcount(0b1011) == 3 && is_pow2(64) && !is_pow2(65) && next_pow2(100) == 128);
    assert(single_number({4, 1, 2, 1, 2}) == 4 && reverse_bits(1) == 0x80000000u && lowest_bit_index(40) == 3);
    assert(subsets({1, 2, 3}).size() == 8);
    assert(gcd(84, 36) == 12 && powmod(2, 10, 1000) == 24 && sieve(30).size() == 10 && isqrt(99) == 9);
    mt19937 g(1); vector<int> s(100); for (int i = 0; i < 100; ++i) s[i] = i;
    assert(reservoir(s, 5, g).size() == 5);
    shuffle_fy(s, g); long sum = 0; for (int x : s) sum += x; assert(sum == 4950);
    assert(kmp_find("FIX.4.4|35=D|55=AAPL", "55=") == 13 && is_palindrome("racecar"));
    puts("07 bits/math/strings: all tests passed");
}
