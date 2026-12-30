// DSA 02 — Linked lists (Microsoft's single most frequent topic historically).
// Draw pointers on paper for every problem. Use a dummy head to avoid edge cases.
#include <cassert>
#include <cstdio>
#include <queue>
#include <unordered_map>
#include <vector>
using namespace std;

struct Node { int val; Node* next = nullptr; Node(int v, Node* n = nullptr) : val(v), next(n) {} };

Node* build(const vector<int>& v) { Node d(0); Node* t = &d; for (int x : v) t = t->next = new Node(x); return d.next; }
vector<int> to_vec(Node* h) { vector<int> v; for (; h; h = h->next) v.push_back(h->val); return v; }

Node* reverse_iter(Node* h) { Node* prev = nullptr; while (h) { Node* nx = h->next; h->next = prev; prev = h; h = nx; } return prev; }
Node* reverse_rec(Node* h) { if (!h || !h->next) return h; Node* r = reverse_rec(h->next); h->next->next = h; h->next = nullptr; return r; }

// Reverse nodes in groups of k (left-over tail stays as is)
Node* reverse_k_group(Node* head, int k) {
    Node dummy(0, head); Node* group_prev = &dummy;
    while (true) {
        Node* kth = group_prev; for (int i = 0; i < k && kth; ++i) kth = kth->next;
        if (!kth) break;
        Node* group_next = kth->next; Node* prev = group_next; Node* cur = group_prev->next;
        while (cur != group_next) { Node* nx = cur->next; cur->next = prev; prev = cur; cur = nx; }
        Node* first = group_prev->next; group_prev->next = kth; group_prev = first;
    }
    return dummy.next;
}

// Floyd: detect cycle and return the node where it begins
Node* cycle_start(Node* h) {
    Node *slow = h, *fast = h;
    while (fast && fast->next) {
        slow = slow->next; fast = fast->next->next;
        if (slow == fast) { slow = h; while (slow != fast) { slow = slow->next; fast = fast->next; } return slow; }
    }
    return nullptr;
}
// Intersection of two lists: two pointers switch heads, meet after a+b+c steps
Node* intersection(Node* a, Node* b) { Node *p = a, *q = b; while (p != q) { p = p ? p->next : b; q = q ? q->next : a; } return p; }
// Remove nth node from end in one pass
Node* remove_nth_from_end(Node* h, int n) {
    Node dummy(0, h); Node *fast = &dummy, *slow = &dummy;
    for (int i = 0; i <= n; ++i) fast = fast->next;
    while (fast) { fast = fast->next; slow = slow->next; }
    Node* del = slow->next; slow->next = del->next; delete del; return dummy.next;
}
// Middle node (second middle for even length)
Node* middle(Node* h) { Node *s = h, *f = h; while (f && f->next) { s = s->next; f = f->next->next; } return s; }
// Palindrome list: reverse second half, compare, (restore)
bool is_palindrome(Node* h) {
    Node* second = reverse_iter(middle(h)); Node* p = h; Node* q = second; bool ok = true;
    while (q) { if (p->val != q->val) { ok = false; break; } p = p->next; q = q->next; }
    reverse_iter(second);   // restore input (good manners in interviews)
    return ok;
}
// Add two numbers stored in reverse order
Node* add_two(Node* a, Node* b) {
    Node d(0); Node* t = &d; int carry = 0;
    while (a || b || carry) { int s = carry + (a ? a->val : 0) + (b ? b->val : 0); carry = s / 10; t = t->next = new Node(s % 10); if (a) a = a->next; if (b) b = b->next; }
    return d.next;
}
Node* merge_two(Node* a, Node* b) {
    Node d(0); Node* t = &d;
    while (a && b) { if (a->val <= b->val) { t->next = a; a = a->next; } else { t->next = b; b = b->next; } t = t->next; }
    t->next = a ? a : b; return d.next;
}
// Merge k sorted lists with a min-heap: O(N log k)
Node* merge_k(vector<Node*> lists) {
    auto cmp = [](Node* x, Node* y) { return x->val > y->val; };
    priority_queue<Node*, vector<Node*>, decltype(cmp)> pq(cmp);
    for (Node* l : lists) if (l) pq.push(l);
    Node d(0); Node* t = &d;
    while (!pq.empty()) { Node* n = pq.top(); pq.pop(); t = t->next = n; if (n->next) pq.push(n->next); }
    return d.next;
}
// Sort list: merge sort, O(n log n), O(log n) stack
Node* sort_list(Node* h) {
    if (!h || !h->next) return h;
    Node *slow = h, *fast = h->next;
    while (fast && fast->next) { slow = slow->next; fast = fast->next->next; }
    Node* right = slow->next; slow->next = nullptr;
    return merge_two(sort_list(h), sort_list(right));
}
// Reorder L0->Ln->L1->Ln-1...
void reorder(Node* h) {
    if (!h) return;
    Node* mid = middle(h); Node* second = reverse_iter(mid->next); mid->next = nullptr;
    for (Node* p = h; second;) { Node* n1 = p->next; Node* n2 = second->next; p->next = second; second->next = n1; p = n1; second = n2; }
}
// Copy list with random pointer: interleave trick, O(1) extra space
struct RNode { int val; RNode* next = nullptr; RNode* random = nullptr; };
RNode* copy_random(RNode* h) {
    for (RNode* p = h; p; p = p->next->next) { RNode* c = new RNode{p->val, p->next, nullptr}; p->next = c; }
    for (RNode* p = h; p; p = p->next->next) p->next->random = p->random ? p->random->next : nullptr;
    RNode d{0}; RNode* t = &d;
    for (RNode* p = h; p; p = p->next) { t = t->next = p->next; p->next = p->next->next; }
    return d.next;
}
// Rotate list right by k
Node* rotate_right(Node* h, int k) {
    if (!h) return h;
    int n = 1; Node* tail = h; while (tail->next) { tail = tail->next; ++n; }
    k %= n; if (!k) return h; tail->next = h;
    for (int i = 0; i < n - k; ++i) tail = tail->next;
    Node* nh = tail->next; tail->next = nullptr; return nh;
}
// Odd-even list: group odd-indexed nodes then even
Node* odd_even(Node* h) {
    if (!h) return h;
    Node *odd = h, *even = h->next, *even_head = even;
    while (even && even->next) { odd = odd->next = even->next; even = even->next = odd->next; }
    odd->next = even_head; return h;
}

int main() {
    assert((to_vec(reverse_iter(build({1, 2, 3}))) == vector<int>{3, 2, 1}));
    assert((to_vec(reverse_rec(build({1, 2, 3}))) == vector<int>{3, 2, 1}));
    assert((to_vec(reverse_k_group(build({1, 2, 3, 4, 5}), 2)) == vector<int>{2, 1, 4, 3, 5}));
    Node* c = build({1, 2, 3, 4}); c->next->next->next->next = c->next; assert(cycle_start(c) == c->next);
    Node* common = build({8, 9}); Node* a = new Node(1, common); Node* b = new Node(5, new Node(6, common));
    assert(intersection(a, b) == common);
    assert((to_vec(remove_nth_from_end(build({1, 2, 3, 4, 5}), 2)) == vector<int>{1, 2, 3, 5}));
    assert(is_palindrome(build({1, 2, 2, 1})) && !is_palindrome(build({1, 2})));
    assert((to_vec(add_two(build({2, 4, 3}), build({5, 6, 4}))) == vector<int>{7, 0, 8}));
    assert((to_vec(merge_k({build({1, 4, 5}), build({1, 3, 4}), build({2, 6})})) == vector<int>{1, 1, 2, 3, 4, 4, 5, 6}));
    assert((to_vec(sort_list(build({4, 2, 1, 3}))) == vector<int>{1, 2, 3, 4}));
    Node* ro = build({1, 2, 3, 4, 5}); reorder(ro); assert((to_vec(ro) == vector<int>{1, 5, 2, 4, 3}));
    RNode r3{3}, r2{2, &r3}, r1{1, &r2}; r1.random = &r3; r3.random = &r1;
    RNode* cp = copy_random(&r1); assert(cp != &r1 && cp->val == 1 && cp->random->val == 3 && cp->next->next->random == cp && r1.next == &r2);
    assert((to_vec(rotate_right(build({1, 2, 3, 4, 5}), 2)) == vector<int>{4, 5, 1, 2, 3}));
    assert((to_vec(odd_even(build({1, 2, 3, 4, 5}))) == vector<int>{1, 3, 5, 2, 4}));
    puts("02 linked lists: all tests passed (nodes intentionally leaked in tests for brevity)");
}
