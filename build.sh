#!/bin/sh
# Builds the C++ engine on macOS / Linux
mkdir -p build
g++ -std=c++11 -O2 -Wall -o build/gacha_engine engine/gacha_engine.cpp engine/dp-code-algo.cpp engine/divide_conquer.cpp engine/Randomisation.cpp engine/knapsack.cpp && echo "Build OK: build/gacha_engine"
