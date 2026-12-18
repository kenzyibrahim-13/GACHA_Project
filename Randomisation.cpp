#include "Randomisation.hpp"


// MULBERRY32 IMPLEMENTATION

Mulberry32::Mulberry32(uint32_t seed)
{
    state = seed;
}

double Mulberry32::generateRandom()
{
    state += 0x6D2B79F5u;

    uint32_t t = state;

    t = (t ^ (t >> 15)) * (t | 1u);

    t ^= t + ((t ^ (t >> 7)) * (t | 61u));

    uint32_t result = t ^ (t >> 14);

    return result / 4294967296.0;
}


// FIVE-STAR PROBABILITY

double getFiveStarProbability(int pity)
{
    int nextPull = pity + 1;

    if (nextPull >= HARD_PITY)
        return 1.0;

    else if (nextPull < SOFT_PITY)
        return BASE_RATE;

    else
        return BASE_RATE + SOFT_PITY_STEP * (nextPull - SOFT_PITY + 1);
}


// HANDLE NO FIVE-STAR

void handleNoFiveStar(GachaState& s)
{
    s.pity++;
}


// CHECK IF FEATURED

bool isFeatured(GachaState& s, Mulberry32& rng)
{
    if (s.guaranteed == 1)
        return true;

    double randomValue = rng.generateRandom();

    return randomValue < FEATURED_RATE;
}


// HANDLE FIVE-STAR

bool handleFiveStar(GachaState& s, Mulberry32& rng)
{
    bool featured = isFeatured(s, rng);

    if (featured)
    {
        s.copies++;
        s.guaranteed = false;
    }
    else
    {
        s.guaranteed = true;
    }

    s.pity = 0;

    return featured;
}


// CHECK IF FIVE-STAR

bool isFiveStar(double probability, Mulberry32& rng)
{
    double randomValue = rng.generateRandom();

    return randomValue < probability;
}


// SINGLE PULL

PullResult singlePull(GachaState& s, Mulberry32& rng)
{
    double probability = getFiveStarProbability(s.pity);

    if (isFiveStar(probability, rng))
    {
        bool featured = handleFiveStar(s, rng);

        if (featured)
            return FEATURED;

        else
            return NON_FEATURED;
    }

    else
    {
        handleNoFiveStar(s);

        return NO_FIVE_STAR;
    }
}


// TEN PULLS

vector<PullResult> tenPulls(GachaState& s, Mulberry32& rng)
{
    vector<PullResult> results;

    for (int i = 0; i < 10; i++)
    {
        PullResult result = singlePull(s, rng);

        results.push_back(result);
    }

    return results;
}


// GET SUCCESS PROBABILITY

double getSuccessProbability(int N, const CombinedDistribution& dist)
{
    if (dist.cdf == nullptr || dist.length <= 0)
        return -1.0;

    if (N < 0 || N >= dist.length)
        return -1.0;

    return dist.cdf[N];
}


// GET LUCK CATEGORY

string getLuckCategory(double probability)
{
    if (probability < 0.0 || probability > 1.0)
        return "Invalid Probability";

    if (probability < 0.10)
        return "Very Lucky";

    else if (probability < 0.30)
        return "Lucky";

    else if (probability < 0.70)
        return "Average";

    else if (probability < 0.90)
        return "Unlucky";

    else
        return "Very Unlucky";
}


// EVALUATE LUCK

LuckResult evaluateLuck(int N, const CombinedDistribution& dist)
{
    LuckResult result;

    result.probability = getSuccessProbability(N, dist);

    if (result.probability < 0.0)
    {
        result.category = "Invalid Input";
        result.valid = false;

        return result;
    }

    result.category = getLuckCategory(result.probability);
    result.valid = true;

    return result;
}