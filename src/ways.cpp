// The bridges and the tunnels: whether one can be begun at a tile, the ways
// their points are laid from one tile to another (src/points.h), and one put
// on the map at once. A bridge is parts of the kind Scenery, each on a
// tile of the ground's kind 5; the builders put it down part by part
// (src/builder.cpp).
#include <windows.h>
#include "bridgeends.h"
#include "builder.h"
#include "effects.h"
#include "params.h"
#include "player.h"
#include "points.h"
#include "vehicle.h"

extern "C" Level *g_current_level;              // the current level
extern "C" WORD g_ground_height[256][256];      // the ground's height, by a tile's corner
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it
extern "C" WORD DAT_0097c8b8[256][256];         // the tunnels', 0x200 more where there's none
extern "C" BYTE DAT_007b00a0[256][256];         // by tile the tunnels' look; 'A' where none
                                                // can be dug
// How much a bridge's height may differ from the ground's it meets
extern "C" int DAT_00749418;

// A tile of the map view drawn again (src/player.cpp)
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);
// The bridge's part on a tile, held; what was in the slot is let go of
extern "C" void __stdcall bridge_part_at(int x, int y, int layer, Scenery **part);

// The kinds of ground, by the tile's low four bits: a bridge's
const int BRIDGE = 5;

// The kinds a bridge can end on: the dry ones (0 to 4 and 7), and with the
// shore's
#define IS_DRY(kind)                                                                              \
    ((kind) == 0 || (kind) == 2 || (kind) == 1 || (kind) == 3 || (kind) == 4 || (kind) == 7)
#define IS_GROUND(kind) (IS_DRY(kind) || (kind) == 11 || (kind) == 12)

const DWORD TAKEN = 0x7000;                     // what stands on it on the surface
const DWORD TUNNEL = 0x80000;

// --- where a bridge can begin -----------------------------------------------

// Whether a bridge two tiles wide can begin at a tile, with one of those beside it
int __stdcall FUN_004402b0(int x, int y, int layer)
{
    if (layer)
        return 0;
    if (can_begin_bridge(x, y, 0)) {
        if (can_begin_bridge(x - 1, y, 0))
            return 1;
        if (can_begin_bridge(x + 1, y, 0))
            return 1;
    }
    if (can_begin_bridge(x, y, 1)) {
        if (can_begin_bridge(x - 1, y, 1))
            return 1;
        if (can_begin_bridge(x + 1, y, 1))
            return 1;
    }
    if (can_begin_bridge(x, y, 2)) {
        if (can_begin_bridge(x, y - 1, 2))
            return 1;
        if (can_begin_bridge(x, y + 1, 2))
            return 1;
    }
    if (can_begin_bridge(x, y, 3)) {
        if (can_begin_bridge(x, y - 1, 3))
            return 1;
        if (can_begin_bridge(x, y + 1, 3))
            return 1;
    }
    return 0;
}

// The same for one tile wide, to any side
int __stdcall FUN_004403e0(int x, int y, int layer)
{
    if (layer)
        return 0;
    if (can_begin_bridge(x, y, 0))
        return 1;
    if (can_begin_bridge(x, y, 1))
        return 1;
    if (can_begin_bridge(x, y, 2))
        return 1;
    return can_begin_bridge(x, y, 3) != 0;
}

// Whether one can begin at a tile and go on to a side: 0 and 1 down and up
// the rows, 2 and 3 right and left. From another bridge's end, to a tile with
// water, lower ground or a bridge as high; from the ground, with dry ground
// behind it
int __stdcall can_begin_bridge(int x, int y, int side)
{
    DWORD cell = g_tiles[y][x];
    int kind = cell & 15;
    if (!IS_GROUND(kind)) {
        if (kind == BRIDGE) {
            Scenery *part = 0;
            bridge_part_at(x, y, 0, &part);
            if (part) {
                int height = part->position.z;
                int next, next_height;
                int to_x, to_y;
                switch (side) {
                case 0:
                    next = g_tiles[y + 1][x] & 15;
                    next_height = g_ground_height[y + 1][x];
                    to_x = x;
                    to_y = y + 1;
                    break;
                case 1:
                    next = g_tiles[y - 1][x] & 15;
                    next_height = g_ground_height[y - 1][x];
                    to_x = x;
                    to_y = y - 1;
                    break;
                case 2:
                    next = g_tiles[y][x + 1] & 15;
                    next_height = g_ground_height[y][x + 1];
                    to_x = x + 1;
                    to_y = y;
                    break;
                case 3:
                    next = g_tiles[y][x - 1] & 15;
                    next_height = g_ground_height[y][x - 1];
                    to_x = x - 1;
                    to_y = y;
                    break;
                default:
                    let_go(part);
                    return 0;
                }
                if (DAT_0073a894 & 1 << next || next == 6) {
                    if (!(g_tiles[to_y][to_x] & TAKEN)) {
                        let_go(part);
                        return 1;
                    }
                } else if (next == BRIDGE) {
                    bridge_part_at(to_x, to_y, 0, &part);
                    if (!part)
                        return 0;
                    if (part->position.z == height) {
                        let_go(part);
                        return 1;
                    }
                } else if (next_height < height && !(g_tiles[to_y][to_x] & TAKEN)) {
                    let_go(part);
                    return 1;
                }
                let_go(part);
            }
        }
        return 0;
    }
    if (cell & TAKEN)
        return 0;
    int height = g_ground_height[y][x];
    int next, next_height;
    DWORD taken;
    switch (side) {
    case 0:
        next = g_tiles[y + 1][x];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = g_ground_height[y + 1][x];
        break;
    case 1:
        next = g_tiles[y - 1][x];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = g_ground_height[y - 1][x];
        break;
    case 2:
        next = g_tiles[y][x + 1];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = g_ground_height[y][x + 1];
        break;
    case 3:
        next = g_tiles[y][x - 1];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = g_ground_height[y][x - 1];
        break;
    default:
        return 0;
    }
    if (taken)
        return 0;
    if (!(DAT_0073a894 & 1 << next) && next != 6) {
        if (next != 11 && next != 12)
            return 0;
        if (next_height >= height)
            return 0;
    }
    int behind;
    switch (side) {
    case 0:
        behind = g_tiles[y - 1][x] & 15;
        break;
    case 1:
        behind = g_tiles[y + 1][x] & 15;
        break;
    case 2:
        behind = g_tiles[y][x - 1] & 15;
        break;
    case 3:
        behind = g_tiles[y][x + 1] & 15;
        break;
    }
    if (IS_DRY(behind))
        return 1;
    return 0;
}

// --- the ground's height at its ends ----------------------------------------

// The ground's height by a tile's corner
#define GROUND g_ground_height

// Behind the end of a bridge two wide, at a tile and the one beside it: the
// mean of the three corners there; and ahead of it, the same a tile on. The
// bridge goes by dx and dy
void __stdcall FUN_004417b0(int x, int y, int beside_x, int beside_y, int dx, int dy, int *behind,
                            int *ahead)
{
    if (absolute(beside_y - y) == 0) {
        if (dy > 0) {
            if (beside_x > x) {
                *behind = (GROUND[y][x] + GROUND[beside_y][beside_x + 1]
                           + GROUND[beside_y][beside_x]) / 3;
                *ahead = (GROUND[beside_y - 1][beside_x] + GROUND[beside_y - 1][beside_x + 1]
                          + GROUND[y - 1][x]) / 3;
            } else {
                *behind = (GROUND[beside_y][beside_x] + GROUND[y][x + 1] + GROUND[y][x]) / 3;
                *ahead = (GROUND[beside_y - 1][beside_x] + GROUND[y - 1][x]
                          + GROUND[y - 1][x + 1]) / 3;
            }
        } else {
            if (beside_x > x) {
                *behind = (GROUND[beside_y + 1][beside_x] + GROUND[beside_y + 1][beside_x + 1]
                           + GROUND[y + 1][x]) / 3;
                *ahead = (GROUND[beside_y + 2][beside_x] + GROUND[beside_y + 2][beside_x + 1]
                          + GROUND[y + 2][x]) / 3;
            } else {
                *behind = (GROUND[beside_y + 1][beside_x] + GROUND[y + 1][x]
                           + GROUND[y + 1][x + 1]) / 3;
                *ahead = (GROUND[beside_y + 2][beside_x] + GROUND[y + 2][x]
                          + GROUND[y + 2][x + 1]) / 3;
            }
        }
    } else {
        if (dx > 0) {
            if (beside_y > y) {
                *behind = (GROUND[beside_y + 1][beside_x] + GROUND[y][x]
                           + GROUND[beside_y][beside_x]) / 3;
                *ahead = (GROUND[beside_y + 1][beside_x - 1] + GROUND[beside_y][beside_x - 1]
                          + GROUND[y][x - 1]) / 3;
            } else {
                *behind = (GROUND[y + 1][x] + GROUND[y][x] + GROUND[beside_y][beside_x]) / 3;
                *ahead = (GROUND[y + 1][x - 1] + GROUND[beside_y][beside_x - 1]
                          + GROUND[y][x - 1]) / 3;
            }
        } else {
            if (beside_y > y) {
                *behind = (GROUND[beside_y + 1][beside_x + 1] + GROUND[beside_y][beside_x + 1]
                           + GROUND[y][x + 1]) / 3;
                *ahead = (GROUND[beside_y][beside_x + 2] + GROUND[beside_y + 1][beside_x + 2]
                          + GROUND[y][x + 2]) / 3;
            } else {
                *behind = (GROUND[beside_y][beside_x + 1] + GROUND[y + 1][x + 1]
                           + GROUND[y][x + 1]) / 3;
                *ahead = (GROUND[beside_y][beside_x + 2] + GROUND[y][x + 2]
                          + GROUND[y + 1][x + 2]) / 3;
            }
        }
    }
}

// The same for a bridge one wide: the means of two corners
void __stdcall FUN_00441b50(int x, int y, int dx, int dy, int *behind, int *ahead)
{
    if (absolute(dx) > absolute(dy)) {
        if (dx > 0) {
            *behind = (GROUND[y + 1][x] + GROUND[y][x]) / 2;
            *ahead = (GROUND[y + 1][x - 1] + GROUND[y][x - 1]) / 2;
        } else {
            *behind = (GROUND[y][x + 1] + GROUND[y + 1][x + 1]) / 2;
            *ahead = (GROUND[y][x + 2] + GROUND[y + 1][x + 2]) / 2;
        }
    } else {
        if (dy > 0) {
            *behind = (GROUND[y][x + 1] + GROUND[y][x]) / 2;
            *ahead = (GROUND[y - 1][x] + GROUND[y - 1][x + 1]) / 2;
        } else {
            *behind = (GROUND[y + 1][x] + GROUND[y + 1][x + 1]) / 2;
            *ahead = (GROUND[y + 2][x] + GROUND[y + 2][x + 1]) / 2;
        }
    }
}

// The height a bridge ends with, that comes by `height` from where the ground
// ahead of it was `other`: as it is, or for one that didn't begin on a bridge
// one between the two ends' if need be. Returns 1 if it can end there, else 0
#define MEET(height, other, on_bridge, behind, ahead, out)                                        \
    if (on_bridge) {                                                                              \
        if (absolute(height - ahead) >= DAT_00749418)                                             \
            return 0;                                                                             \
        *out = height;                                                                            \
        return 1;                                                                                 \
    }                                                                                             \
    if (absolute(other - ahead) >= DAT_00749418 * 2)                                              \
        return 0;                                                                                 \
    if (height < other && behind < ahead) {                                                       \
        int middle = (height < behind ? behind : height) + 0x40;                                  \
        *out = middle;                                                                            \
        if (absolute(middle - other) < DAT_00749418 && absolute(middle - ahead) < DAT_00749418)   \
            return 1;                                                                             \
    }                                                                                             \
    if (height > behind) {                                                                        \
        if (absolute(height - ahead) < DAT_00749418) {                                            \
            *out = height;                                                                        \
            return 1;                                                                             \
        }                                                                                         \
        *out = (ahead + other) / 2;                                                               \
        return 1;                                                                                 \
    }                                                                                             \
    if (absolute(behind - other) < DAT_00749418) {                                                \
        *out = behind;                                                                            \
        return 1;                                                                                 \
    }                                                                                             \
    *out = (ahead + other) / 2;                                                                   \
    return 1;

// Whether a bridge two wide can end at a tile and the one beside it: both on
// free ground, with dry ground a tile on
int __stdcall FUN_00441cc0(int x, int y, int beside_x, int beside_y, int dx, int dy, int on_bridge,
                           int height, int other, int *out)
{
    int kind, beside;
    if (g_tiles[y][x] & TAKEN || (kind = g_tiles[y][x] & 15) == BRIDGE)
        return 0;
    if (g_tiles[beside_y][beside_x] & TAKEN
        || (beside = g_tiles[beside_y][beside_x] & 15) == BRIDGE)
        return 0;
    if (!IS_GROUND(kind))
        return 0;
    if (!IS_GROUND(beside))
        return 0;
    if (absolute(y - beside_y) == 0) {
        if (dy <= 0) {
            kind = g_tiles[y - 1][x] & 15;
            beside = g_tiles[beside_y - 1][beside_x] & 15;
        } else {
            kind = g_tiles[y + 1][x] & 15;
            beside = g_tiles[beside_y + 1][beside_x] & 15;
        }
    } else {
        if (dx <= 0) {
            kind = g_tiles[y][x - 1] & 15;
            beside = g_tiles[beside_y][beside_x - 1] & 15;
        } else {
            kind = g_tiles[y][x + 1] & 15;
            beside = g_tiles[beside_y][beside_x + 1] & 15;
        }
    }
    if (!IS_DRY(kind) || !IS_DRY(beside))
        return 0;
    int behind, ahead;
    FUN_004417b0(x, y, beside_x, beside_y, -dx, -dy, &behind, &ahead);
    MEET(height, other, on_bridge, behind, ahead, out)
}

// The same for one a tile wide
int __stdcall FUN_00441f90(int x, int y, int dx, int dy, int on_bridge, int height, int other,
                           int *out)
{
    int kind;
    if (g_tiles[y][x] & TAKEN || (kind = g_tiles[y][x] & 15) == BRIDGE)
        return 0;
    if (!IS_GROUND(kind))
        return 0;
    if (absolute(dx) > absolute(dy)) {
        if (dx <= 0)
            kind = g_tiles[y][x - 1] & 15;
        else
            kind = g_tiles[y][x + 1] & 15;
    } else {
        if (dy <= 0)
            kind = g_tiles[y - 1][x] & 15;
        else
            kind = g_tiles[y + 1][x] & 15;
    }
    if (!IS_DRY(kind))
        return 0;
    int behind, ahead;
    FUN_00441b50(x, y, -dx, -dy, &behind, &ahead);
    MEET(height, other, on_bridge, behind, ahead, out)
}

// --- a bridge's way ---------------------------------------------------------

extern "C" void *__cdecl FUN_0071eb10(void *to, const void *from, unsigned size); // memmove

// The points' tiles taken by one another's
static __forceinline void swap_tiles(PositionArray *list, int a, int b)
{
    WORD x = list->elements[a].x;
    list->elements[a].x = list->elements[b].x;
    list->elements[b].x = x;
    WORD y = list->elements[a].y;
    list->elements[a].y = list->elements[b].y;
    list->elements[b].y = y;
}

// MFC's InsertAt of one point, inline
static __forceinline void insert_point(PositionArray *list, int index, WORD x, WORD y, WORD kind)
{
    if (index < list->count) {
        int old = list->count;
        list->FUN_00416040(old + 1, -1, 1);
        FUN_0071eb10(&list->elements[index + 1], &list->elements[index],
                (old - index) * sizeof *list->elements);
        Position *point = &list->elements[index];
        memset((void *)point, 0, sizeof *point);
        point->x = 0;
        point->y = 0;
        point->z = 0;
    } else {
        list->FUN_00416040(index + 1, -1, 1);
    }
    list->elements[index].x = x;
    list->elements[index].y = y;
    list->elements[index].z = kind;
}

// Neither beside the other nor over it
#define APART(a, b)                                                                               \
    (absolute((a).x - (b).x) != 0 && absolute((a).y - (b).y) != 0)

// The points of a bridge two tiles wide, a pair of them for each step
int __stdcall FUN_00440820(Type_0042cb30 from, Type_0042cb30 to, PositionArray *list, int *out)
{
    if (from.field_4 || to.field_4)
        return 0;
    line_tiles(from, to, 2, list);
    int count = list->count;
    int i;
    if (count < 2) {
        if (count == 1)
            list->elements[0].z = 0;
        return 0;
    }
    if (count == 2) {
        int x = list->elements[0].x;
        int y = list->elements[0].y;
        int other_x = list->elements[1].x;
        int other_y = list->elements[1].y;
        if (absolute(y - other_y) == 0) {
            if (can_begin_bridge(x, y, 0) && can_begin_bridge(other_x, other_y, 0)
                || can_begin_bridge(x, y, 1) && can_begin_bridge(other_x, other_y, 1)) {
                list->elements[0].z = 2;
                list->elements[1].z = 2;
                return 1;
            }
        } else {
            if (absolute(x - other_x) != 0) {
                list->elements[0].z = 0;
                list->elements[1].z = 0;
                return 0;
            }
            if (can_begin_bridge(x, y, 2) && can_begin_bridge(other_x, other_y, 2)
                || can_begin_bridge(x, y, 3) && can_begin_bridge(other_x, other_y, 3)) {
                list->elements[0].z = 2;
                list->elements[1].z = 2;
                return 1;
            }
        }
        list->elements[0].z = 0;
        list->elements[1].z = 0;
        return 0;
    }
    int dx = to.field_0 - from.field_0;
    int dy = to.field_2 - from.field_2;
    // Which goes with the first at its beginning: the second, or the one after
    int second = 2;
    int begins[2];
    begins[1] = 0;
    begins[0] = 0;
    for (int which = 0; which < 2; which++) {
        int can = 0;
        Position *points = list->elements;
        int x = points[0].x;
        int y = points[0].y;
        int other_x, other_y;
        if (which == 0) {
            other_x = points[1].x;
            other_y = points[1].y;
        } else {
            second = 2;
            other_x = points[2].x;
            other_y = points[2].y;
            if (absolute(other_x - x) != 0 && absolute(other_y - y) != 0 && count > 3) {
                second = 3;
                other_x = points[3].x;
                other_y = points[3].y;
                if (absolute(other_x - x) != 0 && absolute(other_y - y) != 0) {
                    begins[1] = 0;
                    break;
                }
            }
        }
        if (absolute(y - other_y) == 0) {
            if (dy > 0) {
                if (can_begin_bridge(x, y, 0) && can_begin_bridge(other_x, other_y, 0))
                    can = 1;
            } else {
                if (can_begin_bridge(x, y, 1) && can_begin_bridge(other_x, other_y, 1))
                    can = 1;
            }
        } else {
            if (absolute(x - other_x) != 0) {
                for (i = 0; i < count; i++)
                    list->elements[i].z = 0;
                return 0;
            }
            if (dx > 0) {
                if (can_begin_bridge(x, y, 2) && can_begin_bridge(other_x, other_y, 2))
                    can = 1;
            } else {
                if (can_begin_bridge(x, y, 3) && can_begin_bridge(other_x, other_y, 3))
                    can = 1;
            }
        }
        begins[which] = can;
    }
    if (!begins[0]) {
        if (!begins[1]) {
            for (i = 0; i < count; i++)
                list->elements[i].z = 0;
            return 0;
        }
        swap_tiles(list, second, 1);
    } else if (begins[1]) {
        if (absolute(list->elements[second].x - list->elements[0].x) == 0
                && absolute(dx) > absolute(dy)
            || absolute(list->elements[second].y - list->elements[0].y) == 0
                && absolute(dy) > absolute(dx))
            swap_tiles(list, second, 1);
    }
    Position *first = list->elements;
    int first_height, other, on_bridge;
    int first_on = (g_tiles[first[0].y][first[0].x] & 15) == BRIDGE;
    if (first_on || (g_tiles[first[1].y][first[1].x] & 15) == BRIDGE) {
        on_bridge = 1;
        Scenery *part = 0;
        if (first_on)
            bridge_part_at(first[0].x, first[0].y, 0, &part);
        else
            bridge_part_at(first[1].x, first[1].y, 0, &part);
        if (!part)
            return 0;
        other = first_height = part->position.z;
        let_go(part);
    } else {
        on_bridge = 0;
        FUN_004417b0(first[0].x, first[0].y, first[1].x, first[1].y,
                     dx, dy, &first_height, &other);
    }
    int raised = -1;
    int stopped = 0;
    int ended = 0;
    int height = first_height;
    list->elements[0].z = 2;
    list->elements[1].z = 2;
    for (i = 2; i < count; i++) {
        if (stopped) {
            list->elements[i].z = 0;
            continue;
        }
        if (i < count - 1 && !APART(list->elements[i], list->elements[i + 1])) {
            if (FUN_00441cc0(list->elements[i].x, list->elements[i].y,
                             list->elements[i + 1].x, list->elements[i + 1].y, dx, dy,
                             on_bridge, height, other, out)) {
                ended = 1;
            } else if (i < count - 2 && !APART(list->elements[i], list->elements[i + 2])) {
                if (FUN_00441cc0(list->elements[i].x, list->elements[i].y,
                                 list->elements[i + 2].x, list->elements[i + 2].y, dx,
                                 dy, on_bridge, height, other, out)) {
                    ended = 1;
                    swap_tiles(list, i + 2, i + 1);
                }
            }
            if (ended) {
                if (i < count - 2) {
                    // The one after them put before them if they're past it
                    int past = 0;
                    Position *points = list->elements;
                    WORD y = points[i + 2].y;
                    if (dy > 0) {
                        if (y <= points[i].y || y <= points[i + 1].y)
                            past = 1;
                    } else {
                        if (y >= points[i].y || y >= points[i + 1].y)
                            past = 1;
                    }
                    WORD x = points[i + 2].x;
                    int past_x = 0;
                    if (dx > 0) {
                        if (x <= points[i].x || x <= points[i + 1].x)
                            past_x = 1;
                    } else {
                        if (x >= points[i].x || x >= points[i + 1].x)
                            past_x = 1;
                    }
                    if (past_x && past) {
                        list->remove_at(i + 2);
                        insert_point(list, i, x, y, 1);
                        i++;
                    }
                }
                list->elements[i].z = 2;
                stopped = 1;
                list->elements[i + 1].z = 2;
                i++;
                continue;
            }
        }
        Position *point = &list->elements[i];
        DWORD cell = g_tiles[point->y][point->x];
        if ((cell & 15) == BRIDGE) {
            if (!on_bridge) {
                stopped = 1;
                point->z = 0;
            } else {
                Scenery *part = 0;
                bridge_part_at(point->x, point->y, 0, &part);
                if (!part || part->position.z != height) {
                    stopped = 1;
                    list->elements[i].z = 0;
                } else {
                    list->elements[i].z = 1;
                }
                let_go(part);
            }
            continue;
        }
        if (!(cell & TAKEN)) {
            int ground = GROUND[point->y][point->x];
            if (ground < height) {
                if (ground > height - 0x200) {
                    point->z = 1;
                    continue;
                }
            } else if (!on_bridge && absolute(ground - other) < DAT_00749418 - 0x10) {
                height = ground + 0x10;
                if (raised == -1)
                    raised = i;
                point->z = 1;
                continue;
            }
        }
        stopped = 1;
        point->z = 0;
    }
    if (ended)
        return 1;
    if (raised != -1)
        for (i = raised; i < count; i++)
            list->elements[i].z = 0;
    *out = first_height;
    return 1;
}

int __stdcall FUN_00441370(Type_0042cb30 from, Type_0042cb30 to, PositionArray *list, int *out)
{
    if (from.field_4 || to.field_4)
        return 0;
    line_tiles(from, to, 1, list);
    int count = list->count;
    if (count == 0)
        return 0;
    int dx = to.field_0 - from.field_0;
    int dy = to.field_2 - from.field_2;
    int x = list->elements[0].x;
    int y = list->elements[0].y;
    int begins;
    if (absolute(dx) > absolute(dy))
        begins = dx > 0 ? can_begin_bridge(x, y, 2) : can_begin_bridge(x, y, 3);
    else
        begins = dy > 0 ? can_begin_bridge(x, y, 0) : can_begin_bridge(x, y, 1);
    int i;
    if (!begins) {
        for (i = 0; i < count; i++)
            list->elements[i].z = 0;
        return 0;
    }
    Position *first = list->elements;
    int first_height, other, on_bridge;
    if ((g_tiles[first->y][first->x] & 15) == BRIDGE) {
        on_bridge = 1;
        Scenery *part = 0;
        bridge_part_at(first->x, first->y, 0, &part);
        if (!part)
            return 0;
        other = first_height = part->position.z;
        let_go(part);
    } else {
        on_bridge = 0;
        FUN_00441b50(first->x, first->y, dx, dy, &first_height, &other);
    }
    int raised = -1;
    int stopped = 0;
    int ended = 0;
    int height = first_height;
    list->elements[0].z = 2;
    for (i = 1; i < count; i++) {
        if (stopped) {
            list->elements[i].z = 0;
            continue;
        }
        if (FUN_00441f90(list->elements[i].x, list->elements[i].y, dx, dy, on_bridge,
                         height, other, out)) {
            ended = 1;
            stopped = 1;
            list->elements[i].z = 2;
            continue;
        }
        Position *point = &list->elements[i];
        DWORD cell = g_tiles[point->y][point->x];
        if ((cell & 15) == BRIDGE) {
            if (!on_bridge) {
                stopped = 1;
                point->z = 0;
            } else {
                Scenery *part = 0;
                bridge_part_at(point->x, point->y, 0, &part);
                if (!part || part->position.z != height) {
                    stopped = 1;
                    list->elements[i].z = 0;
                } else {
                    list->elements[i].z = 1;
                }
                let_go(part);
            }
            continue;
        }
        if (!(cell & TAKEN)) {
            int ground = GROUND[point->y][point->x];
            if (ground < height) {
                if (ground > height - 0x200) {
                    point->z = 1;
                    continue;
                }
            } else if (!on_bridge && absolute(ground - other) < DAT_00749418 - 0x10) {
                height = ground + 0x10;
                if (raised == -1)
                    raised = i;
                point->z = 1;
                continue;
            }
        }
        stopped = 1;
        point->z = 0;
    }
    if (ended)
        return 1;
    if (raised != -1)
        for (i = raised; i < count; i++)
            list->elements[i].z = 0;
    *out = first_height;
    return 1;
}

// --- a bridge put on the map at once ----------------------------------------

extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2
// A bridge's piece and its angle (src/bridge.cpp)
extern "C" void __stdcall FUN_004c00b0(PositionArray *places, int index, int way,
                                       unsigned height, int *piece, int *facing);

static __forceinline void show_corner(int what, int x, int y)
{
    if (g_map_level == g_current_level)
        FUN_0056a730(what, x, y, 0);
}

// What stands at a corner is as high as the ground, unless something does
static __forceinline void stand_on(int x, int y, int height)
{
    if (!(g_tiles[y][x] & TAKEN) && (g_tiles[y][x] & 15) != BRIDGE)
        DAT_0095c8b8[0][y][x] = (WORD)height;
}

// A corner by a bridge's end as high as it, its terrain of the kind 3
static __forceinline void raise(int x, int y, int height)
{
    DAT_008780a0[y][x] = DAT_008780a0[y][x] & ~7 | 3;
    show_corner(8, x, y);
    GROUND[y][x] = (WORD)height;
    show_corner(2, x, y);
    stand_on(x, y, height);
}

// And one under it, no higher than that
static __forceinline void lower(int x, int y, int height)
{
    if (GROUND[y][x] > height) {
        GROUND[y][x] = (WORD)height;
        show_corner(2, x, y);
        stand_on(x, y, height);
    }
}

static __forceinline void show_corners(int left, int top, int right, int bottom)
{
    RECT tiles;
    tiles.left = left - 3;
    tiles.top = top - 3;
    tiles.right = right + 4;
    tiles.bottom = bottom + 4;
    g_current_level->ground_changed(&tiles, 0);
}

// The ground at the end of a bridge one tile wide, that goes so from it
static __forceinline void meet_ground(int x, int y, int across, int onward, int height)
{
    Corner end[2], under[2];
    find_ends(x, y, across, onward, end, under);
    int below = height - 0x20;
    raise(end[0].x, end[0].y, height);
    lower(under[0].x, under[0].y, below);
    raise(end[1].x, end[1].y, height);
    lower(under[1].x, under[1].y, below);
    show_corners(least(end[0].x, end[1].x), least(end[0].y, end[1].y),
                 most(end[0].x, end[1].x), most(end[0].y, end[1].y));
}

// A part of the bridge made, of the entry's kind, and put on a point's tile
// if there's none there
static __forceinline void put_part(PositionArray *list, int index, int x, int y, int way,
                                   int height, int entry, Scenery *&part)
{
    if ((g_tiles[y][x] & 15) == BRIDGE)
        return;
    int piece, facing;
    FUN_004c00b0(list, index, way, height, &piece, &facing);
    Scenery *made =
        (Scenery *)make_map_object((entry & 0xffff0000) + piece, 0, 1);
    let_go(part);
    part = made;
    part->FUN_004c0f30(x, y, height, way);
    part->FUN_004be510(x, y, facing, (WORD)height, (BYTE)way);
}

extern "C" BYTE DAT_0075e3a4;           // whether the points' array has been made

POINTS(DAT_0075e390, FUN_00443270)

// A bridge two tiles wide, from one tile to another, of parts of an entry's kind
int __stdcall FUN_004421a0(WORD x, WORD y, WORD to_x, WORD to_y, int entry)
{
    Scenery *part = 0;
    NEED(DAT_0075e390, DAT_0075e3a4, 1, FUN_00443270)
    if (DAT_0075e390.count > 0)
        DAT_0075e390.count = 0;
    int height;
    Position from(x, y, 0);
    Position to(to_x, to_y, 0);
    if (!FUN_00440820(by_value(from), by_value(to), &DAT_0075e390, &height)) {
        if (DAT_0075e390.count > 0)
            DAT_0075e390.count = 0;
        return 0;
    }
    int count = DAT_0075e390.count;
    if (count < 2) {
        if (DAT_0075e390.count > 0)
            DAT_0075e390.count = 0;
        return 0;
    }
    int dx = to_x - x;
    int dy = to_y - y;
    int below = height - 0x20;
    Corner end[3], under[3];
    Position *points = DAT_0075e390.elements;
    int first_on = (g_tiles[points[0].y][points[0].x] & 15) == BRIDGE;
    int second_on = (g_tiles[points[1].y][points[1].x] & 15) == BRIDGE;
    if (!first_on || !second_on) {
        // The corners of those that aren't on a bridge already
        int used[3];
        find_corners(points[0], points[1], dx, dy, end, under);
        find_used(points[0], points[1], !first_on, !second_on, used);
        if (used[0]) {
            raise(end[0].x, end[0].y, height);
            lower(under[0].x, under[0].y, below);
        }
        if (used[1]) {
            raise(end[1].x, end[1].y, height);
            lower(under[1].x, under[1].y, below);
        }
        if (used[2]) {
            raise(end[2].x, end[2].y, height);
            lower(under[2].x, under[2].y, below);
        }
        RECT around;
        find_edges(end, used, &around);
        show_corners(around.left, around.top, around.right, around.bottom);
    }
    int i;
    for (i = 2; i < count; i++)
        if (DAT_0075e390.elements[i].z == 2)
            break;
    if (i < count - 1 && DAT_0075e390.elements[i].z == 2
        && DAT_0075e390.elements[i + 1].z == 2) {
        find_corners(DAT_0075e390.elements[i], DAT_0075e390.elements[i + 1], dx > 0 ? 0 : 1,
                     dy > 0 ? 0 : 1, end, under);
        raise(end[0].x, end[0].y, height);
        lower(under[0].x, under[0].y, below);
        raise(end[1].x, end[1].y, height);
        lower(under[1].x, under[1].y, below);
        raise(end[2].x, end[2].y, height);
        lower(under[2].x, under[2].y, below);
        show_corners(least(least(end[0].x, end[1].x), end[2].x),
                     least(least(end[0].y, end[1].y), end[2].y),
                     most(most(end[0].x, end[1].x), end[2].x),
                     most(most(end[0].y, end[1].y), end[2].y));
    }
    int stopped = 0;
    for (i = 0; i < count && !stopped; i++) {
        Position point(&DAT_0075e390.elements[i]);
        if (point.z == 0) {
            stopped = 1;
        } else if (point.z == 1) {
            put_part(&DAT_0075e390, i, point.x, point.y, -1, height, entry, part);
        } else if (point.z == 2) {
            // An end's two, each way
            int way;
            int beside_x = DAT_0075e390.elements[i + 1].x;
            int beside_y = DAT_0075e390.elements[i + 1].y;
            if (i == 0) {
                if (absolute(point.y - beside_y) == 0)
                    way = dy > 0 ? 0 : 1;
                else if (absolute(point.x - beside_x) == 0)
                    way = dx > 0 ? 2 : 3;
                else
                    way = -1;
            } else {
                if (absolute(point.y - beside_y) == 0)
                    way = -dy > 0 ? 0 : 1;
                else if (absolute(point.x - beside_x) == 0)
                    way = -dx > 0 ? 2 : 3;
                else
                    way = -1;
            }
            put_part(&DAT_0075e390, i, point.x, point.y, way, height, entry, part);
            i++;
            put_part(&DAT_0075e390, i, beside_x, beside_y, way, height, entry, part);
        } else {
            stopped = 1;
        }
    }
    if (DAT_0075e390.count > 0)
        DAT_0075e390.count = 0;
    let_go(part);
    return 1;
}

extern "C" BYTE DAT_0075e38c;

POINTS(DAT_0075e378, FUN_00443ca0)

// And one a tile wide
int __stdcall FUN_004432b0(WORD x, WORD y, WORD to_x, WORD to_y, int entry)
{
    Scenery *part = 0;
    NEED(DAT_0075e378, DAT_0075e38c, 1, FUN_00443ca0)
    if (DAT_0075e378.count > 0)
        DAT_0075e378.count = 0;
    int height;
    Position from(x, y, 0);
    Position to(to_x, to_y, 0);
    if (!FUN_00441370(by_value(from), by_value(to), &DAT_0075e378, &height)) {
        if (DAT_0075e378.count > 0)
            DAT_0075e378.count = 0;
        return 0;
    }
    int count = DAT_0075e378.count;
    if (count == 0)
        return 0;
    int dx = to_x - x;
    int dy = to_y - y;
    int across = absolute(dx) > absolute(dy);
    int onward = across ? dx > 0 : dy > 0;
    int first_x = DAT_0075e378.elements[0].x;
    int first_y = DAT_0075e378.elements[0].y;
    if ((g_tiles[first_y][first_x] & 15) != BRIDGE)
        meet_ground(first_x, first_y, across, onward, height);
    int i;
    for (i = 1; i < count; i++)
        if (DAT_0075e378.elements[i].z == 2)
            break;
    if (i < count)
        meet_ground(DAT_0075e378.elements[i].x, DAT_0075e378.elements[i].y, across,
                    !onward, height);
    int stopped = 0;
    for (i = 0; i < count && !stopped; i++) {
        Position point(&DAT_0075e378.elements[i]);
        if (point.z == 0) {
            stopped = 1;
        } else if (point.z == 1) {
            put_part(&DAT_0075e378, i, point.x, point.y, -1, height, entry, part);
        } else if (point.z == 2) {
            int way;
            if (i == 0) {
                if (absolute(dx) > absolute(dy))
                    way = dx > 0 ? 2 : 3;
                else
                    way = dy > 0 ? 0 : 1;
            } else {
                if (absolute(-dx) > absolute(-dy))
                    way = -dx > 0 ? 2 : 3;
                else
                    way = -dy > 0 ? 0 : 1;
            }
            put_part(&DAT_0075e378, i, point.x, point.y, way, height, entry, part);
        } else {
            stopped = 1;
        }
    }
    if (DAT_0075e378.count > 0)
        DAT_0075e378.count = 0;
    let_go(part);
    return 1;
}

// --- the tunnels ------------------------------------------------------------

// Whether a tunnel can begin at a tile: from one beside it
int __stdcall FUN_00443ce0(int x, int y, int layer)
{
    if (layer == 1 && !(g_tiles[y][x] & TUNNEL) && DAT_007b00a0[y][x] != 'A'
        && (g_tiles[y][x - 1] & TUNNEL || g_tiles[y][x + 1] & TUNNEL
            || g_tiles[y - 1][x] & TUNNEL || g_tiles[y + 1][x] & TUNNEL))
        return 1;
    return 0;
}

// Each point's third word set: 1 where a tunnel is to be dug, 0 where there's
// one, and from the first where none can be
#define MARK_POINTS(list)                                                                         \
    int count = list->count;                                                                      \
    int stopped = 0;                                                                              \
    for (int i = 0; i < count; i++) {                                                             \
        if (!stopped) {                                                                           \
            Position *point = &list->elements[i];                                                 \
            if (!(g_tiles[point->y][point->x] & TUNNEL)) {                                        \
                if (DAT_007b00a0[point->y][point->x] != 'A') {                                    \
                    point->z = 1;                                                                 \
                    continue;                                                                     \
                }                                                                                 \
                stopped = 1;                                                                      \
            }                                                                                     \
            point->z = 0;                                                                         \
        } else {                                                                                  \
            list->elements[i].z = 0;                                                              \
        }                                                                                         \
    }

// A tunnel two tiles wide
int __stdcall FUN_00443d40(Type_0042cb30 from, Type_0042cb30 to, PositionArray *list)
{
    if (from.field_4 != 1 || to.field_4 != 1)
        return 0;
    line_tiles(from, to, 2, list);
    MARK_POINTS(list)
    return 1;
}

extern "C" BYTE DAT_0075e374;           // whether the points' array has been made

POINTS(DAT_0075e360, FUN_00444040)

// A tile dug, and shown
static __forceinline void dig(int x, int y, BYTE look)
{
    if (!(g_tiles[y][x] & TUNNEL))
        DAT_0097c8b8[y][x] -= 0x200;
    DWORD &tile = g_tiles[y][x];
    tile |= TUNNEL;
    if (g_map_level == g_current_level)
        FUN_0056a730(1, x, y, 1);
    if (g_map_level == g_current_level)
        FUN_0056a730(1, x, y, 1);
    DAT_007b00a0[y][x] = look;
    RECT tiles;
    tiles.left = x - 1;
    tiles.top = y - 1;
    tiles.right = x + 2;
    tiles.bottom = y + 2;
    g_current_level->ground_changed(&tiles, 1);
}

// Dug at once, from one tile to another. The tiles at its ends have the look
// given, those between one of the four from it on
int __stdcall FUN_00443e00(WORD x, WORD y, WORD to_x, WORD to_y, int look)
{
    Position from(x, y, 1);
    Position to(to_x, to_y, 1);
    NEED(DAT_0075e360, DAT_0075e374, 1, FUN_00444040)
    if (DAT_0075e360.count > 0)
        DAT_0075e360.count = 0;
    if (!FUN_00443d40(by_value(from), by_value(to), &DAT_0075e360)) {
        if (DAT_0075e360.count > 0)
            DAT_0075e360.count = 0;
        return 0;
    }
    int count = DAT_0075e360.count;
    for (int i = 0; i < count; i++) {
        Position point(&DAT_0075e360.elements[i]);
        if (point.z == 1) {
            int own;
            if (i >= 2 && i < count - 2)
                own = i % 4 + look;
            else
                own = look;
            dig(point.x, point.y, (BYTE)own);
        }
    }
    if (DAT_0075e360.count > 0)
        DAT_0075e360.count = 0;
    return 1;
}

// The same for one a tile wide
int __stdcall FUN_00444080(Type_0042cb30 from, Type_0042cb30 to, PositionArray *list)
{
    if (from.field_4 != 1 || to.field_4 != 1)
        return 0;
    line_tiles(from, to, 1, list);
    MARK_POINTS(list)
    return 1;
}

extern "C" BYTE DAT_0075e35c;

POINTS(DAT_0075e348, FUN_00444370)

int __stdcall FUN_00444140(WORD x, WORD y, WORD to_x, WORD to_y, int look)
{
    Position from(x, y, 1);
    Position to(to_x, to_y, 1);
    NEED(DAT_0075e348, DAT_0075e35c, 1, FUN_00444370)
    if (DAT_0075e348.count > 0)
        DAT_0075e348.count = 0;
    if (!FUN_00444080(by_value(from), by_value(to), &DAT_0075e348)) {
        if (DAT_0075e348.count > 0)
            DAT_0075e348.count = 0;
        return 0;
    }
    int count = DAT_0075e348.count;
    for (int i = 0; i < count; i++) {
        Position point(&DAT_0075e348.elements[i]);
        if (point.z == 1) {
            int own;
            if (i != 0 && i != count - 1)
                own = i % 4 + look;
            else
                own = look;
            dig(point.x, point.y, (BYTE)own);
        }
    }
    if (DAT_0075e348.count > 0)
        DAT_0075e348.count = 0;
    return 1;
}

// --- a builder's ------------------------------------------------------------

Type_0044c530 *Type_0044c530::FUN_00446fc0()
{
    field_0 = field_1 = 0;
    field_2 = 0;
    field_3 = 0;
    field_4 = field_8 = 0;
    field_c = 0;
    return this;
}

static __forceinline int price_of(int entry)
{
    return g_parameters.groups.elements[entry >> 16].entry((WORD)entry)->values[4].word;
}

// The price of what a command has it build, by its two entries'; 0 for others
int BuilderVehicle::FUN_004473e0(WORD command)
{
    if (command == 0x23) {
        if (values()->field_c8 != -1)
            return price_of(values()->field_c8);
    } else if (command == 0x25 || command == 0x26) {
        if (values()->field_d0 != -1)
            return price_of(values()->field_d0);
    }
    return 0;
}
