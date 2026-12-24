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

Type_0073b090_flake *Type_0073b090_flake::FUN_0060c270()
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
                         &Type_0073b090_flake::FUN_0060c270);
}

extern "C" Class_00731084 DAT_00a20318[3];  // the cells in sight's index in the next, a view each
extern "C" Class_0073b090 DAT_00a202d8[3];  // their flakes

extern "C" int DAT_00a308a4;            // there's a terrain
extern "C" int DAT_007518f0;            // whether the time goes on: 0 the flakes hang still
extern "C" float DAT_00751240;          // how many frames a second
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];   // the clouds: how thick it falls
extern "C" Class_0073a940 *DAT_00767abc;    // the current level

extern "C" Type_00608380 DAT_009dc800;  // from the map to the camera
extern "C" float DAT_009dcd88;          // pixels to a tile at a depth of 1
extern "C" float DAT_009dcd1c;          // the middle of the screen
extern "C" float DAT_009dcd20;
extern "C" void __stdcall FUN_005fc0a0(float *x, float *y, float *z);   // where the camera is

// The rain's colours, at a drop's lower end and its upper
extern "C" Type_005f0a20 DAT_00a20450;
extern "C" Type_005f0a20 DAT_00a20440;
// and the snow's, at a flake's corner and its others
extern "C" Type_005f0a20 DAT_00a20430;
extern "C" Type_005f0a20 DAT_00a20420;

// The flakes kept for the current view made to be of the cells now in
// sight: a cell seen before keeps its own, the others get those of the
// cells that aren't seen any more
extern "C" void FUN_0060bb70()
{
    int view = DAT_009dc90c;
    unsigned left = DAT_007518f8, right = DAT_007518fc;
    unsigned top = DAT_00751900, bottom = DAT_00751904;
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
        if (DAT_00a202d8[view].field_8 < (int)cells)
            array_set_size_step(&DAT_00a202d8[view], cells, -1, 1);
        for (unsigned i = old_cells; i < cells; i++) {
            DAT_00a202d8[view].field_4[i].field_1e0 = 0xffff;
            DAT_00a202d8[view].field_4[i].field_1e2 = 0xffff;
        }
    }
    if ((unsigned)DAT_007518f8 == old_left && (unsigned)DAT_007518fc == old_right
        && (unsigned)DAT_00751900 == old_top && (unsigned)DAT_00751904 == old_bottom)
        return;
    // The new indices go in the upper halves, beside the old
    int next = 0;
    for (unsigned x = DAT_007518f8; x < (unsigned)DAT_007518fc; x++)
        for (unsigned y = DAT_00751900; y < (unsigned)DAT_00751904; y++) {
            int cell = (y - DAT_00751900) * width - DAT_007518f8 + x;
            if (x >= old_left && x < old_right && y >= old_top && y < old_bottom) {
                DAT_00a20318[view].field_4[cell] |=
                    DAT_00a20318[view].field_4[(y - old_top) * old_width - old_left + x] << 16;
            } else {
                // The next one that isn't of a cell seen then and now
                int kept;
                do {
                    unsigned at_x = DAT_00a202d8[view].field_4[next].field_1e0;
                    unsigned at_y = DAT_00a202d8[view].field_4[next].field_1e2;
                    kept = at_x >= old_left && at_x < old_right && at_y >= old_top
                        && at_y < old_bottom && at_x >= (unsigned)DAT_007518f8
                        && at_x < (unsigned)DAT_007518fc && at_y >= (unsigned)DAT_00751900
                        && at_y < (unsigned)DAT_00751904;
                    next++;
                } while (kept);
                DAT_00a20318[view].field_4[cell] |= (next - 1) << 16;
                DAT_00a202d8[view].field_4[next - 1].field_1e0 = x;
                DAT_00a202d8[view].field_4[next - 1].field_1e2 = y;
            }
        }
    for (; next < DAT_00a202d8[view].field_8; next++) {
        Type_0073b090 *flakes = &DAT_00a202d8[view].field_4[next];
        if (flakes->field_1e0 < (unsigned)DAT_007518f8 || flakes->field_1e0 >= (unsigned)DAT_007518fc
            || flakes->field_1e2 < (unsigned)DAT_00751900
            || flakes->field_1e2 >= (unsigned)DAT_00751904) {
            flakes->field_1e0 = 0xffff;
            flakes->field_1e2 = 0xffff;
        }
    }
    for (unsigned i = 0; i < cells; i++)
        DAT_00a20318[view].field_4[i] = DAT_00a20318[view].field_4[i] >> 16;
}

// A colour as the renderer takes it: none over its largest value, and the
// alpha as much of 1
static __forceinline void take_color(Type_005f0a20 &color)
{
    color.field_0[0] *= DAT_009dd0bc;
    color.field_0[1] *= DAT_009dd0bc;
    color.field_0[2] *= DAT_009dd0bc;
    color.field_0[3] = color.field_0[3] * DAT_009dd0bc * (1 / 255.0f);
}

static __forceinline void limit_color(Type_005f0a20 &color)
{
    if (color.field_0[0] > 1.0f)
        color.field_0[0] = 1.0f;
    if (color.field_0[1] > 1.0f)
        color.field_0[1] = 1.0f;
    if (color.field_0[2] > 1.0f)
        color.field_0[2] = 1.0f;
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
    float at_y = part_of_cell() + ((unsigned)DAT_00751900 + y);
    float at_x = part_of_cell() + ((unsigned)DAT_007518f8 + x);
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
    return x >= (unsigned)DAT_007518f8 && x <= (unsigned)DAT_007518fc
        && y >= (unsigned)DAT_00751900 && y <= (unsigned)DAT_00751904
        && DAT_0099c8b8[row][column] <= height && DAT_0099c8b8[row][column + 1] <= height
        && DAT_0099c8b8[row + 1][column] <= height && DAT_0099c8b8[row + 1][column + 1] <= height;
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
    added((double)DAT_009dc800.field_0[2][1] * (z), (double)DAT_009dc800.field_0[1][1] * (y), \
          (double)DAT_009dc800.field_0[0][1] * (x), DAT_009dc800.field_0[3][1])
#define CAMERA_DEPTH(x, y, z)                                                   \
    added((double)DAT_009dc800.field_0[2][2] * (z), (double)DAT_009dc800.field_0[1][2] * (y), \
          (double)DAT_009dc800.field_0[0][2] * (x), DAT_009dc800.field_0[3][2])
#define CAMERA_ACROSS(x, y)                                                     \
    ((double)DAT_009dc800.field_0[1][0] * (y) + (double)DAT_009dc800.field_0[0][0] * (x) \
     + DAT_009dc800.field_0[3][0])

static __forceinline int on_screen(float x, float y, float depth)
{
    return depth > 0.0f && depth < 1.0f && x >= 0.0f && x < DAT_009dcfc8 && y >= 0.0f
        && y < DAT_009dcfc4;
}

static __forceinline void put(Type_005f12e0 &point, float x, float y, float depth)
{
    point.field_0[0] = x;
    point.field_0[1] = y;
    point.field_0[2] = depth;
}

// The rain drawn, a triangle a drop, a pixel wide at its lower end; and moved
// on by the wind
extern "C" void FUN_0060c280()
{
    if (!DAT_00a308a4 || !DAT_007518d0 || !DAT_00767abc->FUN_00568110() || DAT_00751900 == -1)
        return;
    FUN_0060bb70();
    int view = DAT_009dc90c;
    int width = DAT_007518fc - DAT_007518f8;
    DAT_009dd130(0);
    DAT_009dd108();
    double often = (double)DAT_00751240 * 0.05f;
    double step = 1.0f / often;
    float wind_x = rounded(DAT_00767abc->field_fc * step * 0.025f);
    float wind_y = rounded(DAT_00767abc->field_100 * step * 0.025f);
    float fall = rounded(step * -0.3f);
    Type_005f0a20 color = DAT_00a20450;
    Type_005f0a20 end = DAT_00a20440;
    float length = rounded(DAT_00a20460 * often);
    limit_color(color);
    take_color(color);
    take_color(end);
    float camera_x, camera_y, camera_z;
    FUN_005fc0a0(&camera_x, &camera_y, &camera_z);
    int highest = (int)(camera_z * 1000.0f);
    for (unsigned x = DAT_007518f8; x < (unsigned)DAT_007518fc; x++)
        for (unsigned y = DAT_00751900; y < (unsigned)DAT_00751904; y++) {
            unsigned most = thick(x, y);
            Type_0073b090 *flakes = &DAT_00a202d8[view].field_4[
                DAT_00a20318[view].field_4[(y - DAT_00751900) * width - DAT_007518f8 + x]];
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
                float scale = rounded((double)DAT_009dcd88 / depth);
                float across = rounded(CAMERA_ACROSS(drop->field_0[0], drop->field_0[1]) * scale
                                       + DAT_009dcd1c);
                up = rounded((double)scale * up + DAT_009dcd20);
                // Where it was a while ago
                float before_x = rounded((double)drop->field_0[0] - rounded((double)length * wind_x));
                float before_y = rounded((double)drop->field_0[1] - rounded((double)length * wind_y));
                double before_z = drop->field_0[2] - (double)fallen_by * length;
                float before_up = rounded(CAMERA_UP(before_x, before_y, before_z));
                float before_depth = rounded(CAMERA_DEPTH(before_x, before_y, before_z));
                float before_scale = rounded((double)DAT_009dcd88 / before_depth);
                if (on_screen(across, up, depth)) {
                    Type_005f12e0 a, b, c;
                    put(a, across, up, depth);
                    put(c, (float)(CAMERA_ACROSS(before_x, before_y) * before_scale + DAT_009dcd1c),
                        (float)((double)before_scale * before_up + DAT_009dcd20), before_depth);
                    put(b, across + 1.0f, up, depth);
                    DAT_009dd16c(&a, &color, 0.0f, 0.0f, &b, &color, 0.0f, 0.0f, &c, &end, 0.0f,
                                 0.0f);
                }
            }
        }
    DAT_009dd104();
}

// The snow drawn, a triangle a flake, two to six pixels wide by how near it
// is; and moved on by the wind
extern "C" void FUN_0060cab0()
{
    if (!DAT_00a308a4 || !DAT_007518d4 || !DAT_00767abc->FUN_00568120() || DAT_00751900 == -1)
        return;
    FUN_0060bb70();
    int view = DAT_009dc90c;
    int width = DAT_007518fc - DAT_007518f8;
    DAT_009dd130(0);
    DAT_009dd108();
    double often = (double)DAT_00751240 * 0.05f;
    double step = 1.0f / often;
    float wind_x = rounded(DAT_00767abc->field_fc * step * 0.025f);
    float wind_y = rounded(DAT_00767abc->field_100 * step * 0.025f);
    float fall = rounded(step * -0.05f);
    Type_005f0a20 color = DAT_00a20430;
    Type_005f0a20 end = DAT_00a20420;
    limit_color(color);
    take_color(color);
    take_color(end);
    float camera_x, camera_y, camera_z;
    FUN_005fc0a0(&camera_x, &camera_y, &camera_z);
    int highest = (int)(camera_z * 1000.0f);
    for (unsigned x = DAT_007518f8; x < (unsigned)DAT_007518fc; x++)
        for (unsigned y = DAT_00751900; y < (unsigned)DAT_00751904; y++) {
            unsigned most = thick(x, y);
            Type_0073b090 *flakes = &DAT_00a202d8[view].field_4[
                DAT_00a20318[view].field_4[(y - DAT_00751900) * width - DAT_007518f8 + x]];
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
                float scale = rounded((double)DAT_009dcd88 / depth);
                float across = rounded(CAMERA_ACROSS(flake->field_0[0], flake->field_0[1]) * scale
                                       + DAT_009dcd1c);
                up = rounded((double)scale * up + DAT_009dcd20);
                // A twentieth of a tile higher, for how large it looks
                double higher = flake->field_0[2] + (double)0.05f;
                scale = rounded(DAT_009dcd88 / CAMERA_DEPTH(flake->field_0[0], flake->field_0[1], higher));
                float higher_up = rounded(CAMERA_UP(flake->field_0[0], flake->field_0[1], higher) * scale);
                scale = rounded(CAMERA_ACROSS(flake->field_0[0], flake->field_0[1]) * scale + DAT_009dcd1c);
                double tall = (double)DAT_009dcd20 + higher_up - up;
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
                    Type_005f12e0 a, b, c;
                    put(a, across, up, depth);
                    put(c, across, size + up, depth);
                    put(b, size + across, up, depth);
                    DAT_009dd16c(&a, &color, 0.0f, 0.0f, &b, &end, 0.0f, 0.0f, &c, &end, 0.0f,
                                 0.0f);
                }
            }
        }
    DAT_009dd104();
}
