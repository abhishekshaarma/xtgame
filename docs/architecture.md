# XTGame architecture

```
CLI / demo / CSV
        |
   Worker pool  ---- independent SimConfig jobs (different seeds)
        |
   Simulation   ---- turn loop
        |
  +-----+------+--------------+
  |            |              |
 World+Hex   Economy       AI propose
  tiles        tick        Decision[]
  ownership       |              |
  terrain         |         Action[]
                  |              |
                  +--> validate --> resolve (sorted, deterministic)
                                        |
                                   Diplomacy / battles
                                        |
                                   StateHash + analytics
```

## Turn pipeline

1. Each living kingdom, in increasing `KingdomId` order, scores candidate actions. Scoring reads the world; it does not mutate it.
2. Actions are concatenated and sorted by `(type, actor, target, other)` so conflict order does not depend on proposal order.
3. Diplomacy resolves first (war / peace), then economic spends, then expansion claims.
4. Multiple expands onto the same hex are a scored contest (`power` + local control + a 0–4 PCG roll). Ties break by lower kingdom id.
5. The centralized economy tick applies terrain yields, upkeep, growth, and famine.
6. Territory counts and death (zero population or zero tiles) are refreshed.

## Determinism

- Map generation, kingdom placement, AI, and battles consume a single PCG32 stream seeded from `--seed`.
- Bounded random integers use Lemire's method, not `std::uniform_int_distribution`.
- Parallelism is **job-level only**. Workers never share a `Simulation`. Result vectors are written by job index, so aggregation order is stable.
- `state_hash()` is FNV-1a over tiles, kingdoms, and the stance matrix in index order.

This is **same-platform, same-compiler** reproducibility. We do not claim bitwise identical hashes across MSVC vs libstdc++ or across CPU architectures.

## Why integer economy

Mixing `double` into production and upkeep makes hashes and tests fragile. Yields, upkeep, and population deltas are integer formulas in `economy.cpp` so a recruiter can audit the rules on one page.

## AI

Personalities are weight tables over the same candidate generator (`ai.cpp`). That keeps behavior different and still testable: every proposed action must pass `validate_action`.
