// The picture of the water's waves (waves.h): waves of many lengths added up, each of which
// runs across it a whole number of times.
#include "waves.h"
#include <algorithm>
#include <math.h>
#include <stddef.h>

namespace render {
namespace {

const int SIZE = 256;                   // of their picture

// Numbers of its own, the same each time
class Numbers {
public:
    float next()                        // 0 to 1
    {
        state = state * 1664525 + 1013904223;
        return (float)(state >> 8) / (float)(1 << 24);
    }

private:
    uint32_t state = 2150;
};

// Waves that run whole numbers of times across the picture and down it, so that it repeats. Added up
void add_waves(std::vector<float> &to, Numbers &numbers, int count, float shortest, float longest, float spread)
{
    float wave[SIZE];
    for (int i = 0; i < SIZE; i++)
        wave[i] = sinf((float)i * (float)(2 * M_PI) / SIZE);
    for (int i = 0; i < count; i++) {
        const float often = SIZE / (longest * powf(shortest / longest, ((float)i + numbers.next()) / (float)count));
        const float way = (numbers.next() - 0.5f) * spread;
        const int across = (int)lroundf(cosf(way) * often), down = (int)lroundf(sinf(way) * often);
        const int from = (int)(numbers.next() * SIZE);
        const float high = 1 / std::max(1.0f, hypotf((float)across, (float)down));
        for (int y = 0; y < SIZE; y++)
            for (int x = 0; x < SIZE; x++)
                to[(size_t)y * SIZE + x] += high * wave[(unsigned)(across * x + down * y + from) % SIZE];
    }
}

float most_of(const std::vector<float> &values)
{
    float most = 0;
    for (float value : values)
        most = std::max(most, fabsf(value));
    return most;
}

// -1 to 1 as a byte
uint32_t as_byte(float value) { return (uint32_t)lroundf(std::clamp<float>(value, -1.0f, 1.0f) * 127 + 128); }

// Each level's pixels are the middle of four of the one before
void add_smaller_levels(Waves &waves)
{
    size_t from = 0;
    for (int size = SIZE; size > 1; size /= 2) {
        const size_t next = waves.pixels.size();
        for (int y = 0; y < size; y += 2)
            for (int x = 0; x < size; x += 2) {
                const uint32_t *at = &waves.pixels[from + (size_t)y * size + x];
                const uint32_t four[4] = {at[0], at[1], at[size], at[size + 1]};
                uint32_t made = 0;
                for (int shift = 0; shift < 32; shift += 8) {
                    uint32_t sum = 2;
                    for (uint32_t one : four)
                        sum += one >> shift & 0xff;
                    made |= sum / 4 << shift;
                }
                waves.pixels.push_back(made);
            }
        from = next;
        waves.levels++;
    }
}

}

Waves make_waves()
{
    std::vector<float> high((size_t)SIZE * SIZE), broken((size_t)SIZE * SIZE);
    Numbers numbers;
    add_waves(high, numbers, 90, 9, 80, 4.8f);
    // Water has narrow crests and wide troughs
    const float whole = 1 / most_of(high);
    for (float &one : high)
        one = expf(1.4f * one * whole);
    add_waves(broken, numbers, 24, 10, 60, 6.28f);
    std::vector<float> to_x(high.size()), to_y(high.size());
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            auto at = [&](int column, int row) { return high[(size_t)(row & (SIZE - 1)) * SIZE + (column & (SIZE - 1))]; };
            to_x[(size_t)y * SIZE + x] = at(x + 1, y) - at(x - 1, y);
            to_y[(size_t)y * SIZE + x] = at(x, y + 1) - at(x, y - 1);
        }
    // (the same part of each of them is above and below none)
    float middle = 0;
    for (float one : high)
        middle += one / (float)high.size();
    for (float &one : high)
        one -= middle;
    const float slope = 1 / std::max(most_of(to_x), most_of(to_y)), height = 1 / most_of(high), foam = 1 / most_of(broken);
    Waves made = {SIZE, 1, {}};
    made.pixels.reserve(high.size() * 4 / 3 + 1);
    for (size_t i = 0; i < high.size(); i++)
        made.pixels.push_back(as_byte(to_x[i] * slope) | as_byte(to_y[i] * slope) << 8 | as_byte(high[i] * height) << 16
                              | as_byte(broken[i] * foam) << 24);
    add_smaller_levels(made);
    return made;
}

}
