// SOLID with before/after examples. Interviewers ask "which principle does this violate and how would you fix it?"
import java.util.*;

public class S02_Solid {
    // S — Single Responsibility: one reason to change. Invoice data / tax calc / persistence / printing are separate.
    record Invoice(String customer, long amountPaise) {}
    static final class TaxCalculator { long gst(Invoice i) { return i.amountPaise() * 18 / 100; } }
    interface InvoiceRepository { void save(Invoice i); List<Invoice> all(); }
    static final class InMemoryInvoiceRepo implements InvoiceRepository { private final List<Invoice> l = new ArrayList<>(); public void save(Invoice i) { l.add(i); } public List<Invoice> all() { return l; } }

    // O — Open/Closed: add a new discount without editing existing code (strategy instead of if/else chain)
    interface Discount { long apply(long amt); }
    static final class NoDiscount implements Discount { public long apply(long a) { return a; } }
    static final class Percent implements Discount { final int p; Percent(int p) { this.p = p; } public long apply(long a) { return a * (100 - p) / 100; } }
    static final class FestiveFlat implements Discount { public long apply(long a) { return Math.max(0, a - 50_00); } }   // new class, nothing else edited

    // L — Liskov: subclasses must honour the base contract. Classic violation: Square extends Rectangle (setWidth breaks area expectations).
    // Fix: don't model Square as a mutable Rectangle; use an immutable Shape interface.
    interface Shape { long area(); }
    record Rectangle(long w, long h) implements Shape { public long area() { return w * h; } }
    record Square(long s) implements Shape { public long area() { return s * s; } }

    // I — Interface Segregation: don't force a SimplePrinter to implement fax()
    interface Printer { String print(String d); }
    interface Scanner { String scan(); }
    static final class SimplePrinter implements Printer { public String print(String d) { return "printed:" + d; } }
    static final class AllInOne implements Printer, Scanner { public String print(String d) { return "printed:" + d; } public String scan() { return "scanned"; } }

    // D — Dependency Inversion: high-level policy depends on an abstraction; the concrete sender is injected (testable!)
    interface Notifier { void send(String to, String msg); }
    static final class FakeNotifier implements Notifier { final List<String> sent = new ArrayList<>(); public void send(String to, String m) { sent.add(to + ":" + m); } }
    static final class OrderService {
        private final Notifier n; private final InvoiceRepository repo;
        OrderService(Notifier n, InvoiceRepository r) { this.n = n; this.repo = r; }          // constructor injection
        void place(Invoice i) { repo.save(i); n.send(i.customer(), "order placed"); }
    }

    public static void main(String[] args) {
        assert new TaxCalculator().gst(new Invoice("x", 100_00)) == 18_00;
        List<Discount> ds = List.of(new NoDiscount(), new Percent(10), new FestiveFlat());
        long[] exp = {1000_00, 900_00, 950_00}; for (int i = 0; i < 3; ++i) assert ds.get(i).apply(1000_00) == exp[i];
        List<Shape> shapes = List.of(new Rectangle(2, 3), new Square(3)); assert shapes.get(0).area() + shapes.get(1).area() == 15;
        assert new AllInOne().scan().equals("scanned") && new SimplePrinter().print("a").equals("printed:a");
        FakeNotifier fake = new FakeNotifier(); InMemoryInvoiceRepo repo = new InMemoryInvoiceRepo();
        new OrderService(fake, repo).place(new Invoice("asha", 500)); assert fake.sent.equals(List.of("asha:order placed")) && repo.all().size() == 1;
        System.out.println("S02 SOLID: all checks passed");
    }
}
