// Standalone tests for Module 3 (Randomisation). Build:
//   g++ -std=c++11 -O2 -static -o build/test_randomizer tests/test_randomizer.cpp engine/Randomisation.cpp engine/dp-code-algo.cpp
#include <cstdio>
#include "../engine/Randomisation.hpp"
#include "../engine/dp-code-algo.h"
#include "../engine/gacha_rules.hpp"

static int failures = 0;
static void check(bool ok, const char* name) {
    printf("[%s] %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

int main() {
    // 1. same seed -> same sequence (seed control)
    Mulberry32 a(42), b(42);
    bool same = true;
    for (int i = 0; i < 1000; i++) if (a.generateRandom() != b.generateRandom()) same = false;
    check(same && a.getState() == b.getState(), "same seed gives identical sequence and state");

    // 2. outputs are in [0,1) and the mean is about 0.5
    Mulberry32 r(7);
    double sum = 0; bool inRange = true;
    for (int i = 0; i < 100000; i++) { double x = r.generateRandom(); if (x < 0 || x >= 1) inRange = false; sum += x; }
    check(inRange, "generateRandom stays in [0,1)");
    check(sum / 100000 > 0.49 && sum / 100000 < 0.51, "mean of 100k draws is ~0.5");

    // 3. hard pity: from pity 89 the next pull must be a 5-star
    GachaState s; s.pity = 89; s.guaranteed = false; s.copies = 0; s.pity4 = 0;
    Mulberry32 rngS(123u);
    PullResult sp = singlePull(s, rngS);
    check((sp == FEATURED || sp == NON_FEATURED) && s.pity == 0, "pity 89 -> guaranteed 5-star, pity resets");

    // 4. guarantee: a 5-star with guaranteed = true is always featured
    GachaState g; g.pity = 89; g.guaranteed = true; g.copies = 0; g.pity4 = 0;
    Mulberry32 rngG(999u);
    PullResult w = singlePull(g, rngG);
    check(w == FEATURED && !g.guaranteed && g.copies == 1, "guaranteed=1 -> featured, guarantee consumed");

    // 5. tenPulls matches 10 singlePull calls
    GachaState t1; t1.pity = 40; t1.guaranteed = false; t1.copies = 0; t1.pity4 = 3;
    GachaState t2 = t1;
    Mulberry32 rng1(555u), rng2(555u);
    std::vector<PullResult> ten = tenPulls(t1, rng1);
    bool tenOk = ten.size() == 10;
    for (int i = 0; tenOk && i < 10; i++) if (singlePull(t2, rng2) != ten[i]) tenOk = false;
    check(tenOk && rng1.getState() == rng2.getState(), "tenPulls matches 10 singlePull calls");

    // 6. 4-star pity: never more than 9 pulls in a row without a 4-star or better
    GachaState f; f.pity = 0; f.guaranteed = false; f.copies = 0; f.pity4 = 0;
    Mulberry32 rngF(2024u);
    int streak = 0, worst = 0;
    for (int i = 0; i < 20000; i++) {
        PullResult x = singlePull(f, rngF);
        streak = (x == NO_FIVE_STAR) ? streak + 1 : 0;
        if (streak > worst) worst = streak;
    }
    check(worst <= 9, "4-star guaranteed within 10 pulls");

    // 7. Monte-Carlo agrees with the exact DP (max CDF gap < 2%)
    dpResult exact = probCalculator(1, 0, 0);
    double mean = 0;
    std::vector<double> emp = simulateHunts(1, 0, 0, 20000, 31337u, exact.maxPulls, mean);
    double gap = 0;
    for (int i = 0; i <= exact.maxPulls; i++) { double d = emp[i] - exact.cdf[i]; if (d < 0) d = -d; if (d > gap) gap = d; }
    printf("       simulated mean %.2f pulls, max CDF gap %.4f\n", mean, gap);
    check(gap < 0.02, "simulation matches DP curve");

    // 8. luck judge edge cases
    LuckResult L1 = evaluateLuck(1, exact.cdf), L2 = evaluateLuck(exact.maxPulls, exact.cdf);
    check(L1.valid && L1.luckierThan > 0.99 && L1.category == "Very Lucky" &&
          L2.valid && L2.luckierThan < 1e-9 && L2.category == "Very Unlucky",
          "luck judge: 1 pull is Very Lucky, worst case is Very Unlucky");

    printf("\n%s (%d failure(s))\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
    return failures ? 1 : 0;
}
