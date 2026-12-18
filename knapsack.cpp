
#include "knapsack.hpp"
#include <algorithm>

// check whether main input values are valid
bool isValidInput(int n, int capacity) {

    // number of characters cannot be negative
    if (n < 0) {
        return false;
    }

    // wish budget cannot be negative
    if (capacity < 0) {
        return false;
    }

    return true;
}

// check whether character has valid data
bool isValidCharacter(const Character& character) {

    // each character must have positive wish cost
    if (character.weight <= 0) {
        return false;
    }

    // character value cannot be negative
    if (character.value < 0) {
        return false;
    }

    return true;
}



// solve 0/1 knapsack problem using bottom up
KnapsackResult solveKnapsack2D(
    const vector<Character>& characters,
    int capacity
) {
    int n = characters.size();

    // create dp table and initialize all states with zero
    vector<vector<int>> dp(
        n + 1,
        vector<int>(capacity + 1, 0)
    );

    // fill dp table using knapsack recurrence
    for (int i = 1; i <= n; i++) {

        for (int w = 0; w <= capacity; w++) {

            // skip current character if its weight exceeds capacity
            if (characters[i - 1].weight > w) {

                dp[i][w] = dp[i - 1][w];

            }
            else {

                // calculate value of skipping current character
                int skip = dp[i - 1][w];

                // calculate value of selecting current character
                int take = characters[i - 1].value
                         + dp[i - 1][w - characters[i - 1].weight];

                // store maximum value between taking and skipping
                dp[i][w] = max(skip, take);
            }
        }
    }

    // prepare result structure
    KnapsackResult result;
    result.maxValue = dp[n][capacity];
    result.totalWeight = 0;

    // reconstruct selected characters from dp table
    int remainingCapacity = capacity;

    for (int i = n; i > 0; i--) {

        // check whether current character was selected
        if (dp[i][remainingCapacity] != dp[i - 1][remainingCapacity]) {

            // store selected character index
            result.selectedIndices.push_back(i - 1);

            // update remaining capacity
            remainingCapacity -= characters[i - 1].weight;

            // calculate total weight of selected characters
            result.totalWeight += characters[i - 1].weight;
        }
    }

    // restore original input order
    reverse(
        result.selectedIndices.begin(),
        result.selectedIndices.end()
    );

    return result;
}
