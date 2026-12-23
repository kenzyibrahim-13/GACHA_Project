#ifndef RANDOMISATION_HPP
#define RANDOMISATION_HPP

#include <cstdint>
#include <vector>
#include <algorithm>
#include <string>
#include "gacha_rules.hpp"  // GAME CONSTANTS AND RULES


// The program will need some info to save during making a wish
// This info called the state -> pity, guaranteed, copies, pity4
struct GachaState
{
    int pity = 0;
    bool guaranteed = 0;
    int copies = 0;
    int pity4 = 0; // pulls since last 4-star or better (for the UI 4-star pity)
};


// We need to create a Pseudo Random Number Generator (PRNG) to create random numbers
// The goal from this part to have a function that gives me a random number whenever needed, and gives the same result when we use the same seed
// We will use Mulberry32 Algorithm
class Mulberry32
{
private:
    uint32_t state;  // Stores the current internal state of the generator

public:
    Mulberry32(uint32_t seed);

    double generateRandom();

    uint32_t getState() const // Getter function
    {
        return state;
    }
};


// PULL RESULT
enum PullResult
{
    NO_FIVE_STAR,
    FOUR_STAR,
    FEATURED,
    NON_FEATURED
};


// LUCK RESULT
struct LuckResult
{
    double probability;
    double luckierThan;
    int median;
    std::string category;
    bool valid;
};


// Function declarations

double getFiveStarProbability(int pity);

void handleNoFiveStar(GachaState& s);

bool isFeatured(GachaState& s, Mulberry32& rng);

bool handleFiveStar(GachaState& s, Mulberry32& rng);

bool isFiveStar(double probability, Mulberry32& rng);

PullResult singlePull(GachaState& s, Mulberry32& rng);

std::vector<PullResult> tenPulls(GachaState& s, Mulberry32& rng);

double getSuccessProbability(int N, const std::vector<double>& cdf);

std::string getLuckCategory(double probability);

LuckResult evaluateLuck(
    int N,
    const std::vector<double>& cdf
);

// Monte-Carlo verifier: simulates many hunts using singlePull and returns the empirical CDF
std::vector<double> simulateHunts(
    int copies,
    int guarantee,
    int pity,
    int trials,
    uint32_t seed,
    int maxPulls,
    double& meanPulls
);

#endif
