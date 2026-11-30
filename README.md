# XTGame

[![Build and Test](https://github.com/abhishekshaarma/xtgame/actions/workflows/build.yml/badge.svg)](https://github.com/abhishekshaarma/xtgame/actions/workflows/build.yml)
[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://codespaces.new/abhishekshaarma/xtgame)

Deterministic, multi-agent medieval grand-strategy **simulation engine** in C++20.

Kingdoms occupy a procedurally generated hexagonal world. They stock **gold, intelligence, and control** (the original XTGame resources) plus food and population, then act through a validate-then-resolve action pipeline. The program is an engineering showcase first: reproducible seeds, explicit architecture, tests, and measured benchmarks.

## Why this project exists

It is built to discuss in interviews:

- How to keep a simulation **deterministic** when AI, combat, and threads are involved.
- How to separate **decision making** from **state mutation**.
- How to put economic rules in one place and test them.
- When parallelism helps (independent seeded runs) and when it would destroy reproducibility (sharing a turn).

## Quick start

Requires GNU Make and a C++20 compiler (`g++` 10+ or clang++). On Windows, use MSYS2/MinGW or Git Bash.

```bash
make            # optimized binary -> build/xtgame  (or xtgame.exe)
make run        # recruiter demo (seed 42, short run)
make test
make benchmark
make debug
make clean
```

Useful CLI flags:

```bash
./build/xtgame --demo
./build/xtgame --seed 42 --turns 40 --width 16 --height 12 --kingdoms 5
./build/xtgame --jobs 8 --workers 4 --format csv
./build/xtgame --seed 7 --turns 12 --log
```

## Simulation model

- **Hex map** in axial coordinates (`q`, `r`) with cube distance and six-neighbor topology. The playable region is a rectangle of axial cells; water is impassable.
- **Terrain** (plains, farmland, forest, hills, mountains, water) drives integer yields. Development (0–3) multiplies output.
- **Kingdoms** have a named personality (`expansionist`, `economic`, `defensive`, `aggressive`, `balanced`), a capital, G/I/C stocks, food, population, and military.
- **Economy** (single source of truth in `src/economy.cpp`): tile production, food upkeep, army gold upkeep, growth from surplus, famine from deficit.
- **Actions**: expand, develop, raise army, harvest intelligence, fortify, declare war, offer peace. AI proposes; the engine validates and resolves.
- **Diplomacy / war MVP**: peace or war between pairs. Hostile expansion is a deterministic battle using `power()` plus a small PCG roll. Tie-break is lower kingdom id.

## AI design

One candidate generator, five weight tables. Each kingdom scores the same kinds of moves (open land, enemy land, development, recruitment, intel, fortification, war, peace) and keeps its top two **distinct** action types. Reasons are static strings so logs stay allocation-light and inspectable (`--log`).

Personalities are intentionally simple. They are different enough to compare in aggregate CSV runs, and every proposed action is still required to pass validation.

## Determinism

Identical `--seed` + config produces the same `state_hash` on the same platform and standard library. Randomness is a **PCG32** generator with Lemire bounded integers — not `std::mt19937` distributions, which differ across libraries.

Parallel jobs are independent simulations. Scheduling may finish in any order; results are stored by job index so hashes and CSV rows do not depend on which worker won the race.

We do **not** claim cross-compiler bitwise determinism.

## Performance and parallelism

Hot paths stay on `std::vector` tiles (`index = r * width + q`). Neighbor queries do not use hash maps. AI scans owned tiles and expansion frontiers once per kingdom per turn.

`make benchmark` measures wall time with `std::chrono::steady_clock` for:

- small / medium / large maps
- turns per second
- kingdom-turns per second
- eight independent jobs on 1 vs 4 workers

Numbers in the benchmark table are whatever that run prints. They are not baked into this README.

## Architecture

See [docs/architecture.md](docs/architecture.md) for the turn pipeline diagram and tradeoffs.

Layout:

```
include/xtgame/   public headers
src/              engine + CLI
tests/            unit/integration harness and benchmark driver
docs/             architecture notes
```

## Testing

`make test` builds `build/xtgame_tests` and runs checks for hex geometry, map bounds and reproducibility, PCG sequences, economy formulas, action rejection, full-run hash equality, simulation invariants, AI validity, and serial vs parallel job hashes.

## Interview notes

Useful talking points if you walk someone through the repo:

1. **Decisions vs execution** — agents return `Action` values; only `Simulation::resolve_actions` mutates the world. That is how invalid AI and conflicting expands stay testable.
2. **Deterministic conflict** — sort then contest, never “whoever wrote last.”
3. **RNG as a dependency** — inject a seeded PCG instead of calling `rand()` or library distributions.
4. **Parallelism at the experiment layer** — embarrassingly parallel Monte Carlo over seeds; not a data race through the hex grid.
5. **Integer rules** — economic identity is easier to hash, test, and explain than floating-point production.

## Roadmap

- Persistent treaties (trade, vassalage) on top of the stance matrix.
- Path-aware supply instead of “adjacent hex only” expansion.
- Optional lockstep replay file (action log → re-hash).
- SIMD-friendly SoA tile layout if profiling shows `World` as the bottleneck.

## License

Personal portfolio project. See the git history for authorship.
