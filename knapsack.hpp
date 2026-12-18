#ifndef KNAPSACK_HPP_INCLUDED
#define KNAPSACK_HPP_INCLUDED

#include <vector>
#include <string>

using namespace std;

// store info of each character
struct Character {
    string name;
    int weight;
    int value;
};

// store result returned by knapsack algorithm
struct KnapsackResult {
    int maxValue;
    int totalWeight;
    vector<int> selectedIndices;
};

// solve 0/1 knapsack problem using 2d dynamic programming
KnapsackResult solveKnapsack2D(
    const vector<Character>& characters,
    int capacity
);




// check whether no of characters and capacity are valid
bool isValidInput(int n, int capacity);

// check whether character has valid weight & value
bool isValidCharacter(const Character& character);


#endif // KNAPSACK_HPP_INCLUDED
