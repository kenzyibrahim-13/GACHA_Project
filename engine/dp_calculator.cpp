#include "dp_calculator.hpp"
#include "gacha_rules.hpp"

/* Dynamic Programming is used to calculate the exact probability of success (getting a target 5*)
in gacha systems, given the current pity counter, the 50/50 guarantee state (0/1), and the number of
target copies (constellations) desired.

State: probs[targetCopies][guaranteed][pity] = chance of being in that state after the current pull.
Transitions for every pull (rate = fiveStarRate(pity) from gacha_rules.hpp):
  - no 5*            -> (copies, guaranteed, pity + 1)          with prob (1 - rate)
  - 5*, guaranteed=0 -> lost 50/50: (copies, 1, 0)              with prob rate * (1 - subRate)
                        won  50/50: (copies + 1, 0, 0)          with prob rate * subRate
  - 5*, guaranteed=1 -> (copies + 1, 0, 0)                      with prob rate

Changes made during integration (Member 4):
  - constants now come from gacha_rules.hpp (baseRate 0.006, soft pity 74, hard pity 90) as locked
    in the roadmap, instead of the earlier 0.02 / 50 values
  - function returns the PMF + CDF so the UI and the D&C module can use them
  - the two layers are allocated once and reused (true rolling array) */

using namespace std;

typedef vector<vector<vector<double> > > Matrix3D;

bool isValidState(int desiredTargetCopies, int initialGuarantee, int initialPity) {
    if (initialPity < 0 || initialPity >= HARD_PITY) return false;
    if (initialGuarantee != 0 && initialGuarantee != 1) return false;
    if (desiredTargetCopies < MIN_COPIES || desiredTargetCopies > MAX_COPIES) return false;
    return true;
}

DPResult probCalculator(int desiredTargetCopies, int initialGuarantee, int initialPity) {
    DPResult result;
    result.maxPulls = 0;
    if (!isValidState(desiredTargetCopies, initialGuarantee, initialPity)) return result;

    // worst case: lose every 50/50 and hit hard pity every single time
    int pullMax = (desiredTargetCopies * 2 - initialGuarantee) * HARD_PITY - initialPity;
    result.maxPulls = pullMax;
    result.pmf.assign(pullMax + 1, 0.0); // pmf[0] = 0, you cannot win with 0 pulls

    // two rolling layers: "probs" = after this pull, "nextProbs" = after the next pull
    Matrix3D probs(desiredTargetCopies + 1, vector<vector<double> >(2, vector<double>(HARD_PITY + 1, 0.0)));
    Matrix3D nextProbs = probs;
    probs[0][initialGuarantee][initialPity] = 1.0; // i = targetCopies, j = guarantee, k = pity

    for (int pulls = 1; pulls <= pullMax; pulls++) {
        // clear the layer we are about to fill
        for (int c = 0; c <= desiredTargetCopies; c++)
            for (int g = 0; g <= 1; g++)
                for (int p = 0; p <= HARD_PITY; p++)
                    nextProbs[c][g][p] = 0.0;

        for (int pity = 0; pity < HARD_PITY; pity++) {
            double fiveStarRate5 = fiveStarRate(pity);

            for (int targetCopies = 0; targetCopies < desiredTargetCopies; targetCopies++) {
                for (int guaranteed = 0; guaranteed <= 1; guaranteed++) {
                    double currentProb = probs[targetCopies][guaranteed][pity];
                    if (currentProb == 0.0) continue;

                    // didn't pull a 5*
                    nextProbs[targetCopies][guaranteed][pity + 1] += currentProb * (1.0 - fiveStarRate5);

                    if (guaranteed == 0) {
                        // lost 50/50, pity resets to 0 and guarantee becomes 1
                        nextProbs[targetCopies][1][0] += currentProb * fiveStarRate5 * (1.0 - FEATURED_RATE);
                        // won 50/50, copies + 1, pity resets, guarantee stays 0
                        nextProbs[targetCopies + 1][0][0] += currentProb * fiveStarRate5 * FEATURED_RATE;
                    } else {
                        // guarantee already 1 -> featured 5* for sure
                        nextProbs[targetCopies + 1][0][0] += currentProb * fiveStarRate5;
                    }
                }
            }
        }

        probs.swap(nextProbs); // O(1) swap of the two layers
        // states with all copies collected are never moved forward, so this
        // cell holds exactly the chance of finishing ON this pull
        result.pmf[pulls] = probs[desiredTargetCopies][0][0];
    }

    // CDF = running sum of the PMF
    result.cdf.assign(pullMax + 1, 0.0);
    double running = 0.0;
    for (int n = 0; n <= pullMax; n++) {
        running += result.pmf[n];
        result.cdf[n] = running;
    }
    return result;
}

int pullsForConfidence(const vector<double>& cdf, double target) {
    int n = (int)cdf.size();
    if (n == 0) return -1;
    if (target <= 0.0) return 0;
    if (cdf[n - 1] + 1e-12 < target) return -1;

    int low = 0, high = n - 1, ans = -1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (cdf[mid] + 1e-12 >= target) { ans = mid; high = mid - 1; }
        else low = mid + 1;
    }
    return ans;
}
