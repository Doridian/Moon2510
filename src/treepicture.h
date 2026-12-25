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

extern "C" DWORD g_world_tick;          // the time of day

// The ticks what it's drawn for has, and has left
static __forceinline int ticks(const Puff *puff) { return puff->ticks; }
static __forceinline int ticks_left(const Puff *puff) { return puff->ticks_left; }
static __forceinline int ticks(const TimedEffect *effect) { return effect->all_ticks; }
static __forceinline int ticks_left(const TimedEffect *effect) { return effect->ticks_left; }

// Which picture it shows, and how far through them it is: by those ticks, or
// by the clock, when there may be nothing it's drawn for
template <class T>
static __forceinline int frame_of(const TreeMesh *tree, const T *drawn_for, float &part)
{
    if (!tree->ticks_per_frame) {
        int whole = ticks(drawn_for);
        int done = whole - ticks_left(drawn_for);
        if (done == 0)
            done = 1;
        part = rounded((double)done / whole);
        return tree->frame_count * done / whole + tree->first_frame;
    }
    int whole = tree->frame_count;
    int done = g_world_tick / tree->ticks_per_frame % (unsigned)whole;
    part = rounded((double)done / whole);
    return tree->first_frame + done;
}

// How foggy it is where the node is
static __forceinline float node_fog()
{
    int y = (int)g_node_to_map.rows[3][1];
    int x = (int)g_node_to_map.rows[3][0];
    if (x > g_drawn_right)
        x = g_drawn_right;
    if (y > g_drawn_bottom)
        y = g_drawn_bottom;
    if (x < g_drawn_left)
        x = g_drawn_left;
    if (y < g_drawn_top)
        y = g_drawn_top;
    return g_cell_looks.elements[(y - g_drawn_top) * g_drawn_row_length - g_drawn_left + x].fog;
}

// How big it is, by its size at the start and at the end
#define SIZE(which)                                                             \
    ((double)size2[which] * part + (double)size[which] * rest)

// The node's rows, times a place's part along them
#define NODE(row, axis, by) ((double)g_node_to_map.rows[row][axis] * (by))
#define PLACE(axis) g_node_to_map.rows[3][axis]

// The corners brought nearer
static __forceinline void bring_nearer(const TreeMesh *tree, ScreenPoint *corners)
{
    double nearer = -((double)g_depth_step * tree->size_extra);
    corners[0].parts[2] = (float)(corners[0].parts[2] + nearer);
    corners[1].parts[2] = (float)(corners[1].parts[2] + nearer);
    corners[2].parts[2] = (float)(corners[2].parts[2] + nearer);
    corners[3].parts[2] = (float)(corners[3].parts[2] + nearer);
}

// The rectangle's two triangles
static __forceinline void draw_corners(const TreeMesh *tree, ScreenPoint *corners,
                                       const Colour *color, float left, float top,
                                       float right, float bottom, float fog)
{
    g_write_depth(0);
    g_draw_coloured_triangle(&corners[0], color, left, bottom, fog, &corners[2], color, right, bottom, fog,
                             &corners[1], color, left, top, fog);
    g_draw_coloured_triangle(&corners[1], color, left, top, fog, &corners[2], color, right, bottom, fog,
                             &corners[3], color, right, top, fog);
    g_write_depth(1);
    if (tree->additive)
        g_blend_off();
}

// Where the picture is in the texture
#define PICTURE                                                                 \
    int column = frame % columns, row = frame / columns;                        \
    double width = (double)g_texture_scale * column_width;                      \
    double height = (double)g_texture_scale * row_height;                       \
    float left = rounded(column * width), top = rounded(row * height);          \
    float right = rounded(left + width), bottom = rounded(top + height)

#endif
