// Tests: basics, persistence across reopen, torn write and corruption recovery, compaction, and a randomized
// differential test against std::map with random reopen/compact (the "model-based testing" technique).
#include "kv.hpp"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <map>
#include <random>
namespace fs = std::filesystem;

static std::string tmpfile_path(const char* name) { auto p = fs::temp_directory_path() / name; fs::remove(p); return p.string(); }

int main() {
    assert(kv::crc32("123456789", 9) == 0xCBF43926u);   // standard CRC-32 check value
    std::string p = tmpfile_path("kv_test_basic.log");
    {
        kv::Store s(p);
        s.put("a", "1"); s.put("b", "hello"); s.put("a", "2");
        assert(s.get("a") == "2" && s.get("b") == "hello" && !s.get("zzz"));
        assert(s.del("b") && !s.del("b") && !s.get("b"));
        s.put("empty", "");
        assert(s.get("empty") == std::string(""));
    }
    {   // reopen: state rebuilt from the log
        kv::Store s(p);
        assert(s.get("a") == "2" && !s.get("b") && s.get("empty") == std::string("") && s.size() == 2);
    }
    {   // torn write: chop the last record in half, as if the machine lost power mid-append
        { kv::Store s(p); s.put("last", std::string(100, 'x')); }
        auto full = fs::file_size(p); fs::resize_file(p, full - 50);
        kv::Store s(p);
        assert(!s.get("last") && s.get("a") == "2" && s.stats().recovered_truncated_bytes > 0);
        s.put("after", "ok");                        // log continues cleanly after truncation
        kv::Store s2(p); (void)s2;
    }
    {   // bit rot: flip a byte inside the last record's value -> CRC mismatch -> record dropped
        kv::Store s(p);
        assert(s.get("after") == "ok");
    }
    {
        std::FILE* f = std::fopen(p.c_str(), "r+b"); std::fseek(f, -1, SEEK_END); std::fputc('Z', f); std::fclose(f);
        kv::Store s(p);
        assert(!s.get("after") && s.get("a") == "2");
    }
    {   // compaction keeps live data, drops garbage
        std::string q = tmpfile_path("kv_test_compact.log");
        kv::Store s(q);
        for (int i = 0; i < 1000; ++i) s.put("k" + std::to_string(i % 10), std::string(100, char('a' + i % 26)));
        auto before = s.stats(); s.compact(); auto after = s.stats();
        assert(after.log_bytes < before.log_bytes / 50 && after.dead_bytes == 0 && s.size() == 10);
        assert(s.get("k3") == std::string(100, char('a' + 993 % 26)));
        kv::Store reopened(q); (void)reopened;
        std::printf("compaction: %llu -> %llu bytes\n", (unsigned long long)before.log_bytes, (unsigned long long)after.log_bytes);
    }
    {   // randomized model-based test
        std::string q = tmpfile_path("kv_test_random.log");
        std::map<std::string, std::string> model; std::mt19937 g(123);
        auto s = std::make_unique<kv::Store>(q);
        for (int i = 0; i < 50000; ++i) {
            std::string k = "key" + std::to_string(g() % 500); int op = g() % 100;
            if (op < 60) { std::string v(g() % 64, char('a' + g() % 26)); s->put(k, v); model[k] = v; }
            else if (op < 80) { bool had = model.erase(k); assert(s->del(k) == had); }
            else if (op < 99) { auto got = s->get(k); auto it = model.find(k); assert(it == model.end() ? !got : got == it->second); }
            else if (g() % 2) { s.reset(); s = std::make_unique<kv::Store>(q); }   // crash-free restart
            else s->compact();
        }
        for (auto& [k, v] : model) assert(s->get(k) == v);
        assert(s->size() == model.size());
        std::printf("randomized: 50000 ops vs std::map model, %zu live keys, all consistent\n", model.size());
    }
    std::puts("ALL KV TESTS PASSED");
}
