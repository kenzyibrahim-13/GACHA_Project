#include "Randomisation.hpp"

using namespace std;

// MULBERRY32 IMPLEMENTATION

// Constructor: initializes the generator using the given seed
Mulberry32::Mulberry32(uint32_t seed)
{
    state = seed;
}

// Generates a pseudo-random number between 0.0 and 1.0 (excluding 1.0)
double Mulberry32::generateRandom()
{
    // Step 1: Increase the state by a fixed constant.
    // The 'u' makes the constant an unsigned integer.
    state += 0x6D2B79F5u;

    // Step 2: Copy the updated state into a temporary variable.
    // We use 't' for mixing operations without changing state again.
    uint32_t t = state;

    // Step 3: Mix the bits using XOR, right shift, and multiplication.
    t = (t ^ (t >> 15)) * (t | 1u);

    // Step 4: Perform another mixing operation to improve randomness.
    t ^= t + ((t ^ (t >> 7)) * (t | 61u));

    // Step 5: Mix the bits one final time.
    uint32_t result = t ^ (t >> 14);

    // Step 6: Convert the 32-bit integer into a decimal number
    // between 0.0 (inclusive) and 1.0 (exclusive).
    return result / 4294967296.0;
}


// This function returns the probability of getting a 5-Star in the next wish(next pull)
double getFiveStarProbability(int pity)
{
    return fiveStarRate(pity); // From gacha_rules.hpp
}


// This function updates the GachaState if the wish is not a 5-Star
void handleNoFiveStar(GachaState& s)
{
    s.pity++;
}


// This function decides if the 5-Star will be featured or not
bool isFeatured(GachaState& s, Mulberry32& rng)
{
    if (s.guaranteed == 1)
        return true;

    double randomValue = rng.generateRandom();

    return randomValue < FEATURED_RATE;
}



// This function update the GachaState if the wish is a 5-Star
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
    s.pity4 = 0;

    return featured;
}


// This function decides if the wish will be a 5-Star or not
bool isFiveStar(double probability, Mulberry32& rng)
{
    double randomValue = rng.generateRandom();

    return randomValue < probability;
}


// This function makes a single wish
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

        // 4-star check (guaranteed every 10th pull) for the UI
        double rate4 = (s.pity4 + 1 >= FOUR_STAR_PITY) ? 1.0 : FOUR_STAR_RATE;
        if (rng.generateRandom() < rate4)
        {
            s.pity4 = 0;
            return FOUR_STAR;
        }
        s.pity4++;
        return NO_FIVE_STAR;
    }
}


// This function makes 10 wishes and saves their results in a vector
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


// This function gets the success prob. after N wishes
double getSuccessProbability(int N, const std::vector<double>& cdf)
{
    if (N < 0 || N >= static_cast<int>(cdf.size()))
        return -1.0;

    return cdf[N];
}


// This function categorizes the luck according to the success probability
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


// This function evaluates luck and saves the luck results in the LuckResult struct
LuckResult evaluateLuck(int N, const std::vector<double>& cdf)
{
    LuckResult result{};

    result.probability = getSuccessProbability(N, cdf);

    // Clamp tiny floating-point overshoot from DP summation so worst-case N stays valid
    if (result.probability > 1.0 && result.probability <= 1.0 + 1e-9)
        result.probability = 1.0;

    if (result.probability < 0.0 ||
        result.probability > 1.0)
    {
        result.category = "Invalid Input";
        result.valid = false;
        result.luckierThan = 0.0;
        result.median = -1;

        return result;
    }

    result.category = getLuckCategory(result.probability);

    result.luckierThan = std::max(0.0, 1.0 - result.probability);

    result.median = -1;

    for (int i = 0; i < static_cast<int>(cdf.size()); i++)
    {
        if (cdf[i] >= 0.5)
        {
            result.median = i;
            break;
        }
    }

    result.valid = true;

    return result;
}


// ---------------- Monte-Carlo check ----------------
// Simulates many players with singlePull; returns the empirical CDF
// (used by the Odds Calculator to verify the DP and PRNG agree)
vector<double> simulateHunts(
    int copies,
    int guarantee,
    int pity,
    int trials,
    uint32_t seed,
    int maxPulls,
    double& meanPulls
)
{
    vector<double> counts(maxPulls + 1, 0.0);
    Mulberry32 rng(seed); // keep one continuous random stream across trials
    double total = 0.0;

    for (int t = 0; t < trials; t++)
    {
        GachaState s;
        s.pity = pity;
        s.guaranteed = (guarantee != 0);
        s.copies = 0;
        s.pity4 = 0;

        int pulls = 0;
        while (s.copies < copies && pulls < maxPulls)
        {
            singlePull(s, rng);
            pulls++;
        }

        counts[pulls] += 1.0;
        total += pulls;
    }

    // histogram -> empirical CDF
    vector<double> cdf(maxPulls + 1, 0.0);
    double running = 0.0;
    for (int i = 0; i <= maxPulls; i++)
    {
        running += counts[i];
        cdf[i] = running / trials;
    }
    meanPulls = trials > 0 ? total / trials : 0.0;
    return cdf;
}
