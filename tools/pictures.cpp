// What tools/pictures.py measures in a picture, pixel by pixel. It's read by the port's own
// reader (port/platform/png.cpp), so what can't be read here can't be read by the game either.
#include "../port/platform/png.h"
#include <algorithm>
#include <stdio.h>

namespace {

// How far an outline may be from the original's, in the original's pixels, and by how much of
// the whole opacity a pixel has to be off beyond that to count: half (art/README.md)
const int NEAR = 2, HALF = 128;
// How much darker or lighter than the picture beside it an edge's pixel is, before it's seen
const int SEEN = 24;

struct Pictured {               // tools/pictures.py has the same
    int32_t width, height;
    int32_t compared;           // whether it's a whole multiple of the original, and what's below was counted
    int32_t clear, opaque;      // so many of the original's pixels are clear in it that weren't, and the other way round
    int32_t clear_box[4], opaque_box[4];        // where in the original's image: left, top, right, bottom
    int32_t dark_edge, dark_mixed;      // pixels at its edge where black mixed in would be seen, and where it is
    int32_t light_edge, light_mixed;    // the same with white
};

struct Original {
    const uint8_t *pixels;      // red, green, blue, alpha
    int width, height, across, down;    // so many of it are in the picture

    // Its opacity; beside its edge it goes on where it's repeated
    int alpha(int x, int y) const
    {
        x = across > 1 ? (x + width) % width : std::clamp(x, 0, width - 1);
        y = down > 1 ? (y + height) % height : std::clamp(y, 0, height - 1);
        return pixels[(y * width + x) * 4 + 3];
    }
};

int alpha_of(uint32_t pixel) { return (int)(pixel >> 24); }

float light_of(uint32_t pixel)
{
    return 0.299f * (float)(pixel & 0xff) + 0.587f * (float)(pixel >> 8 & 0xff) + 0.114f * (float)(pixel >> 16 & 0xff);
}

void widen(int32_t *box, int x, int y)
{
    box[0] = std::min(box[0], x);
    box[1] = std::min(box[1], y);
    box[2] = std::max(box[2], x);
    box[3] = std::max(box[3], y);
}

// One of the original's pixels as the picture has it: as the port halves it (port/render/levels.cpp),
// a colour counts by how opaque it is
uint32_t mean_of(const platform::Pixels &picture, int left, int top, int scale)
{
    int64_t alpha = 0, sums[3] = {}, count = (int64_t)scale * scale;
    for (int y = top; y < top + scale; y++)
        for (int x = left; x < left + scale; x++) {
            uint32_t pixel = picture.pixels[(size_t)y * picture.width + x];
            alpha += alpha_of(pixel);
            for (int i = 0; i < 3; i++)
                sums[i] += (int64_t)(pixel >> i * 8 & 0xff) * alpha_of(pixel);
        }
    uint32_t mean = (uint32_t)((alpha + count / 2) / count) << 24;
    for (int i = 0; alpha && i < 3; i++)
        mean |= (uint32_t)((sums[i] + alpha / 2) / alpha) << i * 8;
    return mean;
}

void compare(const platform::Pixels &picture, const Original &original, uint32_t *means, Pictured *found)
{
    int wide = original.width * original.across, high = original.height * original.down;
    int scale = picture.width / wide;
    if (!scale || picture.width != wide * scale || picture.height != high * scale)
        return;
    found->compared = 1;
    // The least and the most opaque that the original is near each of its pixels
    std::vector<int> least((size_t)original.width * original.height), most(least.size());
    for (int y = 0; y < original.height; y++)
        for (int x = 0; x < original.width; x++) {
            int low = 255, high_one = 0;
            for (int down = -NEAR; down <= NEAR; down++)
                for (int right = -NEAR; right <= NEAR; right++) {
                    int alpha = original.alpha(x + right, y + down);
                    low = std::min(low, alpha);
                    high_one = std::max(high_one, alpha);
                }
            least[(size_t)y * original.width + x] = low;
            most[(size_t)y * original.width + x] = high_one;
        }
    for (int y = 0; y < high; y++)
        for (int x = 0; x < wide; x++) {
            uint32_t mean = mean_of(picture, x * scale, y * scale, scale);
            if (means)
                means[(size_t)y * wide + x] = mean;
            int at_x = x % original.width, at_y = y % original.height;
            size_t at = (size_t)at_y * original.width + at_x;
            if (least[at] - alpha_of(mean) >= HALF) {
                found->clear++;
                widen(found->clear_box, at_x, at_y);
            } else if (alpha_of(mean) - most[at] >= HALF) {
                found->opaque++;
                widen(found->opaque_box, at_x, at_y);
            }
        }
}

// Whether a pixel between the opaque and the clear is its opaque neighbours' colour mixed
// with another, black or white, by as much as it's clear. `apart`: how far those two are
void count_mixed(float light, float beside, float share, float other, int32_t *edge, int32_t *mixed)
{
    float apart = beside > other ? beside - other : other - beside;
    if (apart * (1 - share) <= SEEN)
        return;
    ++*edge;
    float off = light - (beside * share + other * (1 - share)), away = beside > other ? beside - light : light - beside;
    if (away > SEEN && (off < 0 ? -off : off) < apart * 0.12f + 4)
        ++*mixed;
}

// A smooth edge is one pixel wide, between a clear one and an opaque one. A shadow or a glow is wider
void look_at_edges(const platform::Pixels &picture, Pictured *found)
{
    int width = picture.width, height = picture.height;
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            uint32_t pixel = picture.pixels[(size_t)y * width + x];
            int alpha = alpha_of(pixel), opaque = 0;
            if (!alpha || alpha == 255)
                continue;
            bool clear = false;
            float beside = 0;
            for (int down = std::max(y - 1, 0); down <= std::min(y + 1, height - 1); down++)
                for (int right = std::max(x - 1, 0); right <= std::min(x + 1, width - 1); right++) {
                    uint32_t other = picture.pixels[(size_t)down * width + right];
                    clear = clear || !alpha_of(other);
                    if (alpha_of(other) == 255) {
                        beside += light_of(other);
                        opaque++;
                    }
                }
            if (!clear || !opaque)
                continue;
            float share = (float)alpha / 255;
            count_mixed(light_of(pixel), beside / (float)opaque, share, 0, &found->dark_edge, &found->dark_mixed);
            count_mixed(light_of(pixel), beside / (float)opaque, share, 255, &found->light_edge, &found->light_mixed);
        }
}

}

// 0: it can't be read, and `why`. `original` may be null, and `means`, which takes the picture
// in the original's size, if it's a whole multiple of that
extern "C" int look_at_picture(const uint8_t *data, size_t size, const uint8_t *original, int width, int height,
                               int across, int down, uint32_t *means, Pictured *found, char *why, size_t why_size)
{
    platform::Pixels picture;
    std::string reason;
    *found = {};
    if (!platform::read_png(data, size, &picture, &reason)) {
        snprintf(why, why_size, "%s", reason.c_str());
        return 0;
    }
    found->width = picture.width;
    found->height = picture.height;
    for (int32_t *box : {found->clear_box, found->opaque_box}) {
        box[0] = box[1] = platform::PNG_MOST;
        box[2] = box[3] = -1;
    }
    if (original)
        compare(picture, {original, width, height, across, down}, means, found);
    look_at_edges(picture, found);
    return 1;
}
