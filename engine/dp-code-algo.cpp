#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <algorithm>

#include "dp-code-algo.h"
#include "gacha_rules.hpp"
using namespace std;

/* Dynamic Programming is used to calculate the exact probability of success (getting a target 5*)in video game gacha
systems, given the value of current pity counter, 50/50 guarantee state (0/1), and the number of targetCopies/ constellations desired.

To achieve this, we need a cumulative distribution function (gives probability that variable Y takes on value less than or equal y)
and to keep track of pity, targetCopies, and guarantee with every pull inside a dp table/memo.

Concepts to understand:
1) Target vs Standard characters:
On any banner, there are target characters (limited or special 5* characters) and standard characters (5* characters that
aren't limited or unique to the banner itself)

2)Pity reset:
After receiving the target 5* character, the pity counter resets (no matter what its count was)
so that you are starting from pity counter of 0 all over again (this matters for getting targetCopies/constellations of the target
character)

3)Sub rate:
Sub rates are concerned with how much the probability increases after soft pity,
supposing we are pulling on an event banner, our sub rate will be 50%

The mechanism is that hard pity is at 90 pulls (if no 5* received in any pull before pull 90, then on pull 90 you MUST receive
a 5*), soft pity is at 74 pulls (increases probability of getting any 5* if no 5* is gotten in the first 73 pulls),
and 50/50 guarantee ensures that after pulling a non-target/ standard 5* character,
the next 5* character you receive will 100% be the target character*/


bool validState(int copies, int guarantee, int pity, const BannerRules& rules)
{ return copies >= MIN_COPIES && copies <= MAX_COPIES && (guarantee == 0 || guarantee == 1) && pity >= 0 && pity < rules.hardPity;
}


dpResult probCalculator (int desiredTargetCopies, int initialGuarantee, int initialPity, const BannerRules& rules)
{ dpResult result;

  if(!validState(desiredTargetCopies,initialGuarantee,initialPity,rules))
  { cerr << "Invalid initial state.\n";
        return result;
  }


  int pullMax = (desiredTargetCopies * 2 - initialGuarantee) * rules.hardPity - initialPity;

  using Matrix3D = vector<vector<vector<double>>> ;
  Matrix3D probs(desiredTargetCopies+1, vector<vector<double>> (2,vector<double>(rules.hardPity + 1,0.0)));
  Matrix3D nextProbs(desiredTargetCopies+1, vector<vector<double>> (2, vector<double>(rules.hardPity + 1,0.0)));
  probs[0][initialGuarantee][initialPity] = 1.0; //i= targetCopies, j= guarantee (0/1), k= pity

  result.maxPulls = pullMax;
  result.pmf.assign(pullMax + 1, 0.0);  // pmf[0] = 0.0
  result.cdf.assign(pullMax + 1, 0.0);


  for(int pulls = 1; pulls <= pullMax ; pulls++)
  { for (auto& copies : nextProbs)
    for (auto& guarantees : copies)
    fill(guarantees.begin(), guarantees.end(), 0.0);

  for(int pity = 0; pity < rules.hardPity ; pity++)
  { double rate = fiveStarRate(pity, rules);

  for(int targetCopies = 0 ; targetCopies < desiredTargetCopies ; targetCopies++)
  {for(int guaranteed = 0 ; guaranteed <=1 ; guaranteed++)
   {double currentProb = probs[targetCopies][guaranteed][pity];
     if(currentProb == 0.0)
        {continue;}
    nextProbs[targetCopies][guaranteed][pity+1] += currentProb * (1.0-rate) ; //didn't pull a 5*
    if(guaranteed == 0) //guarantee not equal to 1
    { nextProbs[targetCopies][1][0] += currentProb * rate * (1.0-rules.featuredRate) ; //lost 50/50, pity resets to 0 and guarantee becomes 1
      nextProbs[targetCopies+1][0][0] += currentProb * rules.featuredRate * rate ; // won 50/50, target targetCopies increase by 1,
                                                                                // pity resets to 0, and guarantee stays 0
    }
    else { //guarantee already equal to 1
    nextProbs[targetCopies+1][0][0] += currentProb * rate; //pulled target 5*, same as case of winning 50/50
    }
  } } }

  swap(probs,nextProbs);
  result.pmf[pulls] = probs[desiredTargetCopies][0][0];
  result.cdf[pulls] = result.cdf[pulls - 1] + result.pmf[pulls];
    }
    return result;
}

dpResult probCalculator (int desiredTargetCopies, int initialGuarantee, int initialPity)
{ return probCalculator(desiredTargetCopies, initialGuarantee, initialPity, CHARACTER_BANNER);
}


int pullsForConfidence(const dpResult& result, double confidence)
  { if(result.cdf.empty())
    return -1;
    if(confidence <= 0.0)
    return 0;

    double target = confidence - 1e-12;  // tolerance for floating-point error
    int low = 0;
    int high = static_cast<int> (result.cdf.size()) - 1;
    int answer = -1; // -1 = not found yet

    while (low <= high)
    { int mid = low + (high - low) / 2; // avoids overflow of (low + high)
      if (result.cdf[mid] >= target)
        { answer = mid; // mid works, but an earlier pull might too
          high = mid - 1; // keep searching the left half
        }
        else
        { low = mid + 1; // too low, search the right half
        }
    }
    return answer;
}







