// The vehicles that build (src/builder.h) and the ground they change: where
// they stand to do it, the heights of the tiles' corners they are to have
// (Class_0072d8b0, their second array), and which of those are left.
#include <windows.h>
#include "builder.h"
#include "building.h"
#include "player.h"
#include "points.h"

extern "C" WORD DAT_0099c8b8[256][256];         // the ground's height, by a tile's corner,
extern "C" WORD DAT_008180a0[256][256];         // the water's in the low 13 bits,
extern "C" BYTE DAT_008780a0[256][256];         // and a corner's bits

// Whether a tile with such corners isn't too steep
extern "C" int __stdcall FUN_006af180(const int *corners);

// Where a tile's corner is among the four, by its column and its row
extern "C" const int DAT_00742044[2][2];

const DWORD TUNNEL = 0x80000;
const DWORD TAKEN_BELOW = 0x38000;      // what stands on a tile in the tunnels

// Whether a vehicle can stand on a tile, by its ground's kind
#define CAN_STAND(cell, layer) ((WORD)DAT_0073a890 & 1 << ground(cell, layer))

// What a tile has of a corner's height
#define HEIGHT(layer, x, y) (!(layer) ? DAT_0099c8b8[y][x] : 0x800)

static inline int length(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// Whether two tiles are right beside each other, and not across a corner
#define BESIDE(x, y, other_x, other_y)                                                            \
    (absolute((x) - (other_x)) == 1 && absolute((y) - (other_y)) == 0                             \
     || absolute((x) - (other_x)) == 0 && absolute((y) - (other_y)) == 1)

// What stands on a tile, in a layer; 4 is a building
static __forceinline BYTE standing(int x, int y, int layer)
{
    return (BYTE)(DAT_008dc8a0[y][x] >> (layer * 3 + 12)) & 7;
}

// A tile a vehicle may stand on for its work, taken if it's the nearest free
// one yet, or its own; or, while there's none, the nearest a vehicle is on
#define CONSIDER(column, row, steep)                                                              \
    DWORD cell = DAT_008dc8a0[row][column];                                                       \
    if (CAN_STAND(cell, layer) && ground(cell, layer) != 6                                        \
        && ((steep) || FUN_00445300(column, row, layer))) {                                       \
        int taken = DAT_008dc8a0[row][column] >> (layer * 3 + 12) & 7;                            \
        if (!taken || column == high_byte(field_24.field_0) && row == high_byte(field_24.field_2)) {          \
            found = 1;                                                                            \
            int away_y = absolute(field_24.field_2 - row * 0x100 - 0x80);                         \
            int away_x = absolute(field_24.field_0 - column * 0x100 - 0x80);                      \
            int away = length(away_x, away_y);                                                    \
            if (none_free || away < best) {                                                       \
                none_free = 0;                                                                    \
                out->field_0 = (WORD)column;                                                      \
                out->field_2 = (WORD)row;                                                         \
                best = away;                                                                      \
            }                                                                                     \
        } else if (none_free && (taken == 2 || taken == 3 || taken == 1)) {                       \
            found = 1;                                                                            \
            int away_y = absolute(field_24.field_2 - row * 0x100 - 0x80);                         \
            int away_x = absolute(field_24.field_0 - column * 0x100 - 0x80);                      \
            int away = length(away_x, away_y);                                                    \
            if (away < best) {                                                                    \
                out->field_0 = (WORD)column;                                                      \
                out->field_2 = (WORD)row;                                                         \
                best = away;                                                                      \
            }                                                                                     \
        }                                                                                         \
    }

#define CLEAR_CORNERS()                                                                           \
    if (field_1dc.field_8 > 0)                                                                    \
        field_1dc.field_8 = 0

// Where to stand in the tunnels for a point of its list: where it is, if
// that's beside it; on the point before; or on the nearest free tile beside
// it. 0 if there's none
int Class_0072d2e4::FUN_004443b0(int index, Type_004127b0 *out)
{
    int best = 0x7fffffff;
    if (index >= field_1bc.field_8)
        return 0;
    Type_004127b0 *points = field_1bc.field_4;
    int x = points[index].field_0;
    int y = points[index].field_2;
    int own_x = high_byte(field_24.field_0);
    int own_y = high_byte(field_24.field_2);
    if (BESIDE(x, y, own_x, own_y)) {
        out->field_0 = (WORD)own_x;
        out->field_2 = (WORD)own_y;
        out->field_4 = 1;
        return 1;
    }
    if (index > 0) {
        int last_x = points[index - 1].field_0;
        int last_y = points[index - 1].field_2;
        if (BESIDE(x, y, last_x, last_y)) {
            DWORD cell = DAT_008dc8a0[last_y][last_x];
            if (cell & TUNNEL
                && (!(cell & TAKEN_BELOW) || last_x == own_x && last_y == own_y)) {
                out->field_0 = points[index - 1].field_0;
                out->field_2 = field_1bc.field_4[index - 1].field_2;
                out->field_4 = 1;
                return 1;
            }
        }
    }
    int found = 0;
#define NEARER(to_x, to_y)                                                                        \
    if (DAT_008dc8a0[to_y][to_x] & TUNNEL && !(DAT_008dc8a0[to_y][to_x] & TAKEN_BELOW)) {         \
        int away_y = absolute((to_y) - own_y) * 10;                                                \
        int away_x = absolute((to_x) - own_x) * 10;                                                \
        int away = length(away_x, away_y);                                                              \
        if (away < best) {                                                                         \
            out->field_0 = (WORD)(to_x);                                                          \
            out->field_2 = (WORD)(to_y);                                                          \
            out->field_4 = 1;                                                                     \
            found = 1;                                                                            \
            best = away;                                                                           \
        }                                                                                         \
    }
    NEARER(x - 1, y)
    NEARER(x + 1, y)
    NEARER(x, y - 1)
    NEARER(x, y + 1)
    return found;
}

// Where to stand for the first of its points, within a distance of it. The
// work 3 also lists the corners to change there, and has to stand on a tile
// they don't make too steep. 0 if there's none
int Class_0072d2e4::FUN_00444750(int work, Type_004127b0 *out, int distance)
{
    int best = 0x7fffffff;
    int found = 0;
    int none_free = 1;
    if (!field_1bc.field_8)
        return 0;
    field_1b4 = values()->field_e0;
    FUN_00445d20();
    FUN_00446fe0();
    int layer = field_24.field_4 >> 13;
#define CAN_WORK(x, y, steep)                                                                     \
    (CAN_STAND(DAT_008dc8a0[y][x], layer) && ground(DAT_008dc8a0[y][x], layer) != 6               \
     && ((steep) || FUN_00445300(x, y, layer))                                                      \
     && (!standing(x, y, layer) || (x) == high_byte(field_24.field_0) && (y) == high_byte(field_24.field_2)))
    // Round the corner from the last two points, for one across from the one
    // before last
    if (work == 3 && field_1d6.field_4) {
        int x = field_1bc.field_4[0].field_0;
        int y = field_1bc.field_4[0].field_2;
        if (absolute(x - field_1d6.field_0) > 0 && absolute(y - field_1d6.field_2) > 0) {
            int dx = field_1d0.field_0 - x;
            if (absolute(dx) > 0)
                x += dx > 0 ? -1 : 1;
            else
                y += field_1d0.field_2 - y > 0 ? -1 : 1;
            x = (WORD)x;
            y = (WORD)y;
            if (CAN_WORK(x, y, 0)) {
                out->field_0 = (WORD)x;
                out->field_2 = (WORD)y;
                CLEAR_CORNERS();
                return 1;
            }
        }
    }
    if (work == 3 || work == 4) {
        if (!field_1d0.field_4) {
            // On the far side of the first point from the second
            if (field_1bc.field_8 > 1) {
                Type_004127b0 *points = field_1bc.field_4;
                int x = points[0].field_0;
                int y = points[0].field_2;
                int dx = points[1].field_0 - x;
                if (absolute(dx) > 0)
                    x += dx > 0 ? -1 : 1;
                else
                    y += points[1].field_2 - y > 0 ? -1 : 1;
                x = (WORD)x;
                y = (WORD)y;
                Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
                if (x >= level->field_8.left && x < level->field_8.right
                    && y >= level->field_8.top && y < level->field_8.bottom
                    && CAN_WORK(x, y, work != 3)) {
                    out->field_0 = (WORD)x;
                    out->field_2 = (WORD)y;
                    CLEAR_CORNERS();
                    return 1;
                }
            }
        } else {
            // On the last point, or the one before
            if (CAN_WORK(field_1d0.field_0, field_1d0.field_2, work != 3)) {
                out->field_0 = field_1d0.field_0;
                out->field_2 = field_1d0.field_2;
                CLEAR_CORNERS();
                return 1;
            }
            if (work == 3 && field_1d6.field_4 && CAN_WORK(field_1d6.field_0, field_1d6.field_2, 0)) {
                out->field_0 = field_1d6.field_0;
                out->field_2 = field_1d6.field_2;
                CLEAR_CORNERS();
                return 1;
            }
        }
    }
    RECT area = FUN_00477690()->FUN_004c82b0()->field_8;
    int x = field_1bc.field_4[0].field_0;
    int y = field_1bc.field_4[0].field_2;
    int left = x - distance;
    if (left < area.left)
        left = area.left;
    int right = x + distance;
    if (right >= area.right)
        right = area.right - 1;
    int top = y - distance;
    if (top < area.top)
        top = area.top;
    int bottom = y + distance;
    if (bottom >= area.bottom)
        bottom = area.bottom - 1;
    int row;
    for (row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            if (column == x && row == y)
                continue;
            if (work == 2 && field_1b8 == 1 && field_1f0
                && !((Class_0072c744 *)field_1f0)->FUN_0042d460(field_1bc.field_4, column, row))
                continue;
            if ((work == 2 || work == 5 || work == 6 || work == 7 || work == 8)
                && !BESIDE(column, row, x, y))
                continue;
            CONSIDER(column, row, work != 3)
        }
    if (found) {
        CLEAR_CORNERS();
        return 1;
    }
    if (work == 3) {
        // Then the edge of the tiles within two
        left = x - 2;
        if (left < area.left)
            left = area.left;
        right = x + 2;
        if (right >= area.right)
            right = area.right - 1;
        top = y - 2;
        if (top < area.top)
            top = area.top;
        bottom = y + 2;
        if (bottom >= area.bottom)
            bottom = area.bottom - 1;
        for (row = top; row <= bottom; row++)
            for (int column = left; column <= right; column++)
                if (column == left || column == right || row == top || row == bottom) {
                    CONSIDER(column, row, 0)
                }
    }
    CLEAR_CORNERS();
    return found;
}

// Whether a tile won't be too steep with the heights its corners are to have
int Class_0072d2e4::FUN_00445300(int x, int y, int layer)
{
    if (!CAN_STAND(DAT_008dc8a0[y][x], layer))
        return 0;
    int corners[4];
    int height = 0;
    int count = field_1dc.field_8;
    for (int row = y; row <= y + 1; row++)
        for (int column = x; column <= x + 1; column++) {
            int i;
            for (i = 0; i < count; i++)
                if (column == field_1dc.field_4[i].field_0 && row == field_1dc.field_4[i].field_1) {
                    height = field_1dc.field_4[i].field_c;
                    break;
                }
            if (i == count)
                height = HEIGHT(layer, column, row);
            corners[DAT_00742044[column - x][row - y]] = height;
        }
    return FUN_006af180(corners);
}

// Where to stand for a tile: the nearest one beside it that's free, or its
// own; failing those the nearest a vehicle stands on. 0 if there's none
int Class_0072d2e4::FUN_00445480(int x, int y, int layer, Type_004127b0 *out)
{
    int best = 0x7fffffff;
    int found = 0;
    int none_free = 1;
    RECT area = FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - 1;
    if (left < area.left)
        left = area.left;
    int right = x + 1;
    if (right >= area.right)
        right = area.right - 1;
    int top = y - 1;
    if (top < area.top)
        top = area.top;
    int bottom = y + 1;
    if (bottom >= area.bottom)
        bottom = area.bottom - 1;
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            if (column == x && row == y)
                continue;
            if (!(absolute(column - x) == 0 && absolute(row - y) == 1
                  || absolute(column - x) == 1 && absolute(row - y) == 0))
                continue;
            CONSIDER(column, row, 1)
        }
    return found;
}

// MFC's Add for a corner
static __forceinline void add_corner(Class_0072d8b0 *corners, int x, int y, int kind)
{
    Type_0044c530 corner((BYTE)x, (BYTE)y, (BYTE)kind);
    int index = corners->field_8;
    corners->FUN_0044c530(index + 1, -1, 1);
    corners->field_4[index] = corner;
}

// The corners to change at the first of its points: the point's own, then the
// ones to the sides of the way from the last point to the next. Kinds 0, 2
// and 4 are for a way that goes on, 1, 3 and 5 for one that begins or ends
void Class_0072d2e4::FUN_00445d20()
{
    int count = field_1bc.field_8;
    CLEAR_CORNERS();
    if (!count)
        return;
    RECT area = FUN_00477690()->FUN_004c82b0()->field_8;
#define POINT(i) field_1bc.field_4[i]
#define AT_X POINT(0).field_0
#define AT_Y POINT(0).field_2
// A corner to the right or below, one or two on, and to the left or above, if
// it's within the area
#define RIGHT(by, kind)                                                                           \
    if (AT_X < area.right - (by))                                                                 \
    add_corner(&field_1dc, AT_X + (by), AT_Y, kind)
#define LEFT(kind)                                                                                \
    if (AT_X > area.left)                                                                         \
    add_corner(&field_1dc, AT_X - 1, AT_Y, kind)
#define BELOW(by, kind)                                                                           \
    if (AT_Y < area.bottom - (by))                                                                \
    add_corner(&field_1dc, AT_X, AT_Y + (by), kind)
#define ABOVE(by, kind)                                                                           \
    if (AT_Y > area.top + (by) - 1)                                                               \
    add_corner(&field_1dc, AT_X, AT_Y - (by), kind)
// Whether the way turns there, that corner beside the point after next
#define TURNS_LEFT                                                                                \
    (count >= 3 && AT_Y - POINT(1).field_2 == 1 && AT_X - POINT(2).field_0 == 1)
#define TURNS_UP                                                                                  \
    (count >= 3 && AT_X - POINT(1).field_0 == 1 && AT_Y - POINT(2).field_2 == 1)
    if (!field_1d0.field_4) {
        add_corner(&field_1dc, AT_X, AT_Y, 1);
        if (count == 1) {
            RIGHT(1, 3);
            LEFT(5);
            RIGHT(2, 5);
        } else if (absolute(AT_X - POINT(1).field_0) <= 0) {
            RIGHT(1, 3);
            RIGHT(2, 5);
            if (!TURNS_LEFT)
                LEFT(5);
        } else {
            BELOW(1, 3);
            BELOW(2, 5);
            if (!TURNS_UP)
                ABOVE(1, 5);
        }
    } else if (count == 1) {
        add_corner(&field_1dc, AT_X, AT_Y, 1);
        if (absolute(AT_X - field_1d0.field_0) <= 0) {
            RIGHT(1, 3);
            LEFT(5);
            RIGHT(2, 5);
        } else {
            BELOW(1, 3);
            ABOVE(1, 5);
            BELOW(2, 5);
        }
    } else {
        add_corner(&field_1dc, AT_X, AT_Y, 0);
        if (absolute(AT_X - field_1d0.field_0) <= 0) {
            int to = AT_X - POINT(1).field_0;
            if (to == 1) {
                RIGHT(1, 2);
                RIGHT(2, 4);
            } else if (to == -1) {
                LEFT(4);
            } else {
                RIGHT(1, 2);
                if (!TURNS_LEFT)
                    LEFT(4);
                RIGHT(2, 4);
            }
        } else {
            int to = AT_Y - POINT(1).field_2;
            if (to == 1) {
                BELOW(1, 2);
                BELOW(2, 4);
            } else if (to == -1) {
                if (field_1d0.field_0 - POINT(1).field_0 == -1) {
                    if (field_1d6.field_4 && field_1d0.field_2 - field_1d6.field_2 == 1) {
                        ABOVE(1, 2);
                        ABOVE(2, 4);
                    } else {
                        RIGHT(1, 2);
                    }
                } else {
                    ABOVE(1, 4);
                }
            } else {
                BELOW(1, 2);
                if (!TURNS_UP)
                    ABOVE(1, 4);
                BELOW(2, 4);
            }
        }
    }
}

// A tile's bits by layer for the ways across its edges and corners: up the
// rows, left, across the corner between them, and up and right
#define WAY_UP(layer) (1 << ((layer) * 4 + 4))
#define WAY_LEFT(layer) (1 << ((layer) * 4 + 5))
#define WAY_UP_LEFT(layer) (1 << ((layer) * 4 + 6))
#define WAY_UP_RIGHT(layer) (1 << ((layer) * 4 + 7))

// Left on a tile no vehicle can stand on, with no way off it, it gets one, to
// the first of the tiles around that one can stand on
void Class_0072d2e4::FUN_00445750()
{
    int layer = field_24.field_4 >> 13;
    int y = high_byte(field_24.field_2);
    int x = high_byte(field_24.field_0);
    DWORD own = DAT_008dc8a0[y][x];
    if (CAN_STAND(own, layer))
        return;
    DWORD up = DAT_008dc8a0[y - 1][x];
    if (CAN_STAND(up, layer) && own & WAY_UP(layer))
        return;
    DWORD up_right = DAT_008dc8a0[y - 1][x + 1];
    if (CAN_STAND(up_right, layer) && own & WAY_UP_RIGHT(layer))
        return;
    DWORD right = DAT_008dc8a0[y][x + 1];
    if (CAN_STAND(right, layer) && DAT_008dc8a0[y][x + 1] & WAY_LEFT(layer))
        return;
    DWORD down_right = DAT_008dc8a0[y + 1][x + 1];
    if (CAN_STAND(down_right, layer) && DAT_008dc8a0[y + 1][x + 1] & WAY_UP_LEFT(layer))
        return;
    DWORD down = DAT_008dc8a0[y + 1][x];
    if (CAN_STAND(down, layer) && DAT_008dc8a0[y + 1][x] & WAY_UP(layer))
        return;
    DWORD down_left = DAT_008dc8a0[y + 1][x - 1];
    if (CAN_STAND(down_left, layer) && DAT_008dc8a0[y + 1][x - 1] & WAY_UP_RIGHT(layer))
        return;
    DWORD left = DAT_008dc8a0[y][x - 1];
    if (CAN_STAND(left, layer) && own & WAY_LEFT(layer))
        return;
    DWORD up_left = DAT_008dc8a0[y - 1][x - 1];
    if (CAN_STAND(up_left, layer) && own & WAY_UP_LEFT(layer))
        return;
    if (CAN_STAND(up, layer))
        DAT_008dc8a0[y][x] = own | WAY_UP(layer);
    else if (CAN_STAND(up_right, layer))
        DAT_008dc8a0[y][x] = own | WAY_UP_RIGHT(layer);
    else if (CAN_STAND(right, layer))
        DAT_008dc8a0[y][x + 1] |= WAY_LEFT(layer);
    else if (CAN_STAND(down_right, layer))
        DAT_008dc8a0[y + 1][x + 1] |= WAY_UP_LEFT(layer);
    else if (CAN_STAND(down, layer))
        DAT_008dc8a0[y + 1][x] |= WAY_UP(layer);
    else if (CAN_STAND(down_left, layer))
        DAT_008dc8a0[y + 1][x - 1] |= WAY_UP_RIGHT(layer);
    else if (CAN_STAND(left, layer))
        DAT_008dc8a0[y][x] = own | WAY_LEFT(layer);
    else if (CAN_STAND(up_left, layer))
        DAT_008dc8a0[y][x] = own | WAY_UP_LEFT(layer);
}

// MFC's RemoveAt for one of the corners
static __forceinline void remove_at(Class_0072d8b0 *corners, int index)
{
    int move = corners->field_8 - (index + 1);
    if (move)
        memcpy(&corners->field_4[index], &corners->field_4[index + 1],
               move * sizeof *corners->field_4);
    corners->field_8--;
}

// The corners it's to change: those by a building, a bridge's end or water
// taken out, then the rest given their heights: their mean, and more or less
// by each one's kind; those are out again that go the wrong way or under
// water. The one after a corner taken out in the second round is passed over
void Class_0072d2e4::FUN_00446fe0()
{
    if (!field_1bc.field_8)
        return;
    int layer = field_24.field_4 >> 13;
    int i = 0;
    while (i < field_1dc.field_8) {
        int y = field_1dc.field_4[i].field_1;
        int x = field_1dc.field_4[i].field_0;
        if (standing(x, y, layer) == 4 || standing(x - 1, y, layer) == 4
            || standing(x, y - 1, layer) == 4 || standing(x - 1, y - 1, layer) == 4
            || (DAT_008780a0[y][x] & 7) == 1
            || !layer && (DAT_008dc8a0[y][x] & 15) == 6
            || DAT_0073a894 & 1 << ground(DAT_008dc8a0[y][x], layer)
            || (DAT_008180a0[y][x] & 0x1fff) >= HEIGHT(layer, x, y))
            remove_at(&field_1dc, i);
        else
            i++;
    }
    int left = field_1dc.field_8;
    if (!left)
        return;
    int sum = 0;
    for (i = 0; i < left; i++)
        sum += HEIGHT(layer, field_1dc.field_4[i].field_0, field_1dc.field_4[i].field_1);
    int mean = sum / field_1dc.field_8;
    for (i = 0; i < field_1dc.field_8; i++) {
        int height = HEIGHT(layer, field_1dc.field_4[i].field_0, field_1dc.field_4[i].field_1);
        Type_0044c530 *corner = &field_1dc.field_4[i];
        switch (corner->field_2) {
        case 0:
        case 2:
            corner->field_c = mean - 0xa0;
            break;
        case 1:
        case 3:
            corner->field_c = mean - 0x50;
            break;
        case 4:
            corner->field_c = mean + 0x80;
            break;
        case 5:
            corner->field_c = mean + 0x40;
            break;
        default:
            corner->field_c = mean;
            break;
        }
        if (corner->field_2 <= 5) {
            int own = corner->field_c;
            if ((corner->field_2 <= 3 ? own > height + 0x28 : own < height - 0x28)
                || (DAT_008180a0[corner->field_1][corner->field_0] & 0x1fff) >= own) {
                remove_at(&field_1dc, i);
                continue;
            }
        }
        corner->field_4 = corner->field_c - height;
        corner->field_8 = 0;
        if (field_1b4)
            corner->field_3 = (BYTE)(corner->field_4 / field_1b4);
        else
            corner->field_3 = 0;
        if (!corner->field_3) {
            if (corner->field_4 > 0)
                corner->field_3 = 1;
            else if (corner->field_4 < 0)
                corner->field_3 = 0xff;
        }
    }
}
