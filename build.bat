@echo off
REM Builds the C++ engine on Windows (MinGW g++, e.g. the one bundled with Code::Blocks)
where g++ >nul 2>nul
if errorlevel 1 (
    if exist "C:\Program Files\CodeBlocks\MinGW\bin\g++.exe" (
        set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"
    ) else (
        echo g++ not found. Install MinGW or Code::Blocks and add g++ to PATH.
        exit /b 1
    )
)
if not exist build mkdir build
g++ -std=c++11 -O2 -Wall -static -o build\gacha_engine.exe engine\gacha_engine.cpp engine\dp-code-algo.cpp engine\divide_conquer.cpp engine\Randomisation.cpp engine\knapsack.cpp
if errorlevel 1 exit /b 1
echo Build OK: build\gacha_engine.exe
