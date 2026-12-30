// The design patterns that actually come up in SDE interviews, each minimal and runnable.
// Creational: Singleton, Factory, Builder. Structural: Adapter, Decorator, Proxy, Facade.
// Behavioural: Strategy, Observer, State, Command (undo), Chain of Responsibility, Iterator, Template Method.
import java.util.*;
import java.util.function.*;

public class S03_DesignPatterns {
    // Singleton: thread-safe lazy init via holder class (JVM guarantees class init is thread-safe)
    static final class Config { private Config() {} private static final class Holder { static final Config I = new Config(); } static Config get() { return Holder.I; } }

    // Factory: callers depend on the interface; creation logic in one place
    interface Payment { String pay(long amt); }
    static Payment paymentFactory(String type) {
        return switch (type) { case "upi" -> a -> "UPI " + a; case "card" -> a -> "CARD " + a; default -> throw new IllegalArgumentException(type); };
    }
    // Builder: many optional params, immutable result, readable call site
    static final class HttpRequest {
        final String url, method; final Map<String, String> headers; final int timeoutMs;
        private HttpRequest(Builder b) { url = b.url; method = b.method; headers = Map.copyOf(b.headers); timeoutMs = b.timeoutMs; }
        static Builder to(String url) { return new Builder(url); }
        static final class Builder { private final String url; private String method = "GET"; private final Map<String, String> headers = new HashMap<>(); private int timeoutMs = 1000;
            Builder(String u) { url = u; } Builder method(String m) { method = m; return this; } Builder header(String k, String v) { headers.put(k, v); return this; }
            Builder timeout(int t) { timeoutMs = t; return this; } HttpRequest build() { if (url.isEmpty()) throw new IllegalStateException(); return new HttpRequest(this); } }
    }
    // Adapter: make a legacy API fit the interface we want
    static final class LegacyXmlWeather { String xml() { return "<t>31</t>"; } }
    interface Weather { int celsius(); }
    static final class XmlWeatherAdapter implements Weather { final LegacyXmlWeather w; XmlWeatherAdapter(LegacyXmlWeather w) { this.w = w; }
        public int celsius() { String s = w.xml(); return Integer.parseInt(s.substring(3, s.length() - 4)); } }
    // Decorator: add behaviour by wrapping (java.io streams are decorators)
    interface Coffee { long cost(); String desc(); }
    record Espresso() implements Coffee { public long cost() { return 100; } public String desc() { return "espresso"; } }
    record Milk(Coffee c) implements Coffee { public long cost() { return c.cost() + 30; } public String desc() { return c.desc() + "+milk"; } }
    record Sugar(Coffee c) implements Coffee { public long cost() { return c.cost() + 10; } public String desc() { return c.desc() + "+sugar"; } }
    // Proxy: same interface, controls access (caching, lazy loading, auth)
    interface Image { String render(); }
    static final class RealImage implements Image { static int loads = 0; RealImage() { ++loads; } public String render() { return "pixels"; } }
    static final class LazyImage implements Image { private RealImage real; public String render() { if (real == null) real = new RealImage(); return real.render(); } }
    // Observer: publisher notifies subscribers (event systems, UI, pub/sub)
    static final class StockTicker { private final List<Consumer<Double>> subs = new ArrayList<>(); void subscribe(Consumer<Double> s) { subs.add(s); } void publish(double p) { subs.forEach(s -> s.accept(p)); } }
    // Strategy: interchangeable algorithms (see S02 Discount). Command with undo:
    interface Command { void exec(); void undo(); }
    static final class Editor { final StringBuilder text = new StringBuilder(); final Deque<Command> history = new ArrayDeque<>();
        void run(Command c) { c.exec(); history.push(c); } void undo() { if (!history.isEmpty()) history.pop().undo(); }
        Command append(String s) { return new Command() { public void exec() { text.append(s); } public void undo() { text.setLength(text.length() - s.length()); } }; } }
    // Chain of responsibility: request passes along handlers (middleware, approval chains)
    static abstract class Approver { Approver next; Approver then(Approver n) { next = n; return n; }
        String approve(long amt) { return canHandle(amt) ? name() : next != null ? next.approve(amt) : "board"; } abstract boolean canHandle(long a); abstract String name(); }
    static final class Lead extends Approver { boolean canHandle(long a) { return a <= 1_000; } String name() { return "lead"; } }
    static final class Manager extends Approver { boolean canHandle(long a) { return a <= 10_000; } String name() { return "manager"; } }
    // Template method: fixed skeleton, steps overridden
    static abstract class DataExporter { final String export() { return header() + body() + "END"; } String header() { return "H|"; } abstract String body(); }
    static final class CsvExporter extends DataExporter { String body() { return "a,b|"; } }
    // Iterator: traverse without exposing internals
    static final class Range implements Iterable<Integer> { final int lo, hi; Range(int l, int h) { lo = l; hi = h; }
        public Iterator<Integer> iterator() { return new Iterator<>() { int cur = lo; public boolean hasNext() { return cur < hi; } public Integer next() { if (!hasNext()) throw new NoSuchElementException(); return cur++; } }; } }

    public static void main(String[] args) {
        assert Config.get() == Config.get();
        assert paymentFactory("upi").pay(5).equals("UPI 5");
        HttpRequest r = HttpRequest.to("https://x").method("POST").header("A", "1").timeout(50).build(); assert r.method.equals("POST") && r.timeoutMs == 50;
        assert new XmlWeatherAdapter(new LegacyXmlWeather()).celsius() == 31;
        Coffee c = new Sugar(new Milk(new Espresso())); assert c.cost() == 140 && c.desc().equals("espresso+milk+sugar");
        Image img = new LazyImage(); assert RealImage.loads == 0; img.render(); img.render(); assert RealImage.loads == 1;
        List<Double> seen = new ArrayList<>(); StockTicker t = new StockTicker(); t.subscribe(seen::add); t.subscribe(p -> {}); t.publish(101.5); assert seen.equals(List.of(101.5));
        Editor e = new Editor(); e.run(e.append("hello")); e.run(e.append(" world")); e.undo(); assert e.text.toString().equals("hello");
        Approver chain = new Lead(); chain.then(new Manager()); assert chain.approve(500).equals("lead") && chain.approve(5_000).equals("manager") && chain.approve(50_000).equals("board");
        assert new CsvExporter().export().equals("H|a,b|END");
        int s = 0; for (int x : new Range(1, 5)) s += x; assert s == 10;
        System.out.println("S03 design patterns: all checks passed");
    }
}
