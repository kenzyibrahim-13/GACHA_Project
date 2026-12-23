# ✦ GACHA-OPT — Wish Dashboard

CSE221 · Design and Analysis of Algorithms (EUI)
Probabilistic drop-rate modeling & multi-banner resource optimization.

All algorithms are written **in C++ from scratch**. The dashboard is plain **HTML/CSS/JavaScript** (charts are drawn by hand on `<canvas>`, so there are no chart libraries). A tiny **Python (standard library only)** server connects the two.

```
Browser (web/)  ──HTTP/JSON──►  server.py  ──runs──►  build/gacha_engine(.exe)  ──►  C++ modules
```

## Run it

1. **Build the engine.** You need `g++` (MinGW / Code::Blocks on Windows).
   - Windows: `build.bat`
   - Mac/Linux: `sh build.sh`
2. **Start the dashboard.** Run `python server.py`, which opens http://localhost:8000.

## Project layout

| File | Module | Owner |
|---|---|---|
| `engine/gacha_rules.hpp` | Shared constants (0.6%, soft pity 74, hard pity 90, 50/50) | All |
| `engine/dp-code-algo.*` | **M1** Exact DP: state `(copies, guarantee, pity)`, rolling array, CDF, percentiles | Member 1 |
| `engine/divide_conquer.*` | **M2** D&C convolution tree for K banners, binary-search percentiles | Member 2 |
| `engine/Randomisation.*` | **M3** Mulberry32 PRNG, 1/10-pull wish randomizer, Luck Judge, Monte-Carlo check | Member 3 |
| `engine/knapsack.*` | Budget planner (0/1 knapsack) | knapsack branch |
| `engine/gacha_engine.cpp` | **M4** Integration CLI: every module → JSON | Member 4 |
| `server.py`, `web/` | **M4** Dashboard UI | Member 4 |
| `tests/test_randomizer.cpp` | Randomizer unit tests | M3 / M5 |
| `tests/test_all.cpp` | Unified QA suite for all modules | M5 |

## Engine commands (JSON interface)

```
gacha_engine dp       <copies> <guarantee> <pity> <budget>
gacha_engine multi    <budget> <capToBudget> <K> [<type> <copies> <guarantee> <pity>] x K
gacha_engine wish     <rngState> <pity> <guarantee> <pity4> <huntPulls> <huntG> <huntP> <count>
gacha_engine simulate <copies> <guarantee> <pity> <trials> <seed>
gacha_engine knapsack <budget> <n> [<name> <copies> <value>] x n
gacha_engine bench
```

Example: `build\gacha_engine.exe dp 1 0 0 90` returns `{"ok":true,"chance":0.5939,"p50":80,"p90":155,...}`

## Dashboard tabs

- **✨ Wish Simulator** (M3): 1-pull and 10-pull wishes with live pity bar and 50/50 status. Seed control means the same seed gives the same pulls. The **Luck Judge** compares how many pulls you needed against the exact DP curve.
- **📈 Odds Calculator** (M1): sliders for pity, copies, budget, and guarantee. Shows the exact chance within budget, the 50/90/99% pull counts, and the CDF/PMF chart. A button overlays 20,000 simulated players to show the DP and the randomizer agree.
- **🧩 Multi-Banner** (M1 + M2): DP for each banner, merged by Divide & Conquer into one "clear everything" curve.
- **💰 Budget Planner** (M1 + knapsack): each character's cost is the number of pulls needed to be 90% sure. The knapsack picks the best set for your wishes.
- **⏱ Benchmarks**: real runtimes of the DP as N grows, and of D&C vs one-by-one merging as K grows.

## Run the tests

**Unified QA suite (all modules, 59 checks):** run `tests.bat` (Windows) or `sh tests.sh` (Mac/Linux).

It covers:
- **Rules**: base rate, soft pity at 74, hard pity at 90.
- **M1 DP**: total probability = 1 for C = 1..7; edge cases N = 0, p = 89, guaranteed = 1; invalid inputs; percentile correctness.
- **M2 D&C**: hand-checked convolution; K = 0 and K = 1; order independence; budget truncation.
- **M3 Randomizer**: seed determinism; chi-square uniformity; hard pity and guarantee transitions; 10-pull = 10 × 1-pull; simulation matches the DP within 2%; Luck Judge.
- **Knapsack**: classic example; zero budget; validation.

Only the randomizer tests:
```
g++ -std=c++11 -O2 -static -o build/test_randomizer tests/test_randomizer.cpp engine/Randomisation.cpp engine/dp-code-algo.cpp
build/test_randomizer
```

## Complexity summary

| Algorithm | Time | Space |
|---|---|---|
| M1 DP | O(N·C·P) | O(C·P) (rolling array) |
| Percentile query | O(log N) | O(1) |
| M2 D&C + FFT merge of K banners | O(K·N·log(KN)·log K), depth O(log K) | O(K·N) |
| M3 PRNG / one wish | O(1) | O(1) |
| Knapsack | O(n·W) | O(n·W) |

> Note: each pair merge in Module 2 uses a from-scratch iterative Cooley–Tukey Radix-2 FFT in O(L log L), so the D&C recurrence T(K) = 2T(K/2) + O(KN log KN) beats sequential naive O(K²N²) merging by an order of magnitude at large K (visible live in the Benchmarks tab). Separate banners are modeled as independent; banners sharing pity collapse into a single DP run with summed copies.
