// What's drawn over the objects of a view: the bars of those that are selected,
// under the mouse or hit lately, and the mark of the one that's a platoon's
// first; and the checked pictures that show how a backend puts pixels.
#include <windows.h>
#include "game.h"
#include "globals.h"
#include "array.h"
#include "mesh.h"
#include "player.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"

extern "C" Class_00730aec **DAT_009db434;   // the objects in the view,
extern "C" int DAT_009db438;                // and how many
extern "C" Type_00608380 DAT_009dccd0;      // the node's to the map
extern "C" int DAT_009dcd80;                // the direction it faces
extern "C" int DAT_009dcd98;                // its barrel's angle
extern "C" Type_00608380 DAT_009dc800;      // from the map to the camera
extern "C" float DAT_009dcd88;              // pixels to a tile at a depth of 1
extern "C" float DAT_009dcd1c;              // the middle of the screen
extern "C" float DAT_009dcd20;
extern "C" int DAT_00751230;                // depth is compared by the smaller
extern "C" unsigned DAT_00767a50;           // the world's tick
extern "C" void __stdcall FUN_005fc0a0(float *x, float *y, float *z);   // where the camera is

// Settings (src/options.cpp): which bars there are
extern "C" int DAT_009db890;                // the hit points'
extern "C" int DAT_009db88c;                // the shield's
extern "C" int DAT_009db888;                // the electronics'
extern "C" int DAT_009db87c;                // the temperature's
extern "C" int DAT_009db884;                // the ammunition's
extern "C" int DAT_009db880;                // 8 at most (slots 54 and 55)
extern "C" int DAT_009db8e0;                // the mark on others' objects too
extern "C" int DAT_007501c8;                // the bars of what's under the mouse
extern "C" int LSDAT_009fca4c;              // and of what was hit lately,
extern "C" int LSDAT_009fc73c;              // for so many ticks
extern "C" int DAT_009db8d4;                // which way the checked pictures are put, from 1

extern "C" Class_0073ae70 *DAT_009db448;    // the bars' picture
extern "C" Class_0073ae70 *DAT_009db7e8;    // the mark's

#define PIXEL (1 / 64.0f)                   // of the bars' picture

// As near as can be, but over what's this near already
static __forceinline float bar_depth()
{
    return DAT_00751230 ? 0.0015f : 0.5005f;
}

static __forceinline void put_corner(Type_005f12e0 &corner, float x, float y)
{
    corner.field_0[2] = bar_depth();
    corner.field_0[0] = x;
    corner.field_0[1] = y;
}

// A bar around a point: as much of it as part, with a piece of the picture;
// empty: and the rest, with the empty bar's
static __forceinline void draw_bar(float x, float y, float half_width, float half_height, float u_left,
                                   double u_right, float v_top, float v_bottom, double part,
                                   const Type_005f0a20 *color, int empty)
{
    Type_005f12e0 left_top, left_bottom, right_top, right_bottom, part_top, part_bottom;
    double at = (part + part - 1.0f) * half_width + x;
    put_corner(left_top, x - half_width, y - half_height);
    put_corner(left_bottom, x - half_width, y + half_height);
    put_corner(right_top, x + half_width, y - half_height);
    put_corner(right_bottom, x + half_width, y + half_height);
    put_corner(part_top, (float)at, y - half_height);
    put_corner(part_bottom, (float)at, y + half_height);
    float left = (u_left + PIXEL) * DAT_009dd0c0;
    float right = (float)((u_right - PIXEL) * DAT_009dd0c0);
    float top = (v_top + PIXEL) * DAT_009dd0c0;
    float bottom = (v_bottom - PIXEL) * DAT_009dd0c0;
    DAT_009dd16c(&left_top, color, left, bottom, &part_top, color, right, bottom, &left_bottom, color,
                 left, top);
    DAT_009dd16c(&left_bottom, color, left, top, &part_top, color, right, bottom, &part_bottom, color,
                 right, top);
    if (empty) {
        left = DAT_009dd0c0 * (0.5f + PIXEL);
        right = DAT_009dd0c0 * (1.0f - PIXEL);
        top = DAT_009dd0c0 * (0.875f + PIXEL);
        bottom = DAT_009dd0c0 - DAT_009dd0c0 * PIXEL;
        DAT_009dd16c(&part_top, color, left, bottom, &right_top, color, right, bottom, &part_bottom,
                     color, left, top);
        DAT_009dd16c(&part_bottom, color, left, top, &right_top, color, right, bottom, &right_bottom,
                     color, right, top);
    }
}

extern "C" void __stdcall FUN_005d2df0(float x, float y, float half_width, float half_height, float u_left,
                                   float u_right, float v_top, float v_bottom, float part,
                                   const Type_005f0a20 *color, int empty)
{
    draw_bar(x, y, half_width, half_height, u_left, u_right, v_top, v_bottom, part, color, empty);
}

static __forceinline double positive(double value)
{
    return value < 0.0f ? -value : value;
}

// About how long a way is, by its parts along the axes
static __forceinline double length_of(double a, double b, double c)
{
    if (a > c) {
        if (a > b) {
            if (b > c)
                return b * 0.5f + c * 0.25f + a;
            return b * 0.25f + c * 0.5f + a;
        }
        return a * 0.5f + c * 0.25f + b;
    }
    if (c > b) {
        if (b > a)
            return a * 0.25f + b * 0.5f + c;
        return a * 0.5f + b * 0.25f + c;
    }
    return a * 0.25f + c * 0.5f + b;
}

// An object's bars. selected: they shine; hidden: it's nobody's of ours or our
// friends', and has fewer; marked: with the mark
extern "C" void __stdcall FUN_005d1f70(Class_00730aec *object, int selected, int hidden, int marked)
{
    DAT_009dd150(1, 0);
    float alpha;
    if (selected)
        alpha = DAT_009dd0bc;
    else
        alpha = DAT_009dd0bc * 0.5f;
    DAT_009dccd0.field_0[3][3] = 1.0f;
    DAT_009dccd0.field_0[3][0] = object->field_24.field_0 * (1 / 256.0f);
    DAT_009dccd0.field_0[3][1] = object->field_24.field_2 * (1 / 256.0f);
    DAT_009dccd0.field_0[3][2] = (object->field_24.field_4 & 0x1fff) * (1 / 256.0f);
    DAT_009dcd80 = object->field_2a;
    DAT_009dcd98 = 0;
    int tilt = -object->field_2b & 0xff;
    float sine = DAT_00a69d00[object->field_2a], cosine = DAT_00a69900[object->field_2a];
    float tilt_sine = DAT_00a69d00[tilt], tilt_cosine = DAT_00a69900[tilt];
    rotation(DAT_009dccd0, tilt_sine, tilt_cosine, sine, cosine, DAT_00a69d00[object->field_2c],
             DAT_00a69900[object->field_2c], -((double)tilt_sine * cosine), (double)tilt_sine * sine);

    // Where the bars are: the mesh's slot for them, or its middle
    Type_004127b0 place;
    place.field_0 = 0;
    place.field_2 = 0;
    place.field_4 = 0;
    object->field_14->FUN_005f0030(0x2d, 0, &place);
    double along = 0.0f, across = 0.0f, up = 0.0f;
    if ((short)place.field_0 != -0x8000) {
        along = -(short)place.field_2 * (1 / 256.0f);
        across = (short)place.field_0 * (1 / 256.0f);
        up = (short)place.field_4 * (1 / 256.0f);
    }
    const float (*node)[4] = DAT_009dccd0.field_0;
    float map_x = rounded(node[1][0] * across + node[2][0] * up + node[0][0] * along + node[3][0]);
    double sum = node[0][1] * along + node[1][1] * across;
    sum += node[2][1] * up;
    float map_y = rounded(sum + node[3][1]);
    double map_z = node[0][2] * along + node[1][2] * across;
    map_z += node[2][2] * up;
    map_z += node[3][2];
    const float (*camera)[4] = DAT_009dc800.field_0;
    double scale = DAT_009dcd88 / (camera[1][2] * map_y + camera[0][2] * map_x + camera[2][2] * map_z
                                   + camera[3][2]);
    float x = rounded((camera[1][0] * map_y + camera[0][0] * map_x + camera[3][0]) * scale + DAT_009dcd1c);
    float y = rounded((camera[1][1] * map_y + camera[0][1] * map_x + camera[2][1] * map_z + camera[3][1])
                      * scale + DAT_009dcd20);

    // Larger where it's nearer to the camera
    float camera_x, camera_y, camera_z;
    FUN_005fc0a0(&camera_x, &camera_y, &camera_z);
    double away_z = positive(camera_z - DAT_009dccd0.field_0[3][2]);
    double away_y = positive(camera_y - DAT_009dccd0.field_0[3][1]);
    double away_x = positive(camera_x - DAT_009dccd0.field_0[3][0]);
    float away = rounded(length_of(away_x, away_y, away_z) * 0.142857149f);
    DAT_009db448->FUN_005ed240(0, 0x1000);
    DAT_009dd108();
    DAT_009dd150(1, 1);
    double near_by = 1.0f / away;
    Type_005f0a20 color;
    color.field_0[3] = alpha;
    float half_width = rounded(near_by * DAT_009dd038 * 0.1f);
    float half_height = rounded(DAT_009dd034 * 0.005f);
    float tall = rounded(near_by * DAT_009dd034 * 0.1f);
    color.field_0[0] = DAT_009dd0bc;
    color.field_0[1] = DAT_009dd0bc;
    color.field_0[2] = DAT_009dd0bc;
    double high = near_by * DAT_009dd034;
    double lower = high * 0.05f + y;
    y = rounded(high * 0.1f + lower);

    int most = DAT_009db890 ? object->FUN_005463b0_s49() : 0;
    int now = object->GetHP();
    double part = (double)now / most;
    float left = rounded(x - half_width);
    draw_bar(x, y, half_width, half_height, 0, part, 0.5f, 0.625f, part, &color, 1);

    most = DAT_009db88c ? object->FUN_005463b0_s51() : 0;
    now = object->GetShield();
    if (most) {
        part = (double)now / most;
        draw_bar(x, rounded(half_height * 1.5f + y), half_width, half_height, 0, part, 0.625f, 0.75f,
                 part, &color, 1);
    }
    float step = rounded(half_height * 1.5f);
    y = rounded(y - step);

    int charged = DAT_009db888 ? (WORD)object->FUN_005463b0_s57() : 0;
    now = charged - object->GetElectronics();
    if (charged) {
        part = (double)now / charged;
        draw_bar(rounded(x - half_width * 0.5f), y, rounded(half_width * 0.45f), half_height, 0.5f,
                 (part + 1.0f) * 0.5f, 0.75f, 0.875f, part, &color, 1);
    }

    most = DAT_009db87c ? (WORD)object->FUN_005463b0_s55() : 0;
    now = object->GetTemperature();
    if (most) {
        if (now) {
            float part_now = rounded((double)now / most);
            float half = rounded(half_width * 0.5f);
            FUN_005d2df0(half + x, y, half, half_height, 0, part_now * 0.5f, 0.75f, 0.875f, part_now,
                         &color, 0);
        }
        y = rounded(y - step);
    } else if (charged)
        y = rounded(y - step);

    most = DAT_009db884 && !hidden ? (WORD)object->FUN_005463b0_s59() : 0;
    now = object->GetAmmo();
    if (most) {
        if (most < 24)
            most = 24;
        if (now) {
            FUN_005d2df0(x, y, half_width, half_height, 0, now * 0.125f, 0.25f, 0.5f,
                         (float)((double)now / most), &color, 0);
            y = rounded(y - step);
        }
    }

    most = DAT_009db880 && !hidden ? (WORD)object->FUN_005463b0_s53() : 0;
    now = (WORD)object->FUN_005463b0_s52();
    if (most) {
        if (now)
            FUN_005d2df0(x, y, half_width, half_height, 0, now * 0.125f, 0, 0.25f,
                         rounded((double)(WORD)object->FUN_005463b0_s52() / most), &color, 0);
        y = rounded(y - step);
    }

    if (marked && (!hidden | DAT_009db8e0)) {
        object->FUN_005463b0_s52();
        DAT_009db7e8->FUN_005ed240(0, 0x1000);
        float z = 0.0015f;
        if (!DAT_00751230)
            z = 0.5005f;
        DAT_009dd064(left, half_width * 0.5f + left, y, y - tall * 0.5f, 0.3125f, 0.6875f, 0.25f, 0.75f,
                     0xffffffff, z);
    }
    DAT_009dd104();
}

#define IN_PLATOON 0xc00101                 // the kind of what can be in one

// Whether it's the first of its platoon
static __forceinline int is_first(Class_00730aec *object)
{
    if ((object->FUN_00404110() & IN_PLATOON) != IN_PLATOON)
        return 0;
    Class_00733594 *platoon = static_cast<Class_0072b6fc *>(object)->FUN_0040def0();
    return platoon && (platoon->field_114.field_8 ? platoon->field_114.field_4[0].field_0 : 0) == object;
}

// The bars of the view's objects; under_mouse: the one under it
extern "C" void __stdcall FUN_005d6220(Class_00730aec *under_mouse)
{
    for (int i = 0; i < DAT_009db438; i++) {
        Class_0072b6fc *object = static_cast<Class_0072b6fc *>(DAT_009db434[i]);
        int hidden = 1;
        if (object->FUN_00477690()) {
            Class_00730f90 *game = DAT_00767a68;
            Class_00733b90 *player = object->FUN_00477690();
            Class_00733b90 *own = game->FUN_0047e0a0();
            if (player && (bit_of(player) & own->field_20))
                hidden = 0;
        }
        if (object->FUN_0049bd90_s295())
            FUN_005d1f70(object, 1, hidden, is_first(object));
        else if (object == under_mouse && object->FUN_00546c50() && DAT_007501c8)
            FUN_005d1f70(object, 0, hidden, is_first(under_mouse));
        else if (LSDAT_009fca4c && (object->FUN_00404110() & 0x101) == 0x101 && object->FUN_00546c50()
                 && (unsigned)(object->LS_0040e020() + LSDAT_009fc73c) > DAT_00767a50)
            FUN_005d1f70(object, 0, hidden, is_first(object));
    }
}

// A picture of white dots, every other one across and down, drawn between these
// pixels; part, rest: how much of it, and beyond its edges
static __forceinline void draw_dots(int size, float left, float right, float top, float bottom,
                                     float part, float rest)
{
    Class_0073ae70 *texture = FUN_005ecb00(size, size, 1, 0, 0);
    {
        HeldImage image(texture, 0);
        int at = 0;
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++)
                image.pixels[at++] = x & y & 1 ? 0xffffffff : 0xff000000;
    }
    texture->FUN_005ed240(0, 0x1000);
    int way = DAT_009db8d4 - 1;
    DAT_009dd064(DAT_009dd0dc[way] + left, DAT_009dd0e4[way] + right, DAT_009dd0dc[way] + top,
                 DAT_009dd0e4[way] + bottom, DAT_009dd0ec[way] * part, DAT_009dd0f4[way] * part + rest,
                 DAT_009dd0ec[way] * part, DAT_009dd0f4[way] * part + rest, 0xffffffff, NEAREST);
    texture->FUN_005ed2c0();
}

// The checked pictures: as large as they are, a part of one, twice over, and
// a quarter of one
extern "C" void FUN_005d7ed0()
{
    DAT_009dd130(0);
    DAT_009dd064(0, DAT_009dd0e4[DAT_009db8d4] + 100.0f, 0, 100.0f, 0, 1.0f, 0, 1.0f, 0xffffff00, NEAREST);
    draw_dots(32, 0, 32.0f, 0, 32.0f, 1.0f, 1.0f);
    draw_dots(32, 100.0f, 132.0f, 100.0f, 132.0f, 1.0f, 1.0f);
    draw_dots(64, 200.0f, 264.0f, 200.0f, 264.0f, 0.5f, 1.0f);
    draw_dots(64, 400.0f, 528.0f, 200.0f, 328.0f, 0.5f, 2.0f);
    draw_dots(128, 300.0f, 428.0f, 300.0f, 428.0f, 0.25f, 1.0f);
}
