// =====================================================================
// GACHA-OPT unified QA test suite (Member 5)
// Tests every module in one run: M1 DP, M2 D&C, M3 Randomizer, Knapsack.
//
// Build + run:   tests.bat        (Windows)
//                sh tests.sh      (Mac/Linux)
// =====================================================================
#include <cstdio>
#include <iostream>
#include <vector>
#include "../engine/gacha_rules.hpp"
#include "../engine/dp-code-algo.h"
#include "../engine/divide_conquer.hpp"
#include "../engine/Randomisation.hpp"
#include "../engine/knapsack.hpp"

using namespace std;

static int passed = 0, failed = 0;

static void check(bool ok, const char* name) {
    printf("  [%s] %s\n", ok ? "PASS" : "FAIL", name);
    if (ok) passed++; else failed++;
}

static double absd(double x) { return x < 0 ? -x : x; }
static bool near(double a, double b, double eps = 1e-9) { return absd(a - b) <= eps; }

static double sum(const vector<double>& v) {
    double s = 0;
    for (size_t i = 0; i < v.size(); i++) s += v[i];
    return s;
}

static bool nonDecreasing(const double* a, int n) {
    for (int i = 1; i < n; i++) if (a[i] + 1e-15 < a[i - 1]) return false;
    return true;
}

// Independent reference 1D convolution (does NOT call divide_conquer.cpp)
static vector<double> refConvolve(const vector<double>& a, const vector<double>& b) {
    vector<double> out(a.size() + b.size() - 1, 0.0);
    for (size_t i = 0; i < a.size(); i++)
        for (size_t j = 0; j < b.size(); j++)
            out[i + j] += a[i] * b[j];
    return out;
}

// Independent analytical PMF for 1 guaranteed 5* from pity 0 (survival product, no DP)
static vector<double> refGuaranteedPmf() {
    vector<double> pmf(HARD_PITY + 1, 0.0);
    double survival = 1.0;
    for (int t = 1; t <= HARD_PITY; t++) {
        double r = fiveStarRate(t - 1);
        pmf[t] = survival * r;
        survival *= (1.0 - r);
    }
    return pmf;
}

// ---------------------------------------------------------------------
// Shared rules
// ---------------------------------------------------------------------
static void testRules() {
    printf("\n== Shared rules (gacha_rules.hpp) ==\n");
    check(near(fiveStarRate(0), 0.006), "pull 1 uses base rate 0.6%");
    check(near(fiveStarRate(72), 0.006), "pull 73 still base rate");
    check(near(fiveStarRate(73), 0.066), "pull 74 starts soft pity (0.6% + 6%)");
    check(near(fiveStarRate(89), 1.0), "pull 90 is hard pity (100%)");
    bool capped = true;
    for (int p = 0; p < HARD_PITY; p++) if (fiveStarRate(p) < 0 || fiveStarRate(p) > 1) capped = false;
    check(capped, "every rate stays inside [0, 1]");
}

// ---------------------------------------------------------------------
// Module 1 - DP
// ---------------------------------------------------------------------
static void testDP() {
    printf("\n== Module 1: Exact DP ==\n");

    // probabilities must add up to exactly 1 for every C, guarantee
    bool allSumToOne = true;
    for (int c = MIN_COPIES; c <= MAX_COPIES; c++)
        for (int g = 0; g <= 1; g++) {
            dpResult r = probCalculator(c, g, 0);
            if (!near(sum(r.pmf), 1.0, 1e-9) || !near(r.cdf[r.maxPulls], 1.0, 1e-9)) allSumToOne = false;
        }
    check(allSumToOne, "total probability = 1.000000 for C = 1..7, g = 0/1");

    dpResult fresh = probCalculator(1, 0, 0);
    check(fresh.maxPulls == 180, "worst case for 1 copy (no guarantee) = 180 pulls");
    check(near(fresh.cdf[0], 0.0), "edge N = 0: chance of success is 0");
    check(near(fresh.pmf[1], 0.003), "first pull: 0.6% * 50% = 0.3%");
    check(nonDecreasing(fresh.cdf.data(), (int)fresh.cdf.size()), "CDF never decreases");

    // edge p = 89 + guaranteed = 1 -> next pull is the featured 5* for sure
    dpResult sure = probCalculator(1, 1, 89);
    check(sure.maxPulls == 1 && near(sure.cdf[1], 1.0), "edge p = 89, guaranteed = 1: success on the very next pull");

    // edge p = 89, no guarantee -> 50% on next pull
    dpResult half = probCalculator(1, 0, 89);
    check(near(half.pmf[1], 0.5), "edge p = 89, guaranteed = 0: exactly 50% on the next pull");

    // guarantee halves the worst case
    dpResult g1 = probCalculator(1, 1, 0);
    check(g1.maxPulls == 90, "guaranteed = 1: worst case is 90 pulls");

    dpResult c7 = probCalculator(7, 0, 0);
    check(c7.maxPulls == 1260, "C = 7 (max): worst case is 14 * 90 = 1260 pulls");

    // invalid states are rejected (temporarily silence cerr so demo output stays clean)
    streambuf* oldCerr = cerr.rdbuf(nullptr);
    bool rejects = probCalculator(0, 0, 0).pmf.empty() && probCalculator(8, 0, 0).pmf.empty() &&
                   probCalculator(1, 2, 0).pmf.empty() && probCalculator(1, 0, 90).pmf.empty() &&
                   probCalculator(1, 0, -1).pmf.empty();
    cerr.rdbuf(oldCerr);
    check(rejects, "invalid states (C=0, C=8, g=2, p=90, p=-1) are rejected");

    // independent cross-check 1: DP (C=1, g=1, p=0) vs analytical survival-product formula
    vector<double> refG1 = refGuaranteedPmf();
    bool matchesG1 = (g1.pmf.size() == refG1.size());
    for (size_t i = 0; matchesG1 && i < refG1.size(); i++)
        if (!near(g1.pmf[i], refG1[i], 1e-12)) matchesG1 = false;
    check(matchesG1, "cross-check: DP (g=1) matches independent survival-product model");

    // independent cross-check 2: DP (C=1, g=0, p=0) vs 0.5*P1 + 0.5*(P1 * P1)
    vector<double> p1p1 = refConvolve(refG1, refG1);
    bool matchesG0 = (fresh.pmf.size() == p1p1.size());
    for (size_t i = 0; matchesG0 && i < p1p1.size(); i++) {
        double expected = 0.5 * (i < refG1.size() ? refG1[i] : 0.0) + 0.5 * p1p1[i];
        if (!near(fresh.pmf[i], expected, 1e-12)) matchesG0 = false;
    }
    check(matchesG0, "cross-check: DP (g=0, 50/50) matches independent 0.5*P1 + 0.5*(P1*P1)");

    // percentile queries
    int p50 = pullsForConfidence(fresh, 0.5), p90 = pullsForConfidence(fresh, 0.9), p99 = pullsForConfidence(fresh, 0.99);
    check(p50 > 0 && p50 < p90 && p90 < p99 && p99 <= 180, "percentiles ordered: 50% < 90% < 99% <= worst case");
    check(fresh.cdf[p90] >= 0.9 && fresh.cdf[p90 - 1] < 0.9, "90% query returns the SMALLEST pull count reaching 90%");
    check(pullsForConfidence(fresh, 0.0) == 0, "0% confidence needs 0 pulls");
    int p100 = pullsForConfidence(fresh, 1.0);
    // the last few pulls before 180 have a chance below 1e-12 (the tolerance), so 100% is reached slightly earlier
    check(p100 > p99 && p100 <= 180 && fresh.cdf[p100] >= 1.0 - 1e-12, "100% confidence is reached by the worst case");
    dpResult emptyDp;
    check(pullsForConfidence(emptyDp, 0.5) == -1, "empty CDF returns -1");
}

// ---------------------------------------------------------------------
// Module 2 - Divide & Conquer
// ---------------------------------------------------------------------
static void testDC() {
    printf("\n== Module 2: Divide & Conquer ==\n");

    // hand-checked example: each banner done in 1 or 2 pulls with 50% each
    double b1[3] = {0.0, 0.5, 0.5}, b2[3] = {0.0, 0.5, 0.5};
    double* mini[2] = {b1, b2};
    int lens[2] = {3, 3};
    CombinedDistribution m = solve_multi_banner(mini, lens, 2, -1);
    check(m.length == 5 && near(m.pmf[2], 0.25) && near(m.pmf[3], 0.5) && near(m.pmf[4], 0.25),
          "2 mini banners convolve to [0, 0, .25, .5, .25]");
    free_distribution(m);

    // K = 0 is handled safely
    CombinedDistribution empty = solve_multi_banner(nullptr, nullptr, 0, -1);
    check(empty.length == 0 && empty.cdf == nullptr, "K = 0 returns an empty distribution");

    // invalid banners must be rejected cleanly (these used to give a wrong answer, crash, or segfault)
    {
        double ok[3] = {0.0, 0.5, 0.5};
        double* zeroP[2] = {ok, ok};  int zeroL[2] = {3, 0};
        CombinedDistribution z = solve_multi_banner(zeroP, zeroL, 2, -1);
        check(z.length == 0 && z.pmf == nullptr && z.cdf == nullptr, "zero-length banner is rejected (empty result)");
        int negL[2] = {3, -5};
        CombinedDistribution ng = solve_multi_banner(zeroP, negL, 2, -1);
        check(ng.length == 0 && ng.pmf == nullptr, "negative-length banner is rejected (no crash)");
        double* nullP[2] = {ok, nullptr};  int nL[2] = {3, 3};
        CombinedDistribution nu = solve_multi_banner(nullP, nL, 2, -1);
        check(nu.length == 0 && nu.pmf == nullptr, "null banner pointer is rejected (no segfault)");
        int ol = -1;
        check(convolve_two(ok, 0, ok, 3, -1, ol) == nullptr && ol == 0, "convolve_two rejects an empty array");
        check(convolve_two_naive(nullptr, 3, ok, 3, -1, ol) == nullptr && ol == 0, "convolve_two_naive rejects null");
        int bothL[2] = {3, 3};
        CombinedDistribution one = solve_multi_banner(zeroP, bothL, 2, 0);
        check(one.length == 1 && near(one.pmf[0], 0.0), "budget = 0 gives a single-entry distribution");
        free_distribution(one);
    }

    // FFT path must keep the exact support: no probability before the earliest possible finish
    {
        dpResult w1 = probCalculator(1, 1, 0), w2 = probCalculator(1, 1, 0);   // guaranteed: earliest finish = 1 pull each
        double* ps[2] = {w1.pmf.data(), w2.pmf.data()};  int ls[2] = {(int)w1.pmf.size(), (int)w2.pmf.size()};
        CombinedDistribution f = solve_multi_banner(ps, ls, 2, -1);
        bool exactZeros = true;
        for (int i = 0; i < 2; i++) if (f.cdf[i] != 0.0) exactZeros = false;   // nothing can finish in < 2 pulls
        check(f.length > 64 && exactZeros, "FFT merge: cdf is exactly 0 before the earliest possible finish");
        check(near(f.cdf[f.length - 1], 1.0, 1e-9) && nonDecreasing(f.cdf, f.length), "FFT merge: total = 1 and cdf non-decreasing");
        free_distribution(f);
    }

    // K = 1 returns the same curve as the DP
    dpResult a = probCalculator(1, 0, 0);
    double* one[1] = {a.pmf.data()};
    int oneLen[1] = {(int)a.pmf.size()};
    CombinedDistribution single = solve_multi_banner(one, oneLen, 1, -1);
    bool same = single.length == (int)a.cdf.size();
    for (int i = 0; same && i < single.length; i++) if (!near(single.cdf[i], a.cdf[i], 1e-12)) same = false;
    check(same, "K = 1 gives back exactly the DP curve");
    free_distribution(single);

    // real banners: total still sums to 1 and max length is correct
    dpResult b = probCalculator(2, 1, 30), c = probCalculator(1, 0, 60);
    double* three[3] = {a.pmf.data(), b.pmf.data(), c.pmf.data()};
    int threeLen[3] = {(int)a.pmf.size(), (int)b.pmf.size(), (int)c.pmf.size()};
    CombinedDistribution all = solve_multi_banner(three, threeLen, 3, -1);
    check(near(all.cdf[all.length - 1], 1.0, 1e-9), "3 real banners: combined total probability = 1");
    check(all.length - 1 == a.maxPulls + b.maxPulls + c.maxPulls, "combined worst case = sum of worst cases");
    check(nonDecreasing(all.cdf, all.length), "combined CDF never decreases");

    // order of banners doesn't matter (convolution is commutative)
    double* rev[3] = {c.pmf.data(), b.pmf.data(), a.pmf.data()};
    int revLen[3] = {threeLen[2], threeLen[1], threeLen[0]};
    CombinedDistribution allRev = solve_multi_banner(rev, revLen, 3, -1);
    bool commutes = allRev.length == all.length;
    for (int i = 0; commutes && i < all.length; i++) if (!near(all.cdf[i], allRev.cdf[i], 1e-12)) commutes = false;
    check(commutes, "banner order does not change the result");
    free_distribution(allRev);

    // independent cross-check: D&C tree vs separate sequential reference convolution
    vector<double> ref3 = refConvolve(refConvolve(a.pmf, b.pmf), c.pmf);
    bool matchesRefDC = (all.length == (int)ref3.size());
    for (int i = 0; matchesRefDC && i < all.length; i++)
        if (!near(all.pmf[i], ref3[i], 1e-11)) matchesRefDC = false;
    check(matchesRefDC, "cross-check: D&C+FFT matches independent reference convolution on 3 banners");

    // mixed banner rules: Character Banner (90 pity, 50/50) + Weapon Banner (80 pity, 37.5%)
    dpResult weap = probCalculator(1, 0, 0, WEAPON_BANNER);
    check(weap.maxPulls == 160 && near(weap.cdf[160], 1.0, 1e-9) && near(weap.pmf[1], 0.007 * 0.375, 1e-12),
          "weapon banner DP: maxPulls=160, total=1.0, first pull=0.007*0.375");
    double* mixed[2] = {a.pmf.data(), weap.pmf.data()};
    int mixedLen[2] = {(int)a.pmf.size(), (int)weap.pmf.size()};
    CombinedDistribution mixDist = solve_multi_banner(mixed, mixedLen, 2, -1);
    vector<double> refMix = refConvolve(a.pmf, weap.pmf);
    bool mixOk = (mixDist.length == (int)refMix.size());
    for (int i = 0; mixOk && i < mixDist.length; i++)
        if (!near(mixDist.pmf[i], refMix[i], 1e-11)) mixOk = false;
    check(mixOk && mixDist.length - 1 == 340, "mixed Character + Weapon D&C+FFT matches reference (max 340 pulls)");
    free_distribution(mixDist);

    // budget truncation
    CombinedDistribution cut = solve_multi_banner(three, threeLen, 3, 100);
    check(cut.length == 101 && near(cut.cdf[100], all.cdf[100], 1e-12), "budget = 100 truncates without changing values");
    free_distribution(cut);

    // percentiles
    int q = get_pulls_for_confidence(all, 0.9);
    check(q > 0 && all.cdf[q] >= 0.9 && all.cdf[q - 1] < 0.9, "D&C 90% query is the smallest valid pull count");
    check(get_pulls_for_confidence(empty, 0.5) == -1, "percentile on empty distribution returns -1");
    free_distribution(all);
}

// ---------------------------------------------------------------------
// Module 3 - Randomizer
// ---------------------------------------------------------------------
static void testRandomizer() {
    printf("\n== Module 3: PRNG & Wish Randomizer ==\n");

    Mulberry32 x(42), y(42), z(43);
    bool same = true, differs = false;
    for (int i = 0; i < 1000; i++) {
        double a = x.generateRandom(), b = y.generateRandom(), c = z.generateRandom();
        if (a != b) same = false;
        if (a != c) differs = true;
    }
    check(same && x.getState() == y.getState(), "same seed -> identical sequence & state");
    check(differs, "different seed -> different sequence");

    Mulberry32 r(7);
    double s = 0;
    bool inRange = true;
    int buckets[10] = {0};
    const int N = 100000;
    for (int i = 0; i < N; i++) {
        double v = r.generateRandom();
        if (v < 0 || v >= 1) inRange = false;
        s += v;
        buckets[(int)(v * 10)]++;
    }
    check(inRange, "generateRandom() stays in [0, 1)");
    check(absd(s / N - 0.5) < 0.01, "mean of 100k draws is ~0.5");
    // chi-square uniformity test, 9 degrees of freedom, 99.9% critical value = 27.88
    double chi = 0;
    for (int i = 0; i < 10; i++) { double d = buckets[i] - N / 10.0; chi += d * d / (N / 10.0); }
    printf("         chi-square = %.2f (must be < 27.88)\n", chi);
    check(chi < 27.88, "chi-square uniformity test passes");

    GachaState hp;
    hp.pity = 89; hp.guaranteed = false; hp.copies = 0; hp.pity4 = 0;
    Mulberry32 rngHp(123u);
    PullResult w1 = singlePull(hp, rngHp);
    check((w1 == FEATURED || w1 == NON_FEATURED) && hp.pity == 0, "edge p = 89: next pull is a 5-star, pity resets");

    GachaState gu;
    gu.pity = 89; gu.guaranteed = true; gu.copies = 0; gu.pity4 = 0;
    Mulberry32 rngGu(999u);
    PullResult w2 = singlePull(gu, rngGu);
    check(w2 == FEATURED && !gu.guaranteed && gu.copies == 1, "edge guaranteed = 1: 5-star is featured, guarantee consumed, copies incremented");

    // losing a 50/50 must set the guarantee
    bool lossSetsGuarantee = true, sawLoss = false;
    for (uint32_t seed = 1; seed < 500; seed++) {
        GachaState t;
        t.pity = 89; t.guaranteed = false; t.copies = 0; t.pity4 = 0;
        Mulberry32 rngT(seed);
        PullResult w = singlePull(t, rngT);
        if (w == NON_FEATURED) { sawLoss = true; if (!t.guaranteed) lossSetsGuarantee = false; }
    }
    check(sawLoss && lossSetsGuarantee, "losing a 50/50 sets guarantee = 1");

    // tenPulls = 10 singlePull calls with the same seed
    GachaState m1; m1.pity = 40; m1.guaranteed = false; m1.copies = 0; m1.pity4 = 3;
    GachaState m2 = m1;
    Mulberry32 rng1(555u), rng2(555u);
    vector<PullResult> ten = tenPulls(m1, rng1);
    bool tenMatches = ten.size() == 10;
    for (int i = 0; tenMatches && i < 10; i++) if (singlePull(m2, rng2) != ten[i]) tenMatches = false;
    check(tenMatches && rng1.getState() == rng2.getState() && m1.pity == m2.pity && m1.pity4 == m2.pity4,
          "tenPulls equals 10 singlePull calls (same state after)");

    // pity never passes 89, 4-star pity never passes 9
    GachaState f; f.pity = 0; f.guaranteed = false; f.copies = 0; f.pity4 = 0;
    Mulberry32 rngF(2024u);
    bool pityOk = true;
    int streak4 = 0, worst4 = 0;
    for (int i = 0; i < 50000; i++) {
        PullResult w = singlePull(f, rngF);
        if (f.pity < 0 || f.pity >= HARD_PITY) pityOk = false;
        streak4 = (w == NO_FIVE_STAR) ? streak4 + 1 : 0;
        if (streak4 > worst4) worst4 = streak4;
    }
    check(pityOk, "pity always stays in 0..89 over 50k pulls");
    check(worst4 <= 9, "a 4-star or better appears at least every 10 pulls");

    // simulator matches the exact DP (M1 and M3 verify each other)
    int cases[3][3] = {{1, 0, 0}, {2, 1, 50}, {3, 0, 0}};
    for (int k = 0; k < 3; k++) {
        dpResult exact = probCalculator(cases[k][0], cases[k][1], cases[k][2]);
        double mean = 0;
        vector<double> emp = simulateHunts(cases[k][0], cases[k][1], cases[k][2], 20000, 1000u + k, exact.maxPulls, mean);
        double gap = 0;
        for (int i = 0; i <= exact.maxPulls; i++) if (absd(emp[i] - exact.cdf[i]) > gap) gap = absd(emp[i] - exact.cdf[i]);
        char name[120];
        sprintf(name, "simulation matches DP for C=%d g=%d p=%d (max CDF gap %.4f < 0.02)", cases[k][0], cases[k][1], cases[k][2], gap);
        check(gap < 0.02, name);
    }

    // luck judge (evaluateLuck)
    dpResult fresh = probCalculator(1, 0, 0);
    LuckResult best = evaluateLuck(1, fresh.cdf), worst = evaluateLuck(180, fresh.cdf), mid = evaluateLuck(80, fresh.cdf);
    LuckResult bad = evaluateLuck(-1, fresh.cdf);
    check(best.valid && best.luckierThan > 0.99 && best.category == "Very Lucky", "luck judge: winning on pull 1 beats >99% (Very Lucky)");
    check(worst.valid && near(worst.luckierThan, 0.0, 1e-9) && worst.category == "Very Unlucky", "luck judge: worst case beats 0% (Very Unlucky)");
    check(mid.valid && mid.median == 80 && mid.luckierThan > 0.4 && mid.luckierThan <= 0.5, "luck judge: median pull count is about 50%");
    check(!bad.valid && bad.category == "Invalid Input", "luck judge: invalid N returns valid = false");
}

// ---------------------------------------------------------------------
// Budget planner - 0/1 knapsack
// ---------------------------------------------------------------------
static void testKnapsack() {
    printf("\n== Budget planner: 0/1 Knapsack ==\n");

    vector<Character> chars(3);
    chars[0].name = "A"; chars[0].weight = 10; chars[0].value = 60;
    chars[1].name = "B"; chars[1].weight = 20; chars[1].value = 100;
    chars[2].name = "C"; chars[2].weight = 30; chars[2].value = 120;
    KnapsackResult r = solveKnapsack2D(chars, 50);
    check(r.maxValue == 220 && r.totalWeight == 50 && r.selectedIndices.size() == 2 &&
          r.selectedIndices[0] == 1 && r.selectedIndices[1] == 2, "classic example: picks B + C for value 220");

    KnapsackResult zero = solveKnapsack2D(chars, 0);
    check(zero.maxValue == 0 && zero.selectedIndices.empty(), "budget 0 -> nothing selected");

    KnapsackResult none = solveKnapsack2D(vector<Character>(), 100);
    check(none.maxValue == 0, "no characters -> value 0");

    KnapsackResult all = solveKnapsack2D(chars, 1000);
    check(all.selectedIndices.size() == 3 && all.maxValue == 280, "huge budget -> takes everything");

    check(!isValidInput(-1, 10) && !isValidInput(2, -5) && isValidInput(0, 0), "input validation");
    Character bad; bad.name = "X"; bad.weight = 0; bad.value = 5;
    check(!isValidCharacter(bad), "a character with cost 0 is rejected");

    // independent cross-check: 2D DP knapsack vs 2^n brute-force subset enumeration
    const int nBF = 8;
    int wBF[nBF] = {35, 55, 70, 90, 110, 130, 155, 210};
    int vBF[nBF] = { 3,  6,  7,  8,  10,  11,  14,  18};
    vector<Character> items(nBF);
    for (int i = 0; i < nBF; i++) { items[i].name = "C"; items[i].weight = wBF[i]; items[i].value = vBF[i]; }
    int caps[4] = {80, 180, 300, 450};
    bool bruteOk = true;
    for (int ci = 0; ci < 4; ci++) {
        int cap = caps[ci], bestVal = 0;
        for (int mask = 0; mask < (1 << nBF); mask++) {
            int tw = 0, tv = 0;
            for (int i = 0; i < nBF; i++) if (mask & (1 << i)) { tw += wBF[i]; tv += vBF[i]; }
            if (tw <= cap && tv > bestVal) bestVal = tv;
        }
        KnapsackResult kr = solveKnapsack2D(items, cap);
        int checkW = 0, checkV = 0;
        for (size_t i = 0; i < kr.selectedIndices.size(); i++) {
            checkW += items[kr.selectedIndices[i]].weight;
            checkV += items[kr.selectedIndices[i]].value;
        }
        if (kr.maxValue != bestVal || checkV != bestVal || checkW != kr.totalWeight || kr.totalWeight > cap)
            bruteOk = false;
    }
    check(bruteOk, "cross-check: knapsack matches 2^n brute force across 4 budgets");
}

int main() {
    printf("GACHA-OPT unified test suite\n");
    testRules();
    testDP();
    testDC();
    testRandomizer();
    testKnapsack();
    printf("\n==============================\n");
    printf("  %d passed, %d failed\n", passed, failed);
    printf("  %s\n", failed ? "SOME TESTS FAILED" : "ALL TESTS PASSED");
    printf("==============================\n");
    return failed ? 1 : 0;
}