// LLD 02 — Elevator system. Focus: state machine per car, request dispatching strategy, SCAN/LOOK scheduling.
// Simplified as a discrete-time simulation so behaviour is testable deterministically.
import java.util.*;

public class L02_Elevator {
    enum Dir { UP, DOWN, IDLE }
    static final class Car {
        final int id; int floor = 0; Dir dir = Dir.IDLE;
        final TreeSet<Integer> up = new TreeSet<>(), down = new TreeSet<>();   // pending stops
        final List<Integer> visited = new ArrayList<>();
        Car(int id) { this.id = id; }
        void addStop(int f) { if (f > floor) up.add(f); else if (f < floor) down.add(f); else visited.add(f); if (dir == Dir.IDLE) dir = f > floor ? Dir.UP : f < floor ? Dir.DOWN : Dir.IDLE; }
        // LOOK algorithm: keep going in current direction while requests exist ahead, then reverse
        void step() {
            if (dir == Dir.UP) { if (up.isEmpty()) { dir = down.isEmpty() ? Dir.IDLE : Dir.DOWN; return; } floor++; if (up.remove(floor)) visited.add(floor); }
            else if (dir == Dir.DOWN) { if (down.isEmpty()) { dir = up.isEmpty() ? Dir.IDLE : Dir.UP; return; } floor--; if (down.remove(floor)) visited.add(floor); }
            if (dir == Dir.UP && up.isEmpty()) dir = down.isEmpty() ? Dir.IDLE : Dir.DOWN;
            if (dir == Dir.DOWN && down.isEmpty()) dir = up.isEmpty() ? Dir.IDLE : Dir.UP;
        }
        int load() { return up.size() + down.size(); }
    }
    interface Dispatcher { Car choose(List<Car> cars, int floor, Dir wanted); }
    // Cost = distance, with a penalty if the car is moving away from the caller
    static final class NearestSuitable implements Dispatcher {
        public Car choose(List<Car> cars, int floor, Dir wanted) {
            Car best = null; int bestCost = Integer.MAX_VALUE;
            for (Car c : cars) {
                int d = Math.abs(c.floor - floor);
                boolean onTheWay = c.dir == Dir.IDLE || (c.dir == Dir.UP && floor >= c.floor && wanted == Dir.UP) || (c.dir == Dir.DOWN && floor <= c.floor && wanted == Dir.DOWN);
                int cost = d + (onTheWay ? 0 : 20) + c.load();
                if (cost < bestCost) { bestCost = cost; best = c; }
            }
            return best;
        }
    }
    static final class Building {
        final List<Car> cars = new ArrayList<>(); final Dispatcher dispatcher;
        Building(int n, Dispatcher d) { for (int i = 0; i < n; ++i) cars.add(new Car(i)); dispatcher = d; }
        Car hallCall(int floor, Dir dir) { Car c = dispatcher.choose(cars, floor, dir); c.addStop(floor); return c; }   // button outside
        void carCall(Car c, int floor) { c.addStop(floor); }                                                          // button inside
        void tick(int n) { for (int i = 0; i < n; ++i) cars.forEach(Car::step); }
    }

    public static void main(String[] args) {
        Car c = new Car(0); c.addStop(5); c.addStop(2); c.addStop(8);
        for (int i = 0; i < 20; ++i) c.step(); assert c.visited.equals(List.of(2, 5, 8)) : c.visited;      // sweeps up, in order
        c.addStop(3); c.addStop(6); c.addStop(1); for (int i = 0; i < 20; ++i) c.step(); assert c.visited.subList(3, 6).equals(List.of(6, 3, 1)) : c.visited;   // sweeps down
        assert c.dir == Dir.IDLE;
        Building b = new Building(2, new NearestSuitable());
        Car a = b.hallCall(0, Dir.UP); b.carCall(a, 10); b.tick(3);          // car a heading up, at floor 3
        Car second = b.hallCall(1, Dir.UP);                                    // a is moving away from floor 1 -> pick the idle car
        assert second != a : "should choose the idle car";
        Car third = b.hallCall(7, Dir.UP); assert third == a : "car on the way up should take it";
        b.tick(15); assert a.visited.containsAll(List.of(7, 10)) && second.visited.contains(1);
        System.out.println("L02 elevator: all checks passed");
    }
}
