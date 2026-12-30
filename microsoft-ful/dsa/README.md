# DSA for Microsoft SDE interviews

Microsoft's coding rounds are mostly **LeetCode medium**, with occasional easy warm-ups and hard follow-ups.
Historically the most frequent topics are **linked lists, trees, strings/arrays, matrices, and "design a data structure"**.
DP, graphs and backtracking appear regularly. Interviewers care a lot about **clean, compilable, bug-free code, edge cases and testing**,
not only the optimal idea.

```bash
g++ -std=c++20 -O2 -Wall 02_linked_lists.cpp && ./a.out      # each file self-tests with assert
for f in *.cpp; do g++ -std=c++20 -O2 $f -o /tmp/t && /tmp/t; done
g++ -std=c++20 -g -fsanitize=address,undefined 09_design_data_structures.cpp && ./a.out   # memory bugs
```

| File | Covers |
|---|---|
| 01_arrays_strings_matrix | atoi, reverse words, palindromes, anagrams, compression, roman, next permutation, rotate, spiral, rotate image, set zeroes, sorted-matrix search, trapping water, sliding windows, min window |
| 02_linked_lists | reverse (iterative/recursive/k-group), Floyd cycle start, intersection, remove nth from end, palindrome, add two numbers, merge k, sort list, reorder, copy with random pointer, rotate, odd-even |
| 03_trees_bst | iterative traversals, zigzag, right view, diameter, max path sum, balanced, symmetric, mirror, LCA (BT & BST), validate BST, kth smallest, insert/delete, build from pre+in, serialize, vertical order, BST → circular DLL, next pointers, BST iterator, path sum III |
| 04_stacks_queues_heaps | valid parens, min stack, queue via stacks, RPN, calculator, decode string, next greater, stock span, largest rectangle, sliding max, kth largest, top-k words, median finder, task scheduler, reorganize string, k closest |
| 05_binary_search_sorting | binary-search-on-answer template, rotated arrays, peak, sqrt, median of two arrays, Koko, kth in matrix; merge/quick/heap/insertion/counting sort, inversion count, quickselect |
| 06_graphs | islands, rotting oranges, course schedule (Kahn), cycle detection, word ladder, clone graph, bipartite, union-find, Dijkstra, Bellman-Ford with K stops, alien dictionary, Prim MST, Tarjan bridges |
| 07_dynamic_programming | 1D (stairs, robber, Kadane, product), knapsack family, LIS (n log n), LCS, edit distance, word break, decode ways, grid DP, maximal square, palindromic DP, interval DP, regex, state-machine DP, bitmask TSP |
| 08_backtracking_bits_tries | subsets, permutations, combination sum, parentheses, phone letters, N-queens (bitmask), word search, sudoku; bit tricks; trie with wildcard; intervals & greedy (meeting rooms, gas station, candy) |
| 09_design_data_structures | LRU, LFU, RandomizedSet, TimeMap, hit counter, token bucket, Twitter feed, nested iterator, snapshot array, ring buffer |

## How to practise (the method matters more than the count)
1. Solve by **pattern**, not randomly. Finish one row of the table below before moving on.
2. Timebox: 25 min for a medium. Stuck? Read the hint/approach only, then code it yourself. **Re-solve 3 days later from scratch.**
3. Keep an error log: problem, what I missed, the trick in one line.
4. Practise **speaking**: explain the approach before coding; state complexity; dry-run on an example; list edge cases (empty, one element, duplicates, negative, overflow, cycles).
5. Write code in a plain editor (no autocomplete) at least once a week. Some interviews use Codility or a shared notepad.

## Microsoft-frequent problem list (LeetCode numbers), ~170 problems
**Arrays / strings (30):** 1 Two Sum, 3 Longest Substring w/o Repeat, 5 Longest Palindromic Substring, 6 Zigzag Conversion, 8 atoi, 11 Container With Most Water, 13/12 Roman, 14 Longest Common Prefix, 15 3Sum, 28 strStr (+ KMP), 31 Next Permutation, 41 First Missing Positive, 42 Trapping Rain Water, 48 Rotate Image, 49 Group Anagrams, 53 Max Subarray, 54 Spiral Matrix, 56 Merge Intervals, 73 Set Matrix Zeroes, 76 Min Window Substring, 151 Reverse Words, 165 Compare Versions, 189 Rotate Array, 238 Product Except Self, 240 Search 2D Matrix II, 344/541 Reverse String, 387 First Unique Char, 443 String Compression, 468 Validate IP Address, 1647 Min Deletions for Unique Frequencies.

**Linked lists (18):** 2 Add Two Numbers, 445 Add Two Numbers II, 19 Remove Nth, 21 Merge Two, 23 Merge k, 24 Swap Pairs, 25 Reverse k-Group, 61 Rotate List, 92 Reverse II, 138 Copy Random, 141/142 Cycle, 143 Reorder, 148 Sort List, 160 Intersection, 206 Reverse, 234 Palindrome, 328 Odd Even, 430 Flatten Multilevel DLL.

**Trees / BST (28):** 94/144/145 traversals (iterative), 98 Validate BST, 101 Symmetric, 102/103 Level & Zigzag, 104 Depth, 105/106 Build Tree, 108 Sorted Array → BST, 110 Balanced, 114 Flatten to List, 116/117 Next Pointers, 124 Max Path Sum, 173 BST Iterator, 199 Right View, 226 Invert, 230 Kth Smallest, 235/236 LCA, 297 Serialize, 314/987 Vertical Order, 426 BST → DLL, 437 Path Sum III, 450 Delete in BST, 543 Diameter, 572 Subtree, 863 Distance K, 958 Completeness.

**Stacks / queues / heaps (16):** 20 Valid Parens, 84 Largest Rectangle, 85 Maximal Rectangle, 150 RPN, 155 Min Stack, 224/227 Calculator, 232 Queue via Stacks, 239 Sliding Window Max, 215 Kth Largest, 295 Median Finder, 347/692 Top K, 394 Decode String, 621 Task Scheduler, 739 Daily Temperatures, 767 Reorganize String, 973 K Closest.

**Binary search (10):** 4 Median of Two Arrays, 33/81 Rotated Search, 34 First & Last, 35 Search Insert, 69 Sqrt, 153 Min Rotated, 162 Peak, 378 Kth in Matrix, 875 Koko, 1011 Ship Within D Days.

**Graphs (18):** 127 Word Ladder, 130 Surrounded Regions, 133 Clone Graph, 200 Islands, 207/210 Course Schedule, 269 Alien Dictionary, 286 Walls & Gates, 323 Connected Components, 399 Evaluate Division, 547 Provinces, 684 Redundant Connection, 743 Network Delay, 785 Bipartite, 787 Cheapest Flights, 994 Rotting Oranges, 1192 Critical Connections, 1584 Min Cost Connect.

**DP (24):** 10 Regex, 44 Wildcard, 62/63 Unique Paths, 64 Min Path Sum, 70 Stairs, 72 Edit Distance, 91 Decode Ways, 115 Distinct Subsequences, 121/122/123/309 Stocks, 139/140 Word Break, 152 Max Product, 198/213 Robber, 221 Maximal Square, 300 LIS, 312 Burst Balloons, 322/518 Coin Change, 416 Partition, 516 LPS, 647 Palindromic Substrings, 1143 LCS.

**Backtracking (12):** 17 Phone Letters, 22 Parentheses, 37 Sudoku, 39/40 Combination Sum, 46/47 Permutations, 51/52 N-Queens, 78/90 Subsets, 79 Word Search, 212 Word Search II (trie), 131 Palindrome Partitioning.

**Design (14):** 146 LRU, 460 LFU, 155 Min Stack, 208 Trie, 211 Add & Search Word, 232 Queue, 284 Peeking Iterator, 341 Nested Iterator, 355 Twitter, 362 Hit Counter, 380/381 RandomizedSet, 705/706 HashSet/Map from scratch, 981 TimeMap, 1146 Snapshot Array.

## Complexity sheet
| Structure | Access | Search | Insert | Delete | Notes |
|---|---|---|---|---|---|
| Array / vector | O(1) | O(n) | O(1) amortised at end | O(n) middle | contiguous, cache-friendly |
| Linked list | O(n) | O(n) | O(1) given node | O(1) given node | no random access |
| Hash map | - | O(1) avg, O(n) worst | O(1) avg | O(1) avg | rehash O(n) spikes |
| Balanced BST (map/set) | - | O(log n) | O(log n) | O(log n) | ordered, lower_bound |
| Binary heap | O(1) top | O(n) | O(log n) | O(log n) pop | build O(n) |
| Trie | - | O(L) | O(L) | O(L) | prefix queries |
| Union-find | - | ~O(α(n)) | - | - | path compression + rank |

Sorting: merge sort O(n log n) stable, O(n) extra; quicksort O(n log n) average, O(n²) worst, in place; heap sort O(n log n) in place, not stable;
counting/radix O(n + k). `std::sort` = introsort. Lower bound for comparison sorting is Ω(n log n).
