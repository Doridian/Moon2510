// The rain and the snow (src/terrain.h's WeatherCellArray): the flakes of each
// cell in sight, kept while the view moves, and drawn as they fall.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "camera.h"
#include "game.h"
#include "level.h"
#include "player.h"
#include "script.h"
#include "terrain.h"
#ifdef PORT
#include "../port/runtime/smooth.h"
#undef rand
#define rand moon_weather_rand          // (its own: it falls in frames that aren't counted too)
#endif

WeatherFlake *WeatherFlake::construct()
{
    return this;
}

// What the compiler makes an array of objects with
extern "C" void __stdcall call_for_elements(void *elements, unsigned size, int count,
                                            WeatherFlake *(WeatherFlake::*construct)());

static __forceinline void construct_elements(WeatherCell *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(*elements));
    for (; count; count--, elements++)
        if (elements)
            call_for_elements(elements->flakes, sizeof(WeatherFlake), 40,
                              &WeatherFlake::construct);
}

extern "C" WordArray g_weather_cell_indices[3];  // the cells in sight's index in the next, a view each
extern "C" WeatherCellArray g_weather_flakes[3];  // their flakes

extern "C" int g_has_terrain;           // there's a terrain
extern "C" int g_weather_moves;         // whether the time goes on: 0 the flakes hang still
extern "C" float g_frames_a_second;     // how many frames a second
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];  // the clouds: how thick it falls
extern "C" Level *g_current_level;          // the current level

extern "C" Matrix g_map_to_camera;      // from the map to the camera
extern "C" float g_tile_pixels;         // pixels to a tile at a depth of 1
extern "C" float g_screen_middle_x;     // the middle of the screen
extern "C" float g_screen_middle_y;

// The rain's colours, at a drop's lower end and its upper
extern "C" Colour g_rain_low_colour;
extern "C" Colour g_rain_high_colour;
// and the snow's, at a flake's corner and its others
extern "C" Colour g_snow_colour;
extern "C" Colour g_snow_end_colour;

// The flakes kept for the current view made to be of the cells now in
// sight: a cell seen before keeps its own, the others get those of the
// cells that aren't seen any more
extern "C" void keep_flakes_in_sight()
{
    int view = g_view_index;
    unsigned left = g_drawn_left, right = g_drawn_right;
    unsigned top = g_drawn_top, bottom = g_drawn_bottom;
    unsigned width = right - left;
    unsigned cells = (bottom - top) * width;
    RECT &seen = g_drawn_view_list[view].room;
    unsigned old_left = seen.left, old_top = seen.top;
    unsigned old_right = seen.right, old_bottom = seen.bottom;
    seen.left = left;
    seen.top = top;
    seen.right = right;
    seen.bottom = bottom;
    unsigned old_width = old_right - old_left;
    unsigned old_cells = (old_bottom - old_top) * old_width;
    if (old_cells < cells) {
        array_set_size_step(&g_weather_cell_indices[view], cells, -1, 1);
        if (g_weather_flakes[view].count < (int)cells)
            array_set_size_step(&g_weather_flakes[view], cells, -1, 1);
        for (unsigned i = old_cells; i < cells; i++) {
            g_weather_flakes[view].elements[i].cell_x = 0xffff;
            g_weather_flakes[view].elements[i].cell_y = 0xffff;
        }
    }
    if ((unsigned)g_drawn_left == old_left && (unsigned)g_drawn_right == old_right
        && (unsigned)g_drawn_top == old_top && (unsigned)g_drawn_bottom == old_bottom)
        return;
    // The new indices go in the upper halves, beside the old
    int next = 0;
    for (unsigned x = g_drawn_left; x < (unsigned)g_drawn_right; x++)
        for (unsigned y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
            int cell = (y - g_drawn_top) * width - g_drawn_left + x;
            if (x >= old_left && x < old_right && y >= old_top && y < old_bottom) {
                g_weather_cell_indices[view].elements[cell] |=
                    g_weather_cell_indices[view].elements[(y - old_top) * old_width - old_left + x] << 16;
            } else {
                // The next one that isn't of a cell seen then and now
                int kept;
                do {
                    unsigned at_x = g_weather_flakes[view].elements[next].cell_x;
                    unsigned at_y = g_weather_flakes[view].elements[next].cell_y;
                    kept = at_x >= old_left && at_x < old_right && at_y >= old_top
                        && at_y < old_bottom && at_x >= (unsigned)g_drawn_left
                        && at_x < (unsigned)g_drawn_right && at_y >= (unsigned)g_drawn_top
                        && at_y < (unsigned)g_drawn_bottom;
                    next++;
                } while (kept);
                g_weather_cell_indices[view].elements[cell] |= (next - 1) << 16;
                g_weather_flakes[view].elements[next - 1].cell_x = x;
                g_weather_flakes[view].elements[next - 1].cell_y = y;
            }
        }
    for (; next < g_weather_flakes[view].count; next++) {
        WeatherCell *flakes = &g_weather_flakes[view].elements[next];
        if (flakes->cell_x < (unsigned)g_drawn_left || flakes->cell_x >= (unsigned)g_drawn_right
            || flakes->cell_y < (unsigned)g_drawn_top
            || flakes->cell_y >= (unsigned)g_drawn_bottom) {
            flakes->cell_x = 0xffff;
            flakes->cell_y = 0xffff;
        }
    }
    for (unsigned i = 0; i < cells; i++)
        g_weather_cell_indices[view].elements[i] = g_weather_cell_indices[view].elements[i] >> 16;
}

// A colour as the renderer takes it: none over its largest value, and the
// alpha as much of 1
static __forceinline void take_color(Colour &color)
{
    color.parts[0] *= g_colour_scale;
    color.parts[1] *= g_colour_scale;
    color.parts[2] *= g_colour_scale;
    color.parts[3] = color.parts[3] * g_colour_scale * (1 / 255.0f);
}

static __forceinline void limit_color(Colour &color)
{
    if (color.parts[0] > 1.0f)
        color.parts[0] = 1.0f;
    if (color.parts[1] > 1.0f)
        color.parts[1] = 1.0f;
    if (color.parts[2] > 1.0f)
        color.parts[2] = 1.0f;
}

// Where along a cell a flake is
static __forceinline float part_of_cell()
{
    return rand() % 64 * (1 / 64.0f);
}

// How many a cell has, by the clouds over it
static __forceinline int thick(unsigned x, unsigned y)
{
    return g_cell_darkness[(int)y >> 2][(int)x >> 2] * 15 / 255;
}

// One more, anywhere from the ground up to the camera
static __forceinline void add_flake(WeatherCell *flakes, unsigned x, unsigned y, int highest)
{
    float z = rand() % highest * 0.001f;
    float at_y = part_of_cell() + ((unsigned)g_drawn_top + y);
    float at_x = part_of_cell() + ((unsigned)g_drawn_left + x);
    WeatherFlake *flake = &flakes->flakes[flakes->flake_count++];
    flake->position[0] = at_x;
    flake->position[1] = at_y;
    flake->position[2] = z;
}

// Whether it's still in the air, over the cells in sight
static __forceinline int in_air(float x, float y, double z)
{
    int column = (int)x, row = (int)y;
    float height = rounded(z * 256.0f);
    return x >= (unsigned)g_drawn_left && x <= (unsigned)g_drawn_right
        && y >= (unsigned)g_drawn_top && y <= (unsigned)g_drawn_bottom
        && g_ground_height[row][column] <= height && g_ground_height[row][column + 1] <= height
        && g_ground_height[row + 1][column] <= height && g_ground_height[row + 1][column + 1] <= height;
}

// One that has fallen: the last of the cell put in its place, or it starts
// anew
static __forceinline void fallen(WeatherCell *flakes, WeatherFlake *flake, unsigned most)
{
    if (flakes->flake_count > most) {
        *flake = flakes->flakes[flakes->flake_count - 1];
        flakes->flake_count--;
    } else {
        float z = rand() % 32000 * 0.001f;
        float y = part_of_cell() + flakes->cell_y;
        float x = part_of_cell() + flakes->cell_x;
        flake->position[0] = x;
        flake->position[1] = y;
        flake->position[2] = z;
    }
}

// Where the camera sees a point: summed from z to x, unrounded
#define CAMERA_UP(x, y, z)                                                      \
    added((double)g_map_to_camera.rows[2][1] * (z), (double)g_map_to_camera.rows[1][1] * (y), \
          (double)g_map_to_camera.rows[0][1] * (x), g_map_to_camera.rows[3][1])
#define CAMERA_DEPTH(x, y, z)                                                   \
    added((double)g_map_to_camera.rows[2][2] * (z), (double)g_map_to_camera.rows[1][2] * (y), \
          (double)g_map_to_camera.rows[0][2] * (x), g_map_to_camera.rows[3][2])
#define CAMERA_ACROSS(x, y)                                                     \
    ((double)g_map_to_camera.rows[1][0] * (y) + (double)g_map_to_camera.rows[0][0] * (x) \
     + g_map_to_camera.rows[3][0])

static __forceinline int on_screen(float x, float y, float depth)
{
    return depth > 0.0f && depth < 1.0f && x >= 0.0f && x < g_screen_width_float && y >= 0.0f
        && y < g_screen_height_float;
}

static __forceinline void put(ScreenPoint &point, float x, float y, float depth)
{
    point.parts[0] = x;
    point.parts[1] = y;
    point.parts[2] = depth;
}

// The rain drawn, a triangle a drop, a pixel wide at its lower end; and moved
// on by the wind
extern "C" void draw_falling_rain()
{
    if (!g_has_terrain || !g_draws_rain || !g_current_level->is_raining() || g_drawn_top == -1)
        return;
    keep_flakes_in_sight();
    int view = g_view_index;
    int width = g_drawn_right - g_drawn_left;
    g_set_textured(0);
    g_blend_alpha();
    double often = (double)g_frames_a_second * 0.05f;
#ifdef PORT
    often = moon_weather_often(often);
#endif
    double step = 1.0f / often;
    float wind_x = rounded(g_current_level->weather_move_x * step * 0.025f);
    float wind_y = rounded(g_current_level->weather_move_y * step * 0.025f);
    float fall = rounded(step * -0.3f);
    Colour color = g_rain_low_colour;
    Colour end = g_rain_high_colour;
    float length = rounded(g_rain_length * often);
    limit_color(color);
    take_color(color);
    take_color(end);
    float camera_x, camera_y, camera_z;
    camera_place(&camera_x, &camera_y, &camera_z);
    int highest = (int)(camera_z * 1000.0f);
    for (unsigned x = g_drawn_left; x < (unsigned)g_drawn_right; x++)
        for (unsigned y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
            unsigned most = thick(x, y);
            WeatherCell *flakes = &g_weather_flakes[view].elements[
                g_weather_cell_indices[view].elements[(y - g_drawn_top) * width - g_drawn_left + x]];
            if (g_weather_moves && flakes->flake_count < most)
                add_flake(flakes, x, y, highest);
            for (unsigned i = 0; i < flakes->flake_count; i++) {
                WeatherFlake *drop = &flakes->flakes[i];
                float fallen_by = rounded(((double)(i & 7) * 0.08f + 1.0f) * fall);
                if (g_weather_moves) {
                    float at_x = rounded(wind_x + drop->position[0]);
                    drop->position[0] = at_x;
                    float at_y = rounded(wind_y + drop->position[1]);
                    drop->position[1] = at_y;
                    double at_z = (double)drop->position[2] + fallen_by;    // the height tested isn't rounded
                    drop->position[2] = (float)at_z;
                    if (!in_air(at_x, at_y, at_z))
                        fallen(flakes, drop, most);
                }
                float up = rounded(CAMERA_UP(drop->position[0], drop->position[1], drop->position[2]));
                float depth = rounded(CAMERA_DEPTH(drop->position[0], drop->position[1], drop->position[2]));
                float scale = rounded((double)g_tile_pixels / depth);
                float across = rounded(CAMERA_ACROSS(drop->position[0], drop->position[1]) * scale
                                       + g_screen_middle_x);
                up = rounded((double)scale * up + g_screen_middle_y);
                // Where it was a while ago
                float before_x = rounded((double)drop->position[0] - rounded((double)length * wind_x));
                float before_y = rounded((double)drop->position[1] - rounded((double)length * wind_y));
                double before_z = drop->position[2] - (double)fallen_by * length;
                float before_up = rounded(CAMERA_UP(before_x, before_y, before_z));
                float before_depth = rounded(CAMERA_DEPTH(before_x, before_y, before_z));
                float before_scale = rounded((double)g_tile_pixels / before_depth);
                if (on_screen(across, up, depth)) {
                    ScreenPoint a, b, c;
                    put(a, across, up, depth);
                    put(c, (float)(CAMERA_ACROSS(before_x, before_y) * before_scale + g_screen_middle_x),
                        (float)((double)before_scale * before_up + g_screen_middle_y), before_depth);
                    put(b, across + 1.0f, up, depth);
                    g_draw_tinted_triangle(&a, &color, 0.0f, 0.0f, &b, &color, 0.0f, 0.0f, &c, &end, 0.0f,
                                           0.0f);
                }
            }
        }
    g_blend_off();
}

// The snow drawn, a triangle a flake, two to six pixels wide by how near it
// is; and moved on by the wind
extern "C" void draw_falling_snow()
{
    if (!g_has_terrain || !g_draws_snow || !g_current_level->is_snowing() || g_drawn_top == -1)
        return;
    keep_flakes_in_sight();
    int view = g_view_index;
    int width = g_drawn_right - g_drawn_left;
    g_set_textured(0);
    g_blend_alpha();
    double often = (double)g_frames_a_second * 0.05f;
#ifdef PORT
    often = moon_weather_often(often);
#endif
    double step = 1.0f / often;
    float wind_x = rounded(g_current_level->weather_move_x * step * 0.025f);
    float wind_y = rounded(g_current_level->weather_move_y * step * 0.025f);
    float fall = rounded(step * -0.05f);
    Colour color = g_snow_colour;
    Colour end = g_snow_end_colour;
    limit_color(color);
    take_color(color);
    take_color(end);
    float camera_x, camera_y, camera_z;
    camera_place(&camera_x, &camera_y, &camera_z);
    int highest = (int)(camera_z * 1000.0f);
    for (unsigned x = g_drawn_left; x < (unsigned)g_drawn_right; x++)
        for (unsigned y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
            unsigned most = thick(x, y);
            WeatherCell *flakes = &g_weather_flakes[view].elements[
                g_weather_cell_indices[view].elements[(y - g_drawn_top) * width - g_drawn_left + x]];
            if (g_weather_moves && flakes->flake_count < most)
                add_flake(flakes, x, y, highest);
            for (unsigned i = 0; i < flakes->flake_count; i++) {
                WeatherFlake *flake = &flakes->flakes[i];
                if (g_weather_moves) {
                    float at_x = rounded(wind_x + flake->position[0]);
                    flake->position[0] = at_x;
                    float at_y = rounded(wind_y + flake->position[1]);
                    flake->position[1] = at_y;
                    double at_z = ((double)(i & 7) * 0.08f + 1.0f) * fall + flake->position[2];
                    flake->position[2] = (float)at_z;
                    if (!in_air(at_x, at_y, at_z))
                        fallen(flakes, flake, most);
                }
                float up = rounded(CAMERA_UP(flake->position[0], flake->position[1], flake->position[2]));
                float depth = rounded(CAMERA_DEPTH(flake->position[0], flake->position[1],
                                                   flake->position[2]));
                float scale = rounded((double)g_tile_pixels / depth);
                float across = rounded(CAMERA_ACROSS(flake->position[0], flake->position[1]) * scale
                                       + g_screen_middle_x);
                up = rounded((double)scale * up + g_screen_middle_y);
                // A twentieth of a tile higher, for how large it looks
                double higher = flake->position[2] + (double)0.05f;
                scale = rounded(g_tile_pixels / CAMERA_DEPTH(flake->position[0], flake->position[1], higher));
                float higher_up = rounded(CAMERA_UP(flake->position[0], flake->position[1], higher) * scale);
                scale = rounded(CAMERA_ACROSS(flake->position[0], flake->position[1]) * scale + g_screen_middle_x);
                double tall = (double)g_screen_middle_y + higher_up - up;
                if (tall < 0.0f)
                    tall = -tall;
                double wide = (double)scale - across;
                if (wide < 0.0f)
                    wide = -wide;
                float size = rounded(wide < tall ? wide * 0.5f + tall : tall * 0.5f + wide);
                if (size < 2.0f)
                    size = 2.0f;
                else if (size > 6.0f)
                    size = 6.0f;
                if (on_screen(across, up, depth)) {
                    ScreenPoint a, b, c;
                    put(a, across, up, depth);
                    put(c, across, size + up, depth);
                    put(b, size + across, up, depth);
                    g_draw_tinted_triangle(&a, &color, 0.0f, 0.0f, &b, &end, 0.0f, 0.0f, &c, &end, 0.0f,
                                           0.0f);
                }
            }
        }
    g_blend_off();
}
