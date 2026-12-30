// Throughput of put/get with and without fsync per write. Durability has a price: measure it.
#include "kv.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <random>
using Clock = std::chrono::steady_clock;
static double secs(Clock::time_point a) { return std::chrono::duration<double>(Clock::now() - a).count(); }
int main() {
    auto p = (std::filesystem::temp_directory_path() / "kv_bench.log").string();
    std::string val(100, 'v'); const int N = 200000;
    { std::filesystem::remove(p); kv::Store s(p);
      auto t = Clock::now(); for (int i = 0; i < N; ++i) s.put("key" + std::to_string(i), val); double w = secs(t);
      std::mt19937 g(1); t = Clock::now(); size_t found = 0; for (int i = 0; i < N; ++i) found += s.get("key" + std::to_string(g() % N)).has_value(); double r = secs(t);
      std::printf("no fsync : put %8.0f ops/s | random get %8.0f ops/s (page cache hits) | found %zu\n", N / w, N / r, found);
      t = Clock::now(); kv::Store again(p); std::printf("recovery : rebuilt index of %zu keys in %.0f ms\n", again.size(), secs(t) * 1e3); }
    { std::filesystem::remove(p); kv::Store s(p, kv::Sync::EveryWrite); const int M = 200;
      auto t = Clock::now(); for (int i = 0; i < M; ++i) s.put("key" + std::to_string(i), val); double w = secs(t);
      std::printf("fsync/put: put %8.0f ops/s  (%.2f ms each) -> group commit batches many writes per fsync\n", M / w, w / M * 1e3); }
    std::filesystem::remove(p);
}
