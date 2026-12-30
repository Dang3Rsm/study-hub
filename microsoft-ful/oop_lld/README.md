# OOP & low-level design (LLD)

Microsoft rounds often include an **object-oriented design** question ("design a parking lot / elevator / file system"),
or a coding question where class design is judged (clean APIs, extensibility, tests). Language: Java here. It reads almost like C#,
which Microsoft uses heavily. Use C++, Java, C# or Python in interviews, whichever you are fastest and cleanest in.

```bash
./run_all.sh                       # compiles and runs all lessons with assertions on (JDK 17+)
javac -d /tmp/o java/L01_ParkingLot.java && java -ea -cp /tmp/o L01_ParkingLot
```

| File | Topic |
|---|---|
| S01_OopPillars | encapsulation, abstraction, inheritance, polymorphism, overloading vs overriding, equals/hashCode, records, composition |
| S02_Solid | each SOLID principle as a violation-and-fix pair, dependency injection for testability |
| S03_DesignPatterns | Singleton, Factory, Builder, Adapter, Decorator, Proxy, Observer, Command (undo), Chain of Responsibility, Template Method, Iterator |
| C01_Concurrency | bounded blocking queue, print-in-order, multithreaded FizzBuzz, deadlock + lock ordering, RW lock, race demo, CompletableFuture |
| L01_ParkingLot | strategies for pricing and allocation, thread-safe spot claiming, concurrency test |
| L02_Elevator | per-car state machine, LOOK scheduling, dispatcher strategy |
| L03_VendingMachine | State pattern, transactional change-making |
| L04_Splitwise | split strategies, paise rounding, debt simplification |
| L05_FileSystem | Composite pattern, path walking, recursive size, find |
| L06_TicTacToe | N×N O(1) win check, Player interface, minimax bot |

## The LLD interview recipe (45 minutes)
1. **Clarify requirements (5 min).** List functional requirements, mark what's in and out of scope, ask about scale and concurrency.
2. **Identify entities and relationships (5 min).** Nouns become classes and verbs become methods. Draw a quick class diagram: is-a vs has-a, multiplicities.
3. **Define APIs (5 min).** Write the public methods with signatures and the exceptions or errors they raise.
4. **Pick patterns where change is expected.** Pricing becomes a Strategy, machine modes become State, notifications become Observer, object creation becomes Factory/Builder.
5. **Code the core flows (20 min).** Use enums, immutable value objects, and no public fields. Validate inputs.
6. **Discuss extensions (5 min).** Concurrency (what's shared, which locks or atomics), persistence, testing, and adding a new type without modifying old code (open/closed principle).

Common mistakes: jumping into code without requirements; god classes; using `double` for money; ignoring concurrency;
inheritance where composition fits; not being able to say what's thread-safe.

## Design these yourself (no reference; time-box 45 min each, then review against the recipe)
1. Library management (members, copies vs books, reservations, fines)
2. Movie ticket booking (BookMyShow): seat locking with timeouts, concurrency on the same seat
3. Snake and ladder / chess (board, pieces, move validation, Strategy for player types)
4. Logger framework (levels, appenders/sinks, formatters, async, Chain of Responsibility)
5. In-memory cache with eviction policies (LRU/LFU/TTL via Strategy), thread-safe
6. Rate limiter library (token bucket, sliding window log, sliding window counter)
7. Notification service (email/SMS/push channels, templates, retries, user preferences)
8. Meeting room scheduler / calendar (interval conflicts, recurring events)
9. ATM (state machine, cash dispenser with denominations, card/PIN auth)
10. Hotel booking, ride sharing (Uber LLD), food delivery, Stack Overflow, Amazon locker, digital wallet
