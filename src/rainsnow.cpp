// The rain and the snow (src/terrain.h's Class_0073b090): the flakes of each
// cell in sight, kept while the view moves, and drawn as they fall.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "level.h"
#include "player.h"
#include "script.h"
#include "terrain.h"

Type_0073b090_flake *Type_0073b090_flake::construct()
{
    return this;
}

// What the compiler makes an array of objects with
extern "C" void __stdcall FUN_00401000(void *elements, unsigned size, int count,
                                       Type_0073b090_flake *(Type_0073b090_flake::*construct)());

static __forceinline void construct_elements(Type_0073b090 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(*elements));
    for (; count; count--, elements++)
        if (elements)
            FUN_00401000(elements->field_0, sizeof(Type_0073b090_flake), 40,
                         &Type_0073b090_flake::construct);
}

extern "C" WordArray DAT_00a20318[3];       // the cells in sight's index in the next, a view each
extern "C" Class_0073b090 DAT_00a202d8[3];  // their flakes

extern "C" int DAT_00a308a4;            // there's a terrain
extern "C" int DAT_007518f0;            // whether the time goes on: 0 the flakes hang still
extern "C" float DAT_00751240;          // how many frames a second
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];   // the clouds: how thick it falls
extern "C" Level *g_current_level;          // the current level

extern "C" Matrix g_map_to_camera;      // from the map to the camera
extern "C" float g_tile_pixels;         // pixels to a tile at a depth of 1
extern "C" float g_screen_middle_x;     // the middle of the screen
extern "C" float g_screen_middle_y;
extern "C" void __stdcall camera_place(float *x, float *y, float *z);   // where the camera is

// The rain's colours, at a drop's lower end and its upper
extern "C" Colour DAT_00a20450;
extern "C" Colour DAT_00a20440;
// and the snow's, at a flake's corner and its others
extern "C" Colour DAT_00a20430;
extern "C" Colour DAT_00a20420;

// The flakes kept for the current view made to be of the cells now in
// sight: a cell seen before keeps its own, the others get those of the
// cells that aren't seen any more
extern "C" void FUN_0060bb70()
{
    int view = g_view_index;
    unsigned left = g_drawn_left, right = g_drawn_right;
    unsigned top = g_drawn_top, bottom = g_drawn_bottom;
    unsigned width = right - left;
    unsigned cells = (bottom - top) * width;
    RECT &seen = DAT_009dcd6c[view].field_38;
    unsigned old_left = seen.left, old_top = seen.top;
    unsigned old_right = seen.right, old_bottom = seen.bottom;
    seen.left = left;
    seen.top = top;
    seen.right = right;
    seen.bottom = bottom;
    unsigned old_width = old_right - old_left;
    unsigned old_cells = (old_bottom - old_top) * old_width;
    if (old_cells < cells) {
        array_set_size_step(&DAT_00a20318[view], cells, -1, 1);
        if (DAT_00a202d8[view].count < (int)cells)
            array_set_size_step(&DAT_00a202d8[view], cells, -1, 1);
        for (unsigned i = old_cells; i < cells; i++) {
            DAT_00a202d8[view].elements[i].field_1e0 = 0xffff;
            DAT_00a202d8[view].elements[i].field_1e2 = 0xffff;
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
                DAT_00a20318[view].elements[cell] |=
                    DAT_00a20318[view].elements[(y - old_top) * old_width - old_left + x] << 16;
            } else {
                // The next one that isn't of a cell seen then and now
                int kept;
                do {
                    unsigned at_x = DAT_00a202d8[view].elements[next].field_1e0;
                    unsigned at_y = DAT_00a202d8[view].elements[next].field_1e2;
                    kept = at_x >= old_left && at_x < old_right && at_y >= old_top
                        && at_y < old_bottom && at_x >= (unsigned)g_drawn_left
                        && at_x < (unsigned)g_drawn_right && at_y >= (unsigned)g_drawn_top
                        && at_y < (unsigned)g_drawn_bottom;
                    next++;
                } while (kept);
                DAT_00a20318[view].elements[cell] |= (next - 1) << 16;
                DAT_00a202d8[view].elements[next - 1].field_1e0 = x;
                DAT_00a202d8[view].elements[next - 1].field_1e2 = y;
            }
        }
    for (; next < DAT_00a202d8[view].count; next++) {
        Type_0073b090 *flakes = &DAT_00a202d8[view].elements[next];
        if (flakes->field_1e0 < (unsigned)g_drawn_left || flakes->field_1e0 >= (unsigned)g_drawn_right
            || flakes->field_1e2 < (unsigned)g_drawn_top
            || flakes->field_1e2 >= (unsigned)g_drawn_bottom) {
            flakes->field_1e0 = 0xffff;
            flakes->field_1e2 = 0xffff;
        }
    }
    for (unsigned i = 0; i < cells; i++)
        DAT_00a20318[view].elements[i] = DAT_00a20318[view].elements[i] >> 16;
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
    return DAT_0078b09c[(int)y >> 2][(int)x >> 2] * 15 / 255;
}

// One more, anywhere from the ground up to the camera
static __forceinline void add_flake(Type_0073b090 *flakes, unsigned x, unsigned y, int highest)
{
    float z = rand() % highest * 0.001f;
    float at_y = part_of_cell() + ((unsigned)g_drawn_top + y);
    float at_x = part_of_cell() + ((unsigned)g_drawn_left + x);
    Type_0073b090_flake *flake = &flakes->field_0[flakes->field_1e4++];
    flake->field_0[0] = at_x;
    flake->field_0[1] = at_y;
    flake->field_0[2] = z;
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
static __forceinline void fallen(Type_0073b090 *flakes, Type_0073b090_flake *flake, unsigned most)
{
    if (flakes->field_1e4 > most) {
        *flake = flakes->field_0[flakes->field_1e4 - 1];
        flakes->field_1e4--;
    } else {
        float z = rand() % 32000 * 0.001f;
        float y = part_of_cell() + flakes->field_1e2;
        float x = part_of_cell() + flakes->field_1e0;
        flake->field_0[0] = x;
        flake->field_0[1] = y;
        flake->field_0[2] = z;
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
    return depth > 0.0f && depth < 1.0f && x >= 0.0f && x < DAT_009dcfc8 && y >= 0.0f
        && y < DAT_009dcfc4;
}

static __forceinline void put(ScreenPoint &point, float x, float y, float depth)
{
    point.parts[0] = x;
    point.parts[1] = y;
    point.parts[2] = depth;
}

// The rain drawn, a triangle a drop, a pixel wide at its lower end; and moved
// on by the wind
extern "C" void FUN_0060c280()
{
    if (!DAT_00a308a4 || !DAT_007518d0 || !g_current_level->FUN_00568110() || g_drawn_top == -1)
        return;
    FUN_0060bb70();
    int view = g_view_index;
    int width = g_drawn_right - g_drawn_left;
    DAT_009dd130(0);
    g_blend_alpha();
    double often = (double)DAT_00751240 * 0.05f;
    double step = 1.0f / often;
    float wind_x = rounded(g_current_level->field_fc * step * 0.025f);
    float wind_y = rounded(g_current_level->field_100 * step * 0.025f);
    float fall = rounded(step * -0.3f);
    Colour color = DAT_00a20450;
    Colour end = DAT_00a20440;
    float length = rounded(DAT_00a20460 * often);
    limit_color(color);
    take_color(color);
    take_color(end);
    float camera_x, camera_y, camera_z;
    camera_place(&camera_x, &camera_y, &camera_z);
    int highest = (int)(camera_z * 1000.0f);
    for (unsigned x = g_drawn_left; x < (unsigned)g_drawn_right; x++)
        for (unsigned y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
            unsigned most = thick(x, y);
            Type_0073b090 *flakes = &DAT_00a202d8[view].elements[
                DAT_00a20318[view].elements[(y - g_drawn_top) * width - g_drawn_left + x]];
            if (DAT_007518f0 && flakes->field_1e4 < most)
                add_flake(flakes, x, y, highest);
            for (unsigned i = 0; i < flakes->field_1e4; i++) {
                Type_0073b090_flake *drop = &flakes->field_0[i];
                float fallen_by = rounded(((double)(i & 7) * 0.08f + 1.0f) * fall);
                if (DAT_007518f0) {
                    float at_x = rounded(wind_x + drop->field_0[0]);
                    drop->field_0[0] = at_x;
                    float at_y = rounded(wind_y + drop->field_0[1]);
                    drop->field_0[1] = at_y;
                    double at_z = (double)drop->field_0[2] + fallen_by;     // the height tested isn't rounded
                    drop->field_0[2] = (float)at_z;
                    if (!in_air(at_x, at_y, at_z))
                        fallen(flakes, drop, most);
                }
                float up = rounded(CAMERA_UP(drop->field_0[0], drop->field_0[1], drop->field_0[2]));
                float depth = rounded(CAMERA_DEPTH(drop->field_0[0], drop->field_0[1], drop->field_0[2]));
                float scale = rounded((double)g_tile_pixels / depth);
                float across = rounded(CAMERA_ACROSS(drop->field_0[0], drop->field_0[1]) * scale
                                       + g_screen_middle_x);
                up = rounded((double)scale * up + g_screen_middle_y);
                // Where it was a while ago
                float before_x = rounded((double)drop->field_0[0] - rounded((double)length * wind_x));
                float before_y = rounded((double)drop->field_0[1] - rounded((double)length * wind_y));
                double before_z = drop->field_0[2] - (double)fallen_by * length;
                float before_up = rounded(CAMERA_UP(before_x, before_y, before_z));
                float before_depth = rounded(CAMERA_DEPTH(before_x, before_y, before_z));
                float before_scale = rounded((double)g_tile_pixels / before_depth);
                if (on_screen(across, up, depth)) {
                    ScreenPoint a, b, c;
                    put(a, across, up, depth);
                    put(c, (float)(CAMERA_ACROSS(before_x, before_y) * before_scale + g_screen_middle_x),
                        (float)((double)before_scale * before_up + g_screen_middle_y), before_depth);
                    put(b, across + 1.0f, up, depth);
                    DAT_009dd16c(&a, &color, 0.0f, 0.0f, &b, &color, 0.0f, 0.0f, &c, &end, 0.0f,
                                 0.0f);
                }
            }
        }
    g_blend_off();
}

// The snow drawn, a triangle a flake, two to six pixels wide by how near it
// is; and moved on by the wind
extern "C" void FUN_0060cab0()
{
    if (!DAT_00a308a4 || !DAT_007518d4 || !g_current_level->FUN_00568120() || g_drawn_top == -1)
        return;
    FUN_0060bb70();
    int view = g_view_index;
    int width = g_drawn_right - g_drawn_left;
    DAT_009dd130(0);
    g_blend_alpha();
    double often = (double)DAT_00751240 * 0.05f;
    double step = 1.0f / often;
    float wind_x = rounded(g_current_level->field_fc * step * 0.025f);
    float wind_y = rounded(g_current_level->field_100 * step * 0.025f);
    float fall = rounded(step * -0.05f);
    Colour color = DAT_00a20430;
    Colour end = DAT_00a20420;
    limit_color(color);
    take_color(color);
    take_color(end);
    float camera_x, camera_y, camera_z;
    camera_place(&camera_x, &camera_y, &camera_z);
    int highest = (int)(camera_z * 1000.0f);
    for (unsigned x = g_drawn_left; x < (unsigned)g_drawn_right; x++)
        for (unsigned y = g_drawn_top; y < (unsigned)g_drawn_bottom; y++) {
            unsigned most = thick(x, y);
            Type_0073b090 *flakes = &DAT_00a202d8[view].elements[
                DAT_00a20318[view].elements[(y - g_drawn_top) * width - g_drawn_left + x]];
            if (DAT_007518f0 && flakes->field_1e4 < most)
                add_flake(flakes, x, y, highest);
            for (unsigned i = 0; i < flakes->field_1e4; i++) {
                Type_0073b090_flake *flake = &flakes->field_0[i];
                if (DAT_007518f0) {
                    float at_x = rounded(wind_x + flake->field_0[0]);
                    flake->field_0[0] = at_x;
                    float at_y = rounded(wind_y + flake->field_0[1]);
                    flake->field_0[1] = at_y;
                    double at_z = ((double)(i & 7) * 0.08f + 1.0f) * fall + flake->field_0[2];
                    flake->field_0[2] = (float)at_z;
                    if (!in_air(at_x, at_y, at_z))
                        fallen(flakes, flake, most);
                }
                float up = rounded(CAMERA_UP(flake->field_0[0], flake->field_0[1], flake->field_0[2]));
                float depth = rounded(CAMERA_DEPTH(flake->field_0[0], flake->field_0[1], flake->field_0[2]));
                float scale = rounded((double)g_tile_pixels / depth);
                float across = rounded(CAMERA_ACROSS(flake->field_0[0], flake->field_0[1]) * scale
                                       + g_screen_middle_x);
                up = rounded((double)scale * up + g_screen_middle_y);
                // A twentieth of a tile higher, for how large it looks
                double higher = flake->field_0[2] + (double)0.05f;
                scale = rounded(g_tile_pixels / CAMERA_DEPTH(flake->field_0[0], flake->field_0[1], higher));
                float higher_up = rounded(CAMERA_UP(flake->field_0[0], flake->field_0[1], higher) * scale);
                scale = rounded(CAMERA_ACROSS(flake->field_0[0], flake->field_0[1]) * scale + g_screen_middle_x);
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
                    DAT_009dd16c(&a, &color, 0.0f, 0.0f, &b, &end, 0.0f, 0.0f, &c, &end, 0.0f,
                                 0.0f);
                }
            }
        }
    g_blend_off();
}
