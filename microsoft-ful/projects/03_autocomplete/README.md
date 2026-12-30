# Project 03: search autocomplete (typeahead)

```bash
python3 -m unittest test_autocomplete -v
python3 autocomplete.py      # REPL: type prefixes; "+term" records a search and re-ranks live
```
* **Trie with a cached top-k per node.** A query costs O(|prefix|) plus O(k) for the answer, with no subtree walk at query time. An update costs O(|term|·k log k).
* **Typo tolerance.** A DFS over the trie carries a Levenshtein DP row and prunes branches once `min(row) > max_edits`. Note that a transposition ("mircosoft") costs 2 edits in Levenshtein; Damerau-Levenshtein makes it 1 (exercise).
* **Tests:** ranking, live updates, normalisation, fuzzy matches, and a randomized check that the cached top-k equals a brute-force subtree walk.

## System design discussion (the interview version: "design search suggestions for Bing")
* **Data:** aggregate query logs offline (a daily batch plus streaming deltas), apply filters (offensive and personal content), build tries **per shard** (by first characters) and per locale.
* **Serving:** tries live in memory on suggestion servers, replicated and fronted by a cache (the most common prefixes are a tiny set). Browser debounce (~100 ms) and caching of prefix responses cut QPS.
* **Ranking:** popularity with time decay, personalisation (recent searches), freshness (trending, via count-min sketch heavy hitters), and location.
* **Updates:** rebuild and swap immutable tries atomically (blue/green) instead of mutating live ones under heavy read load.

## Extensions
Damerau-Levenshtein transpositions · time-decayed scores · compress the trie (radix tree) and measure memory · a sharded HTTP service in front.
