// One rate of samples turned into another: what each new sample is made of.
#ifndef MOON_PLATFORM_RATES_H
#define MOON_PLATFORM_RATES_H

#include <vector>

namespace platform {

// A new sample lies between two of the old ones, at one of `up` places, and
// the next one is `down` of those places further on. It's the sum of `taps`
// old ones, each times its weight: a sinc under Kaiser's window. From 22050 to
// 48000 that keeps what's below 10 kHz as it is and what isn't in the sound
// (above 11.8 kHz) out, by 70 dB.
struct RateWeights {
    RateWeights(int from, int to);

    int up, down;                       // the rates without what they share: 1, 1 if they're the same
    int taps;                           // 1 then
    int before;                         // how many of them lie before the place, but for the one at it
    std::vector<float> weights;         // taps of them for each place

    const float *at(int place) const { return &weights[(size_t)place * (size_t)taps]; }
};

// Made once for each pair, and kept. Any thread
const RateWeights &rate_weights(int from, int to);

}

#endif
