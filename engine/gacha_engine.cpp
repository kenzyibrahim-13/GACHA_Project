// =====================================================================
// Module 4 - Integration layer (Member 4)
// One small command-line program that connects all algorithm modules
// and prints JSON, so the web dashboard can talk to the C++ code.
//
//   gacha_engine dp       <copies> <guarantee> <pity> <budget>
//   gacha_engine multi    <budget> <capToBudget> <K> [<type> <copies> <guarantee> <pity>] x K
//   gacha_engine wish     <rng> <pity> <guarantee> <pity4> <huntPulls> <huntG> <huntP> <count>
//   gacha_engine simulate <copies> <guarantee> <pity> <trials> <seed>
//   gacha_engine knapsack <budget> <n> [<name> <copies> <value>] x n
//   gacha_engine bench
// =====================================================================
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <chrono>

#include "gacha_rules.hpp"
#include "dp-code-algo.h"
#include "divide_conquer.hpp"
#include "Randomisation.hpp"
#include "knapsack.hpp"

using namespace std;

// ---------------- tiny JSON helpers ----------------
static void fail(const char* msg) { printf("{\"ok\":false,\"error\":\"%s\"}\n", msg); }

static void printArray(const double* a, int n) {
    printf("[");
    for (int i = 0; i < n; i++) printf(i ? ",%.8g" : "%.8g", a[i]);
    printf("]");
}

static void printString(const string& s) {
    printf("\"");
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"' || c == '\\') printf("\\%c", c);
        else if ((unsigned char)c >= 32) printf("%c", c);
    }
    printf("\"");
}

static int argInt(int argc, char** argv, int i) { return i < argc ? atoi(argv[i]) : 0; }

static double nowMs() {
    return chrono::duration<double, milli>(chrono::high_resolution_clock::now().time_since_epoch()).count();
}

// ---------------- Module 1: single banner odds ----------------
static int cmdDp(int argc, char** argv) {
    if (argc < 6) { fail("usage: dp copies guarantee pity budget"); return 1; }
    int copies = argInt(argc, argv, 2), g = argInt(argc, argv, 3), pity = argInt(argc, argv, 4);
    int budget = argInt(argc, argv, 5);
    if (!validState(copies, g, pity)) { fail("invalid state (copies 1-7, guarantee 0/1, pity 0-89)"); return 1; }

    double t0 = nowMs();
    dpResult r = probCalculator(copies, g, pity);
    double t1 = nowMs();

    double chance = budget <= 0 ? 0.0 : (budget >= r.maxPulls ? r.cdf[r.maxPulls] : r.cdf[budget]);
    double expected = 0.0;
    for (int n = 0; n <= r.maxPulls; n++) expected += n * r.pmf[n];

    printf("{\"ok\":true,\"maxPulls\":%d,\"budget\":%d,\"chance\":%.8g,\"expected\":%.4f,"
           "\"p50\":%d,\"p90\":%d,\"p99\":%d,\"total\":%.10f,\"timeMs\":%.4f,\"pmf\":",
           r.maxPulls, budget, chance, expected,
           pullsForConfidence(r, 0.5), pullsForConfidence(r, 0.9), pullsForConfidence(r, 0.99),
           r.cdf[r.maxPulls], t1 - t0);
    printArray(r.pmf.data(), (int)r.pmf.size());
    printf(",\"cdf\":");
    printArray(r.cdf.data(), (int)r.cdf.size());
    printf("}\n");
    return 0;
}

// ---------------- Module 2: multi banner (DP -> D&C + FFT) ----------------
static int cmdMulti(int argc, char** argv) {
    int budget = argInt(argc, argv, 2);
    int capToBudget = argInt(argc, argv, 3);
    int k = argInt(argc, argv, 4);
    if (k < 1 || k > 8 || argc < 5 + 4 * k) { fail("usage: multi budget capToBudget K (type copies guarantee pity) x K"); return 1; }

    vector<dpResult> banners(k);
    vector<double*> pmfs(k);
    vector<int> lengths(k);
    for (int i = 0; i < k; i++) {
        string type = argv[5 + 4 * i];
        int c = argInt(argc, argv, 6 + 4 * i), g = argInt(argc, argv, 7 + 4 * i), p = argInt(argc, argv, 8 + 4 * i);
        const BannerRules& rules = (type == "weapon") ? WEAPON_BANNER : CHARACTER_BANNER;
        if (!validState(c, g, p, rules)) { fail("invalid banner state"); return 1; }
        banners[i] = probCalculator(c, g, p, rules);   // Module 1 per banner
        pmfs[i] = banners[i].pmf.data();
        lengths[i] = (int)banners[i].pmf.size();
    }

    int maxPullsArg = (capToBudget && budget >= 0) ? budget : -1;
    double t0 = nowMs();
    CombinedDistribution d = solve_multi_banner(pmfs.data(), lengths.data(), k, maxPullsArg); // Module 2
    double t1 = nowMs();
    if (d.length <= 0) { fail("could not combine banners (empty distribution)"); return 1; }

    int last = d.length - 1;
    double chance = (budget <= 0 || last < 0) ? 0.0 : (budget >= last ? d.cdf[last] : d.cdf[budget]);
    printf("{\"ok\":true,\"budget\":%d,\"capped\":%s,\"maxPulls\":%d,\"chance\":%.8g,\"p50\":%d,\"p90\":%d,\"p99\":%d,"
           "\"timeMs\":%.4f,\"cdf\":",
           budget, capToBudget ? "true" : "false", last, chance, get_pulls_for_confidence(d, 0.5),
           get_pulls_for_confidence(d, 0.9), get_pulls_for_confidence(d, 0.99), t1 - t0);
    printArray(d.cdf, d.length);
    printf(",\"banners\":[");
    for (int i = 0; i < k; i++) {
        printf(i ? ",{" : "{");
        printf("\"maxPulls\":%d,\"p50\":%d,\"p90\":%d,\"cdf\":", banners[i].maxPulls,
               pullsForConfidence(banners[i], 0.5), pullsForConfidence(banners[i], 0.9));
        printArray(banners[i].cdf.data(), (int)banners[i].cdf.size());
        printf("}");
    }
    printf("]}\n");
    free_distribution(d);
    return 0;
}

// ---------------- Module 3: live wishes + luck judge ----------------
static int cmdWish(int argc, char** argv) {
    if (argc < 10) { fail("usage: wish rng pity guarantee pity4 huntPulls huntG huntP count"); return 1; }
    uint32_t rngSeed = (uint32_t)strtoul(argv[2], 0, 10);
    Mulberry32 rng(rngSeed);
    GachaState s;
    s.pity = argInt(argc, argv, 3);
    int gInt = argInt(argc, argv, 4);
    s.guaranteed = (gInt != 0);
    s.copies = 0;
    s.pity4 = argInt(argc, argv, 5);
    int huntPulls = argInt(argc, argv, 6), huntG = argInt(argc, argv, 7), huntP = argInt(argc, argv, 8);
    int count = argInt(argc, argv, 9);
    if (s.pity < 0 || s.pity >= HARD_PITY || (gInt != 0 && gInt != 1) || count < 1 || count > 100) {
        fail("invalid wish state"); return 1;
    }

    printf("{\"ok\":true,\"results\":[");
    for (int i = 0; i < count; i++) {
        int pullNumber = s.pity + 1;
        double rate = getFiveStarProbability(s.pity);
        PullResult pr = singlePull(s, rng);
        int rarity = (pr == FEATURED || pr == NON_FEATURED) ? 5 : (pr == FOUR_STAR ? 4 : 3);
        bool featured = (pr == FEATURED);
        bool lost5050 = (pr == NON_FEATURED);
        huntPulls++;
        printf(i ? ",{" : "{");
        printf("\"rarity\":%d,\"featured\":%s,\"lost5050\":%s,\"pullNumber\":%d,\"rate\":%.4f",
               rarity, featured ? "true" : "false", lost5050 ? "true" : "false", pullNumber, rate);
        if (featured) {
            // Luck Judge: how lucky was this hunt compared to the exact DP curve?
            dpResult exact = probCalculator(1, huntG, huntP);
            int evalN = huntPulls;
            if (evalN >= (int)exact.cdf.size()) evalN = (int)exact.cdf.size() - 1;
            LuckResult L = evaluateLuck(evalN, exact.cdf);
            printf(",\"luck\":{\"pulls\":%d,\"luckierThan\":%.6f,\"cdfAtPulls\":%.6f,\"median\":%d,\"verdict\":\"%s\",\"cdf\":",
                   huntPulls, L.luckierThan, L.probability, L.median, L.category.c_str());
            printArray(exact.cdf.data(), (int)exact.cdf.size());
            printf("}");
            huntPulls = 0;            // a new hunt starts from the state after this pull
            huntG = s.guaranteed ? 1 : 0;
            huntP = s.pity;
        }
        printf("}");
    }
    printf("],\"state\":{\"rng\":%u,\"pity\":%d,\"guarantee\":%d,\"pity4\":%d,\"huntPulls\":%d,\"huntG\":%d,\"huntP\":%d}}\n",
           rng.getState(), s.pity, s.guaranteed ? 1 : 0, s.pity4, huntPulls, huntG, huntP);
    return 0;
}

// ---------------- Monte-Carlo vs exact DP ----------------
static int cmdSimulate(int argc, char** argv) {
    if (argc < 7) { fail("usage: simulate copies guarantee pity trials seed"); return 1; }
    int copies = argInt(argc, argv, 2), g = argInt(argc, argv, 3), pity = argInt(argc, argv, 4);
    int trials = argInt(argc, argv, 5);
    uint32_t seed = (uint32_t)strtoul(argv[6], 0, 10);
    if (!validState(copies, g, pity) || trials < 1 || trials > 100000) { fail("invalid input"); return 1; }

    dpResult exact = probCalculator(copies, g, pity);
    double expected = 0.0;
    for (int n = 0; n <= exact.maxPulls; n++) expected += n * exact.pmf[n];

    double mean = 0.0;
    double t0 = nowMs();
    vector<double> emp = simulateHunts(copies, g, pity, trials, seed, exact.maxPulls, mean);
    double t1 = nowMs();

    double maxGap = 0.0; // biggest distance between the two curves (Kolmogorov-Smirnov style)
    for (int i = 0; i <= exact.maxPulls; i++) {
        double gap = emp[i] - exact.cdf[i];
        if (gap < 0) gap = -gap;
        if (gap > maxGap) maxGap = gap;
    }
    printf("{\"ok\":true,\"trials\":%d,\"meanSim\":%.4f,\"meanExact\":%.4f,\"maxGap\":%.6f,\"timeMs\":%.3f,\"cdf\":",
           trials, mean, expected, maxGap, t1 - t0);
    printArray(emp.data(), (int)emp.size());
    printf("}\n");
    return 0;
}

// ---------------- Budget planner (0/1 knapsack branch) ----------------
static int cmdKnapsack(int argc, char** argv) {
    int budget = argInt(argc, argv, 2), n = argInt(argc, argv, 3);
    if (n < 0 || n > 20 || argc < 4 + 3 * n || !isValidInput(n, budget) || budget > 20000) {
        fail("usage: knapsack budget n (name copies value) x n"); return 1;
    }
    vector<Character> chars(n);
    vector<int> copiesOf(n);
    for (int i = 0; i < n; i++) {
        chars[i].name = argv[4 + 3 * i];
        copiesOf[i] = argInt(argc, argv, 5 + 3 * i);
        chars[i].value = argInt(argc, argv, 6 + 3 * i);
        if (copiesOf[i] < MIN_COPIES || copiesOf[i] > MAX_COPIES) { fail("copies must be 1-7"); return 1; }
        // wish cost = pulls needed for 90% confidence, computed by Module 1
        chars[i].weight = pullsForConfidence(probCalculator(copiesOf[i], 0, 0), 0.9);
        if (!isValidCharacter(chars[i])) { fail("invalid character"); return 1; }
    }
    KnapsackResult r = solveKnapsack2D(chars, budget);

    // ---- Refinement with Module 2 -------------------------------------------------------------
    // The knapsack uses each character's stand-alone "90% sure" cost and ADDS them up. But the 90% cost of
    // several independent hunts together is smaller than the sum of the separate 90% costs (bad luck on one
    // banner is offset by good luck on another). So we (1) measure the TRUE chance of the chosen set with the
    // D&C module, and (2) try to add skipped characters (highest value first) while that true chance stays >= 90%.
    const double TARGET = 0.9;
    vector<dpResult> dps(n);                       // exact distribution per character (Module 1)
    for (int i = 0; i < n; i++) dps[i] = probCalculator(copiesOf[i], 0, 0);

    vector<int> picked(n, 0);
    for (size_t i = 0; i < r.selectedIndices.size(); i++) picked[r.selectedIndices[i]] = 1;
    vector<int> upgraded(n, 0);

    // true chance of getting EVERY character in `set` within the budget, and their combined 90% cost
    auto evalSet = [&](const vector<int>& set, int& cost90) -> double {
        vector<double*> pm; vector<int> ln;
        for (int i = 0; i < n; i++)
            if (set[i]) { pm.push_back(dps[i].pmf.data()); ln.push_back((int)dps[i].pmf.size()); }
        if (pm.empty()) { cost90 = 0; return 1.0; }
        CombinedDistribution d = solve_multi_banner(pm.data(), ln.data(), (int)pm.size(), -1);   // Module 2
        double chance = 0.0;
        cost90 = -1;
        if (d.length > 0) {
            int last = d.length - 1;
            chance = (budget <= 0) ? 0.0 : (budget >= last ? d.cdf[last] : d.cdf[budget]);
            cost90 = get_pulls_for_confidence(d, TARGET);
        }
        free_distribution(d);
        return chance;
    };

    vector<int> tried(n, 0);
    for (;;) {                                     // one pass in value order is enough: adding members only lowers the chance
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (picked[i] || tried[i] || chars[i].value <= 0) continue;
            if (best < 0 || chars[i].value > chars[best].value ||
                (chars[i].value == chars[best].value && chars[i].weight < chars[best].weight)) best = i;
        }
        if (best < 0) break;
        tried[best] = 1;
        vector<int> trial = picked;
        trial[best] = 1;
        int c90 = 0;
        if (evalSet(trial, c90) >= TARGET - 1e-9) { picked = trial; upgraded[best] = 1; }
    }

    int cost90 = 0, totalValue = 0, naiveWeight = 0;
    double chance = evalSet(picked, cost90);
    for (int i = 0; i < n; i++) if (picked[i]) { totalValue += chars[i].value; naiveWeight += chars[i].weight; }
    int used = (cost90 >= 0) ? cost90 : naiveWeight;   // pulls needed for 90% confidence on the whole plan

    printf("{\"ok\":true,\"budget\":%d,\"maxValue\":%d,\"totalWeight\":%d,\"chance\":%.6f,\"naiveWeight\":%d,\"characters\":[",
           budget, totalValue, used, chance, naiveWeight);
    for (int i = 0; i < n; i++) {
        printf(i ? ",{\"name\":" : "{\"name\":");
        printString(chars[i].name);
        printf(",\"copies\":%d,\"cost\":%d,\"value\":%d,\"selected\":%s,\"upgraded\":%s}", copiesOf[i], chars[i].weight, chars[i].value,
               picked[i] ? "true" : "false", upgraded[i] ? "true" : "false");
    }
    printf("]}\n");
    return 0;
}

// ---------------- Benchmarks (runtime scaling for N and K) ----------------
static double* sequentialCombine(double** pmfs, const int* lens, int k, int& outLen) {
    // naive "one by one" O(K^2 N^2) merge, used to compare against the D&C + FFT tree
    outLen = lens[0];
    double* acc = new double[outLen];
    for (int i = 0; i < outLen; i++) acc[i] = pmfs[0][i];
    for (int b = 1; b < k; b++) {
        int newLen = 0;
        double* next = convolve_two_naive(acc, outLen, pmfs[b], lens[b], -1, newLen);
        delete[] acc;
        acc = next;
        outLen = newLen;
    }
    return acc;
}

// the Windows clock is coarse (~1 ms), so repeat the work until at least
// 50 ms have passed and report the average time of one run
template <class F> static double averageMs(F work) {
    int reps = 0;
    double t0 = nowMs(), elapsed = 0.0;
    do { work(); reps++; elapsed = nowMs() - t0; } while (elapsed < 50.0 || reps < 3);
    return elapsed / reps;
}

static int cmdBench() {
    printf("{\"ok\":true,\"dp\":[");
    for (int c = MIN_COPIES; c <= MAX_COPIES; c++) {
        dpResult r;
        double ms = averageMs([&]() { r = probCalculator(c, 0, 0); });
        printf(c > MIN_COPIES ? ",{" : "{");
        printf("\"copies\":%d,\"n\":%d,\"ms\":%.4f,\"total\":%.10f}", c, r.maxPulls, ms, r.cdf[r.maxPulls]);
    }
    printf("],\"dc\":[");
    dpResult base = probCalculator(1, 0, 0);
    int ks[6] = {1, 2, 4, 8, 16, 32};
    for (int idx = 0; idx < 6; idx++) {
        int k = ks[idx];
        vector<double*> pmfs(k, base.pmf.data());
        vector<int> lens(k, (int)base.pmf.size());

        int lenDc = 0;
        double msDc = averageMs([&]() {
            CombinedDistribution d = solve_multi_banner(pmfs.data(), lens.data(), k, -1);
            lenDc = d.length;
            free_distribution(d);
        });
        double msSeq = averageMs([&]() {
            int l = 0;
            double* s = sequentialCombine(pmfs.data(), lens.data(), k, l);
            delete[] s;
        });
        printf(idx ? ",{" : "{");
        printf("\"k\":%d,\"n\":%d,\"msDc\":%.4f,\"msSeq\":%.4f}", k, lenDc - 1, msDc, msSeq);
    }
    printf("]}\n");
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) { fail("no command (dp | multi | wish | simulate | knapsack | bench)"); return 1; }
    string cmd = argv[1];
    if (cmd == "dp") return cmdDp(argc, argv);
    if (cmd == "multi") return cmdMulti(argc, argv);
    if (cmd == "wish") return cmdWish(argc, argv);
    if (cmd == "simulate") return cmdSimulate(argc, argv);
    if (cmd == "knapsack") return cmdKnapsack(argc, argv);
    if (cmd == "bench") return cmdBench();
    fail("unknown command");
    return 1;
}