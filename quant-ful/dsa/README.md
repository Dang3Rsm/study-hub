# DSA for Quant Dev Interviews

Quant-dev interviews (HFT/prop shops/banks) ask **LeetCode medium–hard**, but with emphasis on
**heaps, hashing, intervals, streaming, order-book-like data structures, bit tricks and DP on prices**.
You must also be able to state **time + space complexity** and discuss **cache behaviour**.

## How to use this folder
1. Read a file top to bottom. Each function is one pattern; `main()` has asserts as tests.
2. Close the file. **Re-implement every function from memory** in a fresh file (code here is
   deliberately compact — expand it into clean code when you rewrite it).
3. Solve the LeetCode problems listed for that pattern (below). Timebox 25 min; if stuck, study and redo after 3 days (spaced repetition).
4. Compile: `g++ -std=c++20 -O2 -Wall 01_arrays_two_pointers_sliding_window.cpp && ./a.out`

| File | Patterns |
|---|---|
| 01 | hashing, two pointers, Kadane, stock profit, sliding window, monotonic deque, prefix sums, Dutch flag, Boyer–Moore |
| 02 | binary search template, search-on-answer, bisection, merge/quick/heap/counting sort, quickselect |
| 03 | linked list reversal/cycle/merge, stacks, monotonic stack, min-stack, **LRU cache** |
| 04 | tree traversals, BST validation, LCA, top-k heap, **k-way merge**, trie, **Fenwick tree**, **segment tree** |
| 05 | BFS/DFS, topological sort, union-find, Dijkstra, **Bellman-Ford FX arbitrage**, islands, Kruskal |
| 06 | 1D/2D DP, knapsack, LIS, LCS, edit distance, **stock DP family**, interval DP, bitmask DP |
| 07 | bit tricks, gcd/powmod/sieve, **reservoir sampling**, **Fisher–Yates**, KMP |
| 08 | backtracking, N-Queens (bitmask), intervals, meeting rooms, greedy |

## Complexity cheat sheet
| Structure | Access | Search | Insert | Delete | Notes |
|---|---|---|---|---|---|
| Array/vector | O(1) | O(n) / O(log n) sorted | O(1)* end | O(n) | contiguous, cache-friendly |
| Hash map | – | O(1) avg, O(n) worst | O(1) avg | O(1) avg | rehash spikes |
| Balanced BST (map) | – | O(log n) | O(log n) | O(log n) | ordered iteration |
| Binary heap | top O(1) | O(n) | O(log n) | O(log n) | build-heap O(n) |
| Fenwick / Segment tree | – | range query O(log n) | update O(log n) | – | |
| Union-Find | – | ~O(α(n)) | ~O(α(n)) | – | path compression + union by size |

Sorting: comparison lower bound Ω(n log n). Quick sort avg O(n log n) worst O(n²) (introsort in std::sort fixes it). Merge sort stable. Counting/radix O(n+k).

## Curated problem list (~150), grouped by pattern
**Arrays/Hashing:** Two Sum, Contains Duplicate, Group Anagrams, Top K Frequent Elements, Product of Array Except Self, Longest Consecutive Sequence, Encode/Decode Strings, Subarray Sum Equals K, Majority Element, First Missing Positive, Insert Delete GetRandom O(1).
**Two pointers:** Valid Palindrome, 3Sum, Container With Most Water, Trapping Rain Water, Sort Colors, Remove Duplicates from Sorted Array.
**Sliding window:** Best Time to Buy and Sell Stock, Longest Substring Without Repeating, Longest Repeating Character Replacement, Permutation in String, Minimum Window Substring, Sliding Window Maximum, Sliding Window Median.
**Stack:** Valid Parentheses, Min Stack, Evaluate RPN, Daily Temperatures, Car Fleet, Largest Rectangle in Histogram, Online Stock Span, Basic Calculator II.
**Binary search:** Binary Search, Search 2D Matrix, Koko Eating Bananas, Find Min in Rotated Array, Search in Rotated Array, Time Based Key-Value Store, Median of Two Sorted Arrays, Capacity to Ship Packages, Split Array Largest Sum.
**Linked list:** Reverse List, Merge Two Lists, Reorder List, Remove Nth From End, Copy List with Random Pointer, Add Two Numbers, Linked List Cycle (I/II), Find Duplicate Number, **LRU Cache**, **LFU Cache**, Merge K Sorted Lists, Reverse Nodes in k-Group.
**Trees:** Invert, Max Depth, Diameter, Balanced, Same Tree, Subtree, LCA of BST/BT, Level Order, Right Side View, Good Nodes, Validate BST, Kth Smallest in BST, Build from Preorder+Inorder, Max Path Sum, Serialize/Deserialize.
**Heaps:** Kth Largest in Stream, Last Stone Weight, K Closest Points, Task Scheduler, Design Twitter, **Find Median from Data Stream**, Merge K Sorted, IPO, Reorganize String.
**Tries:** Implement Trie, Add and Search Words, Word Search II.
**Backtracking:** Subsets I/II, Combination Sum I/II, Permutations I/II, Word Search, Palindrome Partitioning, Letter Combinations, N-Queens.
**Graphs:** Number of Islands, Clone Graph, Max Area of Island, Pacific Atlantic, Surrounded Regions, Rotting Oranges, Course Schedule I/II, Redundant Connection, Number of Connected Components, Graph Valid Tree, Word Ladder, Network Delay Time, Cheapest Flights Within K Stops, Min Cost to Connect Points, Swim in Rising Water, Alien Dictionary, Reconstruct Itinerary, **Evaluate Division** (≈ FX rates graph).
**1D DP:** Climbing Stairs, House Robber I/II, Longest Palindromic Substring, Palindromic Substrings, Decode Ways, Coin Change, Max Product Subarray, Word Break, LIS, Partition Equal Subset Sum.
**2D DP:** Unique Paths, LCS, **Best Time to Buy/Sell Stock II/III/IV/with Cooldown/with Fee**, Coin Change II, Target Sum, Interleaving String, Longest Increasing Path in Matrix, Distinct Subsequences, Edit Distance, Burst Balloons, Regular Expression Matching.
**Greedy/Intervals:** Max Subarray, Jump Game I/II, Gas Station, Hand of Straights, Merge Intervals, Insert Interval, Non-overlapping Intervals, Meeting Rooms I/II, Min Interval to Include Each Query.
**Bits/Math:** Single Number, Number of 1 Bits, Counting Bits, Reverse Bits, Missing Number, Sum of Two Integers, Reverse Integer, Pow(x,n), Multiply Strings, Rotate Image, Spiral Matrix, Set Matrix Zeroes, Random Pick with Weight, Linked List Random Node (reservoir).
**Design (quant-flavoured):** Design an Order Book (see `projects/01_order_book`), Stock Price Fluctuation (LC 2034), Design Hit Counter, Moving Average from Data Stream, Time-Based Key-Value Store, Snapshot Array, Design Underground System, Range Sum Query Mutable (Fenwick/segment tree).

## Interview-specific advice
* Talk first: restate, clarify constraints (n? duplicates? negative? streaming?), give brute force + complexity, then optimise.
* Write **compiling C++**: correct includes, `size_t` vs `int` comparisons, no UB.
* Test on paper: empty input, one element, duplicates, overflow (`long long`), negatives.
* Quant shops often follow up with "what if this is a stream of 10M ticks/sec?" → think memory layout, O(1) per update, avoiding allocations.
