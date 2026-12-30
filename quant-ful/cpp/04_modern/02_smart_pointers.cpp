// =====================================================================
// 02_smart_pointers.cpp — LEVEL: Intermediate
// unique_ptr (exclusive ownership, zero-overhead), shared_ptr (ref-counted,
// atomic inc/dec = NOT free), weak_ptr (break cycles), custom deleters,
// make_unique/make_shared, enable_shared_from_this.
// =====================================================================
#include <cstdio>
#include <memory>

struct Conn {
    int id; explicit Conn(int i) : id(i) { std::printf("  open conn %d\n", id); }
    ~Conn() { std::printf("  close conn %d\n", id); }
};

struct Node { std::shared_ptr<Node> next; std::weak_ptr<Node> prev; ~Node() { std::puts("  ~Node"); } };

int main() {
    std::puts("unique_ptr:");
    {
        auto c = std::make_unique<Conn>(1);
        std::unique_ptr<Conn> c2 = std::move(c);   // ownership transfer; copy is deleted
        std::printf("  c is %s\n", c ? "set" : "null");
        std::printf("  sizeof(unique_ptr)=%zu (same as raw ptr)\n", sizeof c2);
    }
    std::puts("custom deleter (C FILE*):");
    {
        struct FileCloser { void operator()(FILE* f) const { if (f) std::fclose(f); } };
        std::unique_ptr<FILE, FileCloser> fp(std::fopen("/dev/null", "w"));
        std::fprintf(fp.get(), "hello");
    }   // fclose called automatically

    std::puts("shared_ptr:");
    {
        auto a = std::make_shared<Conn>(2);       // ONE allocation: object + control block
        {
            auto b = a;                            // atomic ref-count increment
            std::printf("  use_count=%ld  sizeof(shared_ptr)=%zu\n", a.use_count(), sizeof a);
        }
        std::printf("  use_count=%ld\n", a.use_count());
    }
    std::puts("cycle broken by weak_ptr:");
    {
        auto n1 = std::make_shared<Node>(), n2 = std::make_shared<Node>();
        n1->next = n2; n2->prev = n1;              // if prev were shared_ptr -> leak
        if (auto p = n2->prev.lock()) std::puts("  prev alive");
    }
    // Low-latency notes:
    //  * pass unique_ptr/shared_ptr by reference or pass raw T* / T& when not
    //    transferring ownership (avoid refcount atomics on hot path).
    //  * shared_ptr copying across threads -> cache line ping-pong on the counter.
}
