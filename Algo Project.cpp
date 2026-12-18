#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <algorithm>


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
a 5*),soft pity is at 50 pulls (increases probability of getting any 5* if no 5* is gotten in the first 50 pulls),
and 50/50 guarantee ensures that after pulling a non-target/ standard 5* character,
the next 5* character you receive will 100% be the target character*/


const int hardPity = 90;
const int softPity = 50;
const double probability = 0.02;
const double subRate = 0.5;

void probCalculator (int desiredTargetCopies, int initialGuarantee, int initialPity)
{ if (initialPity < 0 || initialPity >= hardPity || (initialGuarantee != 0 && initialGuarantee != 1) || desiredTargetCopies <= 0) {
        cerr << "Invalid initial state.\n";
        return; }

  int pullMax = (desiredTargetCopies * 2 - initialGuarantee) * hardPity - initialPity;

  vector<double> pdist;
  pdist.reserve(pullMax);

  using Matrix3D = vector<vector<vector<double>>> ;
  Matrix3D probs(desiredTargetCopies+1, vector<vector<double>> (2,vector<double>(hardPity + 1,0.0)));
  probs[0][initialGuarantee][initialPity] = 1.0; //i= targetCopies, j= guarantee (0/1), k= pity


  for(int pulls = 0; pulls < pullMax ; pulls++)
  { Matrix3D nextProbs(desiredTargetCopies+1, vector<vector<double>> (2, vector<double>(hardPity + 1,0.0)));

  for(int pity = 0; pity < hardPity ; pity++)
  { double fiveStarRate = probability;
    if(pity >= softPity)
    fiveStarRate = min(1.0,probability * (pity - softPity + 2));

    if(pity == (hardPity -1))
    fiveStarRate = 1.0;

  for(int targetCopies = 0 ; targetCopies < desiredTargetCopies ; targetCopies++)
  {for(int guaranteed = 0 ; guaranteed <=1 ; guaranteed++)
   {double currentProb = probs[targetCopies][guaranteed][pity];
     if(currentProb == 0.0)
        {continue;}
    nextProbs[targetCopies][guaranteed][pity+1] += currentProb * (1.0-fiveStarRate) ; //didn't pull a 5*
    if(guaranteed == 0) //guarantee not equal to 1
    { nextProbs[targetCopies][1][0] += currentProb * fiveStarRate * (1.0-subRate) ; //lost 50/50, pity resets to 0 and guarantee becomes 1
      nextProbs[targetCopies+1][0][0] += currentProb * subRate * fiveStarRate ; // won 50/50, target targetCopies increase by 1,
                                                                                // pity resets to 0, and guarantee stays 0
    }
    else { //guarantee already equal to 1
    nextProbs[targetCopies+1][0][0] += currentProb * fiveStarRate; //pulled target 5*, same as case of winning 50/50
    }
  } } }

  swap(probs,nextProbs);
  pdist.push_back(probs[desiredTargetCopies][0][0]); //reaching the desired target copies always resets guarantee and pity to 0

}

}

