#ifndef GACHA_RULES_HPP
#define GACHA_RULES_HPP

// =====================================================================
// Shared game constants (locked in Phase 1 of the roadmap).
// EVERY module (DP, Randomizer, Benchmarks) reads its rates from here,
// so the exact math and the live simulator always follow the same rules.
// Model reference: https://kylechen.net/writing/gacha-probability/
// =====================================================================

const double BASE_RATE      = 0.006; // 0.6% chance of a 5-star per pull
const int    SOFT_PITY      = 74;    // from pull #74 the rate starts climbing
const double SOFT_PITY_STEP = 0.06;  // +6% per pull after soft pity starts
const int    HARD_PITY      = 90;    // pull #90 is a guaranteed 5-star
const double FEATURED_RATE  = 0.5;   // the 50/50 coin flip
const int    MIN_COPIES     = 1;     // C in [1, 7]
const int    MAX_COPIES     = 7;

// 4-star rules (only used by the live wish simulator for nicer visuals)
const double FOUR_STAR_RATE = 0.051;
const int    FOUR_STAR_PITY = 10;

// pity = number of pulls already made since the last 5-star (0..89)
// returns the chance that the NEXT pull (pull number pity+1) is a 5-star
inline double fiveStarRate(int pity) {
    int pullNumber = pity + 1;
    if (pullNumber >= HARD_PITY) return 1.0;
    if (pullNumber >= SOFT_PITY) {
        double rate = BASE_RATE + SOFT_PITY_STEP * (pullNumber - SOFT_PITY + 1);
        return rate > 1.0 ? 1.0 : rate;
    }
    return BASE_RATE;
}

#endif
