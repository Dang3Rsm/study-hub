import random, string, unittest
from autocomplete import Autocomplete, DEMO

class T(unittest.TestCase):
    def setUp(self):
        self.ac = Autocomplete(k=3)
        for t, c in DEMO.items(): self.ac.add(t, c)
    def test_basic_ranking(self):
        self.assertEqual(self.ac.suggest("micro"), ["microsoft", "microsoft teams", "microsoft azure"])
        self.assertEqual(self.ac.suggest("on"), ["onedrive", "onenote"]); self.assertEqual(self.ac.suggest("zzz"), [])
    def test_update_changes_ranking(self):
        self.ac.add("microwave", 1000)
        self.assertEqual(self.ac.suggest("micro")[0], "microwave"); self.assertEqual(self.ac.suggest("microw"), ["microwave"])
    def test_case_and_whitespace(self):
        self.ac.add("  OneNote ", 1); self.assertEqual(self.ac.suggest("ONEN"), ["onenote"])
    def test_fuzzy(self):
        self.assertIn("microsoft", self.ac.suggest_fuzzy("mircos", 2)); self.assertEqual(self.ac.suggest_fuzzy("outlok")[0], "outlook")
        self.assertEqual(self.ac.suggest_fuzzy("onedrive")[0], "onedrive")
    def test_cache_matches_brute_force_randomized(self):
        rng = random.Random(5); ac = Autocomplete(k=4)
        words = ["".join(rng.choice("abc") for _ in range(rng.randint(1, 6))) for _ in range(400)]
        for w in words: ac.add(w, rng.randint(1, 5))
        for _ in range(500):
            p = "".join(rng.choice("abc") for _ in range(rng.randint(0, 3)))
            self.assertEqual(ac.suggest(p), ac.top_k_brute(p), p)

if __name__ == "__main__": unittest.main()
