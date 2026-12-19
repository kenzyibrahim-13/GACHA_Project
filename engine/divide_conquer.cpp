#include "divide_conquer.hpp"
#include <cmath>

namespace {
struct Complex { double r, i; };

// From-scratch iterative Cooley-Tukey Radix-2 FFT (no external libraries)
// Time: O(n log n) where n is a power of 2
void fft_inplace(Complex* a, int n, bool invert) {
    // bit-reversal permutation
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { Complex tmp = a[i]; a[i] = a[j]; a[j] = tmp; }
    }
    const double PI = 3.14159265358979323846;
    for (int len = 2; len <= n; len <<= 1) {
        double ang = 2.0 * PI / len * (invert ? -1.0 : 1.0);
        double wr_step = std::cos(ang), wi_step = std::sin(ang);
        for (int i = 0; i < n; i += len) {
            double wr = 1.0, wi = 0.0;
            int half = len >> 1;
            for (int j = 0; j < half; ++j) {
                Complex u = a[i + j];
                Complex v = a[i + j + half];
                double vr = v.r * wr - v.i * wi;
                double vi = v.r * wi + v.i * wr;
                a[i + j]        = { u.r + vr, u.i + vi };
                a[i + j + half] = { u.r - vr, u.i - vi };
                double nwr = wr * wr_step - wi * wi_step;
                wi = wr * wi_step + wi * wr_step;
                wr = nwr;
            }
        }
    }
    if (invert) {
        for (int i = 0; i < n; ++i) { a[i].r /= n; a[i].i /= n; }
    }
}
} // namespace

double* convolve_two_naive(const double* pmf_a, int len_a, const double* pmf_b, int len_b, int max_pulls, int& out_len){
    if (pmf_a == nullptr || pmf_b == nullptr || len_a <= 0 || len_b <= 0 || len_a > 100000000 || len_b > 100000000) {
        out_len = 0;   // invalid input: not a distribution
        return nullptr;
    }
    int full_len= len_a+len_b-1; //length of both
    if(max_pulls >= 0 && full_len>max_pulls + 1){ //budget set so we dont waste time calculating pulls the player cant afford
        out_len=max_pulls+1;
    } 
    else{
        out_len=full_len;
    }

    double* result=new double[out_len];
    for(int t=0; t<out_len; ++t){
        result[t]=0.0;
    }

    // 1d discrete convolution
    for(int i=0; i<len_a; ++i){ //i is pulls spent on banner a
        if(pmf_a[i]==0.0) //if theres 0 chance of finishing banner a on pull i then we skip the inner loop
            continue; // skip zero-probability states
        for(int j=0; j<len_b; ++j){ //j is pulls spent on banner b
            if(i + j>=out_len) //stops early once total pulls exceed the budget
                break;
            result[i + j]+=pmf_a[i]*pmf_b[j];
        }
    }
    return result;
}

double* convolve_two(const double* pmf_a, int len_a, const double* pmf_b, int len_b, int max_pulls, int& out_len){
    // Input validation: an empty / null / negative-length array is not a distribution.
    // (Before this guard: len 0 gave a bogus array, a negative length crashed with bad_array_new_length.)
    if (pmf_a == nullptr || pmf_b == nullptr || len_a <= 0 || len_b <= 0 || len_a > 100000000 || len_b > 100000000) {
        out_len = 0;
        return nullptr;
    }
    int full_len = len_a + len_b - 1;
    out_len = (max_pulls >= 0 && full_len > max_pulls + 1) ? (max_pulls + 1) : full_len;

    // For small arrays, direct O(n^2) convolution is faster than FFT setup
    if (len_a < 64 || len_b < 64 || out_len < 64) {
        return convolve_two_naive(pmf_a, len_a, pmf_b, len_b, max_pulls, out_len);
    }

    // Only indices < out_len can contribute to the output
    int use_a = (len_a < out_len) ? len_a : out_len;
    int use_b = (len_b < out_len) ? len_b : out_len;
    int need = use_a + use_b - 1;
    int n = 1;
    while (n < need) n <<= 1;

    Complex* fa = new Complex[n];
    Complex* fb = new Complex[n];
    for (int i = 0; i < n; ++i) {
        fa[i] = { (i < use_a) ? pmf_a[i] : 0.0, 0.0 };
        fb[i] = { (i < use_b) ? pmf_b[i] : 0.0, 0.0 };
    }

    fft_inplace(fa, n, false);
    fft_inplace(fb, n, false);
    for (int i = 0; i < n; ++i) {
        double r = fa[i].r * fb[i].r - fa[i].i * fb[i].i;
        double im = fa[i].r * fb[i].i + fa[i].i * fb[i].r;
        fa[i] = { r, im };
    }
    fft_inplace(fa, n, true);

    // The exact support of a convolution is [first_a + first_b, last_a + last_b], where first/last are
    // the first/last non-zero entries of the inputs. FFT rounding leaves ~1e-17 noise outside it,
    // so we clear it: the result then has exact zeros before the earliest possible finish (e.g. cdf[0] == 0).
    int first_a = 0, last_a = use_a - 1, first_b = 0, last_b = use_b - 1;
    while (first_a < use_a && pmf_a[first_a] == 0.0) ++first_a;
    while (first_b < use_b && pmf_b[first_b] == 0.0) ++first_b;
    while (last_a >= 0 && pmf_a[last_a] == 0.0) --last_a;
    while (last_b >= 0 && pmf_b[last_b] == 0.0) --last_b;
    int lo = first_a + first_b, hi = last_a + last_b;

    double* result = new double[out_len];
    for (int i = 0; i < out_len; ++i) {
        bool inside = (i >= lo && i <= hi);
        result[i] = (inside && fa[i].r > 0.0) ? fa[i].r : 0.0; // also clamps tiny negative dust
    }
    delete[] fa;
    delete[] fb;
    return result;
}

//our recursive function that splits k banners in half until we reach single banners then merges them back together
double* combine_banners_dc(double** banner_pmfs, const int* lengths, int left, int right, int max_pulls, int& out_len){
    //base case (single banner)
    //allocating a fresh copy of its array (trimmed to max_pulls if needed) and return it
    //is copied bc the parent recursive calls will delete the arrays returned to them
    //if we returned the original pointer directly, delete[] would destroy member 1's original data
    if(left == right){
        int src_len=lengths[left];
        if(banner_pmfs[left] == nullptr || src_len <= 0){ out_len = 0; return nullptr; } // invalid banner

        out_len=(max_pulls>=0 && src_len>max_pulls + 1)?(max_pulls+1):src_len;
        double* copy=new double[out_len];
        for(int i=0; i<out_len; ++i){
            copy[i]=banner_pmfs[left][i];
        }
        return copy;
    }

    //divide
    int mid = left+(right-left)/2;
    int left_len = 0;
    int right_len = 0;

    //conquer
    double* left_pmf =combine_banners_dc(banner_pmfs, lengths, left, mid, max_pulls, left_len);
    double* right_pmf =combine_banners_dc(banner_pmfs, lengths, mid + 1, right, max_pulls, right_len);

    //combine
    //calls convolve_two to merge left_pmf and right_pmf into merged
    //then delete[] on left_pmf and right_pmf to avoid memory leak
    double* merged = nullptr;
    if (left_pmf != nullptr && right_pmf != nullptr)
        merged = convolve_two(left_pmf, left_len, right_pmf, right_len, max_pulls, out_len);
    else
        out_len = 0;
    delete[] left_pmf;
    delete[] right_pmf;
    return merged;
}

CombinedDistribution solve_multi_banner(double** banner_pmfs, const int* lengths, int k, int max_pulls){
    CombinedDistribution dist;
    dist.pmf = nullptr;
    dist.cdf = nullptr;
    dist.length = 0;

    if(k <= 0 || banner_pmfs == nullptr || lengths == nullptr){ //safety check
        return dist;
    }

    for(int i = 0; i < k; ++i){ // every banner must be a real, non-empty distribution
        if(banner_pmfs[i] == nullptr || lengths[i] <= 0) return dist;
    }

    int out_len = 0;
    dist.pmf = combine_banners_dc(banner_pmfs, lengths, 0, k - 1, max_pulls, out_len);
    if(dist.pmf == nullptr || out_len <= 0){ dist.pmf = nullptr; dist.length = 0; return dist; }
    dist.length = out_len;

    //build cumulative distribution function (cdf)
    //loops through dist.pmf once to keep a running_sum so dist.cdf[i] holds the total 
    //probability of succeeding in <= i pulls (gets plotted on the UI curve)
    dist.cdf = new double[out_len];
    double running_sum = 0.0;
    for(int i = 0; i < out_len; ++i){
        running_sum += dist.pmf[i];
        dist.cdf[i] = running_sum;
    }
    return dist;
}

int get_pulls_for_confidence(const CombinedDistribution& dist, double target_prob){

    //returms -1 if the array is empty or if target_prob is impossible to reach within the budget (like asking for 99% confidence when your max pulls only give 40%)
    //then returns 0 if target_prob <= 0.0 (0% confidence requires 0 pulls obv)
    if(dist.cdf == nullptr || dist.length<=0)
        return -1;
    if(target_prob<=0.0)
        return 0;
    if(target_prob>dist.cdf[dist.length - 1]+1e-12) 
        return -1;

    int low=0;
    int high=dist.length-1;
    int ans=-1;

    //check mid if dist.cdf[mid] + 1e-12 >= target_prob then mid pulls is enough to hit the target confidence
    //we save ans = mid as our best answer so far then move high = mid - 1 to check if an even smaller pull count on the left can work
    //else if mid pulls isntt enough then we discard the left half and search higher pull counts
    while(low<=high){ //binary search loop
        int mid = low+(high-low)/2;
        if(dist.cdf[mid] + 1e-12>=target_prob){
            ans = mid;       //mid satisfies the target so search left for an even smaller pull count
            high = mid-1;
        } 
        else{
            low = mid+1;
        }
    }
    return ans;
}

//solve_multi_banner allocates pmf and cdf with new[]
//whoever calls it must call free_distribution to release RAM back to the system
void free_distribution(CombinedDistribution& dist){
    delete[] dist.pmf;
    delete[] dist.cdf;
    dist.pmf = nullptr;
    dist.cdf = nullptr;
    dist.length = 0;
}