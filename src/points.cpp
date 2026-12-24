// The points from one tile to another (src/points.h)
#include <windows.h>
#include <string.h>
#include "position.h"
#include "points.h"

// MFC's Add
static __forceinline void add(PositionArray *list, WORD x, WORD y)
{
    int index = list->count;
    list->FUN_00416040(index + 1, -1, 1);
    Position *point = &list->elements[index];
    point->x = x;
    point->y = y;
    point->z = 0;
}

// A tile on from another, along the way's longer side or its shorter one
static __forceinline void on(WORD &at, int step)
{
    if (step > 0)
        at++;
    else
        at--;
}

// From one tile to another in steps of about half a tile, each tile once and
// no two that touch at a corner alone. For a width of 2, one more beside each
extern "C" void __stdcall line_tiles(Type_0042cb30 from, Type_0042cb30 to, int width,
                                     PositionArray *list)
{
    int first = 1;
    if (list->count > 0)
        list->count = 0;
    WORD at_x = from.field_0, at_y = from.field_2;
    from.field_0 = from.field_0 * 256 + 0x80;
    from.field_2 = from.field_2 * 256 + 0x80;
    to.field_0 = to.field_0 * 256 + 0x80;
    to.field_2 = to.field_2 * 256 + 0x80;
    WORD x = from.field_0, y = from.field_2;
    int down = absolute(from.field_2 - to.field_2);
    int across = absolute(from.field_0 - to.field_0);
    int length = across < down ? across / 2 + down : down / 2 + across;
    int step_x, step_y;
    if (length > 0) {
        step_x = (to.field_0 - from.field_0) * 128 / length;
        step_y = (to.field_2 - from.field_2) * 128 / length;
    } else {
        step_x = 0;
        step_y = 0;
    }
    int steps = length / 128 + (length % 128 != 0);
    int last = 0;
    if (width == 1) {
        do {
            if (steps == 0) {
                if (at_x == to.field_0 >> 8 && at_y == to.field_2 >> 8 && !first)
                    return;
                last = 1;
            } else
                steps--;
            if (x >> 8 != at_x || y >> 8 != at_y || first) {
                if (x >> 8 != at_x && y >> 8 != at_y) {
                    if (absolute(step_x) > absolute(step_y))
                        on(at_x, step_x);
                    else
                        on(at_y, step_y);
                    add(list, at_x, at_y);
                }
                at_x = x >> 8;
                at_y = y >> 8;
                add(list, at_x, at_y);
                first = 0;
            }
            x += (short)step_x;
            y += (short)step_y;
        } while (!last);
        return;
    }
    first = 1;
    do {
        if (steps == 0) {
            if (at_x == to.field_0 >> 8 && at_y == to.field_2 >> 8 && !first)
                break;
            last = 1;
        } else
            steps--;
        WORD tile_x = x >> 8, tile_y = y >> 8;
        if (tile_x != at_x || tile_y != at_y || first) {
            int count = list->count;
            if (count <= 0 || list->elements[count - 1].x != tile_x
                || list->elements[count - 1].y != tile_y)
                add(list, tile_x, tile_y);
            if (tile_x != at_x && tile_y != at_y) {
                if (absolute(step_x) > absolute(step_y))
                    on(at_x, step_x);
                else
                    on(at_y, step_y);
                add(list, at_x, at_y);
            }
            at_x = tile_x;
            at_y = tile_y;
            if (absolute(step_x) > absolute(step_y))
                on(tile_y, step_y);
            else
                on(tile_x, step_x);
            add(list, tile_x, tile_y);
            first = 0;
        }
        x += (short)step_x;
        y += (short)step_y;
    } while (!last);
    // The last one goes if it isn't by the two before it
    int index = list->count - 1;
    if (index > 1) {
        const Position *point = &list->elements[index];
        if (absolute(point[0].x - point[-1].x) >= 2
            || absolute(point[0].y - point[-1].y) >= 2
            || absolute(point[0].x - point[-2].x) >= 2
            || absolute(point[0].y - point[-2].y) >= 2) {
            int move = list->count - index - 1;
            if (move)
                memcpy(&list->elements[index], &list->elements[index + 1],
                       move * sizeof(Position));
            list->count--;
        }
    }
}
