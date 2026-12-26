// A picture's smaller levels, and what's in its transparent pixels.
#include "larger.h"
#include <math.h>
#include <stddef.h>

namespace render {

static int part(uint32_t pixel, int which) { return (int)(pixel >> which * 8 & 0xff); }

// Four pixels made one. A colour counts by how opaque it is: what's behind a
// transparent pixel doesn't come out at an edge
static uint32_t between(const uint32_t *four)
{
    int alpha = 0;
    for (int i = 0; i < 4; i++)
        alpha += part(four[i], 3);
    uint32_t made = (uint32_t)((alpha + 2) / 4) << 24;
    for (int which = 0; which < 3; which++) {
        int sum = 0;
        for (int i = 0; i < 4; i++)
            sum += part(four[i], which) * (alpha ? part(four[i], 3) : 1);
        int count = alpha ? alpha : 4;
        made |= (uint32_t)((sum + count / 2) / count) << which * 8;
    }
    return made;
}

// Pixels with nothing in them take the colour of the level above, which has
// their neighbours': the card blends colours whether they're seen or not
static void fill_clear(uint32_t *level, int width, int height, const uint32_t *smaller)
{
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
            if (!(level[y * width + x] >> 24))
                level[y * width + x] = smaller[y / 2 * (width / 2) + x / 2] & 0xffffff;
}

void make_levels(Larger *larger, int original_width, int original_levels)
{
    int width = larger->width, height = larger->height, own = 0;
    size_t from = 0;
    larger->levels = 1;
    std::vector<size_t> starts = {0};
    while (width % 2 == 0 && height % 2 == 0 && (width > original_width || ++own < original_levels)) {
        size_t next = from + (size_t)width * height;
        larger->pixels.resize(next + (size_t)(width / 2) * (height / 2));
        const uint32_t *above = &larger->pixels[from];
        uint32_t *to = &larger->pixels[next];
        for (int y = 0; y < height / 2; y++)
            for (int x = 0; x < width / 2; x++) {
                const uint32_t *at = above + (size_t)y * 2 * width + (size_t)x * 2;
                uint32_t four[4] = {at[0], at[1], at[width], at[width + 1]};
                *to++ = between(four);
            }
        width /= 2;
        height /= 2;
        from = next;
        starts.push_back(from);
        larger->levels++;
    }
    for (int i = larger->levels - 2; i >= 0; i--)
        fill_clear(&larger->pixels[starts[i]], larger->width >> i, larger->height >> i, &larger->pixels[starts[i + 1]]);
}

void mean_part(unsigned size, float from, float to, float *in_texture_from, float *in_texture_to)
{
    float step = (*in_texture_to - *in_texture_from) / (to - from), at = *in_texture_from * (float)size;
    float middle = at - floorf(at) - 0.5f;          // 0: in the middle of a pixel
    if (!size || !(to > from) || !(step > 0) || middle > 0.01f || middle < -0.01f)
        return;
    float back = 0.5f / (float)size - step / 2;
    *in_texture_from -= back;
    *in_texture_to -= back;
}

}
