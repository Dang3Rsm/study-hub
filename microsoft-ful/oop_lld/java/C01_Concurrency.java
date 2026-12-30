// Concurrency questions asked in SDE rounds, in Java:
// 1) bounded blocking queue (wait/notifyAll and the "while not if" rule)  2) print in order across threads (semaphores)
// 3) FizzBuzz multithreaded  4) bank transfer deadlock and the lock-ordering fix  5) read-write lock cache
// 6) thread pool + futures + CompletableFuture  7) race condition demo with AtomicLong / LongAdder fix
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;
import java.util.concurrent.locks.*;

public class C01_Concurrency {
    static final class BoundedBlockingQueue<T> {
        private final Object[] buf; private int head, size;
        BoundedBlockingQueue(int cap) { buf = new Object[cap]; }
        synchronized void put(T x) throws InterruptedException { while (size == buf.length) wait(); buf[(head + size++) % buf.length] = x; notifyAll(); }   // while: spurious wakeups
        @SuppressWarnings("unchecked") synchronized T take() throws InterruptedException { while (size == 0) wait(); T x = (T) buf[head]; buf[head] = null; head = (head + 1) % buf.length; --size; notifyAll(); return x; }
    }
    // LeetCode 1114 Print in Order: semaphores as "baton passing"
    static final class InOrder { final Semaphore s2 = new Semaphore(0), s3 = new Semaphore(0); final StringBuffer out = new StringBuffer();
        void first() { out.append("first"); s2.release(); } void second() throws InterruptedException { s2.acquire(); out.append("second"); s3.release(); }
        void third() throws InterruptedException { s3.acquire(); out.append("third"); } }
    // LeetCode 1195 FizzBuzz multithreaded: one shared counter, each thread waits for "its" numbers
    static final class FizzBuzz { final int n; int cur = 1; final List<String> out = new ArrayList<>(); FizzBuzz(int n) { this.n = n; }
        synchronized void run(java.util.function.IntPredicate mine, java.util.function.IntFunction<String> emit) throws InterruptedException {
            while (true) { while (cur <= n && !mine.test(cur)) wait(); if (cur > n) { notifyAll(); return; } out.add(emit.apply(cur)); ++cur; notifyAll(); } } }
    // Deadlock: transfer(a,b) and transfer(b,a) concurrently each hold one lock and wait for the other.
    // Fix: global lock ordering (always lock the lower id first). Alternatives: tryLock with timeout, single lock.
    static final class Account { final int id; long bal; final ReentrantLock lock = new ReentrantLock(); Account(int id, long b) { this.id = id; bal = b; } }
    static void transfer(Account from, Account to, long amt) {
        Account first = from.id < to.id ? from : to, second = from.id < to.id ? to : from;
        first.lock.lock(); try { second.lock.lock(); try { if (from.bal >= amt) { from.bal -= amt; to.bal += amt; } } finally { second.lock.unlock(); } } finally { first.lock.unlock(); }
    }
    // Read-mostly cache: many readers in parallel, writers exclusive
    static final class RwCache<K, V> { private final Map<K, V> m = new HashMap<>(); private final ReadWriteLock rw = new ReentrantReadWriteLock();
        V get(K k) { rw.readLock().lock(); try { return m.get(k); } finally { rw.readLock().unlock(); } }
        void put(K k, V v) { rw.writeLock().lock(); try { m.put(k, v); } finally { rw.writeLock().unlock(); } } }

    static int unsafeCounter = 0;
    public static void main(String[] args) throws Exception {
        BoundedBlockingQueue<Integer> q = new BoundedBlockingQueue<>(4); long[] sum = {0};
        Thread prod = new Thread(() -> { try { for (int i = 1; i <= 10_000; ++i) q.put(i); q.put(-1); } catch (InterruptedException e) { Thread.currentThread().interrupt(); } });
        Thread cons = new Thread(() -> { try { for (int x; (x = q.take()) != -1;) sum[0] += x; } catch (InterruptedException e) { Thread.currentThread().interrupt(); } });
        prod.start(); cons.start(); prod.join(); cons.join(); assert sum[0] == 50_005_000L;

        InOrder io = new InOrder(); Thread t3 = new Thread(() -> { try { io.third(); } catch (InterruptedException e) {} }), t2 = new Thread(() -> { try { io.second(); } catch (InterruptedException e) {} });
        t3.start(); t2.start(); Thread.sleep(20); io.first(); t2.join(); t3.join(); assert io.out.toString().equals("firstsecondthird");

        FizzBuzz fb = new FizzBuzz(15); List<Thread> ts = List.of(
            new Thread(() -> { try { fb.run(i -> i % 15 == 0, i -> "fizzbuzz"); } catch (InterruptedException e) {} }),
            new Thread(() -> { try { fb.run(i -> i % 3 == 0 && i % 5 != 0, i -> "fizz"); } catch (InterruptedException e) {} }),
            new Thread(() -> { try { fb.run(i -> i % 5 == 0 && i % 3 != 0, i -> "buzz"); } catch (InterruptedException e) {} }),
            new Thread(() -> { try { fb.run(i -> i % 3 != 0 && i % 5 != 0, Integer::toString); } catch (InterruptedException e) {} }));
        ts.forEach(Thread::start); for (Thread t : ts) t.join(); assert fb.out.get(14).equals("fizzbuzz") && fb.out.get(2).equals("fizz") && fb.out.size() == 15;

        Account a = new Account(1, 1_000_000), b = new Account(2, 1_000_000); ExecutorService pool = Executors.newFixedThreadPool(8);
        List<Future<?>> fs = new ArrayList<>(); for (int i = 0; i < 20_000; ++i) { boolean ab = i % 2 == 0; fs.add(pool.submit(() -> { if (ab) transfer(a, b, 7); else transfer(b, a, 7); })); }
        for (var f : fs) f.get(5, TimeUnit.SECONDS);   // would time out if we deadlocked
        assert a.bal + b.bal == 2_000_000 : "money must be conserved";

        RwCache<String, Integer> cache = new RwCache<>(); cache.put("x", 1); assert cache.get("x") == 1;

        // Race condition: ++ is read-modify-write, not atomic
        AtomicLong atomic = new AtomicLong(); LongAdder adder = new LongAdder(); List<Future<?>> rs = new ArrayList<>();
        for (int t = 0; t < 8; ++t) rs.add(pool.submit(() -> { for (int i = 0; i < 100_000; ++i) { unsafeCounter++; atomic.incrementAndGet(); adder.increment(); } }));
        for (var f : rs) f.get();
        assert atomic.get() == 800_000 && adder.sum() == 800_000;
        CompletableFuture<Integer> cf = CompletableFuture.supplyAsync(() -> 20, pool).thenCombine(CompletableFuture.supplyAsync(() -> 22, pool), Integer::sum);
        assert cf.get() == 42;
        pool.shutdown(); pool.awaitTermination(5, TimeUnit.SECONDS);
        System.out.println("C01 concurrency: all checks passed. unsynchronised counter = " + unsafeCounter + " (expected 800000: that gap is the race)");
    }
}
