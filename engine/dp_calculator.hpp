#ifndef DP_CALCULATOR_HPP
#define DP_CALCULATOR_HPP

#include <vector>

// Module 1 - Exact Probability Calculator (Dynamic Programming)
// Based on Member 1's "Algo Project.cpp" (dp-probability-calculator branch).

struct DPResult {
    std::vector<double> pmf; // pmf[n] = exact chance of finishing ON pull n
    std::vector<double> cdf; // cdf[n] = chance of finishing WITHIN n pulls
    int maxPulls;            // worst case number of pulls (cdf[maxPulls] = 1)
};

bool isValidState(int desiredTargetCopies, int initialGuarantee, int initialPity);

// builds the (copies, guarantee, pity) state table pull by pull
// using two rolling layers -> memory O(C * Pmax), time O(N * C * Pmax)
DPResult probCalculator(int desiredTargetCopies, int initialGuarantee, int initialPity);

// smallest n with cdf[n] >= target (binary search, cdf is non-decreasing)
// returns -1 if the target can never be reached
int pullsForConfidence(const std::vector<double>& cdf, double target);

#endif
