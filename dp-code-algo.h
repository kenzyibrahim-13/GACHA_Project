#ifndef DP-CODE-ALGO_H_INCLUDED
#define DP-CODE-ALGO_H_INCLUDED

#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <algorithm>



using namespace std;

struct dpResult
{ vector <double> pmf;
  vector <double> cdf;
  int maxPulls = 0;
};

bool validState (int desiredTargetCopies , int initialGuarantee, int initialPity);
double fiveStarRate(int pity);
dpResult probCalculator (int desiredTargetCopies, int initialGuarantee, int initialPity);
int pullsForConfidence (dpResult result, double confidence);


#endif // DP-CODE-ALGO_H_INCLUDED
