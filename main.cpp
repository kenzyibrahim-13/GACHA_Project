#include <iostream>
#include <iomanip>
#include <cmath>
#include <chrono>
#include <vector>
#include "divide_conquer.hpp"
#include "dp-code-algo.h"

//mock banner pmf (hard pity at 90 pulls & soft pity at 74)
double* create_mock_banner(int& len){
    len = 91; //indices 0 to 90
    double* pmf = new double[len];
    pmf[0] = 0.0;

    double survival = 1.0; //probability of not hitting the 5 star yet
    for(int pull = 1; pull <= 90; ++pull){
        double rate = 0.006; //base rate 0.6%
        if(pull>=74 && pull<90){
            rate += 0.06*(pull-73); //soft pity ramp up
        } 
        else if(pull==90){
            rate= 1.0; //hard pity guarantee
        }
        if(rate>1.0) 
            rate=1.0;

        pmf[pull]=survival*rate;
        survival*=(1.0-rate);
    }
    return pmf;
}

int main(){
    std::cout<<std::fixed<<std::setprecision(6);

    //test 1- mini exact sanity check (2 banners, 50% at 1 pull, 50% at 2 pulls)
    double b1[3] ={0.0, 0.5, 0.5};
    double b2[3] ={0.0, 0.5, 0.5};
    double* mini_banners[2] ={b1, b2};
    int mini_lengths[2] = {3, 3};

    CombinedDistribution mini_res = solve_multi_banner(mini_banners, mini_lengths, 2, -1);
    std::cout << "=== Test 1: Mini Sanity Check ===\n";
    for(int i = 0; i<mini_res.length; ++i){
        std::cout << "Pulls: " << i << " | PMF: " << mini_res.pmf[i] << " | CDF: " << mini_res.cdf[i] << "\n";
    }
    free_distribution(mini_res);

    //test 2: 3 realistic gacha banners (up to 270 pulls max) + percentile queries
    const int K = 3;
    double* banners[K];
    int lengths[K];
    for(int i = 0; i < K; ++i){
        banners[i] = create_mock_banner(lengths[i]);
    }

    auto start = std::chrono::high_resolution_clock::now();
    CombinedDistribution gacha_res = solve_multi_banner(banners, lengths, K, -1);
    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();

    std::cout << "\n=== Test 2: 3 Gacha Banners (Max 270 Pulls) ===\n";
    std::cout << "Total Probability Sum (CDF[270]): " << gacha_res.cdf[gacha_res.length - 1] << "\n";
    std::cout << "Chance within 150 pulls: " << gacha_res.cdf[150] * 100.0 << "%\n";
    std::cout << "Chance within 200 pulls: " << gacha_res.cdf[200] * 100.0 << "%\n";
    std::cout << "50% Confidence Pulls: " << get_pulls_for_confidence(gacha_res, 0.50) << "\n";
    std::cout << "90% Confidence Pulls: " << get_pulls_for_confidence(gacha_res, 0.90) << "\n";
    std::cout << "99% Confidence Pulls: " << get_pulls_for_confidence(gacha_res, 0.99) << "\n";
    std::cout << "Execution Time: " << ms << " ms\n";

    free_distribution(gacha_res);
    for(int i = 0; i < K; ++i){
        delete[] banners[i];
    }

    //test 3: edge cases (k=0, k=1, budget=0)
    std::cout << "\n=== Test 3: Edge Cases ===\n";
    CombinedDistribution empty_res = solve_multi_banner(nullptr, nullptr, 0, -1);
    std::cout << "K=0 length: " << empty_res.length << "\n";

    int single_len = 0;
    double* single_banner = create_mock_banner(single_len);
    CombinedDistribution single_res = solve_multi_banner(&single_banner, &single_len, 1, 0);
    std::cout << "K=1, max_pulls=0 -> length: " << single_res.length
              << ", CDF[0]: " << single_res.cdf[0] << "\n";
    free_distribution(single_res);
    delete[] single_banner;

    //test 4: big-o scaling benchmark across K = 1, 2, 4, 8, 16 banners
    std::cout << "\n=== Test 4: Runtime Scaling Benchmark (N=90 per banner) ===\n";
    int k_values[5] = {1, 2, 4, 8, 16};
    for(int idx = 0; idx < 5; ++idx){
        int curr_k = k_values[idx];
        double** bench_banners = new double*[curr_k];
        int* bench_lengths = new int[curr_k];
        for(int i = 0; i < curr_k; ++i){
            bench_banners[i] = create_mock_banner(bench_lengths[i]);
        }

        auto b_start = std::chrono::high_resolution_clock::now();
        CombinedDistribution bench_res = solve_multi_banner(bench_banners, bench_lengths, curr_k, -1);
        auto b_end = std::chrono::high_resolution_clock::now();
        double b_ms = std::chrono::duration<double, std::milli>(b_end - b_start).count();

        std::cout << "K = " << std::setw(2) << curr_k
                  << " | Max Pulls = " << std::setw(4) << (bench_res.length - 1)
                  << " | CDF Sum = " << bench_res.cdf[bench_res.length - 1]
                  << " | Time = " << b_ms << " ms\n";

        free_distribution(bench_res);
        for(int i = 0; i < curr_k; ++i){
            delete[] bench_banners[i];
        }
        delete[] bench_banners;
        delete[] bench_lengths;
    }

    //test 5: integration with m1's code (dp)
    dpResult dp_b1 = probCalculator(1, 0, 0);
    dpResult dp_b2 = probCalculator(1, 0, 0);
    double* dp_banners[2] = { dp_b1.pmf.data(), dp_b2.pmf.data() };
    int dp_lengths[2] = { static_cast<int>(dp_b1.pmf.size()), static_cast<int>(dp_b2.pmf.size()) };
    CombinedDistribution dp_res = solve_multi_banner(dp_banners, dp_lengths, 2, -1);
    std::cout << "\n=== Test 5: DP + Divide & Conquer Integration ===\n";
    std::cout << "Total Probability Sum: " << dp_res.cdf[dp_res.length - 1] << "\n";
    std::cout << "50% Confidence Pulls: " << get_pulls_for_confidence(dp_res, 0.50) << "\n";
    std::cout << "90% Confidence Pulls: " << get_pulls_for_confidence(dp_res, 0.90) << "\n";
    free_distribution(dp_res);
    
    return 0;
}
