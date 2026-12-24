# XTGame

[![Build and Test](https://github.com/abhishekshaarma/xtgame/actions/workflows/build.yml/badge.svg)](https://github.com/abhishekshaarma/xtgame/actions/workflows/build.yml)
[![Open in GitHub Codespaces](https://github.com/codespaces/badge.svg)](https://codespaces.new/abhishekshaarma/xtgame)

Deterministic, multi-agent medieval grand-strategy **simulation engine** in C++20.

Kingdoms occupy a procedurally generated hexagonal world.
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

