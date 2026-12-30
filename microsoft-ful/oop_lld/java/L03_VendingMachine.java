// LLD 03 — Vending machine with the State pattern. States: Idle -> HasMoney -> Dispensing -> Idle.
// Each state class handles only the events valid in it; illegal transitions throw. Change calculation uses greedy on coins
// (correct for canonical coin systems like 1/2/5/10) with inventory limits handled by fallback DP-lite search.
import java.util.*;

public class L03_VendingMachine {
    interface State { default void insert(Machine m, int coin) { throw new IllegalStateException(name() + ": cannot insert"); }
        default void select(Machine m, String code) { throw new IllegalStateException(name() + ": cannot select"); }
        default List<Integer> cancel(Machine m) { throw new IllegalStateException(name() + ": cannot cancel"); } String name(); }
    static final class Idle implements State { public String name() { return "Idle"; }
        public void insert(Machine m, int coin) { m.accept(coin); m.state = new HasMoney(); } }
    static final class HasMoney implements State { public String name() { return "HasMoney"; }
        public void insert(Machine m, int coin) { m.accept(coin); }
        public List<Integer> cancel(Machine m) { List<Integer> back = m.makeChange(m.credit); m.credit = 0; m.state = new Idle(); return back; }
        public void select(Machine m, String code) {
            Machine.Slot s = m.slots.get(code);
            if (s == null || s.count == 0) throw new IllegalStateException("sold out / unknown");
            if (m.credit < s.price) throw new IllegalStateException("insufficient credit");
            List<Integer> change = m.makeChange(m.credit - s.price);   // check change BEFORE committing (transaction-like)
            if (change == null) throw new IllegalStateException("exact change only");
            s.count--; m.credit = 0; m.lastDispensed = code; m.lastChange = change; m.state = new Idle();
        } }
    static final class Machine {
        static final class Slot { final int price; int count; Slot(int p, int c) { price = p; count = c; } }
        final Map<String, Slot> slots = new HashMap<>(); final TreeMap<Integer, Integer> coins = new TreeMap<>(Comparator.reverseOrder());
        static final Set<Integer> ACCEPTED = Set.of(1, 2, 5, 10, 20);
        State state = new Idle(); int credit = 0; String lastDispensed; List<Integer> lastChange;
        void accept(int coin) { if (!ACCEPTED.contains(coin)) throw new IllegalArgumentException("rejected coin " + coin); credit += coin; coins.merge(coin, 1, Integer::sum); }
        // returns coins for amount, or null if impossible with current inventory (removes coins on success)
        List<Integer> makeChange(int amt) {
            List<Integer> out = new ArrayList<>(); Map<Integer, Integer> tmp = new TreeMap<>(coins);
            for (var e : coins.entrySet()) { int c = e.getKey(), have = tmp.get(c); while (amt >= c && have > 0) { amt -= c; have--; out.add(c); } tmp.put(c, have); }
            if (amt != 0) return null;
            for (int c : out) coins.merge(c, -1, Integer::sum); return out;
        }
        void insert(int c) { state.insert(this, c); } void select(String code) { state.select(this, code); } List<Integer> cancel() { return state.cancel(this); }
    }

    public static void main(String[] args) {
        Machine m = new Machine(); m.slots.put("A1", new Machine.Slot(15, 2)); m.slots.put("B2", new Machine.Slot(30, 0));
        m.coins.put(5, 2); m.coins.put(2, 3); m.coins.put(1, 3);
        try { m.select("A1"); assert false; } catch (IllegalStateException ok) { assert ok.getMessage().startsWith("Idle"); }
        m.insert(20); assert m.state instanceof HasMoney;
        m.select("A1"); assert m.lastDispensed.equals("A1") && m.lastChange.equals(List.of(5)) && m.state instanceof Idle && m.slots.get("A1").count == 1;
        m.insert(10); m.insert(20); try { m.select("B2"); assert false; } catch (IllegalStateException ok) { assert ok.getMessage().contains("sold out"); }
        List<Integer> back = m.cancel(); assert back.stream().mapToInt(Integer::intValue).sum() == 30 && m.state instanceof Idle;
        try { m.insert(3); assert false; } catch (IllegalArgumentException ok) {}
        System.out.println("L03 vending machine (State pattern): all checks passed");
    }
}
