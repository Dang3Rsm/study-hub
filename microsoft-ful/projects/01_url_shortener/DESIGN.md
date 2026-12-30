# Design: URL shortener at scale

## Requirements
* Functional: create a short link (optional alias, optional expiry), redirect, delete, basic click analytics.
* Non-functional: redirect latency p99 < 50 ms, 99.99% availability for redirects, links must not collide, durable.
* Scale (assumed): 100M new links/month (about 40 writes/s, peak 200); 100:1 read:write gives about 4k redirects/s, peak 20k/s.

## Estimates
* Storage: 100M/month × 12 × 5 years = 6B links × ~500 B = **3 TB**. Codes: 62^7 = 3.5 trillion, so 7 characters is plenty.
* Cache: 20% of links get 80% of traffic. Caching the 20% hottest of a day's ~350M redirects (unique ≈ 50M × 500 B) needs ~25 GB, so a few Redis nodes.

## API
`POST /api/links {url, alias?, ttl_seconds?} -> 201 {code}` · `GET /{code} -> 302` · `GET /api/links/{code}` · `DELETE /api/links/{code}`

## High-level architecture
```
client → DNS/Anycast → CDN / edge (optional caching of 302s with short TTL)
       → L7 load balancer → stateless app servers (autoscaled)
             ├── Redis cluster (code → url, TTL) ── cache-aside, ~95% hit ratio
             ├── KV database, sharded by code (Cosmos DB / DynamoDB / Cassandra), 3 replicas
             ├── ID service: ranges of ids leased per app server (e.g. 10k at a time from a counter in ZooKeeper/etcd or a DB sequence)
             └── click events → Kafka / Event Hubs → stream processor → analytics store (aggregated per code/day)
```

## Key decisions & trade-offs
| Decision | Options | Choice & why |
|---|---|---|
| Code generation | hash(url) truncated (collisions → retry), random + check, **counter ranges** | Counter ranges: no collisions, no read-before-write. Scramble or encrypt the id so codes aren't sequential |
| Same URL twice | Reuse the existing code, or create a new one | New code (per-user analytics; avoids an index lookup on a huge URL column) |
| DB | SQL vs KV | Access is by primary key only, so a KV store gives easy horizontal sharding. SQL also works with sharding |
| Redirect | 301 vs 302 | 302: keeps analytics and allows delete or expiry. 301 cuts load but browsers cache it forever |
| Click counting | Sync UPDATE vs async events | Async events: a write per redirect would make the DB the bottleneck |
| Expiry | Check on read vs a cleanup job | Both: lazy check on read, plus a background TTL sweep (or the DB's native TTL) |
| Rate limiting | Per-server vs shared | Token bucket in Redis (Lua script for atomicity), keyed by API key or IP |

## Failure modes
* Cache down: fall back to the DB, protected by request coalescing and a circuit breaker.
* A hot key (a viral link): served by the CDN, local in-process LRU and Redis replicas.
* ID service down: servers keep handing out their leased ranges, which buys time.
* Region outage: multi-region active-active reads, single-writer region per shard, or a conflict-free code space per region (use a region prefix bit in the id).

## Security
Reject javascript:/data: URLs; check targets against malware lists (Safe Browsing); stop people enumerating links; rate-limit link creation; require auth for delete.
