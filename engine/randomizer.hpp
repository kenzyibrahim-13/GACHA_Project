#ifndef RANDOMIZER_HPP
#define RANDOMIZER_HPP

#include <vector>

// Module 3 - Custom PRNG & Wish Randomizer (Randomization)
// Everything is written from scratch: no <random>, no rand().

typedef unsigned int u32; // 32-bit unsigned (int is 32 bits on all our compilers)

// ---------- Mulberry32 PRNG ----------
// one 32-bit state, same seed => same sequence of pulls (seed control)
struct Mulberry32 {
    u32 state;
    explicit Mulberry32(u32 seed) : state(seed) {}
    u32 nextU32();
    double nextDouble(); // uniform in [0, 1)
};

// ---------- Wish state ----------
// everything needed to continue a wish session exactly where it stopped
struct WishState {
    u32 rng;       // PRNG state
    int pity;      // pulls since last 5-star (0..89)
    int guarantee; // 1 = next 5-star is guaranteed featured
    int pity4;     // pulls since last 4-star or better (0..9)
};

struct WishResult {
    int rarity;      // 3, 4 or 5
    bool featured;   // 5-star was the featured (limited) character
    bool lost5050;   // 5-star was a standard character (lost the coin flip)
    int pullNumber;  // which pull since the last 5-star this was (1..90)
    double rate;     // the 5-star chance used for this pull
};

// one pull with exact soft pity / hard pity / 50-50 state transitions
WishResult singleWish(WishState& s);

// 1-pull or 10-pull (any count) -> just repeats singleWish
std::vector<WishResult> multiWish(WishState& s, int count);

// ---------- Luck Judge ----------
// compares the pulls you actually needed with Module 1's exact CDF
struct LuckReport {
    int pulls;          // pulls you needed
    double cdfAtPulls;  // chance a random player finishes within that many pulls
    double luckierThan; // share of players who would need MORE pulls = 1 - cdf[pulls]
    int median;         // 50% pull count from the DP
    const char* verdict;
};
LuckReport judgeLuck(int pullsUsed, const std::vector<double>& cdf);

// ---------- Monte-Carlo check ----------
// simulates many players with the randomizer; returns empirical CDF
// (used to verify the DP and the PRNG agree with each other)
std::vector<double> simulateHunts(int copies, int guarantee, int pity, int trials, u32 seed, int maxPulls, double& meanPulls);

#endif
