// =====================================================================
// 03_arena_pmr.cpp — LEVEL: Advanced
// Arena / bump / monotonic allocator: allocate by bumping a pointer, free
// everything at once. std::pmr (polymorphic memory resources, C++17) lets
// STL containers use it. Great for per-message or per-request scratch memory.
// =====================================================================
#include <array>
#include <cstddef>
#include <cstdio>
#include <memory_resource>
#include <vector>

class Arena {
    std::byte* base_; std::size_t cap_, off_ = 0;
public:
    Arena(std::byte* buf, std::size_t cap) : base_(buf), cap_(cap) {}
    void* alloc(std::size_t n, std::size_t align = alignof(std::max_align_t)) {
        std::size_t p = (off_ + align - 1) & ~(align - 1);   // round up to alignment (power of 2)
        if (p + n > cap_) return nullptr;
        off_ = p + n; return base_ + p;
    }
    void reset() { off_ = 0; }
    std::size_t used() const { return off_; }
};

int main() {
    alignas(64) static std::byte storage[1 << 16];
    Arena a(storage, sizeof storage);
    auto* x = static_cast<double*>(a.alloc(sizeof(double) * 10, alignof(double)));
    auto* y = static_cast<char*>(a.alloc(3, 1));
    std::printf("arena used=%zu x=%p y=%p\n", a.used(), (void*)x, (void*)y);
    a.reset();

    // pmr: vector that allocates from a stack buffer, falls back to null (throws) if exceeded
    std::array<std::byte, 4096> buf;
    std::pmr::monotonic_buffer_resource mbr(buf.data(), buf.size(), std::pmr::null_memory_resource());
    std::pmr::vector<int> v(&mbr);
    v.reserve(500);
    for (int i = 0; i < 500; ++i) v.push_back(i);
    std::printf("pmr vector size=%zu, data in stack buffer: %d\n", v.size(),
                (std::byte*)v.data() >= buf.data() && (std::byte*)v.data() < buf.data() + buf.size());
}
