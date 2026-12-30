// OOP pillars in Java: encapsulation, abstraction, inheritance, polymorphism, plus
// overloading vs overriding, abstract class vs interface, equals/hashCode, immutability, composition.
// Run: javac S01_OopPillars.java && java -ea S01_OopPillars
import java.util.*;

public class S01_OopPillars {
    // Encapsulation: state is private, invariants enforced in one place
    static final class BankAccount {
        private final String id; private long balancePaise;          // money in integer minor units, never double
        BankAccount(String id, long initial) { if (initial < 0) throw new IllegalArgumentException("negative"); this.id = id; this.balancePaise = initial; }
        void withdraw(long amt) { if (amt <= 0 || amt > balancePaise) throw new IllegalStateException("insufficient funds"); balancePaise -= amt; }
        void deposit(long amt) { if (amt <= 0) throw new IllegalArgumentException("bad amount"); balancePaise += amt; }
        long balance() { return balancePaise; }
    }
    // Abstraction + inheritance: abstract class shares state/code; interface declares capability
    interface Drawable { String draw(); default String describe() { return "drawable " + draw(); } }
    static abstract class Shape implements Drawable {
        private final String name; protected Shape(String n) { name = n; }
        abstract double area();                                       // must override
        public String draw() { return name + String.format("(%.2f)", area()); }
    }
    static final class Circle extends Shape { final double r; Circle(double r) { super("circle"); this.r = r; } double area() { return Math.PI * r * r; } }
    static final class Rect extends Shape { final double w, h; Rect(double w, double h) { super("rect"); this.w = w; this.h = h; } double area() { return w * h; } }

    // Overloading = compile-time choice by signature; overriding = run-time choice by object type (dynamic dispatch)
    static String kind(Object o) { return "object"; }
    static String kind(String s) { return "string"; }

    // Value object: immutable, equals + hashCode consistent (needed for HashMap/HashSet keys)
    static final class Point {
        private final int x, y; Point(int x, int y) { this.x = x; this.y = y; }
        @Override public boolean equals(Object o) { return o instanceof Point p && p.x == x && p.y == y; }
        @Override public int hashCode() { return Objects.hash(x, y); }
    }
    record Money(long paise, String currency) { Money { if (paise < 0) throw new IllegalArgumentException(); } }   // Java 16+ record = immutable value type

    // Composition over inheritance: a Car HAS an Engine, it is not an Engine
    interface Engine { String start(); }
    static final class Petrol implements Engine { public String start() { return "vroom"; } }
    static final class Electric implements Engine { public String start() { return "hum"; } }
    static final class Car { private final Engine e; Car(Engine e) { this.e = e; } String start() { return e.start(); } }

    public static void main(String[] args) {
        BankAccount a = new BankAccount("A1", 10_000); a.withdraw(2_500); a.deposit(500); assert a.balance() == 8_000;
        try { a.withdraw(1_000_000); assert false; } catch (IllegalStateException ex) { /* expected */ }

        List<Shape> shapes = List.of(new Circle(1), new Rect(2, 3));
        double total = 0; for (Shape s : shapes) total += s.area();   // polymorphism: one call site, different behaviour
        assert Math.abs(total - (Math.PI + 6)) < 1e-9;
        assert shapes.get(1).describe().equals("drawable rect(6.00)");

        Object o = "hello"; assert kind(o).equals("object") && kind("hello").equals("string");   // static type decides overload!

        Set<Point> pts = new HashSet<>(List.of(new Point(1, 2), new Point(1, 2))); assert pts.size() == 1;
        assert new Money(100, "INR").equals(new Money(100, "INR"));
        assert new Car(new Electric()).start().equals("hum") && new Car(new Petrol()).start().equals("vroom");
        System.out.println("S01 OOP pillars: all checks passed");
    }
}
