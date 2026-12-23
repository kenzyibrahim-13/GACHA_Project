#!/bin/sh
# Builds and runs the unified QA test suite (all modules)
mkdir -p build
g++ -std=c++11 -O2 -Wall -o build/test_all tests/test_all.cpp engine/dp-code-algo.cpp engine/divide_conquer.cpp engine/Randomisation.cpp engine/knapsack.cpp && ./build/test_all
