// The waves of the water (water.h), made of numbers as the first water is drawn: nothing of the game's.
#ifndef MOON_RENDER_WAVES_H
#define MOON_RENDER_WAVES_H

#include <stdint.h>
#include <vector>

namespace render {

// A texture that repeats: the waves' slope to x and to y in red and green, their height in blue,
// and what breaks the foam up in alpha; a half of each is none. All its levels, the largest first
struct Waves {
    int size, levels;
    std::vector<uint32_t> pixels;
};
Waves make_waves();

}

#endif
