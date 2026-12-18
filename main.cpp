
#include <iostream>
#include <vector>
#include "knapsack.hpp"

using namespace std;

int main() {

    int n;
    int capacity;


    cout << "enter number of characters: ";

    if (!(cin >> n)) {
       cout << "error: please enter a valid integer\n";
        return 1;
}

   cout << "enter wish budget: ";

if (!(cin >> capacity)) {
    cout << "error: please enter a valid integer\n";
    return 1;
}

     // validate number of characters and wish budget
    if (!isValidInput(n, capacity)) {
        cout << "error: invalid number of characters or wish budget\n";
        return 1;
    }

    // create vector to store all characters
    vector<Character> characters(n);

    // info of each character
    for (int i = 0; i < n; i++) {

cout << "\nenter character name: ";

if (!(cin >> characters[i].name)) {
    cout << "error: invalid character name\n";
    return 1;
}


cout << "enter wish cost: ";

if (!(cin >> characters[i].weight)) {
    cout << "error: wish cost must be an integer\n";
    return 1;
}

cout << "enter character value: ";

if (!(cin >> characters[i].value)) {
    cout << "error: character value must be an integer\n";
    return 1;
}

// validate current character data
if (!isValidCharacter(characters[i])) {
    cout << "error: invalid character data\n";
    return 1;
}

        // validate current character data
        if (!isValidCharacter(characters[i])) {
            cout << "error: invalid character data\n";
            return 1;
        }

    }

    // solve knapsack problem
    KnapsackResult result = solveKnapsack2D(characters, capacity);

    // final solution
    cout << "\n knapsack solution \n";

    cout << "selected characters:\n";

    for (int index : result.selectedIndices) {
        cout << characters[index].name << endl;
    }

    cout << "total wishes used: "
         << result.totalWeight << endl;

    cout << "maximum total value: "
         << result.maxValue << endl;

    return 0;
}
