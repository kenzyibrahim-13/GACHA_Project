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
2. **Start the dashboard.** Run `python server.py`, which opens http://127.0.0.1:8000.

## Project layout

| File | Module | Owner |
|---|---|---|
| `engine/gacha_rules.hpp` | Shared constants & `BannerRules` (Character: 90 pity, 50/50 · Weapon: 80 pity, 37.5%) | All |
| `engine/dp-code-algo.*` | **M1** Exact DP: state `(copies, guarantee, pity)`, rolling array, CDF, percentiles | Member 1 |
| `engine/divide_conquer.*` | **M2** D&C tree + from-scratch Cooley–Tukey Radix-2 FFT for K banners, binary-search percentiles | Member 2 |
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

Every tab, card, and graph includes explicit algorithm labels (≤ 2-line descriptions), quick-start demo presets, and Big-O complexity badges.

- **✨ Wish Simulator** (M3 + M1): 1-pull and 10-pull wishes with live pity bar and 50/50 status. Seed control means the same seed gives the same pulls. The **Luck Judge** compares how many pulls you needed against the exact DP curve.
- **📈 Odds Calculator** (M1 + M3): sliders for pity, copies, budget, and guarantee. Shows the exact chance within budget, the 50/90/99% pull counts, and the CDF/PMF chart. Includes a **500 / 5,000 / 20,000** trial-count selector to overlay Monte Carlo simulation on the exact DP curve with live timing (`MC ms vs DP ms`) and max curve-gap comparison.
- **🧩 Multi-Banner** (M1 + M2): per-banner DP with selectable **Character (90 pity)** or **Weapon (80 pity)** rules, merged via Divide & Conquer + FFT into one "clear everything" curve, plus a **Cap convolution to budget** truncation toggle.
- **💰 Budget Planner** (M1 + Knapsack + M2): each character's initial cost is the pulls needed to be 90% sure (M1 DP). The 0/1 knapsack picks the best set, then M2 (D&C) verifies the true combined odds and upgrades extra characters that still fit at ≥ 90% combined odds.
- **⏱ Benchmarks** (M1 + M2): real C++ runtimes of the DP as N grows, and of D&C + FFT vs one-by-one naive merging as K grows.

## Run the tests

**Unified QA suite (all modules, 68 checks):** run `tests.bat` (Windows) or `sh tests.sh` (Mac/Linux).

It covers:
- **Rules**: base rate, soft pity at 74, hard pity at 90, rates clamped in `[0, 1]`.
- **M1 DP**: total probability = 1 for C = 1..7; edge cases N = 0, p = 89, guaranteed = 1; invalid inputs; percentile correctness; **cross-checks** against independent analytical survival-product and 50/50 convolution models.
- **M2 D&C + FFT**: hand-checked convolution; K = 0 and K = 1; null/zero/negative-length input safety; FFT exact-support check; order independence; budget truncation; **Weapon banner DP & mixed Character + Weapon D&C+FFT**; **cross-check** against independent sequential reference convolution.
- **M3 Randomisation**: seed determinism; chi-square uniformity; hard pity and guarantee transitions; `tenPulls` = 10 × `singlePull`; simulation matches the DP within 2%; Luck Judge (`evaluateLuck`).
- **Knapsack**: classic example; zero/empty/large budget; validation; **cross-check** against 2ⁿ brute-force subset enumeration.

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

> Note: each pair merge in Module 2 uses a from-scratch iterative Cooley–Tukey Radix-2 FFT in O(L log L), so the D&C recurrence T(K) = 2T(K/2) + O(KN log KN) beats sequential naive O(K²N²) merging as K grows (~3× faster by K = 32, visible live in the Benchmarks tab). Separate banners are modeled as independent; banners sharing pity collapse into a single DP run with summed copies.
