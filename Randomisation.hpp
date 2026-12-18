#ifndef RANDOMISATION_HPP
#define RANDOMISATION_HPP

#include <iostream>
#include <cstdint>
#include <vector>
#include <string>
#include "divide_conquer.hpp"

using namespace std;


// GAME CONSTANTS
const double BASE_RATE = 0.006;
const int SOFT_PITY = 74;
const double SOFT_PITY_STEP = 0.06;
const int HARD_PITY = 90;
const double FEATURED_RATE = 0.5;
const int MIN_COPIES = 1;
const int MAX_COPIES = 7;


// GACHA STATE
struct GachaState
{
    int pity = 0;
    bool guaranteed = 0;
    int copies = 0;
};


// RANDOM NUMBER GENERATOR
class Mulberry32
{
private:
    uint32_t state;

public:
    Mulberry32(uint32_t seed);

    double generateRandom();
};


// PULL RESULT
enum PullResult
{
    NO_FIVE_STAR,
    FEATURED,
    NON_FEATURED
};


// LUCK RESULT
struct LuckResult
{
    double probability;
    string category;
    bool valid;
};


// FUNCTION DECLARATIONS

double getFiveStarProbability(int pity);

void handleNoFiveStar(GachaState& s);

bool isFeatured(GachaState& s, Mulberry32& rng);

bool handleFiveStar(GachaState& s, Mulberry32& rng);

bool isFiveStar(double probability, Mulberry32& rng);

PullResult singlePull(GachaState& s, Mulberry32& rng);

vector<PullResult> tenPulls(GachaState& s, Mulberry32& rng);

double getSuccessProbability(int N, const CombinedDistribution& dist);

string getLuckCategory(double probability);

LuckResult evaluateLuck(int N, const CombinedDistribution& dist);


#endif