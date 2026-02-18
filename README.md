# Console Ludo (C++17)

A complete console implementation of **Ludo** with reusable game logic, human/AI players, configurable rules, deterministic dice seeding, CMake build files, and unit tests.

## Features

- 2–4 players.
- Human and AI players (greedy baseline).
- Core rules:
  - 52-cell outer loop and 6-cell home lane per player.
  - Start positions: 0, 13, 26, 39.
  - Roll `6` to leave nest.
  - Extra turn on `6` (configurable).
  - Exact roll required for final finish cell.
  - Safe squares prevent captures.
  - Optional stack behavior configured through `GameRules`.
- Deterministic mode via `--seed`.
- Unit tests for movement/capture/safe squares/win condition and AI preference.

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/ludo --players 4 --seed 123
```

- `--players N` where `N` is 2–4.
- `--seed S` sets deterministic RNG seed.

At startup each seat is configured as:
- `h` for human
- `a` for AI

## Tests

```bash
ctest --test-dir build --output-on-failure
```

or directly:

```bash
./build/ludo_tests
```

## Rule toggles

`GameRules` (in `include/ludo/types.hpp`) contains toggles:

- `allowStacking`
- `captureEntireStack`
- `extraTurnOnSix`
- `extraTurnOnCapture`
- `exactEntryToFinish`
- `sixWithoutMovesGrantsExtraTurn`
- `safeSquares`

You can adjust defaults in code or wire them to future command-line flags.

## Project layout

- `include/ludo/` — core public headers.
- `src/` — engine, player implementations, console app.
- `tests/` — deterministic unit tests.
- `scripts/` — deterministic regression scenario seed + suggested move script.
