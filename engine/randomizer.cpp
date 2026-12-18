#include "randomizer.hpp"
#include "gacha_rules.hpp"

using namespace std;

// ---------------- Mulberry32 ----------------
// Each call: add a fixed odd constant to the state (so the period is 2^32),
// then scramble the bits with xor-shifts and multiplications.
u32 Mulberry32::nextU32() {
    state += 0x6D2B79F5u;
    u32 t = state;
    t = (t ^ (t >> 15)) * (t | 1u);
    t ^= t + ((t ^ (t >> 7)) * (t | 61u));
    return t ^ (t >> 14);
}

double Mulberry32::nextDouble() {
    return nextU32() / 4294967296.0; // divide by 2^32 -> [0, 1)
}

// ---------------- Wish randomizer ----------------
WishResult singleWish(WishState& s) {
    Mulberry32 rng(s.rng);
    WishResult r;
    r.featured = false;
    r.lost5050 = false;
    r.pullNumber = s.pity + 1;
    r.rate = fiveStarRate(s.pity); // same rule table as the DP

    if (rng.nextDouble() < r.rate) {
        // ---- 5-star! ----
        r.rarity = 5;
        if (s.guarantee == 1) {
            r.featured = true;          // guarantee is consumed
            s.guarantee = 0;
        } else if (rng.nextDouble() < FEATURED_RATE) {
            r.featured = true;          // won the 50/50
        } else {
            r.lost5050 = true;          // lost the 50/50 -> next one guaranteed
            s.guarantee = 1;
        }
        s.pity = 0;
        s.pity4 = 0;
    } else {
        s.pity++;
        // ---- 4-star check (guaranteed every 10th pull) ----
        double rate4 = (s.pity4 + 1 >= FOUR_STAR_PITY) ? 1.0 : FOUR_STAR_RATE;
        if (rng.nextDouble() < rate4) {
            r.rarity = 4;
            s.pity4 = 0;
        } else {
            r.rarity = 3;
            s.pity4++;
        }
    }
    s.rng = rng.state; // save PRNG state so the next pull continues the sequence
    return r;
}

vector<WishResult> multiWish(WishState& s, int count) {
    vector<WishResult> results;
    for (int i = 0; i < count; i++) results.push_back(singleWish(s));
    return results;
}

// ---------------- Luck Judge ----------------
LuckReport judgeLuck(int pullsUsed, const vector<double>& cdf) {
    LuckReport rep;
    int last = (int)cdf.size() - 1;
    if (pullsUsed > last) pullsUsed = last;
    if (pullsUsed < 0) pullsUsed = 0;
    rep.pulls = pullsUsed;
    rep.cdfAtPulls = cdf[pullsUsed];
    rep.luckierThan = 1.0 - cdf[pullsUsed];
    if (rep.luckierThan < 0.0) rep.luckierThan = 0.0;

    // median via linear scan
    rep.median = last;
    for (int i = 0; i <= last; i++) {
        if (cdf[i] >= 0.5) { rep.median = i; break; }
    }

    if (rep.luckierThan >= 0.90)      rep.verdict = "Blessed by RNG";
    else if (rep.luckierThan >= 0.60) rep.verdict = "Lucky";
    else if (rep.luckierThan >= 0.40) rep.verdict = "Average";
    else if (rep.luckierThan >= 0.10) rep.verdict = "Unlucky";
    else                              rep.verdict = "Cursed";
    return rep;
}

// ---------------- Monte-Carlo check ----------------
vector<double> simulateHunts(int copies, int guarantee, int pity, int trials, u32 seed, int maxPulls, double& meanPulls) {
    vector<double> counts(maxPulls + 1, 0.0);
    u32 rngState = seed;
    double total = 0.0;

    for (int t = 0; t < trials; t++) {
        WishState s;
        s.rng = rngState;
        s.pity = pity;
        s.guarantee = guarantee;
        s.pity4 = 0;
        int got = 0, pulls = 0;
        while (got < copies && pulls < maxPulls) {
            WishResult w = singleWish(s);
            pulls++;
            if (w.featured) got++;
        }
        rngState = s.rng; // keep one continuous random stream
        counts[pulls] += 1.0;
        total += pulls;
    }

    // histogram -> empirical CDF
    vector<double> cdf(maxPulls + 1, 0.0);
    double running = 0.0;
    for (int i = 0; i <= maxPulls; i++) {
        running += counts[i];
        cdf[i] = running / trials;
    }
    meanPulls = trials > 0 ? total / trials : 0.0;
    return cdf;
}
