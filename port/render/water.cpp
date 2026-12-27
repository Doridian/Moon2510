// The water's look (water.h): what the shader needs to know of the view and the hour.
//
// The waves go by the world's ticks, between two of them too. So they stand still in a pause
// and are as fast as the game. Nothing here is read by the game, nor are its random numbers used.
#include "water.h"
#include <algorithm>
#include <math.h>
#include "device.h"
#include "times.h"
#include "../runtime/smooth.h"
#include "../../src/port.h"
#include "../../src/renderer.h"
#include "../../src/scene.h"
#include "../../src/terrain.h"
#include "../../src/globals.h"
#undef min
#undef max

extern "C" unsigned g_world_tick;
extern "C" Matrix g_map_to_camera;
extern "C" float g_tile_pixels;
extern "C" float g_screen_middle_x;
extern "C" float g_screen_middle_y;
extern "C" LightColour g_sun_colour;
extern "C" LightColour g_ambient_light;

namespace render {
namespace {

bool is_on = true;                      // the player's setting

// --- the look --------------------------------------------------------------------------------------

struct Way { double x, y, z; };

// The ways on the map that the camera's right, up and ahead are: a point is the camera's place and
// so much of each. (its matrix the other way round)
void find_ways(Way (&ways)[3])
{
    const auto &m = g_map_to_camera.rows;
    const Way columns[3] = {{m[0][0], m[1][0], m[2][0]}, {m[0][1], m[1][1], m[2][1]}, {m[0][2], m[1][2], m[2][2]}};
    auto across = [](const Way &a, const Way &b) {
        return Way{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    };
    for (int i = 0; i < 3; i++) {
        const Way &own = columns[i];
        const Way made = across(columns[(i + 1) % 3], columns[(i + 2) % 3]);
        const double size = own.x * made.x + own.y * made.y + own.z * made.z;
        ways[i] = {made.x / size, made.y / size, made.z / size};
    }
}

void put(float *to, double x, double y, double z, double last)
{
    to[0] = (float)x;
    to[1] = (float)y;
    to[2] = (float)z;
    to[3] = (float)last;
}

void look_from_camera(WaterLook &look)
{
    Way ways[3];
    find_ways(ways);
    const float *moved = g_map_to_camera.rows[3];
    const double pixel = 1 / (double)g_tile_pixels, x = -g_screen_middle_x * pixel, y = -g_screen_middle_y * pixel;
    put(look.across, ways[0].x * pixel, ways[0].y * pixel, ways[0].z * pixel, 0);
    put(look.up, ways[1].x * pixel, ways[1].y * pixel, ways[1].z * pixel, 0);
    put(look.ahead, ways[0].x * x + ways[1].x * y + ways[2].x, ways[0].y * x + ways[1].y * y + ways[2].y,
        ways[0].z * x + ways[1].z * y + ways[2].z, 0);
    const int ROUND = 0x1000;           // ticks: all waves are where they were after so many
    put(look.camera, -(ways[0].x * moved[0] + ways[1].x * moved[1] + ways[2].x * moved[2]),
        -(ways[0].y * moved[0] + ways[1].y * moved[1] + ways[2].y * moved[2]),
        -(ways[0].z * moved[0] + ways[1].z * moved[1] + ways[2].z * moved[2]),
        ((g_world_tick & (ROUND - 1)) + (double)moon_tick_part()) / ROUND);
}

// The middle of the game's own picture of the water without a shore: its smallest level
void take_own_colour(WaterLook &look, const TextureImage &image)
{
    unsigned width = image.width, height = image.height;
    const DWORD *pixels = image.pixels;
    for (unsigned left = image.level_count; left > 1 && width > 1 && height > 1; left--) {
        pixels += (size_t)width * height;
        width /= 2;
        height /= 2;
    }
    const unsigned count = width * height, step = count / 64 + 1;
    float sums[4] = {};
    int taken = 0;
    for (unsigned i = 0; i < count; i += step, taken++)
        for (int part = 0; part < 4; part++)
            sums[part] += (float)(pixels[i] >> part * 8 & 0xff);
    for (int part = 0; part < 4; part++)
        look.own_colour[part] = sums[part] / (255.0f * (float)std::max(taken, 1));
}

void light_of_hour(WaterLook &look)
{
    const float *sun = g_sun_vector.direction;
    put(look.sun, sun[0], sun[1], sun[2], 0);
    static const float BLUER[] = {0.80f, 1.0f, 1.25f};
    const float height = std::max(sun[2], 0.0f);
    const float brightest = std::max({g_sun_colour.parts[0], g_sun_colour.parts[1], g_sun_colour.parts[2], 0.0f});
    const float risen = std::clamp<float>(sun[2] / 0.4f, 0.0f, 1.0f);
    look.sun_colour[3] = risen * risen * (3 - 2 * risen) * brightest;
    for (int i = 0; i < 3; i++) {
        look.sun_colour[i] = g_sun_colour.parts[i] / std::max(brightest, 0.001f);
        // The sky is lit as the land is, bluer above and hazier the lower one looks
        look.sky_above[i] = (g_ambient_light.parts[i] + g_sun_colour.parts[i] * 0.3f) * BLUER[i];
        look.sky_beside[i] = g_ambient_light.parts[i] * 0.5f + g_sun_colour.parts[i] * 0.4f + g_fog_colour[i] * 0.5f;
        look.level_light[i] = std::clamp<float>(height * g_sun_colour.parts[i] + g_ambient_light.parts[i], 0.0f, 1.0f)
            * g_water_colour.parts[i];
    }
}

}

void show_better_water(bool on) { is_on = on; }

bool begin_water(const Texture *original)
{
    if (!is_on || original_pixels() || !original->texture_images.count || !original->texture_images.elements[0].pixels)
        return false;
    WaterLook look = {};
    look_from_camera(look);
    take_own_colour(look, original->texture_images.elements[0]);
    light_of_hour(look);
    return set_water(look);
}

void draw_water_cell(const WaterCorner (&corners)[4], int wet, bool across)
{
    Timed timed(Part::Water);
    enum { LEFT_TOP, LEFT_BOTTOM, RIGHT_TOP, RIGHT_BOTTOM };
    enum { WET_LEFT_TOP = 1, WET_RIGHT_TOP = 2, WET_LEFT_BOTTOM = 4, WET_RIGHT_BOTTOM = 8 };
    if (!across) {
        if (wet & (WET_LEFT_BOTTOM | WET_RIGHT_BOTTOM | WET_LEFT_TOP))
            draw_water_triangle(corners[LEFT_BOTTOM], corners[RIGHT_BOTTOM], corners[LEFT_TOP]);
        if (wet & (WET_LEFT_TOP | WET_RIGHT_BOTTOM | WET_RIGHT_TOP))
            draw_water_triangle(corners[LEFT_TOP], corners[RIGHT_BOTTOM], corners[RIGHT_TOP]);
    } else {
        if (wet & (WET_LEFT_BOTTOM | WET_RIGHT_BOTTOM | WET_RIGHT_TOP))
            draw_water_triangle(corners[LEFT_BOTTOM], corners[RIGHT_BOTTOM], corners[RIGHT_TOP]);
        if (wet & (WET_LEFT_BOTTOM | WET_RIGHT_TOP | WET_LEFT_TOP))
            draw_water_triangle(corners[LEFT_BOTTOM], corners[RIGHT_TOP], corners[LEFT_TOP]);
    }
}

}
