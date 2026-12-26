// PNG files read, for the pictures a player puts in place of the game's
// (port/render/larger.h). Every kind of the format but the interlaced ones.
#ifndef MOON_PLATFORM_PNG_H
#define MOON_PLATFORM_PNG_H

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace platform {

// A picture as the renderers take textures: red in the low byte, alpha in the high
struct Pixels {
    int width, height;
    std::vector<uint32_t> pixels;
};

constexpr int PNG_MOST = 8192;          // the longest side that's read

// Any bytes may be given. False: it's no such file, or a broken one, and why
bool read_png(const uint8_t *data, size_t size, Pixels *picture, std::string *why);

}

#endif
