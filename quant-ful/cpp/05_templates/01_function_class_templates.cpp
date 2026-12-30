// =====================================================================
// 01_function_class_templates.cpp — LEVEL: Intermediate
// Templates = compile-time code generation. Topics: function & class
// templates, non-type template params (NTTP), specialisation (full/partial),
// template argument deduction, CTAD, two-phase lookup, `typename` keyword.
// =====================================================================
#include <array>
#include <cstdio>
#include <type_traits>

template <class T> T max_of(T a, T b) { return a < b ? b : a; }

// NTTP: capacity is a compile-time constant -> no heap, bounds known, mask trick
template <class T, std::size_t N> class RingBuffer {
    static_assert((N & (N - 1)) == 0, "N must be power of two");
    std::array<T, N> buf_{}; std::size_t head_ = 0, tail_ = 0;
public:
    bool push(const T& v) { if (tail_ - head_ == N) return false; buf_[tail_++ & (N - 1)] = v; return true; }
    bool pop(T& out) { if (head_ == tail_) return false; out = buf_[head_++ & (N - 1)]; return true; }
    std::size_t size() const { return tail_ - head_; }
};

// Primary template + full specialisation
template <class T> struct TypeName { static constexpr const char* value = "unknown"; };
template <> struct TypeName<int> { static constexpr const char* value = "int"; };
template <> struct TypeName<double> { static constexpr const char* value = "double"; };
// Partial specialisation (class templates only): all pointers
template <class T> struct TypeName<T*> { static constexpr const char* value = "pointer"; };

// CTAD: class template argument deduction (C++17)
template <class A, class B> struct Pair { A a; B b; };
template <class A, class B> Pair(A, B) -> Pair<A, B>;

// Dependent names need `typename`
template <class C> typename C::value_type first(const C& c) { return *c.begin(); }

int main() {
    std::printf("max_of=%d %g\n", max_of(3, 7), max_of<double>(2, 2.5));  // explicit arg resolves int/double clash
    RingBuffer<int, 8> rb;
    for (int i = 0; i < 10; ++i) rb.push(i);
    int x = -1; rb.pop(x);
    std::printf("ring size=%zu popped=%d\n", rb.size(), x);
    std::printf("%s %s %s %s\n", TypeName<int>::value, TypeName<double>::value, TypeName<char*>::value, TypeName<float>::value);
    Pair p{1, 2.5};
    static_assert(std::is_same_v<decltype(p), Pair<int, double>>);
    std::array<int, 3> arr{9, 8, 7};
    std::printf("first=%d\n", first(arr));
}
// NOTE: templates are defined in headers because the compiler needs the full
// definition at instantiation. Cost: compile time & code bloat. Use `extern template`.
