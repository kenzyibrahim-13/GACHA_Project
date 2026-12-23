@echo off
REM Builds and runs the unified QA test suite (all modules)
where g++ >nul 2>nul
if errorlevel 1 set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"
if not exist build mkdir build
g++ -std=c++11 -O2 -Wall -static -o build\test_all.exe tests\test_all.cpp engine\dp-code-algo.cpp engine\divide_conquer.cpp engine\Randomisation.cpp engine\knapsack.cpp
if errorlevel 1 exit /b 1
build\test_all.exe
