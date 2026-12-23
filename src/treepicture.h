// A tree's picture, as its effects draw it (src/treedraw.cpp, src/treesprites.cpp):
// which of its texture's it is now, its size, the fog, and its rectangle.
#ifndef E2150_TREEPICTURE_H
#define E2150_TREEPICTURE_H

#include "effects.h"
#include "mesh.h"
#include "objects.h"
#include "renderer.h"
#include "scene.h"
#include "terrain.h"

extern "C" DWORD DAT_00767a50;          // the time of day

// The ticks what it's drawn for has, and has left
static __forceinline int ticks(const Type_00545c30 *puff) { return puff->field_e; }
static __forceinline int ticks_left(const Type_00545c30 *puff) { return puff->field_c; }
static __forceinline int ticks(const Class_0072eabc *effect) { return effect->field_6c; }
static __forceinline int ticks_left(const Class_0072eabc *effect) { return effect->field_68; }

// Which picture it shows, and how far through them it is: by those ticks, or
// by the clock, when there may be nothing it's drawn for
template <class T>
static __forceinline int frame_of(const Class_0073acf0 *tree, const T *drawn_for, float &part)
{
    if (!tree->field_388) {
        int whole = ticks(drawn_for);
        int done = whole - ticks_left(drawn_for);
        if (done == 0)
            done = 1;
        part = rounded((double)done / whole);
        return tree->field_37c * done / whole + tree->field_378;
    }
    int whole = tree->field_37c;
    int done = DAT_00767a50 / tree->field_388 % (unsigned)whole;
    part = rounded((double)done / whole);
    return tree->field_378 + done;
}

// How foggy it is where the node is
static __forceinline float node_fog()
{
    int y = (int)DAT_009dccd0.field_0[3][1];
    int x = (int)DAT_009dccd0.field_0[3][0];
    if (x > DAT_007518fc)
        x = DAT_007518fc;
    if (y > DAT_00751904)
        y = DAT_00751904;
    if (x < DAT_007518f8)
        x = DAT_007518f8;
    if (y < DAT_00751900)
        y = DAT_00751900;
    return DAT_00a20408.field_4[(y - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + x].field_14;
}

// How big it is, by its size at the start and at the end
#define SIZE(which)                                                             \
    ((double)field_3a4[which] * part + (double)field_394[which] * rest)

// The node's rows, times a place's part along them
#define NODE(row, axis, by) ((double)DAT_009dccd0.field_0[row][axis] * (by))
#define PLACE(axis) DAT_009dccd0.field_0[3][axis]

// The corners brought nearer
static __forceinline void bring_nearer(const Class_0073acf0 *tree, Type_005f12e0 *corners)
{
    double nearer = -((double)DAT_009dc8bc * tree->field_3b4);
    corners[0].field_0[2] = (float)(corners[0].field_0[2] + nearer);
    corners[1].field_0[2] = (float)(corners[1].field_0[2] + nearer);
    corners[2].field_0[2] = (float)(corners[2].field_0[2] + nearer);
    corners[3].field_0[2] = (float)(corners[3].field_0[2] + nearer);
}

// The rectangle's two triangles
static __forceinline void draw_corners(const Class_0073acf0 *tree, Type_005f12e0 *corners,
                                       const Type_005f0a20 *color, float left, float top,
                                       float right, float bottom, float fog)
{
    DAT_009dd110(0);
    DAT_009dd170(&corners[0], color, left, bottom, fog, &corners[2], color, right, bottom, fog,
                 &corners[1], color, left, top, fog);
    DAT_009dd170(&corners[1], color, left, top, fog, &corners[2], color, right, bottom, fog,
                 &corners[3], color, right, top, fog);
    DAT_009dd110(1);
    if (tree->field_3c0)
        DAT_009dd104();
}

// Where the picture is in the texture
#define PICTURE                                                                 \
    int column = frame % field_380, row = frame / field_380;                    \
    double width = (double)DAT_009dd0c0 * field_38c;                            \
    double height = (double)DAT_009dd0c0 * field_390;                           \
    float left = rounded(column * width), top = rounded(row * height);          \
    float right = rounded(left + width), bottom = rounded(top + height)

#endif
