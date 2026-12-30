// =====================================================================
// 03_pointers_references_memory.cpp — LEVEL: Beginner -> Intermediate
// Build: g++ -std=c++20 -Wall -g -fsanitize=address,undefined 03_*.cpp -o t && ./t
//
// GOALS
//  * Stack vs heap. Pointer arithmetic. nullptr. References.
//  * new/delete and why we (almost) never write them directly (-> RAII)
//  * Dangling pointers, double free, leaks, buffer overflows
//  * const correctness: const T*, T* const, const T* const
//  * Function pointers (used in dispatch tables)
// =====================================================================
#include <cstdio>
#include <cstring>
#include <iostream>

struct Order { long id; double px; int qty; };

void print(const Order* o) {             // pointer to const Order: can't modify *o
    if (!o) { std::puts("null order"); return; }
    std::printf("Order{id=%ld px=%.2f qty=%d}\n", o->id, o->px, o->qty);
}
void fill(Order& o, int q) { o.qty -= q; }  // reference: alias, never null, can't reseat

int add(int a, int b) { return a + b; }
int mul(int a, int b) { return a * b; }

int main() {
    // ---------- Stack: automatic storage, freed at scope end, very fast
    int x = 10;
    int* px = &x;          // address-of
    *px = 20;              // dereference
    std::printf("x=%d  &x=%p  px=%p  *px=%d\n", x, (void*)&x, (void*)px, *px);

    int& rx = x;           // reference must be initialised; is just another name
    rx = 30;
    std::printf("after rx=30, x=%d\n", x);

    // ---------- Pointer arithmetic: moves by sizeof(T)
    int arr[5] = {1, 2, 3, 4, 5};
    int* p = arr;          // array decays to pointer to first element
    std::printf("p[2]=%d *(p+2)=%d  (p+1)-p = %td elements, %zu bytes apart\n",
                p[2], *(p + 2), (p + 1) - p, sizeof(int));

    // ---------- Heap: dynamic storage (malloc/new) — slow-ish (allocator, locks,
    // page faults). Hot paths in HFT avoid heap allocation entirely.
    Order* o = new Order{1, 101.5, 100};
    print(o);
    fill(*o, 40);
    print(o);
    delete o;              // must match new; new[] must match delete[]
    o = nullptr;           // good hygiene: avoid dangling pointer
    print(o);

    int* buf = new int[4]{};
    buf[3] = 7;
    delete[] buf;

    // ---------- const variants
    int a = 1, b = 2;
    const int* p1 = &a;    // pointee const  (*p1 = 5 illegal; p1 = &b OK)
    int* const p2 = &a;    // pointer const  (*p2 = 5 OK; p2 = &b illegal)
    const int* const p3 = &a; // both const
    p1 = &b; *p2 = 5;
    (void)p3;
    std::printf("a=%d *p1=%d\n", a, *p1);

    // ---------- Function pointers: tables of handlers (e.g. per message type)
    int (*ops[2])(int, int) = {add, mul};
    std::printf("ops[0](3,4)=%d ops[1](3,4)=%d\n", ops[0](3, 4), ops[1](3, 4));

    // ---------- memcpy: how binary messages are often decoded (safe type-punning)
    unsigned char wire[sizeof(Order)];
    Order src{42, 99.75, 10}, dst{};
    std::memcpy(wire, &src, sizeof src);    // serialise (same machine/endianness)
    std::memcpy(&dst, wire, sizeof dst);    // deserialise
    print(&dst);
    // DON'T: Order* bad = reinterpret_cast<Order*>(wire);  -> strict aliasing +
    // alignment issues. memcpy is optimised to a plain load by the compiler.

    // ---------- Common bugs (uncomment one at a time with -fsanitize=address):
    // int* leak = new int(5);                 // leak: never deleted
    // int* d = new int(1); delete d; *d = 2;  // use-after-free
    // int over[3]; over[3] = 1;               // stack buffer overflow
    // int* df = new int; delete df; delete df;// double free
    return 0;
}
// EXERCISES
//  1. Implement my_strlen(const char*) with pointer arithmetic only.
//  2. Implement a dynamic array (push_back, growth x2) with new[]/delete[];
//     then notice how painful it is -> motivates RAII & std::vector.
//  3. Run valgrind --leak-check=full ./t with the leak line uncommented.
