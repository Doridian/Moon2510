// The rows of the ground a rectangle drawn with the mouse covers, as the camera
// turns it (src/spans.h).
#include <windows.h>
#include <stdlib.h>
#include "angles.h"
#include "points.h"
#include "position.h"
#include "spans.h"

extern "C" PositionArray g_side_points;     // the points of a side
extern "C" BYTE g_side_points_static;
extern "C" void __cdecl destruct_side_points();


static __forceinline void keep_within(Position &tile, const RECT *edges)
{
    if (tile.x < edges->left)
        tile.x = (WORD)edges->left;
    else if (tile.x >= edges->right)
        tile.x = (WORD)edges->right - 1;
    if (tile.y < edges->top)
        tile.y = (WORD)edges->top;
    else if (tile.y >= edges->bottom)
        tile.y = (WORD)edges->bottom - 1;
}

// A position to its tile
static __forceinline void to_tile(Position &position)
{
    position.x = position.x >> 8;
    position.y = position.y >> 8;
}

extern "C" void __stdcall rows_of_rectangle(const RECT *edges, short x1, short y1, short x2, short y2,
                                            int camera, Span *rows)
{
    Position first(0, 0, 0);
    Position second(0, 0, 0);
    Position last(0, 0, 0);
    Position fourth(0, 0, 0);
    if (!(g_side_points_static & 1)) {
        g_side_points_static |= 1;
        construct_array(&g_side_points);
        atexit(destruct_side_points);
    }
    if (g_side_points.count > 0)
        g_side_points.count = 0;
    memset(rows, 0xff, 256 * sizeof *rows);

    first.x = (x1 << 8) + 0x80;
    first.y = (y1 << 8) + 0x80;
    last.x = (x2 << 8) + 0x80;
    last.y = (y2 << 8) + 0x80;
    int way_x = last.x - first.x;
    int way_y = last.y - first.y;
    WORD middle_x = way_x / 2 + first.x;
    WORD middle_y = way_y / 2 + first.y;
    // the other two corners are the first turned about the middle, one way and
    // the other
    BYTE angle = (camera - angle_of(way_x, way_y) - 0x40) * 2;
    BYTE opposite = angle + 0x80;
    int x = first.x - middle_x;
    int y = first.y - middle_y;
    second.x = (WORD)(int)(g_cosines[angle] * x - g_sines[angle] * y + middle_x);
    second.y = (WORD)(int)(g_cosines[angle] * y + g_sines[angle] * x + middle_y);
    fourth.x
        = (WORD)(int)(g_cosines[opposite] * x - g_sines[opposite] * y + middle_x);
    fourth.y
        = (WORD)(int)(g_cosines[opposite] * y + g_sines[opposite] * x + middle_y);
    to_tile(first);
    to_tile(second);
    to_tile(last);
    to_tile(fourth);
    keep_within(first, edges);
    keep_within(second, edges);
    keep_within(last, edges);
    keep_within(fourth, edges);

    for (int side = 0; side < 4; side++) {
        if (g_side_points.count > 0)
            g_side_points.count = 0;
        switch (side) {
        case 0:
            line_tiles(by_value(first), by_value(second), 1, &g_side_points);
            break;
        case 1:
            line_tiles(by_value(second), by_value(last), 1, &g_side_points);
            break;
        case 2:
            line_tiles(by_value(last), by_value(fourth), 1, &g_side_points);
            break;
        case 3:
            line_tiles(by_value(fourth), by_value(first), 1, &g_side_points);
            break;
        }
        for (int i = 0; i < g_side_points.count; i++) {
            Span *row = &rows[g_side_points.elements[i].y];
            if (row->first == -1) {
                row->first = g_side_points.elements[i].x;
                rows[g_side_points.elements[i].y].last = g_side_points.elements[i].x;
            } else if (g_side_points.elements[i].x < row->first) {
                row->first = g_side_points.elements[i].x;
            } else if (g_side_points.elements[i].x > row->last) {
                row->last = g_side_points.elements[i].x;
            }
        }
    }
    if (g_side_points.count > 0)
        g_side_points.count = 0;
}
