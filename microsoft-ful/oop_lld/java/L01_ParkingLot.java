// LLD 01 — Parking lot. The most-asked LLD question.
// Requirements (clarify these aloud first!): multiple floors; spot sizes SMALL/MEDIUM/LARGE; vehicles bike/car/truck;
// a vehicle fits a spot of its size or bigger; issue ticket at entry; fee by duration and vehicle type at exit;
// show free spots per floor; concurrency-safe (several entry gates).
// Entities: ParkingLot -> Floor -> Spot; Vehicle; Ticket; PricingStrategy; SpotAllocationStrategy.
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;

public class L01_ParkingLot {
    enum Size { SMALL, MEDIUM, LARGE }
    enum VehicleType { BIKE(Size.SMALL), CAR(Size.MEDIUM), TRUCK(Size.LARGE); final Size size; VehicleType(Size s) { size = s; } }
    record Vehicle(String plate, VehicleType type) {}
    static final class Spot {
        final String id; final Size size; private Vehicle parked;
        Spot(String id, Size s) { this.id = id; this.size = s; }
        synchronized boolean tryPark(Vehicle v) { if (parked != null) return false; parked = v; return true; }   // atomic claim
        synchronized void free() { parked = null; }
        synchronized boolean isFree() { return parked == null; }
    }
    static final class Floor {
        final int no; final List<Spot> spots = new ArrayList<>();
        Floor(int no, int small, int medium, int large) { this.no = no; int i = 0;
            for (int k = 0; k < small; ++k) spots.add(new Spot(no + "-S" + i++, Size.SMALL));
            for (int k = 0; k < medium; ++k) spots.add(new Spot(no + "-M" + i++, Size.MEDIUM));
            for (int k = 0; k < large; ++k) spots.add(new Spot(no + "-L" + i++, Size.LARGE)); }
        long free(Size s) { return spots.stream().filter(x -> x.size == s && x.isFree()).count(); }
    }
    record Ticket(long id, Vehicle vehicle, Spot spot, long entryMillis) {}
    interface PricingStrategy { long feePaise(Ticket t, long exitMillis); }
    static final class HourlyPricing implements PricingStrategy {
        private final Map<VehicleType, Long> perHour = Map.of(VehicleType.BIKE, 20_00L, VehicleType.CAR, 50_00L, VehicleType.TRUCK, 100_00L);
        public long feePaise(Ticket t, long exit) { long hours = Math.max(1, (exit - t.entryMillis() + 3_599_999) / 3_600_000); return hours * perHour.get(t.vehicle().type()); }   // round up, min 1h
    }
    interface SpotAllocationStrategy { Optional<Spot> allocate(List<Floor> floors, Vehicle v); }
    static final class NearestFirst implements SpotAllocationStrategy {   // smallest fitting size first, lowest floor first
        public Optional<Spot> allocate(List<Floor> floors, Vehicle v) {
            for (Size s : Size.values()) { if (s.ordinal() < v.type().size.ordinal()) continue;
                for (Floor f : floors) for (Spot sp : f.spots) if (sp.size == s && sp.tryPark(v)) return Optional.of(sp); }
            return Optional.empty();
        }
    }
    static final class ParkingLot {
        private final List<Floor> floors; private final PricingStrategy pricing; private final SpotAllocationStrategy alloc;
        private final Map<Long, Ticket> active = new ConcurrentHashMap<>(); private final AtomicLong ids = new AtomicLong();
        ParkingLot(List<Floor> f, PricingStrategy p, SpotAllocationStrategy a) { floors = f; pricing = p; alloc = a; }
        Optional<Ticket> enter(Vehicle v, long now) {
            return alloc.allocate(floors, v).map(sp -> { Ticket t = new Ticket(ids.incrementAndGet(), v, sp, now); active.put(t.id(), t); return t; });
        }
        long exit(long ticketId, long now) {
            Ticket t = active.remove(ticketId); if (t == null) throw new IllegalArgumentException("unknown or already used ticket");
            t.spot().free(); return pricing.feePaise(t, now);
        }
        long free(Size s) { return floors.stream().mapToLong(f -> f.free(s)).sum(); }
    }

    public static void main(String[] args) throws Exception {
        ParkingLot lot = new ParkingLot(List.of(new Floor(0, 1, 2, 1), new Floor(1, 1, 1, 0)), new HourlyPricing(), new NearestFirst());
        Ticket bike = lot.enter(new Vehicle("KA01", VehicleType.BIKE), 0).orElseThrow();
        assert bike.spot().size == Size.SMALL;
        Ticket bike2 = lot.enter(new Vehicle("KA02", VehicleType.BIKE), 0).orElseThrow(); assert bike2.spot().id.startsWith("1-S");
        Ticket bike3 = lot.enter(new Vehicle("KA03", VehicleType.BIKE), 0).orElseThrow(); assert bike3.spot().size == Size.MEDIUM;   // overflow to bigger spot
        Ticket truck = lot.enter(new Vehicle("TR1", VehicleType.TRUCK), 0).orElseThrow();
        assert lot.enter(new Vehicle("TR2", VehicleType.TRUCK), 0).isEmpty();   // no large spot left
        assert lot.exit(truck.id(), 90 * 60_000) == 200_00;                      // 1.5h -> 2h * ₹100
        assert lot.exit(bike.id(), 10 * 60_000) == 20_00;                        // minimum 1 hour
        try { lot.exit(bike.id(), 0); assert false; } catch (IllegalArgumentException ok) {}

        // Concurrency check: 8 gates race for the remaining medium spots; never double-allocate
        ExecutorService pool = Executors.newFixedThreadPool(8); List<Future<Optional<Ticket>>> fs = new ArrayList<>();
        for (int i = 0; i < 50; ++i) { int k = i; fs.add(pool.submit(() -> lot.enter(new Vehicle("C" + k, VehicleType.CAR), 0))); }
        Set<String> spots = new HashSet<>(); int ok = 0;
        for (var f : fs) { var t = f.get(); if (t.isPresent()) { ++ok; assert spots.add(t.get().spot().id) : "double allocation!"; } }
        pool.shutdown();
        assert ok == 3 : ok;   // 3 medium spots minus 1 taken by bike3 = 2, plus the large spot the truck freed = 3
        System.out.println("L01 parking lot: all checks passed (" + ok + " cars parked concurrently, no double allocation)");
    }
}
