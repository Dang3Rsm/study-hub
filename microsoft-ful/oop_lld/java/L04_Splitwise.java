// LLD 04 — Splitwise (expense sharing). Splits: EQUAL, EXACT, PERCENT (strategy). Balances as a net ledger.
// Follow-up asked often: "simplify debts" = minimise number of transactions (greedy max-creditor/max-debtor heaps).
// Rounding: work in paise; give the leftover paise to the first participants so totals always match exactly.
import java.util.*;

public class L04_Splitwise {
    interface SplitStrategy { Map<String, Long> split(long amount, List<String> users, List<Long> params); }
    static final class Equal implements SplitStrategy { public Map<String, Long> split(long amt, List<String> u, List<Long> p) {
        Map<String, Long> m = new LinkedHashMap<>(); long base = amt / u.size(), rem = amt % u.size();
        for (int i = 0; i < u.size(); ++i) m.put(u.get(i), base + (i < rem ? 1 : 0)); return m; } }
    static final class Exact implements SplitStrategy { public Map<String, Long> split(long amt, List<String> u, List<Long> p) {
        if (p.stream().mapToLong(Long::longValue).sum() != amt) throw new IllegalArgumentException("exact amounts must sum to total");
        Map<String, Long> m = new LinkedHashMap<>(); for (int i = 0; i < u.size(); ++i) m.put(u.get(i), p.get(i)); return m; } }
    static final class Percent implements SplitStrategy { public Map<String, Long> split(long amt, List<String> u, List<Long> p) {
        if (p.stream().mapToLong(Long::longValue).sum() != 100) throw new IllegalArgumentException("percents must sum to 100");
        Map<String, Long> m = new LinkedHashMap<>(); long given = 0;
        for (int i = 0; i < u.size(); ++i) { long s = amt * p.get(i) / 100; m.put(u.get(i), s); given += s; }
        m.merge(u.get(0), amt - given, Long::sum); return m; } }   // rounding leftover

    static final class Ledger {
        private final Map<String, Long> net = new TreeMap<>();   // +ve: is owed money, -ve: owes money
        void addExpense(String payer, long amount, List<String> users, SplitStrategy s, List<Long> params) {
            Map<String, Long> shares = s.split(amount, users, params);
            net.merge(payer, amount, Long::sum);
            shares.forEach((u, sh) -> net.merge(u, -sh, Long::sum));
        }
        long balance(String u) { return net.getOrDefault(u, 0L); }
        // Greedy settle: match the largest creditor with the largest debtor. At most (n-1) transfers.
        List<String> simplify() {
            PriorityQueue<long[]> cred = new PriorityQueue<>((a, b) -> Long.compare(b[0], a[0])), debt = new PriorityQueue<>((a, b) -> Long.compare(b[0], a[0]));
            List<String> names = new ArrayList<>(net.keySet());
            for (int i = 0; i < names.size(); ++i) { long v = net.get(names.get(i)); if (v > 0) cred.add(new long[]{v, i}); else if (v < 0) debt.add(new long[]{-v, i}); }
            List<String> tx = new ArrayList<>();
            while (!cred.isEmpty()) {
                long[] c = cred.poll(), d = debt.poll(); long x = Math.min(c[0], d[0]);
                tx.add(names.get((int) d[1]) + "->" + names.get((int) c[1]) + ":" + x);
                if (c[0] > x) cred.add(new long[]{c[0] - x, c[1]}); if (d[0] > x) debt.add(new long[]{d[0] - x, d[1]});
            }
            return tx;
        }
    }

    public static void main(String[] args) {
        Ledger l = new Ledger();
        l.addExpense("A", 1000, List.of("A", "B", "C"), new Equal(), List.of());              // 334, 333, 333
        assert l.balance("A") == 666 && l.balance("B") == -333 && l.balance("C") == -333;
        l.addExpense("B", 500, List.of("A", "C"), new Exact(), List.of(200L, 300L));
        l.addExpense("C", 999, List.of("A", "B", "C"), new Percent(), List.of(50L, 25L, 25L));
        long sum = 0; for (String u : List.of("A", "B", "C")) sum += l.balance(u); assert sum == 0 : "ledger must balance";
        List<String> tx = l.simplify(); assert tx.size() <= 2 : tx;
        try { l.addExpense("A", 100, List.of("A", "B"), new Exact(), List.of(10L, 20L)); assert false; } catch (IllegalArgumentException ok) {}
        System.out.println("L04 splitwise: balances " + Map.of("A", l.balance("A"), "B", l.balance("B"), "C", l.balance("C")) + ", settle: " + tx);
    }
}
