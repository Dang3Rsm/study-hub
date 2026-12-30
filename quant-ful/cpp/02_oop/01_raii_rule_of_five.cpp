// =====================================================================
// 01_raii_rule_of_five.cpp — LEVEL: Intermediate (MUST-KNOW for interviews)
//
// RAII = Resource Acquisition Is Initialization: tie a resource's lifetime
// (memory, file, socket, lock, mmap) to an object's lifetime. Destructor
// releases it -> exception-safe, no leaks.
//
// Rule of 0: if you don't manage a resource, write none of the special members.
// Rule of 3 (C++98): if you need dtor OR copy-ctor OR copy-assign, you need all 3.
// Rule of 5 (C++11): + move-ctor and move-assign.
//
// Below: a hand-written Buffer to SEE every special member get called.
// =====================================================================
#include <algorithm>
#include <cstdio>
#include <utility>
#include <vector>

class Buffer {
public:
    explicit Buffer(std::size_t n) : size_(n), data_(new int[n]{}) {
        std::printf("  ctor(%zu)\n", n);
    }
    ~Buffer() {                                   // 1. destructor
        std::printf("  dtor(%zu)%s\n", size_, data_ ? "" : " [moved-from]");
        delete[] data_;
    }
    Buffer(const Buffer& o) : size_(o.size_), data_(new int[o.size_]) {   // 2. copy ctor (deep copy)
        std::copy(o.data_, o.data_ + size_, data_);
        std::printf("  copy-ctor(%zu)\n", size_);
    }
    Buffer& operator=(const Buffer& o) {          // 3. copy assignment — copy-and-swap idiom
        std::printf("  copy-assign\n");
        Buffer tmp(o);                            // may throw; *this untouched => strong guarantee
        swap(tmp);
        return *this;
    }
    Buffer(Buffer&& o) noexcept                   // 4. move ctor — steal, leave source valid-but-empty
        : size_(std::exchange(o.size_, 0)), data_(std::exchange(o.data_, nullptr)) {
        std::printf("  move-ctor(%zu)\n", size_);
    }
    Buffer& operator=(Buffer&& o) noexcept {      // 5. move assignment
        std::printf("  move-assign\n");
        if (this != &o) {
            delete[] data_;
            size_ = std::exchange(o.size_, 0);
            data_ = std::exchange(o.data_, nullptr);
        }
        return *this;
    }
    void swap(Buffer& o) noexcept { std::swap(size_, o.size_); std::swap(data_, o.data_); }
    std::size_t size() const { return size_; }
private:
    std::size_t size_;
    int* data_;
};

Buffer make(std::size_t n) { return Buffer(n); }   // RVO: guaranteed copy elision (C++17)

// A RAII "scope guard" for any cleanup — e.g. closing a fd, restoring state.
template <class F> struct ScopeExit {
    F f; ~ScopeExit() { f(); }
};
template <class F> ScopeExit(F) -> ScopeExit<F>;   // deduction guide

int main() {
    std::puts("A: construct");        Buffer a(3);
    std::puts("B: copy");             Buffer b = a;
    std::puts("C: move");             Buffer c = std::move(a);
    std::puts("D: copy-assign");      b = c;
    std::puts("E: move-assign");      b = Buffer(5);
    std::puts("F: RVO (no copy/move printed)"); Buffer d = make(7);

    // WHY noexcept on move matters: vector growth uses move only if it's noexcept
    // (strong exception guarantee via std::move_if_noexcept). Remove noexcept
    // above and watch this switch to copy-ctor!
    std::puts("G: vector growth");
    std::vector<Buffer> v;
    v.emplace_back(1);
    v.emplace_back(2);   // reallocation -> moves element 0

    {
        ScopeExit guard{[] { std::puts("H: scope guard fired"); }};
    }
    std::puts("I: end of main (destructors in reverse order)");
}
// INTERVIEW Qs
//  * What happens if a destructor throws? (std::terminate if during unwinding;
//    destructors are implicitly noexcept)
//  * Difference copy elision / RVO / NRVO? (RVO of prvalue guaranteed C++17; NRVO optional)
//  * Is a moved-from object usable? (valid but unspecified; can assign/destroy)
