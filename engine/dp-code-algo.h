#ifndef DP_CODE_ALGO_H_INCLUDED
#define DP_CODE_ALGO_H_INCLUDED

#include <vector>
#include "gacha_rules.hpp"

struct dpResult
{
  std::vector<double> pmf;
  std::vector<double> cdf;
  int maxPulls = 0;
};

bool validState(int desiredTargetCopies, int initialGuarantee, int initialPity, const BannerRules& rules = CHARACTER_BANNER);
dpResult probCalculator(int desiredTargetCopies, int initialGuarantee, int initialPity, const BannerRules& rules);
dpResult probCalculator(int desiredTargetCopies, int initialGuarantee, int initialPity);
int pullsForConfidence(const dpResult& result, double confidence);

#endif // DP_CODE_ALGO_H_INCLUDED
