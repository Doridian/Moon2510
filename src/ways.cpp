// The bridges and the tunnels: whether one can be begun at a tile, the ways
// their points are laid from one tile to another (src/points.h), and one put
// on the map at once. A bridge is parts of the kind Class_00733060, each on a
// tile of the ground's kind 5; the builders put it down part by part
// (src/builder.cpp).
#include <windows.h>
#include "builder.h"
#include "effects.h"
#include "params.h"
#include "player.h"
#include "points.h"
#include "vehicle.h"

extern "C" Class_0073a940 *DAT_00767abc;        // the current level
extern "C" WORD DAT_0099c8b8[256][256];         // the ground's height, by a tile's corner
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it
extern "C" WORD DAT_0097c8b8[256][256];         // the tunnels', 0x200 more where there's none
extern "C" BYTE DAT_007b00a0[256][256];         // by tile the tunnels' look; 'A' where none
                                                // can be dug
// How much a bridge's height may differ from the ground's it meets
extern "C" int DAT_00749418;

// A tile of the map view drawn again (src/player.cpp)
extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);
// The bridge's part on a tile, held; what was in the slot is let go of
extern "C" void __stdcall FUN_00549510(int x, int y, int layer, Class_00733060 **part);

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
    if (FUN_00440460(x, y, 0)) {
        if (FUN_00440460(x - 1, y, 0))
            return 1;
        if (FUN_00440460(x + 1, y, 0))
            return 1;
    }
    if (FUN_00440460(x, y, 1)) {
        if (FUN_00440460(x - 1, y, 1))
            return 1;
        if (FUN_00440460(x + 1, y, 1))
            return 1;
    }
    if (FUN_00440460(x, y, 2)) {
        if (FUN_00440460(x, y - 1, 2))
            return 1;
        if (FUN_00440460(x, y + 1, 2))
            return 1;
    }
    if (FUN_00440460(x, y, 3)) {
        if (FUN_00440460(x, y - 1, 3))
            return 1;
        if (FUN_00440460(x, y + 1, 3))
            return 1;
    }
    return 0;
}

// The same for one tile wide, to any side
int __stdcall FUN_004403e0(int x, int y, int layer)
{
    if (layer)
        return 0;
    if (FUN_00440460(x, y, 0))
        return 1;
    if (FUN_00440460(x, y, 1))
        return 1;
    if (FUN_00440460(x, y, 2))
        return 1;
    return FUN_00440460(x, y, 3) != 0;
}

// Whether one can begin at a tile and go on to a side: 0 and 1 down and up
// the rows, 2 and 3 right and left. From another bridge's end, to a tile with
// water, lower ground or a bridge as high; from the ground, with dry ground
// behind it
int __stdcall FUN_00440460(int x, int y, int side)
{
    DWORD cell = DAT_008dc8a0[y][x];
    int kind = cell & 15;
    if (!IS_GROUND(kind)) {
        if (kind == BRIDGE) {
            Class_00733060 *part = 0;
            FUN_00549510(x, y, 0, &part);
            if (part) {
                int height = part->field_24.field_4;
                int next, next_height;
                int to_x, to_y;
                switch (side) {
                case 0:
                    next = DAT_008dc8a0[y + 1][x] & 15;
                    next_height = DAT_0099c8b8[y + 1][x];
                    to_x = x;
                    to_y = y + 1;
                    break;
                case 1:
                    next = DAT_008dc8a0[y - 1][x] & 15;
                    next_height = DAT_0099c8b8[y - 1][x];
                    to_x = x;
                    to_y = y - 1;
                    break;
                case 2:
                    next = DAT_008dc8a0[y][x + 1] & 15;
                    next_height = DAT_0099c8b8[y][x + 1];
                    to_x = x + 1;
                    to_y = y;
                    break;
                case 3:
                    next = DAT_008dc8a0[y][x - 1] & 15;
                    next_height = DAT_0099c8b8[y][x - 1];
                    to_x = x - 1;
                    to_y = y;
                    break;
                default:
                    let_go(part);
                    return 0;
                }
                if (DAT_0073a894 & 1 << next || next == 6) {
                    if (!(DAT_008dc8a0[to_y][to_x] & TAKEN)) {
                        let_go(part);
                        return 1;
                    }
                } else if (next == BRIDGE) {
                    FUN_00549510(to_x, to_y, 0, &part);
                    if (!part)
                        return 0;
                    if (part->field_24.field_4 == height) {
                        let_go(part);
                        return 1;
                    }
                } else if (next_height < height && !(DAT_008dc8a0[to_y][to_x] & TAKEN)) {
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
    int height = DAT_0099c8b8[y][x];
    int next, next_height;
    DWORD taken;
    switch (side) {
    case 0:
        next = DAT_008dc8a0[y + 1][x];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = DAT_0099c8b8[y + 1][x];
        break;
    case 1:
        next = DAT_008dc8a0[y - 1][x];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = DAT_0099c8b8[y - 1][x];
        break;
    case 2:
        next = DAT_008dc8a0[y][x + 1];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = DAT_0099c8b8[y][x + 1];
        break;
    case 3:
        next = DAT_008dc8a0[y][x - 1];
        taken = (DWORD)next >> 12 & 7;
        next &= 15;
        next_height = DAT_0099c8b8[y][x - 1];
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
        behind = DAT_008dc8a0[y - 1][x] & 15;
        break;
    case 1:
        behind = DAT_008dc8a0[y + 1][x] & 15;
        break;
    case 2:
        behind = DAT_008dc8a0[y][x - 1] & 15;
        break;
    case 3:
        behind = DAT_008dc8a0[y][x + 1] & 15;
        break;
    }
    if (IS_DRY(behind))
        return 1;
    return 0;
}

// --- the ground's height at its ends ----------------------------------------

// The ground's height by a tile's corner
#define GROUND DAT_0099c8b8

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
    if (DAT_008dc8a0[y][x] & TAKEN || (kind = DAT_008dc8a0[y][x] & 15) == BRIDGE)
        return 0;
    if (DAT_008dc8a0[beside_y][beside_x] & TAKEN
        || (beside = DAT_008dc8a0[beside_y][beside_x] & 15) == BRIDGE)
        return 0;
    if (!IS_GROUND(kind))
        return 0;
    if (!IS_GROUND(beside))
        return 0;
    if (absolute(y - beside_y) == 0) {
        if (dy <= 0) {
            kind = DAT_008dc8a0[y - 1][x] & 15;
            beside = DAT_008dc8a0[beside_y - 1][beside_x] & 15;
        } else {
            kind = DAT_008dc8a0[y + 1][x] & 15;
            beside = DAT_008dc8a0[beside_y + 1][beside_x] & 15;
        }
    } else {
        if (dx <= 0) {
            kind = DAT_008dc8a0[y][x - 1] & 15;
            beside = DAT_008dc8a0[beside_y][beside_x - 1] & 15;
        } else {
            kind = DAT_008dc8a0[y][x + 1] & 15;
            beside = DAT_008dc8a0[beside_y][beside_x + 1] & 15;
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
    if (DAT_008dc8a0[y][x] & TAKEN || (kind = DAT_008dc8a0[y][x] & 15) == BRIDGE)
        return 0;
    if (!IS_GROUND(kind))
        return 0;
    if (absolute(dx) > absolute(dy)) {
        if (dx <= 0)
            kind = DAT_008dc8a0[y][x - 1] & 15;
        else
            kind = DAT_008dc8a0[y][x + 1] & 15;
    } else {
        if (dy <= 0)
            kind = DAT_008dc8a0[y - 1][x] & 15;
        else
            kind = DAT_008dc8a0[y + 1][x] & 15;
    }
    if (!IS_DRY(kind))
        return 0;
    int behind, ahead;
    FUN_00441b50(x, y, -dx, -dy, &behind, &ahead);
    MEET(height, other, on_bridge, behind, ahead, out)
}

// --- a bridge's way ---------------------------------------------------------

int __stdcall FUN_00441370(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list, int *out)
{
    if (from.field_4 || to.field_4)
        return 0;
    FUN_00411ea0(from, to, 1, list);
    int count = list->field_8;
    if (count == 0)
        return 0;
    int dx = to.field_0 - from.field_0;
    int dy = to.field_2 - from.field_2;
    int x = list->field_4[0].field_0;
    int y = list->field_4[0].field_2;
    int begins;
    if (absolute(dx) > absolute(dy))
        begins = dx > 0 ? FUN_00440460(x, y, 2) : FUN_00440460(x, y, 3);
    else
        begins = dy > 0 ? FUN_00440460(x, y, 0) : FUN_00440460(x, y, 1);
    int i;
    if (!begins) {
        for (i = 0; i < count; i++)
            list->field_4[i].field_4 = 0;
        return 0;
    }
    Type_004127b0 *first = list->field_4;
    int first_height, other, on_bridge;
    if ((DAT_008dc8a0[first->field_2][first->field_0] & 15) == BRIDGE) {
        on_bridge = 1;
        Class_00733060 *part = 0;
        FUN_00549510(first->field_0, first->field_2, 0, &part);
        if (!part)
            return 0;
        other = first_height = part->field_24.field_4;
        let_go(part);
    } else {
        on_bridge = 0;
        FUN_00441b50(first->field_0, first->field_2, dx, dy, &first_height, &other);
    }
    int raised = -1;
    int stopped = 0;
    int ended = 0;
    int height = first_height;
    list->field_4[0].field_4 = 2;
    for (i = 1; i < count; i++) {
        if (stopped) {
            list->field_4[i].field_4 = 0;
            continue;
        }
        if (FUN_00441f90(list->field_4[i].field_0, list->field_4[i].field_2, dx, dy, on_bridge,
                         height, other, out)) {
            ended = 1;
            stopped = 1;
            list->field_4[i].field_4 = 2;
            continue;
        }
        Type_004127b0 *point = &list->field_4[i];
        DWORD cell = DAT_008dc8a0[point->field_2][point->field_0];
        if ((cell & 15) == BRIDGE) {
            if (!on_bridge) {
                stopped = 1;
                point->field_4 = 0;
            } else {
                Class_00733060 *part = 0;
                FUN_00549510(point->field_0, point->field_2, 0, &part);
                if (!part || part->field_24.field_4 != height) {
                    stopped = 1;
                    list->field_4[i].field_4 = 0;
                } else {
                    list->field_4[i].field_4 = 1;
                }
                let_go(part);
            }
            continue;
        }
        if (!(cell & TAKEN)) {
            int ground = GROUND[point->field_2][point->field_0];
            if (ground < height) {
                if (ground > height - 0x200) {
                    point->field_4 = 1;
                    continue;
                }
            } else if (!on_bridge && absolute(ground - other) < DAT_00749418 - 0x10) {
                height = ground + 0x10;
                if (raised == -1)
                    raised = i;
                point->field_4 = 1;
                continue;
            }
        }
        stopped = 1;
        point->field_4 = 0;
    }
    if (ended)
        return 1;
    if (raised != -1)
        for (i = raised; i < count; i++)
            list->field_4[i].field_4 = 0;
    *out = first_height;
    return 1;
}

// --- the tunnels ------------------------------------------------------------

// Whether a tunnel can begin at a tile: from one beside it
int __stdcall FUN_00443ce0(int x, int y, int layer)
{
    if (layer == 1 && !(DAT_008dc8a0[y][x] & TUNNEL) && DAT_007b00a0[y][x] != 'A'
        && (DAT_008dc8a0[y][x - 1] & TUNNEL || DAT_008dc8a0[y][x + 1] & TUNNEL
            || DAT_008dc8a0[y - 1][x] & TUNNEL || DAT_008dc8a0[y + 1][x] & TUNNEL))
        return 1;
    return 0;
}

// Each point's third word set: 1 where a tunnel is to be dug, 0 where there's
// one, and from the first where none can be
#define MARK_POINTS(list)                                                                         \
    int count = list->field_8;                                                                    \
    int stopped = 0;                                                                              \
    for (int i = 0; i < count; i++) {                                                             \
        if (!stopped) {                                                                           \
            Type_004127b0 *point = &list->field_4[i];                                             \
            if (!(DAT_008dc8a0[point->field_2][point->field_0] & TUNNEL)) {                       \
                if (DAT_007b00a0[point->field_2][point->field_0] != 'A') {                        \
                    point->field_4 = 1;                                                           \
                    continue;                                                                     \
                }                                                                                 \
                stopped = 1;                                                                      \
            }                                                                                     \
            point->field_4 = 0;                                                                   \
        } else {                                                                                  \
            list->field_4[i].field_4 = 0;                                                         \
        }                                                                                         \
    }

// A tunnel two tiles wide
int __stdcall FUN_00443d40(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list)
{
    if (from.field_4 != 1 || to.field_4 != 1)
        return 0;
    FUN_00411ea0(from, to, 2, list);
    MARK_POINTS(list)
    return 1;
}

extern "C" BYTE DAT_0075e374;           // whether the points' array has been made

POINTS(DAT_0075e360, FUN_00444040)

// A tile dug, and shown
static __forceinline void dig(int x, int y, BYTE look)
{
    if (!(DAT_008dc8a0[y][x] & TUNNEL))
        DAT_0097c8b8[y][x] -= 0x200;
    DWORD &tile = DAT_008dc8a0[y][x];
    tile |= TUNNEL;
    if (DAT_009d08c4 == DAT_00767abc)
        FUN_0056a730(1, x, y, 1);
    if (DAT_009d08c4 == DAT_00767abc)
        FUN_0056a730(1, x, y, 1);
    DAT_007b00a0[y][x] = look;
    RECT tiles;
    tiles.left = x - 1;
    tiles.top = y - 1;
    tiles.right = x + 2;
    tiles.bottom = y + 2;
    DAT_00767abc->FUN_00561180(&tiles, 1);
}

// Dug at once, from one tile to another. The tiles at its ends have the look
// given, those between one of the four from it on
int __stdcall FUN_00443e00(WORD x, WORD y, WORD to_x, WORD to_y, int look)
{
    Type_004127b0 from(x, y, 1);
    Type_004127b0 to(to_x, to_y, 1);
    NEED(DAT_0075e360, DAT_0075e374, 1, FUN_00444040)
    if (DAT_0075e360.field_8 > 0)
        DAT_0075e360.field_8 = 0;
    if (!FUN_00443d40(by_value(from), by_value(to), &DAT_0075e360)) {
        if (DAT_0075e360.field_8 > 0)
            DAT_0075e360.field_8 = 0;
        return 0;
    }
    int count = DAT_0075e360.field_8;
    for (int i = 0; i < count; i++) {
        Type_004127b0 point(&DAT_0075e360.field_4[i]);
        if (point.field_4 == 1) {
            int own;
            if (i >= 2 && i < count - 2)
                own = i % 4 + look;
            else
                own = look;
            dig(point.field_0, point.field_2, (BYTE)own);
        }
    }
    if (DAT_0075e360.field_8 > 0)
        DAT_0075e360.field_8 = 0;
    return 1;
}

// The same for one a tile wide
int __stdcall FUN_00444080(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list)
{
    if (from.field_4 != 1 || to.field_4 != 1)
        return 0;
    FUN_00411ea0(from, to, 1, list);
    MARK_POINTS(list)
    return 1;
}

extern "C" BYTE DAT_0075e35c;

POINTS(DAT_0075e348, FUN_00444370)

int __stdcall FUN_00444140(WORD x, WORD y, WORD to_x, WORD to_y, int look)
{
    Type_004127b0 from(x, y, 1);
    Type_004127b0 to(to_x, to_y, 1);
    NEED(DAT_0075e348, DAT_0075e35c, 1, FUN_00444370)
    if (DAT_0075e348.field_8 > 0)
        DAT_0075e348.field_8 = 0;
    if (!FUN_00444080(by_value(from), by_value(to), &DAT_0075e348)) {
        if (DAT_0075e348.field_8 > 0)
            DAT_0075e348.field_8 = 0;
        return 0;
    }
    int count = DAT_0075e348.field_8;
    for (int i = 0; i < count; i++) {
        Type_004127b0 point(&DAT_0075e348.field_4[i]);
        if (point.field_4 == 1) {
            int own;
            if (i != 0 && i != count - 1)
                own = i % 4 + look;
            else
                own = look;
            dig(point.field_0, point.field_2, (BYTE)own);
        }
    }
    if (DAT_0075e348.field_8 > 0)
        DAT_0075e348.field_8 = 0;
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
    return DAT_00767ac0.field_4.field_4[entry >> 16].entry((WORD)entry)->field_18[4].word;
}

// The price of what a command has it build, by its two entries'; 0 for others
int Class_0072d2e4::FUN_004473e0(WORD command)
{
    if (command == 0x1f) {
        if (values()->field_c8 != -1)
            return price_of(values()->field_c8);
    } else if (command == 0x21 || command == 0x22) {
        if (values()->field_d0 != -1)
            return price_of(values()->field_d0);
    }
    return 0;
}
