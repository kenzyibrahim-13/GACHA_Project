// Standalone tests for Module 3 (randomizer). Build:
//   g++ -std=c++11 -O2 -static -o build/test_randomizer tests/test_randomizer.cpp engine/randomizer.cpp engine/dp_calculator.cpp
#include <cstdio>
#include "../engine/randomizer.hpp"
#include "../engine/dp_calculator.hpp"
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
    for (int i = 0; i < 1000; i++) if (a.nextU32() != b.nextU32()) same = false;
    check(same, "same seed gives identical sequence");

    // 2. outputs are in [0,1) and the mean is about 0.5
    Mulberry32 r(7);
    double sum = 0; bool inRange = true;
    for (int i = 0; i < 100000; i++) { double x = r.nextDouble(); if (x < 0 || x >= 1) inRange = false; sum += x; }
    check(inRange, "nextDouble stays in [0,1)");
    check(sum / 100000 > 0.49 && sum / 100000 < 0.51, "mean of 100k draws is ~0.5");

    // 3. hard pity: from pity 89 the next pull must be a 5-star
    WishState s = {123u, 89, 0, 0};
    check(singleWish(s).rarity == 5 && s.pity == 0, "pity 89 -> guaranteed 5-star, pity resets");

    // 4. guarantee: a 5-star with guarantee = 1 is always featured
    WishState g = {999u, 89, 1, 0};
    WishResult w = singleWish(g);
    check(w.featured && g.guarantee == 0, "guarantee=1 -> featured, guarantee consumed");

    // 5. 4-star pity: never more than 9 pulls in a row without a 4-star or better
    WishState f = {2024u, 0, 0, 0};
    int streak = 0, worst = 0;
    for (int i = 0; i < 20000; i++) {
        WishResult x = singleWish(f);
        streak = (x.rarity >= 4) ? 0 : streak + 1;
        if (streak > worst) worst = streak;
    }
    check(worst <= 9, "4-star guaranteed within 10 pulls");

    // 6. Monte-Carlo agrees with the exact DP (max CDF gap < 2%)
    DPResult exact = probCalculator(1, 0, 0);
    double mean = 0;
    std::vector<double> emp = simulateHunts(1, 0, 0, 20000, 31337u, exact.maxPulls, mean);
    double gap = 0;
    for (int i = 0; i <= exact.maxPulls; i++) { double d = emp[i] - exact.cdf[i]; if (d < 0) d = -d; if (d > gap) gap = d; }
    printf("       simulated mean %.2f pulls, max CDF gap %.4f\n", mean, gap);
    check(gap < 0.02, "simulation matches DP curve");

    // 7. luck judge edge cases
    LuckReport L1 = judgeLuck(1, exact.cdf), L2 = judgeLuck(exact.maxPulls, exact.cdf);
    check(L1.luckierThan > 0.99 && L2.luckierThan < 1e-9, "luck judge: 1 pull is blessed, worst case is cursed");

    printf("\n%s (%d failure(s))\n", failures ? "SOME TESTS FAILED" : "ALL TESTS PASSED", failures);
    return failures ? 1 : 0;
}
