// =====================================================================
// 05_simd_intro.cpp — LEVEL: Advanced
// SIMD: one instruction processes 4 doubles (AVX2) / 8 (AVX-512).
// Three ways: (a) auto-vectorisation (write simple loops, -O3 -march=native,
// check with -fopt-info-vec), (b) intrinsics (<immintrin.h>), (c) libraries.
// Example: dot product (e.g. linear signal = weights · features).
// Build: g++ -std=c++20 -O3 -march=native 05_simd_intro.cpp
// =====================================================================
#include <chrono>
#include <cstdio>
#include <vector>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

double dot_scalar(const double* a, const double* b, std::size_t n) {
    double s = 0;
    for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];   // NOT auto-vectorised w/o -ffast-math: FP add isn't associative!
    return s;
}
double dot_4acc(const double* a, const double* b, std::size_t n) {   // break dependency chain manually
    double s0 = 0, s1 = 0, s2 = 0, s3 = 0; std::size_t i = 0;
    for (; i + 4 <= n; i += 4) { s0 += a[i] * b[i]; s1 += a[i + 1] * b[i + 1]; s2 += a[i + 2] * b[i + 2]; s3 += a[i + 3] * b[i + 3]; }
    for (; i < n; ++i) s0 += a[i] * b[i];
    return (s0 + s1) + (s2 + s3);
}
#if defined(__AVX2__) && defined(__FMA__)
double dot_avx2(const double* a, const double* b, std::size_t n) {
    __m256d acc0 = _mm256_setzero_pd(), acc1 = _mm256_setzero_pd(); std::size_t i = 0;
    for (; i + 8 <= n; i += 8) {
        acc0 = _mm256_fmadd_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i), acc0);
        acc1 = _mm256_fmadd_pd(_mm256_loadu_pd(a + i + 4), _mm256_loadu_pd(b + i + 4), acc1);
    }
    alignas(32) double t[4]; _mm256_store_pd(t, _mm256_add_pd(acc0, acc1));
    double s = t[0] + t[1] + t[2] + t[3];
    for (; i < n; ++i) s += a[i] * b[i];
    return s;
}
#endif

int main() {
    constexpr std::size_t N = 4096; constexpr int REP = 100000;
    std::vector<double> a(N, 1.0001), b(N, 0.9999);
    auto run = [&](const char* name, auto f) {
        double s = 0; auto t0 = std::chrono::steady_clock::now();
        for (int r = 0; r < REP; ++r) { s += f(a.data(), b.data(), N); a[r % N] += 1e-12; }
        double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / REP;
        std::printf("%-10s %8.1f ns per %zu-dot (%.2f GFLOP/s) s=%g\n", name, ns, N, 2.0 * N / ns, s);
    };
    run("scalar", dot_scalar);
    run("4-acc", dot_4acc);
#if defined(__AVX2__) && defined(__FMA__)
    run("avx2+fma", dot_avx2);
#else
    std::puts("compile with -march=native for the AVX2 version");
#endif
}
