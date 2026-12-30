"""Search autocomplete / typeahead (the "design Bing / search box suggestions" problem).

Trie where every node caches its top-k completions, so a query costs O(len(prefix)) plus O(k) for the
answer, instead of walking the whole subtree. Updating a term's frequency refreshes the caches along its path in
O(len(term) * k log k). Typo tolerance: suggestions for prefixes within edit distance 1, via DFS over the trie with a
DP row per node (the classic Levenshtein-automaton-lite technique).

  python3 autocomplete.py            # demo REPL on a built-in word list; type a prefix, '+word' to record a search
"""
import heapq

class Node:
    __slots__ = ("children", "count", "top")
    def __init__(self): self.children, self.count, self.top = {}, 0, []   # top: list of (-count, term), sorted, len <= k

class Autocomplete:
    def __init__(self, k: int = 5):
        self.k, self.root = k, Node()

    def add(self, term: str, count: int = 1) -> None:
        term = term.strip().lower()
        if not term: return
        path, n = [self.root], self.root
        for ch in term:
            n = n.children.setdefault(ch, Node()); path.append(n)
        n.count += count
        entry = (-n.count, term)
        for node in path:                                  # refresh cached top-k on the path
            top = [e for e in node.top if e[1] != term]
            top.append(entry); top.sort()
            node.top = top[: self.k]

    def _node(self, prefix):
        n = self.root
        for ch in prefix:
            n = n.children.get(ch)
            if n is None: return None
        return n

    def suggest(self, prefix: str):
        n = self._node(prefix.lower())
        return [t for _, t in n.top] if n else []

    def suggest_fuzzy(self, prefix: str, max_edits: int = 1):
        """Completions of any trie prefix within `max_edits` of `prefix`. Exact matches rank first."""
        prefix = prefix.lower(); results = {}
        first_row = list(range(len(prefix) + 1))
        def dfs(node, ch, prev_row, depth):
            row = [prev_row[0] + 1]
            for i in range(1, len(prefix) + 1):
                row.append(min(row[i - 1] + 1, prev_row[i] + 1, prev_row[i - 1] + (prefix[i - 1] != ch)))
            if row[-1] <= max_edits:                      # this trie path matches the whole prefix approximately
                for negc, term in node.top: results[term] = min(results.get(term, (9, 0)), (row[-1], negc))
            if min(row) <= max_edits:                     # prune: no extension can get back under the limit
                for c, child in node.children.items(): dfs(child, c, row, depth + 1)
        for c, child in self.root.children.items(): dfs(child, c, first_row, 1)
        ranked = sorted(results.items(), key=lambda kv: (kv[1][0], kv[1][1], kv[0]))   # by edits, then popularity
        return [t for t, _ in ranked[: self.k]]

    def top_k_brute(self, prefix):   # reference implementation for tests: walk the whole subtree
        n = self._node(prefix.lower()); out = []
        def walk(node, acc):
            if node.count: out.append((-node.count, acc))
            for c, ch in node.children.items(): walk(ch, acc + c)
        if n: walk(n, prefix.lower())
        return [t for _, t in heapq.nsmallest(self.k, out)]

DEMO = {"microsoft": 900, "microsoft teams": 700, "microsoft word": 650, "microsoft excel": 640, "microwave": 300,
        "microsoft azure": 680, "micro sd card": 120, "minecraft": 800, "mint": 90, "operating system": 400,
        "operating system notes": 150, "open ai": 500, "outlook": 610, "onedrive": 420, "onenote": 380}

if __name__ == "__main__":
    ac = Autocomplete(k=5)
    for t, c in DEMO.items(): ac.add(t, c)
    print("type a prefix (or +term to record a search, Ctrl-D to quit)")
    while True:
        try: q = input("> ")
        except EOFError: break
        if q.startswith("+"): ac.add(q[1:]); print("recorded"); continue
        print("  exact:", ac.suggest(q)); print("  fuzzy:", ac.suggest_fuzzy(q))
