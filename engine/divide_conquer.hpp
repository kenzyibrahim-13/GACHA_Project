#ifndef DIVIDE_CONQUER_HPP
#define DIVIDE_CONQUER_HPP

//this is to hold the probability distributions across k banners
struct CombinedDistribution {
    double* pmf;   //pointer array, pmf[i] = exact probability of winning on pull i
    double* cdf;   //pointer array, cdf[i] = cumulative probability of winning within i pulls
    int length;    //array size (max_pulls + 1)
};

//to merge two independent banner pmf arrays via 1d discrete convolution (uses from-scratch FFT for large arrays)
double* convolve_two(const double* pmf_a, int len_a, const double* pmf_b, int len_b, int max_pulls, int& out_len);

//naive O(len_a * len_b) convolution (kept for small arrays and benchmark comparison)
double* convolve_two_naive(const double* pmf_a, int len_a, const double* pmf_b, int len_b, int max_pulls, int& out_len);

//for recursive divide & conquer tree to combine k banners
double* combine_banners_dc(double** banner_pmfs, const int* lengths, int left, int right, int max_pulls, int& out_len);

//created for member 4 integration layer
CombinedDistribution solve_multi_banner(double** banner_pmfs, const int* lengths, int k, int max_pulls);

//finds minimum pulls needed to reach target_prob (0.90) in O(log N) via binary search
//returns -1 if target_prob cannot be reached within dist.length-1 pulls
int get_pulls_for_confidence(const CombinedDistribution& dist, double target_prob);

//helper fn to free dynamically allocated memory in CombinedDistribution
void free_distribution(CombinedDistribution& dist);

#endif