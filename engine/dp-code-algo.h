#ifndef DP_CODE_ALGO_H_INCLUDED
#define DP_CODE_ALGO_H_INCLUDED

#include <vector>

struct dpResult
{
  std::vector<double> pmf;
  std::vector<double> cdf;
  int maxPulls = 0;
};

bool validState(int desiredTargetCopies, int initialGuarantee, int initialPity);
dpResult probCalculator(int desiredTargetCopies, int initialGuarantee, int initialPity);
int pullsForConfidence(const dpResult& result, double confidence);

#endif // DP_CODE_ALGO_H_INCLUDED
