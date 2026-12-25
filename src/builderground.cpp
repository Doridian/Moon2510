// The vehicles that build (src/builder.h) and the ground they change: where
// they stand to do it, the heights of the tiles' corners they are to have
// (GroundPointArray, their second array), and which of those are left.
#include <windows.h>
#include "builder.h"
#include "building.h"
#include "player.h"
#include "points.h"
#include "builderwork.h"

extern "C" WORD g_ground_height[256][256];      // the ground's height, by a tile's corner,
extern "C" WORD g_water_height[256][256];       // the water's in the low 13 bits,
extern "C" BYTE g_terrain_kinds[256][256];      // the terrain's kinds, bits 0 to 2; bit 7: turned

// Whether a tile with such corners isn't too steep
extern "C" int __stdcall is_flat_enough(const int *corners);

// Where a tile's corner is among the four, by its column and its row
extern "C" const int g_corner_order[2][2];

const DWORD TUNNEL = 0x80000;
const DWORD TAKEN_BELOW = 0x38000;      // what stands on a tile in the tunnels

// Whether a vehicle can stand on a tile, by its ground's kind
#define CAN_STAND(cell, layer) ((WORD)g_ground_kinds_to_stand & 1 << ground(cell, layer))

// What a tile has of a corner's height
#define HEIGHT(layer, x, y) (!(layer) ? g_ground_height[y][x] : 0x800)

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
    return (BYTE)(g_tiles[y][x] >> (layer * 3 + 12)) & 7;
}

// A tile a vehicle may stand on for its work, taken if it's the nearest free
// one yet, or its own; or, while there's none, the nearest a vehicle is on
#define CONSIDER(column, row, steep)                                                              \
    DWORD cell = g_tiles[row][column];                                                            \
    if (CAN_STAND(cell, layer) && ground(cell, layer) != 6                                        \
        && ((steep) || will_be_flat(column, row, layer))) {                                       \
        int taken = g_tiles[row][column] >> (layer * 3 + 12) & 7;                                 \
        if (!taken || column == high_byte(position.x) && row == high_byte(position.y)) {          \
            found = 1;                                                                            \
            int away_y = absolute(position.y - row * 0x100 - 0x80);                               \
            int away_x = absolute(position.x - column * 0x100 - 0x80);                            \
            int away = length(away_x, away_y);                                                    \
            if (none_free || away < best) {                                                       \
                none_free = 0;                                                                    \
                out->x = (WORD)column;                                                            \
                out->y = (WORD)row;                                                               \
                best = away;                                                                      \
            }                                                                                     \
        } else if (none_free && (taken == 2 || taken == 3 || taken == 1)) {                       \
            found = 1;                                                                            \
            int away_y = absolute(position.y - row * 0x100 - 0x80);                               \
            int away_x = absolute(position.x - column * 0x100 - 0x80);                            \
            int away = length(away_x, away_y);                                                    \
            if (away < best) {                                                                    \
                out->x = (WORD)column;                                                            \
                out->y = (WORD)row;                                                               \
                best = away;                                                                      \
            }                                                                                     \
        }                                                                                         \
    }

#define CLEAR_CORNERS()                                                                           \
    if (corners_to_change.count > 0)                                                              \
        corners_to_change.count = 0

// Where to stand in the tunnels for a point of its list: where it is, if
// that's beside it; on the point before; or on the nearest free tile beside
// it. 0 if there's none
int BuilderVehicle::nearest_tunnel_beside(int index, Position *out)
{
    int best = 0x7fffffff;
    if (index >= points.count)
        return 0;
    Position *points = this->points.elements;
    int x = points[index].x;
    int y = points[index].y;
    int own_x = high_byte(position.x);
    int own_y = high_byte(position.y);
    if (BESIDE(x, y, own_x, own_y)) {
        out->x = (WORD)own_x;
        out->y = (WORD)own_y;
        out->z = 1;
        return 1;
    }
    if (index > 0) {
        int last_x = points[index - 1].x;
        int last_y = points[index - 1].y;
        if (BESIDE(x, y, last_x, last_y)) {
            DWORD cell = g_tiles[last_y][last_x];
            if (cell & TUNNEL
                && (!(cell & TAKEN_BELOW) || last_x == own_x && last_y == own_y)) {
                out->x = points[index - 1].x;
                out->y = this->points.elements[index - 1].y;
                out->z = 1;
                return 1;
            }
        }
    }
    int found = 0;
#define NEARER(to_x, to_y)                                                                        \
    if (g_tiles[to_y][to_x] & TUNNEL && !(g_tiles[to_y][to_x] & TAKEN_BELOW)) {                   \
        int away_y = absolute((to_y) - own_y) * 10;                                               \
        int away_x = absolute((to_x) - own_x) * 10;                                               \
        int away = length(away_x, away_y);                                                        \
        if (away < best) {                                                                        \
            out->x = (WORD)(to_x);                                                                \
            out->y = (WORD)(to_y);                                                                \
            out->z = 1;                                                                           \
            found = 1;                                                                            \
            best = away;                                                                          \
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
int BuilderVehicle::find_work_place(int work, Position *out, int distance)
{
    int best = 0x7fffffff;
    int found = 0;
    int none_free = 1;
    if (!points.count)
        return 0;
    work_ticks = values()->ditch_ticks;
    find_corners_to_change();
    set_corner_heights();
    int layer = position.z >> 13;
#define CAN_WORK(x_, y_, steep)                                                                   \
    (CAN_STAND(g_tiles[y_][x_], layer) && ground(g_tiles[y_][x_], layer) != 6                     \
     && ((steep) || will_be_flat(x_, y_, layer))                                                  \
     && (!standing(x_, y_, layer) || (x_) == high_byte(position.x) && (y_) == high_byte(position.y)))
    // Round the corner from the last two points, for one across from the one
    // before last
    if (work == BUILDS_DITCH && point_before_last.z) {
        int x = points.elements[0].x;
        int y = points.elements[0].y;
        if (absolute(x - point_before_last.x) > 0 && absolute(y - point_before_last.y) > 0) {
            int dx = last_point.x - x;
            if (absolute(dx) > 0)
                x += dx > 0 ? -1 : 1;
            else
                y += last_point.y - y > 0 ? -1 : 1;
            x = (WORD)x;
            y = (WORD)y;
            if (CAN_WORK(x, y, 0)) {
                out->x = (WORD)x;
                out->y = (WORD)y;
                CLEAR_CORNERS();
                return 1;
            }
        }
    }
    if (work == BUILDS_DITCH || work == BUILDS_FLAT_GROUND) {
        if (!last_point.z) {
            // On the far side of the first point from the second
            if (points.count > 1) {
                Position *points = this->points.elements;
                int x = points[0].x;
                int y = points[0].y;
                int dx = points[1].x - x;
                if (absolute(dx) > 0)
                    x += dx > 0 ? -1 : 1;
                else
                    y += points[1].y - y > 0 ? -1 : 1;
                x = (WORD)x;
                y = (WORD)y;
                Level *level = player_part()->get_level();
                if (x >= level->edges.left && x < level->edges.right
                    && y >= level->edges.top && y < level->edges.bottom
                    && CAN_WORK(x, y, work != BUILDS_DITCH)) {
                    out->x = (WORD)x;
                    out->y = (WORD)y;
                    CLEAR_CORNERS();
                    return 1;
                }
            }
        } else {
            // On the last point, or the one before
            if (CAN_WORK(last_point.x, last_point.y, work != BUILDS_DITCH)) {
                out->x = last_point.x;
                out->y = last_point.y;
                CLEAR_CORNERS();
                return 1;
            }
            if (work == BUILDS_DITCH && point_before_last.z
                && CAN_WORK(point_before_last.x, point_before_last.y, 0)) {
                out->x = point_before_last.x;
                out->y = point_before_last.y;
                CLEAR_CORNERS();
                return 1;
            }
        }
    }
    RECT area = player_part()->get_level()->edges;
    int x = points.elements[0].x;
    int y = points.elements[0].y;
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
            if (work == BUILDS_WALL && walls_are_buildings == 1 && last_wall
                && !((Building *)last_wall)->is_off_line_to(points.elements, column, row))
                continue;
            if ((work == BUILDS_WALL || work == BUILDS_WIDE_BRIDGE || work == BUILDS_NARROW_BRIDGE
                || work == BUILDS_WIDE_TUNNEL || work == BUILDS_NARROW_TUNNEL)
                && !BESIDE(column, row, x, y))
                continue;
            CONSIDER(column, row, work != BUILDS_DITCH)
        }
    if (found) {
        CLEAR_CORNERS();
        return 1;
    }
    if (work == BUILDS_DITCH) {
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
int BuilderVehicle::will_be_flat(int x, int y, int layer)
{
    if (!CAN_STAND(g_tiles[y][x], layer))
        return 0;
    int corners[4];
    int height = 0;
    int count = corners_to_change.count;
    for (int row = y; row <= y + 1; row++)
        for (int column = x; column <= x + 1; column++) {
            int i;
            for (i = 0; i < count; i++)
                if (column == corners_to_change.elements[i].x && row == corners_to_change.elements[i].y) {
                    height = corners_to_change.elements[i].wanted_height;
                    break;
                }
            if (i == count)
                height = HEIGHT(layer, column, row);
            corners[g_corner_order[column - x][row - y]] = height;
        }
    return is_flat_enough(corners);
}

// Where to stand for a tile: the nearest one beside it that's free, or its
// own; failing those the nearest a vehicle stands on. 0 if there's none
int BuilderVehicle::place_beside_tile(int x, int y, int layer, Position *out)
{
    int best = 0x7fffffff;
    int found = 0;
    int none_free = 1;
    RECT area = player_part()->get_level()->edges;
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
static __forceinline void add_corner(GroundPointArray *corners, int x, int y, int kind)
{
    CornerHeight corner((BYTE)x, (BYTE)y, (BYTE)kind);
    int index = corners->count;
    corners->set_size(index + 1, -1, 1);
    corners->elements[index] = corner;
}

// The corners to change at the first of its points: the point's own, then the
// ones to the sides of the way from the last point to the next. Kinds 0, 2
// and 4 are for a way that goes on, 1, 3 and 5 for one that begins or ends
void BuilderVehicle::find_corners_to_change()
{
    int count = points.count;
    CLEAR_CORNERS();
    if (!count)
        return;
    RECT area = player_part()->get_level()->edges;
#define POINT(i) points.elements[i]
#define AT_X POINT(0).x
#define AT_Y POINT(0).y
// A corner to the right or below, one or two on, and to the left or above, if
// it's within the area
#define RIGHT(by, kind)                                                                           \
    if (AT_X < area.right - (by))                                                                 \
    add_corner(&corners_to_change, AT_X + (by), AT_Y, kind)
#define LEFT(kind)                                                                                \
    if (AT_X > area.left)                                                                         \
    add_corner(&corners_to_change, AT_X - 1, AT_Y, kind)
#define BELOW(by, kind)                                                                           \
    if (AT_Y < area.bottom - (by))                                                                \
    add_corner(&corners_to_change, AT_X, AT_Y + (by), kind)
#define ABOVE(by, kind)                                                                           \
    if (AT_Y > area.top + (by) - 1)                                                               \
    add_corner(&corners_to_change, AT_X, AT_Y - (by), kind)
// Whether the way turns there, that corner beside the point after next
#define TURNS_LEFT                                                                                \
    (count >= 3 && AT_Y - POINT(1).y == 1 && AT_X - POINT(2).x == 1)
#define TURNS_UP                                                                                  \
    (count >= 3 && AT_X - POINT(1).x == 1 && AT_Y - POINT(2).y == 1)
    if (!last_point.z) {
        add_corner(&corners_to_change, AT_X, AT_Y, 1);
        if (count == 1) {
            RIGHT(1, 3);
            LEFT(5);
            RIGHT(2, 5);
        } else if (absolute(AT_X - POINT(1).x) <= 0) {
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
        add_corner(&corners_to_change, AT_X, AT_Y, 1);
        if (absolute(AT_X - last_point.x) <= 0) {
            RIGHT(1, 3);
            LEFT(5);
            RIGHT(2, 5);
        } else {
            BELOW(1, 3);
            ABOVE(1, 5);
            BELOW(2, 5);
        }
    } else {
        add_corner(&corners_to_change, AT_X, AT_Y, 0);
        if (absolute(AT_X - last_point.x) <= 0) {
            int to = AT_X - POINT(1).x;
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
            int to = AT_Y - POINT(1).y;
            if (to == 1) {
                BELOW(1, 2);
                BELOW(2, 4);
            } else if (to == -1) {
                if (last_point.x - POINT(1).x == -1) {
                    if (point_before_last.z && last_point.y - point_before_last.y == 1) {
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
void BuilderVehicle::make_way_off()
{
    int layer = position.z >> 13;
    int y = high_byte(position.y);
    int x = high_byte(position.x);
    DWORD own = g_tiles[y][x];
    if (CAN_STAND(own, layer))
        return;
    DWORD up = g_tiles[y - 1][x];
    if (CAN_STAND(up, layer) && own & WAY_UP(layer))
        return;
    DWORD up_right = g_tiles[y - 1][x + 1];
    if (CAN_STAND(up_right, layer) && own & WAY_UP_RIGHT(layer))
        return;
    DWORD right = g_tiles[y][x + 1];
    if (CAN_STAND(right, layer) && g_tiles[y][x + 1] & WAY_LEFT(layer))
        return;
    DWORD down_right = g_tiles[y + 1][x + 1];
    if (CAN_STAND(down_right, layer) && g_tiles[y + 1][x + 1] & WAY_UP_LEFT(layer))
        return;
    DWORD down = g_tiles[y + 1][x];
    if (CAN_STAND(down, layer) && g_tiles[y + 1][x] & WAY_UP(layer))
        return;
    DWORD down_left = g_tiles[y + 1][x - 1];
    if (CAN_STAND(down_left, layer) && g_tiles[y + 1][x - 1] & WAY_UP_RIGHT(layer))
        return;
    DWORD left = g_tiles[y][x - 1];
    if (CAN_STAND(left, layer) && own & WAY_LEFT(layer))
        return;
    DWORD up_left = g_tiles[y - 1][x - 1];
    if (CAN_STAND(up_left, layer) && own & WAY_UP_LEFT(layer))
        return;
    if (CAN_STAND(up, layer))
        g_tiles[y][x] = own | WAY_UP(layer);
    else if (CAN_STAND(up_right, layer))
        g_tiles[y][x] = own | WAY_UP_RIGHT(layer);
    else if (CAN_STAND(right, layer))
        g_tiles[y][x + 1] |= WAY_LEFT(layer);
    else if (CAN_STAND(down_right, layer))
        g_tiles[y + 1][x + 1] |= WAY_UP_LEFT(layer);
    else if (CAN_STAND(down, layer))
        g_tiles[y + 1][x] |= WAY_UP(layer);
    else if (CAN_STAND(down_left, layer))
        g_tiles[y + 1][x - 1] |= WAY_UP_RIGHT(layer);
    else if (CAN_STAND(left, layer))
        g_tiles[y][x] = own | WAY_LEFT(layer);
    else if (CAN_STAND(up_left, layer))
        g_tiles[y][x] = own | WAY_UP_LEFT(layer);
}

// MFC's RemoveAt for one of the corners
static __forceinline void remove_at(GroundPointArray *corners, int index)
{
    int move = corners->count - (index + 1);
    if (move)
        memcpy(&corners->elements[index], &corners->elements[index + 1],
               move * sizeof *corners->elements);
    corners->count--;
}

// The corners it's to change: those by a building, a bridge's end or water
// taken out, then the rest given their heights: their mean, and more or less
// by each one's kind; those are out again that go the wrong way or under
// water. The one after a corner taken out in the second round is passed over
void BuilderVehicle::set_corner_heights()
{
    if (!points.count)
        return;
    int layer = position.z >> 13;
    int i = 0;
    while (i < corners_to_change.count) {
        int y = corners_to_change.elements[i].y;
        int x = corners_to_change.elements[i].x;
        if (standing(x, y, layer) == 4 || standing(x - 1, y, layer) == 4
            || standing(x, y - 1, layer) == 4 || standing(x - 1, y - 1, layer) == 4
            || (g_terrain_kinds[y][x] & 7) == 1
            || !layer && (g_tiles[y][x] & 15) == 6
            || g_water_kinds & 1 << ground(g_tiles[y][x], layer)
            || (g_water_height[y][x] & 0x1fff) >= HEIGHT(layer, x, y))
            remove_at(&corners_to_change, i);
        else
            i++;
    }
    int left = corners_to_change.count;
    if (!left)
        return;
    int sum = 0;
    for (i = 0; i < left; i++)
        sum += HEIGHT(layer, corners_to_change.elements[i].x, corners_to_change.elements[i].y);
    int mean = sum / corners_to_change.count;
    for (i = 0; i < corners_to_change.count; i++) {
        int height = HEIGHT(layer, corners_to_change.elements[i].x, corners_to_change.elements[i].y);
        CornerHeight *corner = &corners_to_change.elements[i];
        switch (corner->corner_kind) {
        case 0:
        case 2:
            corner->wanted_height = mean - 0xa0;
            break;
        case 1:
        case 3:
            corner->wanted_height = mean - 0x50;
            break;
        case 4:
            corner->wanted_height = mean + 0x80;
            break;
        case 5:
            corner->wanted_height = mean + 0x40;
            break;
        default:
            corner->wanted_height = mean;
            break;
        }
        if (corner->corner_kind <= 5) {
            int own = corner->wanted_height;
            if ((corner->corner_kind <= 3 ? own > height + 0x28 : own < height - 0x28)
                || (g_water_height[corner->y][corner->x] & 0x1fff) >= own) {
                remove_at(&corners_to_change, i);
                continue;
            }
        }
        corner->to_rise = corner->wanted_height - height;
        corner->risen = 0;
        if (work_ticks)
            corner->step = (BYTE)(corner->to_rise / work_ticks);
        else
            corner->step = 0;
        if (!corner->step) {
            if (corner->to_rise > 0)
                corner->step = 1;
            else if (corner->to_rise < 0)
                corner->step = 0xff;
        }
    }
}
