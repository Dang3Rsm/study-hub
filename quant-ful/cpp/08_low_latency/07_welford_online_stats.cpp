// =====================================================================
// 07_welford_online_stats.cpp — LEVEL: Intermediate
// O(1)-per-update streaming statistics used inside strategies:
//  * Welford mean/variance (numerically stable)
//  * EWMA (exponentially weighted moving average) & EW variance
//  * Rolling window sum with a ring buffer
//  * Streaming median with two heaps (also a classic DSA interview question)
// =====================================================================
#include <cmath>
#include <cstdio>
#include <functional>
#include <queue>
#include <vector>

struct Welford {
    long n = 0; double mean = 0, m2 = 0;
    void add(double x) { ++n; double d = x - mean; mean += d / n; m2 += d * (x - mean); }
    double var() const { return n > 1 ? m2 / (n - 1) : 0; }   // sample variance
};

struct Ewma {
    double alpha, mean = 0, var = 0; bool init = false;
    explicit Ewma(double halflife) : alpha(1 - std::exp(std::log(0.5) / halflife)) {}
    void add(double x) {
        if (!init) { mean = x; init = true; return; }
        double d = x - mean; mean += alpha * d; var = (1 - alpha) * (var + alpha * d * d);
    }
};

template <int W> struct RollingSum {
    double buf[W] = {}; int i = 0, n = 0; double sum = 0;
    void add(double x) { sum += x - buf[i]; buf[i] = x; i = (i + 1) % W; if (n < W) ++n; }
    double mean() const { return sum / n; }   // NOTE: drift from FP error; recompute periodically
};

class StreamingMedian {
    std::priority_queue<double> lo;                                        // max-heap
    std::priority_queue<double, std::vector<double>, std::greater<>> hi;   // min-heap
public:
    void add(double x) {
        if (lo.empty() || x <= lo.top()) lo.push(x); else hi.push(x);
        if (lo.size() > hi.size() + 1) { hi.push(lo.top()); lo.pop(); }
        else if (hi.size() > lo.size()) { lo.push(hi.top()); hi.pop(); }
    }
    double median() const { return lo.size() > hi.size() ? lo.top() : (lo.top() + hi.top()) / 2; }
};

int main() {
    Welford w; Ewma e(10); RollingSum<5> r; StreamingMedian sm;
    for (double x : {5.0, 3.0, 8.0, 1.0, 9.0, 2.0, 7.0}) { w.add(x); e.add(x); r.add(x); sm.add(x); }
    std::printf("welford mean=%.3f var=%.3f | ewma mean=%.3f sd=%.3f | roll5 mean=%.3f | median=%.1f\n",
                w.mean, w.var(), e.mean, std::sqrt(e.var), r.mean(), sm.median());
}
