#include "rates.h"
#include <map>
#include <math.h>
#include <mutex>
#include <numeric>
#include <utility>

namespace platform {

static const double PI = 3.14159265358979323846;
static const double KAISER = 7;         // how steep against how clean: some 70 dB
static const int HALF = 32;             // old samples on either side, more if the new rate is lower

// The modified Bessel function of order 0, which Kaiser's window is made of
static double bessel(double x)
{
    double sum = 1, term = 1;
    for (int i = 1; term > sum * 1e-12; i++) {
        term *= x / (2 * i) * (x / (2 * i));
        sum += term;
    }
    return sum;
}

RateWeights::RateWeights(int from, int to)
{
    int common = std::gcd(from, to);
    up = to / common;
    down = from / common;
    if (up == down) {
        taps = 1;
        before = 0;
        weights = {1};
        return;
    }
    // Cut off a little below half of the new rate, if that's the lower one
    double cut = up < down ? 0.95 * up / down : 1;
    int half = (int)ceil(HALF / cut);
    taps = 2 * half;
    before = half - 1;
    weights.resize((size_t)up * (size_t)taps);
    for (int place = 0; place < up; place++) {
        float *row = &weights[(size_t)place * (size_t)taps];
        std::vector<double> exact((size_t)taps);
        double sum = 0;
        for (int i = 0; i < taps; i++) {
            double x = i - before - (double)place / up;
            double side = x / half;
            double window = fabs(side) < 1 ? bessel(KAISER * sqrt(1 - side * side)) : 0;
            exact[(size_t)i] = (x == 0 ? 1 : sin(PI * x * cut) / (PI * x * cut)) * window;
            sum += exact[(size_t)i];
        }
        for (int i = 0; i < taps; i++)
            row[i] = (float)(exact[(size_t)i] / sum);
    }
}

const RateWeights &rate_weights(int from, int to)
{
    static std::mutex lock;
    static std::map<std::pair<int, int>, RateWeights> made;
    std::lock_guard<std::mutex> held(lock);
    return made.try_emplace({from, to}, from, to).first->second;
}

}
