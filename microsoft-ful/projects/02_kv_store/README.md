# Project 02: crash-safe key-value store (C++20, Bitcask design)

The storage engine idea behind Riak's Bitcask, and a simpler cousin of the LSM trees in RocksDB, Cassandra and Cosmos DB's
storage layer. It teaches file I/O, durability, checksums, crash recovery, compaction, and **model-based testing**.

```bash
make test     # built with AddressSanitizer + UBSan
make bench
```

## Design
* **Log record:** `[crc32][key_len][val_len][flags][key][value]`, appended to a single file. A delete appends a *tombstone*.
* **Index:** an in-memory hash map `key → (value offset, length)`, so a get is one `pread`. The limit: all keys must fit in RAM.
* **Recovery:** scan the log from the start and verify each CRC. At the first torn or corrupt record, truncate the file there.
* **Compaction:** write the live records to `file.compact`, `fsync`, then `rename()`, which is atomic on POSIX. A crash at any point leaves one complete file.
* **Durability knob:** `Sync::EveryWrite` calls `fdatasync` after each put.

## Measured (on my machine; record yours)
| | |
|---|---|
| put, no fsync | ~450k ops/s |
| random get (warm page cache) | ~920k ops/s |
| recovery: rebuild index for 200k keys | ~350 ms |
| put with fsync on every write | **~16 ops/s (62 ms each)** on this disk |

The last row is the lesson: durability costs a disk flush. Real databases use **group commit**, collecting many writes per fsync,
which is also the reason `synchronous=NORMAL` helped project 01.

## Tests
CRC check value; basic operations; persistence across a reopen; a **torn write** (file cut mid-record); **bit rot** (one flipped byte);
compaction (115 KB down to 1.1 KB); and 50,000 random operations checked against a `std::map` model with random restarts and compactions.
UBSan caught a real bug while I built this: `memcpy(dst, nullptr, 0)` from an empty `string_view` is undefined behaviour.

## Extensions (pick some, each is an interview story)
1. Group commit: a background thread fsyncs every 2 ms, and `put()` waits on a condition variable for its batch.
2. Hint files: write `key → offset` at compaction time so startup doesn't scan the full log.
3. Segmented logs: roll to a new file at 64 MB, compact old segments in the background, reads keep working (concurrency!).
4. Turn it into an LSM tree: memtable (skip list) → sorted SSTables with sparse index + Bloom filter → leveled compaction.
5. Put a TCP server in front (a RESP subset, so `redis-cli` can talk to it). Benchmark with many clients.
6. Fuzz `recover()` with random file corruptions (libFuzzer).
