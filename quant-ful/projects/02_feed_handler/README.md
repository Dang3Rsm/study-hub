# Project 02 — Binary Market-Data Feed Handler (C++)

Real exchanges publish **binary** feeds (NASDAQ ITCH, CME MDP3/SBE, NSE TBT) over UDP multicast.
A feed handler decodes them as fast as possible and rebuilds the order book. This project uses a
simplified ITCH-like protocol (`protocol.hpp`) so you can practise without exchange data.

## Run
```bash
g++ -std=c++20 -O3 -march=native gen_feed.cpp -o gen_feed && ./gen_feed feed.bin 3000000
g++ -std=c++20 -O3 -march=native feed_handler.cpp -o feed_handler && ./feed_handler feed.bin
```

## Concepts
* **Packed structs, big-endian fields** — `#pragma pack`, `__builtin_bswap*`, `memcpy` loads (no UB from misaligned casts).
* **Length-prefixed framing** — always advance by the length, so unknown message types can be skipped (forward compatibility).
* **Sequence numbers** — gap ⇒ request retransmit (MoldUDP64 rerequest) or resync from snapshot.
* **L3 (market-by-order) → L2 (market-by-price) → L1 (BBO)** derivation.
* **mmap + MAP_POPULATE** for replaying captured pcap/binary files (backtesting uses the *same* code path as live).

## Milestones
1. Read the generator; draw the byte layout of each message on paper (offsets!).
2. Replace `std::unordered_map` / `std::map` in `L3Book` with `projects/01_order_book`'s techniques (flat price array, pool). Target: >2× throughput.
3. Make the handler a template on a `Listener` (CRTP) that receives `on_bbo(bid, ask)` callbacks.
4. Inject gaps in the generator (skip seq numbers) and implement a recovery state machine: `LIVE → GAP_DETECTED → BUFFERING → RECOVERED`.
5. Stretch: read a real **NASDAQ ITCH 5.0** sample file (published on NASDAQ's FTP: `emi.nasdaq.com/ITCH/`) and parse it — the spec PDF is public.
6. Stretch: receive the feed over UDP multicast (see `os/experiments/08_udp_multicast.c`) with A/B line arbitration.
