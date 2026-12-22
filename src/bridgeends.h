// The corners of the ground at a bridge's ends, for one put on the map at once
// (src/ways.cpp) and for the vehicles that build one (src/bridgework.cpp)
#ifndef E2150_BRIDGEENDS_H
#define E2150_BRIDGEENDS_H

#include <windows.h>
#include "points.h"
#include "position.h"

struct Corner {
    int x, y;
};
#define SET(corner, to_x, to_y) (corner.x = (to_x), corner.y = (to_y))

static __forceinline int least(int a, int b) { return a < b ? a : b; }
static __forceinline int most(int a, int b) { return a > b ? a : b; }

// Those at the end of a bridge one tile wide, that goes across from it or down,
// the way the numbers grow or the other: two as high as the bridge, and two
// under it
static __forceinline void find_ends(int x, int y, int across, int onward, Corner *end,
                                    Corner *under)
{
    if (across) {
        if (onward) {
            SET(end[0], x, y);
            SET(under[0], x + 1, y);
            SET(end[1], x, y + 1);
            SET(under[1], x + 1, y + 1);
        } else {
            SET(end[0], x + 1, y);
            SET(under[0], x, y);
            SET(end[1], x + 1, y + 1);
            SET(under[1], x, y + 1);
        }
    } else {
        if (onward) {
            SET(end[0], x, y);
            SET(under[0], x, y + 1);
            SET(end[1], x + 1, y);
            SET(under[1], x + 1, y + 1);
        } else {
            SET(end[0], x, y + 1);
            SET(under[0], x, y);
            SET(end[1], x + 1, y + 1);
            SET(under[1], x + 1, y);
        }
    }
}

// The same for a pair of tiles beside each other: three corners, the first
// two by either and the third by the one further on
static __forceinline void find_corners(const Type_004127b0 &a, const Type_004127b0 &b, int dx,
                                       int dy, Corner *end, Corner *under)
{
    int ax = a.field_0, ay = a.field_2;
    int bx = b.field_0, by = b.field_2;
    if (absolute(by - ay) == 0) {
        int past = dy > 0 ? 0 : 1;
        SET(end[0], ax, ay + past);
        SET(under[0], ax, ay + 1 - past);
        SET(end[1], bx, by + past);
        SET(under[1], bx, by + 1 - past);
        if (bx > ax) {
            SET(end[2], bx + 1, by + past);
            SET(under[2], bx + 1, by + 1 - past);
        } else {
            SET(end[2], ax + 1, ay + past);
            SET(under[2], ax + 1, ay + 1 - past);
        }
    } else {
        int past = dx > 0 ? 0 : 1;
        SET(end[0], ax + past, ay);
        SET(under[0], ax + 1 - past, ay);
        SET(end[1], bx + past, by);
        SET(under[1], bx + 1 - past, by);
        if (by > ay) {
            SET(end[2], bx + past, by + 1);
            SET(under[2], bx + 1 - past, by + 1);
        } else {
            SET(end[2], ax + past, ay + 1);
            SET(under[2], ax + 1 - past, ay + 1);
        }
    }
}

// Which of the three are by one of the tiles asked for
static __forceinline void find_used(const Type_004127b0 &a, const Type_004127b0 &b, int first,
                                    int second, int *used)
{
    int after = b.field_2 == a.field_2 ? b.field_0 > a.field_0 : b.field_2 > a.field_2;
    used[0] = first;
    if (after) {
        used[1] = first;
        used[2] = 0;
        if (second) {
            used[2] = 1;
            used[1] = 1;
        }
    } else {
        used[2] = first;
        used[1] = 0;
        if (second) {
            used[0] = 1;
            used[1] = 1;
        }
    }
}

// The edges of those used
static __forceinline void find_edges(const Corner *end, const int *used, RECT *around)
{
    around->left = least(least(used[1] ? end[1].x : 0xff, used[0] ? end[0].x : 0xff),
                         used[2] ? end[2].x : 0xff);
    around->right = most(most(used[1] ? end[1].x : 0, used[0] ? end[0].x : 0),
                         used[2] ? end[2].x : 0);
    around->top = least(least(used[1] ? end[1].y : 0xff, used[0] ? end[0].y : 0xff),
                        used[2] ? end[2].y : 0xff);
    around->bottom = most(most(used[1] ? end[1].y : 0, used[0] ? end[0].y : 0),
                          used[2] ? end[2].y : 0);
}

#endif
