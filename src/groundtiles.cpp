// What a level's ground is, worked out from its corners' kinds and heights
// (ground_changed_in): which tile each cell shows and which way it's cut, whether one can go over it
// and to which cells around it, and where the water is. A level does it as
// it's loaded, the game where the ground has changed, and the map editor.
#include <windows.h>
#include <string.h>
#include "liquid.h"
#include "editor.h"
#include "region.h"
#include "port.h"

extern "C" int g_bridge_height_tolerance;  // how much the ground may bend from a cell to the next,
extern "C" int g_diagonal_height_tolerance;  // across a corner,
extern "C" int g_most_tile_bend;        // and within a cell;
extern "C" int g_most_tile_rise;        // from which rise on a cell can't be gone over,
extern "C" int g_most_flat_tile_rise;   // or not by all;
extern "C" int g_deep_water_depth;      // and from which depth on water is deep
extern "C" DWORD g_way_back_steps[0x19cc];    // the way a search has come, ten steps in each

extern "C" int __stdcall corners_kind(const int *corners);
extern "C" int __stdcall make_tunnel_walls(int left, int top, int right, int bottom);
extern "C" int __stdcall leave_ways_in_area(const RECT *area, int layer);
extern "C" int __stdcall settle_all_in(const RECT *area, int layer);

// What a cell is, in the low bits of its word (g_tiles). GROUND_WIDE,
// ROUGH_WIDE and DEEP_WIDE have none but their own around them.
enum {
    GROUND, ROUGH, GROUND_WIDE, ROUGH_WIDE, BUILT = 5, SHORE, SLOPE, SHALLOW, DEEP, DEEP_WIDE,
    BLOCKED, BLOCKED_12, BLOCKED_WATER = 14, OUTSIDE
};

// What the map view is told has changed
enum { CHANGED_CELL = 1, CHANGED_WATER = 2, CHANGED_KIND = 8 };

static __forceinline int cell_is(DWORD cell) { return cell & 0xf; }

static __forceinline void set_cell(int x, int y, int what)
{
    g_tiles[y][x] = g_tiles[y][x] & ~0xf | what;
    tell_map(CHANGED_CELL, x, y, 0);
}

// The kinds of a cell's four corners, around it
static __forceinline void kinds_around(int x, int y, int *kinds)
{
    kinds[0] = kind_at(x, y);
    kinds[1] = kind_at(x + 1, y);
    kinds[2] = kind_at(x + 1, y + 1);
    kinds[3] = kind_at(x, y + 1);
}

static __forceinline int lower(int a, int b) { return a < b ? a : b; }
static __forceinline int higher(int a, int b) { return a >= b ? a : b; }

static __forceinline void at_least(LONG &value, int least)
{
    if (value <= least)
        value = least;
}
static __forceinline void at_most(LONG &value, int most)
{
    if (value >= most)
        value = most;
}

static __forceinline int magnitude(int value) { return value < 0 ? -value : value; }

// --- a corner painted -----------------------------------------------------------------

// Around the corner that's painted, the corners two away on each side, and
// the cells between them
enum { NEAR_CORNERS = 5, NEAR_CELLS = 4 };

static const BYTE around[8][2] = {      // the eight corners next to it, y and x
    { 1, 1 }, { 1, 2 }, { 1, 3 }, { 2, 3 }, { 3, 3 }, { 3, 2 }, { 3, 1 }, { 2, 1 }
};

// The corners' kinds tried until there's a tile for each cell
struct Painting
{
    BYTE kinds[NEAR_CORNERS][NEAR_CORNERS];
    int tiles[NEAR_CORNERS][NEAR_CORNERS];  // of NEAR_CELLS each way; -1: not found yet
    BYTE choices[8][3];                 // the kinds each of the eight may be,
    BYTE count[8];                      // how many,
    BYTE tried[8];                      // and which it is

    BYTE &kind(int corner) { return kinds[around[corner][0]][around[corner][1]]; }
    void forget(int corner);
    void next(int corner);
    void choose(int corner) { kind(corner) = choices[corner][tried[corner]]; }
};

// The tiles of the four cells at one of the eight corners
void Painting::forget(int corner)
{
    int row = around[corner][0], column = around[corner][1];
    tiles[row - 1][column - 1] = -1;
    tiles[row - 1][column] = -1;
    tiles[row][column - 1] = -1;
    tiles[row][column] = -1;
}

// The next of its kinds that's another than it has
void Painting::next(int corner)
{
    do
        tried[corner]++;
    while (tried[corner] < count[corner] && kind(corner) == choices[corner][tried[corner]]);
}

// One of so many tiles, by chance
static __forceinline WORD any_of(const WORD *tiles, int count)
{
    return tiles[-(int)((land_random() - 1) * count * (float)(-1.0f / 0x7fff))];
}

// A corner of another kind (-1: the one it has, and another tile for its
// cell), and the corners around it with it where there'd be no tiles
// otherwise. 0 if it can't be.
extern "C" int __stdcall lay_corner_kind(int kind, int second, int x, int y)
{
    Level *level = g_current_level;
    const RECT &edges = level->edges;
    if (!g_paint_over_kinds[kind_at(x, y)])
        return 0;
    Painting painting;
    int corners[4];
    WORD tiles[16];
    int row, column, i;
    int at_x, at_y;
    for (row = 0, at_y = y - 2; at_y <= y + 2; row++, at_y++)
        for (column = 0, at_x = x - 2; at_x <= x + 2; column++, at_x++) {
            painting.tiles[row][column] = -1;
            if (at_x < edges.left || at_x >= edges.right || at_y < edges.top
                || at_y >= edges.bottom)
                painting.kinds[row][column] = 3;
            else
                painting.kinds[row][column] = g_terrain_kinds[at_y][at_x] & 7;
        }

    if (kind == -1 || kind == painting.kinds[2][2]) {
        corners[0] = painting.kinds[2][2];
        corners[1] = painting.kinds[2][3];
        corners[2] = painting.kinds[3][3];
        corners[3] = painting.kinds[3][2];
        if (corners[0] != corners[1] || corners[1] != corners[2] || corners[2] != corners[3])
            return 1;
        int count = tiles_for_corners(corners, second, tiles, 0);
        if (count == 0)
            return 0;
        // (the original reads the tiles around here, and does nothing with them)
        BYTE *own = &g_terrain_kinds[y][x];
        WORD tile = any_of(tiles, count);
        if (*own & 0x80)
            tile |= 0x8000;
        g_cell_tiles[y][x] = tile;
        if (second)
            *own |= 8;
        else
            *own &= ~8;
        return 1;
    }

    painting.kinds[2][2] = (BYTE)kind;
    for (i = 0; i < 8; i++) {
        BYTE old = painting.kind(i);
        BYTE *choices = painting.choices[i];
        painting.tried[i] = 0;
        painting.count[i] = 1;
        choices[0] = old;
        choices[1] = 0;
        choices[2] = 0;
        if (!g_paint_over_kinds[old])
            continue;
        if (old != kind)
            choices[painting.count[i]++] = (BYTE)kind;
        if (old != 3)
            choices[painting.count[i]++] = 3;
    }

    // Around it from corner to corner, each one's four cells
    int corner = 0;
    int attempts = 0;
    for (;;) {
        int found = 1;
        for (i = 0; i < 4; i++) {
            row = around[corner][0] - 1 + i / 2;
            column = around[corner][1] - 1 + i % 2;
            if (painting.tiles[row][column] != -1)
                continue;
            corners[0] = painting.kinds[row][column] & 7;
            corners[1] = painting.kinds[row][column + 1] & 7;
            corners[2] = painting.kinds[row + 1][column + 1] & 7;
            corners[3] = painting.kinds[row + 1][column] & 7;
            int count = tiles_for_corners(corners, 0, tiles, 0);
            attempts++;
            if (count == 0) {
                found = 0;
                break;
            }
            painting.tiles[row][column] = any_of(tiles, count);
        }
        if (found) {
            int missing = 0;
            for (row = 0; row < NEAR_CELLS; row++)
                for (column = 0; column < NEAR_CELLS; column++)
                    if (painting.tiles[row][column] == -1)
                        missing = 1;
            if (!missing)
                break;
            corner = (corner + 2) & 7;
            continue;
        }
        // Another kind for the corner; then for the one after it, and before it
        if (attempts > 120)
            return 0;
        painting.forget(corner);
        painting.next(corner);
        if (painting.tried[corner] == painting.count[corner]) {
            painting.tried[corner] = 0;
            int after = (corner + 1) & 7;
            painting.forget(after);
            painting.next(after);
            if (painting.tried[after] == painting.count[after]) {
                painting.tried[after] = 0;
                int before = (corner + 7) & 7;
                painting.next(before);
                painting.forget(before);
                if (painting.tried[before] >= painting.count[before])
                    return 0;
                painting.choose(before);
            }
            painting.choose(after);
        }
        painting.choose(corner);
    }

    for (row = 0; row < NEAR_CELLS; row++)
        for (column = 0; column < NEAR_CELLS; column++) {
            int at_x = x - 2 + column, at_y = y - 2 + row;
            if (at_x < edges.left || at_x + 1 >= edges.right || at_y < edges.top
                || at_y + 1 >= edges.bottom)
                continue;
            if (painting.kinds[row][column] != kind_at(at_x, at_y)
                || painting.kinds[row][column + 1] != kind_at(at_x + 1, at_y)
                || painting.kinds[row + 1][column + 1] != kind_at(at_x + 1, at_y + 1)
                || painting.kinds[row + 1][column] != kind_at(at_x, at_y + 1))
                g_cell_tiles[at_y][at_x] = painting.tiles[row][column]
                    | (g_terrain_kinds[at_y][at_x] & 0x80 ? 0x8000 : 0);
        }
    for (row = 0; row < NEAR_CORNERS; row++)
        for (column = 0; column < NEAR_CORNERS; column++) {
            int at_x = x - 2 + column, at_y = y - 2 + row;
            if (at_x < edges.left || at_x >= edges.right || at_y < edges.top
                || at_y >= edges.bottom)
                continue;
            g_terrain_kinds[at_y][at_x] = g_terrain_kinds[at_y][at_x] & 0xf8 | painting.kinds[row][column];
            tell_map(CHANGED_KIND, at_x, at_y, 0);
        }
    return 1;
}

// --- where one can go -----------------------------------------------------------------

enum { NORTH = 0x10, WEST = 0x20, NORTH_WEST = 0x40, NORTH_EAST = 0x80 };

// Whether the ground goes on over an edge much as it came: not a bend of
// more than so much
static __forceinline int goes_on(int before, int edge, int after, int most)
{
    return edge - before >= after - edge - most && edge - before <= after - edge + most;
}

static __forceinline int can_leave(DWORD cell)
{
    return cell_is(cell) != BLOCKED && cell_is(cell) != BLOCKED_12;
}

// The ways from each cell of some (the last row and column with them) to the
// ones around it. 1 if there are any.
extern "C" int __stdcall mark_steep_cells(RECT tiles)
{
    Level *level = g_current_level;
    const RECT &edges = level->edges;
    int found = 0;
    for (int y = tiles.top; y <= tiles.bottom; y++)
        for (int x = tiles.left; x <= tiles.right; x++) {
            DWORD *cell = &g_tiles[y][x];
            int border = level->border;
            if (!(y > edges.top + border && y < edges.bottom - border - 1
                  && x > edges.left + border && x < edges.right - border - 1)) {
                if (y > edges.top) {
                    *cell &= ~NORTH;
                    if (x > edges.left)
                        *cell &= ~NORTH_WEST;
                    if (x < edges.right - 1)
                        *cell &= ~NORTH_EAST;
                }
                if (y < edges.bottom - 1)
                    g_tiles[y + 1][x] &= ~NORTH;
                if (x > edges.left)
                    *cell &= ~WEST;
                if (x < edges.right - 1)
                    cell[1] &= ~WEST;
                continue;
            }
            if (cell_is(*cell) == BUILT)
                continue;
            *cell &= ~(NORTH | WEST | NORTH_WEST | NORTH_EAST);
            if (!can_leave(*cell))
                continue;
            const WORD *height = &g_ground_height[y][x];
            int own = height[0], right = height[1], across = height[0x101], below = height[0x100];
            int bend;
            if (g_terrain_kinds[y][x] & 0x80)
                bend = right + below - (own + across >> 1) * 2;
            else
                bend = own + across - (right + below >> 1) * 2;
            if (magnitude(bend) > g_most_tile_bend) {
                set_cell(x, y, BLOCKED);
                continue;
            }
            int up = y > edges.top + border + 1 && y > 0;
            int back = x > edges.left + border + 1 && x > 0;
            if (up && can_leave(cell[-0x100])
                && goes_on(height[-0x100], own, below, g_bridge_height_tolerance))
                *cell |= NORTH;
            if (back && can_leave(cell[-1]) && goes_on(height[-1], own, right, g_bridge_height_tolerance))
                *cell |= WEST;
            if (up && back && can_leave(cell[-0x101])
                && goes_on(height[-0x101], own, across, g_diagonal_height_tolerance))
                *cell |= NORTH_WEST;
            if (up && x < edges.right - border - 2 && x < edges.right - 1 && can_leave(cell[-0xff])
                && goes_on(height[-0xfe], right, below, g_diagonal_height_tolerance))
                *cell |= NORTH_EAST;
            // (the original compares them with what there was, already cleared)
            if (*cell & (NORTH | WEST | NORTH_WEST | NORTH_EAST))
                found = 1;
        }
    return found;
}

// The steps each way
static const int steps[8][2] = {
    { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 }, { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 }
};

// A search's way back: three bits a step, the first in the highest
struct Trail
{
    int at;
    int shift;

    void start()
    {
        at = 0;
        shift = 27;
        g_way_back_steps[0] = 0;
    }
    int add(int way, int size);
    int take();
};

// 0 if there's no more room
inline int Trail::add(int way, int size)
{
    g_way_back_steps[at] |= way << shift;
    shift -= 3;
    if (shift < 0) {
        at++;
        if (at >= size)
            return 0;
        shift = 27;
        g_way_back_steps[at] = 0;
    }
    return 1;
}

// The last step, or -1 back at the start
inline int Trail::take()
{
    shift += 3;
    if (shift > 27) {
        at--;
        shift = 0;
    }
    if (at < 0)
        return -1;
    int way = g_way_back_steps[at] >> shift & 7;
    g_way_back_steps[at] &= -8 << shift;
    return way;
}

static __forceinline void close_off(int x, int y)
{
    int what = cell_is(g_tiles[y][x]);
    set_cell(x, y, what >= SHALLOW && what <= DEEP_WIDE ? BLOCKED_WATER : OUTSIDE);
}

// The ground one can go over from among some cells (the last row and column
// with them) and that's too small to be of use made ground one can't. 1 if
// there was any.
extern "C" int __stdcall block_small_ground(RECT tiles)
{
    Level *level = g_current_level;
    const RECT &edges = level->edges;
    int least = level->least_passable_cells;
    int size = (edges.bottom - edges.top + 1) * (edges.right - edges.left + 1);
    DWORD seen[256][8];
    memset(seen, 0, sizeof seen);
    int found = 0;
    for (int from_y = tiles.top; from_y <= tiles.bottom; from_y++)
        for (int from_x = tiles.left; from_x <= tiles.right; from_x++) {
            DWORD cell = g_tiles[from_y][from_x];
            if (cell_is(cell) == BLOCKED || cell_is(cell) == BLOCKED_12
                || cell_is(cell) == OUTSIDE || cell_is(cell) == BUILT || (cell & 0x7000) == 0x4000
                || seen[from_y][from_x >> 5] & 1 << (from_x & 31))
                continue;
            // How much there is
            Trail trail;
            int x = from_x, y = from_y;
            int count = 1;
            int way = 0;
            seen[y][x >> 5] |= 1 << (x & 31);
            trail.start();
            for (;;) {
                while (way < 8) {
                    int to_x = x + steps[way][0], to_y = y + steps[way][1];
                    if (is_open(x, y, 0, way) && !(seen[to_y][to_x >> 5] & 1 << (to_x & 31))
                        && (count <= least || to_x >= tiles.left && to_x <= tiles.right
                            && to_y >= tiles.top && to_y <= tiles.bottom)) {
                        x = to_x;
                        y = to_y;
                        seen[y][x >> 5] |= 1 << (x & 31);
                        count++;
                        if (!trail.add(way, size))
                            return 0;
                        way = 0;
                    } else
                        way++;
                }
                way = trail.take();
                if (way < 0)
                    break;
                x -= steps[way][0];
                y -= steps[way][1];
            }
            if (count > least)
                continue;
            // The same again, closing it: and what an earlier search has seen
            // next to it, as far as the count goes
            found = 1;
            way = 0;
            seen[y][x >> 5] &= ~(1 << (x & 31));
            trail.start();
            close_off(x, y);
            for (;;) {
                while (way < 8) {
                    int to_x = x + steps[way][0], to_y = y + steps[way][1];
                    if (is_open(x, y, 0, way) && seen[to_y][to_x >> 5] & 1 << (to_x & 31)) {
                        x = to_x;
                        y = to_y;
                        close_off(x, y);
                        seen[y][x >> 5] &= ~(1 << (x & 31));
                        count--;
                        if (!trail.add(way, size))
                            return 1;
                        way = 0;
                    } else
                        way++;
                }
                if (count < 1)
                    break;
                way = trail.take();
                if (way < 0)
                    break;
                x -= steps[way][0];
                y -= steps[way][1];
            }
        }
    return found;
}

// Which cells have room around them for the largest: none but the like of
// them in a square of so many. The original keeps the square's cells as bits
// from one cell to the next, going back and forth; here they're looked at
// again for each, in the same order.
extern "C" void __stdcall mark_roomy_cells(RECT tiles, int size)
{
    Level *level = g_current_level;
    const RECT &edges = level->edges;
    int half = size / 2;
    int border = higher(level->border, half);
    int top = higher(tiles.top - half, edges.top + border);
    int left = higher(tiles.left - half, edges.left + border);
    int right = lower(tiles.right + half, edges.right - border - 1);
    int bottom = lower(tiles.bottom + half, edges.bottom - border - 1);
    if (top >= bottom || left >= right)
        return;
    for (int y = top; y <= bottom; y++)
        for (int n = left; n <= right; n++) {
            int x = (y - top) & 1 ? left + right - n : n;
            int what = cell_is(g_tiles[y][x]);
            if (what > ROUGH_WIDE && what != DEEP && what != DEEP_WIDE)
                continue;
            int not_ground = 0, not_rough = 0, not_deep = 0;
            for (int row = y - half; row <= y + half; row++)
                for (int column = x - half; column <= x + half; column++) {
                    DWORD cell = g_tiles[row][column];
                    switch (cell_is(cell)) {
                    case GROUND:
                    case GROUND_WIDE:
                        not_deep = 1;
                        break;
                    case ROUGH:
                    case ROUGH_WIDE:
                    case SLOPE:
                        not_ground = not_deep = 1;
                        break;
                    case DEEP:
                    case DEEP_WIDE:
                        not_ground = not_rough = 1;
                        break;
                    default:
                        not_ground = not_rough = not_deep = 1;
                    }
                    if ((cell & 0x7000) == 0x4000)
                        not_ground = not_rough = not_deep = 1;
                }
            int now = what;
            switch (what) {
            case GROUND:
            case GROUND_WIDE:
                now = not_ground ? GROUND : GROUND_WIDE;
                break;
            case ROUGH:
            case ROUGH_WIDE:
                now = not_rough ? ROUGH : ROUGH_WIDE;
                break;
            case DEEP:
            case DEEP_WIDE:
                now = not_deep ? DEEP : DEEP_WIDE;
                break;
            }
            if (now != what)
                set_cell(x, y, now);
        }
}

// --- the water ------------------------------------------------------------------------

static __forceinline int is_dry(int x, int y)
{
    return (g_water_height[y][x] & 0x1fff) < g_ground_height[y][x];
}

// The water taken from under ground that's dry all around
extern "C" void __stdcall remove_water_under_dry_ground(RECT tiles)
{
    Level *level = g_current_level;
    const RECT &edges = level->edges;
    int right = lower(tiles.right, edges.right);
    int bottom = lower(tiles.bottom, edges.bottom);
    for (int y = tiles.top; y < bottom; y++)
        for (int x = tiles.left; x < right; x++) {
            if (!is_dry(x, y) || !is_dry(x + 1, y) || !is_dry(x + 1, y + 1) || !is_dry(x, y + 1))
                continue;
            int up = y > edges.top, down = y + 2 < edges.bottom;
            int after = x + 2 < edges.right;
            if (x > edges.left
                && (up && !is_dry(x - 1, y - 1) || !is_dry(x - 1, y + 1) || !is_dry(x - 1, y)
                    || down && !is_dry(x - 1, y + 2)))
                continue;
            if (up && (!is_dry(x, y - 1) || after && !is_dry(x + 2, y - 1) || !is_dry(x + 1, y - 1)))
                continue;
            if (down
                && (after && !is_dry(x + 2, y + 2) || !is_dry(x + 1, y + 2) || !is_dry(x, y + 2)))
                continue;
            if (after && (!is_dry(x + 2, y) || !is_dry(x + 2, y + 1)))
                continue;
            for (int row = y; row <= y + 1; row++)
                for (int column = x; column <= x + 1; column++) {
                    g_water_height[row][column] &= 0xe000;
                    tell_map(CHANGED_WATER, column, row, 0);
                }
        }
}

// --- all of it ------------------------------------------------------------------------

// A tile among those there are, in their order
static __forceinline int is_among(const WORD *tiles, int count, WORD tile)
{
    int first = 0, last = count - 1;
    if (last < 0 || tile < tiles[0] || tile > tiles[last])
        return 0;
    while (first <= last) {
        int middle = (first + last) / 2;
        if (tiles[middle] == tile)
            return 1;
        if (tiles[middle] < tile)
            first = middle + 1;
        else
            last = middle - 1;
    }
    return 0;
}

static __forceinline int alike(const int *kinds, int kind)
{
    return kinds[0] == kind && kinds[1] == kind && kinds[2] == kind && kinds[3] == kind;
}

// The ground of a cell that's too steep for some: rough ground stays what it is
static __forceinline int slope(const int *kinds)
{
    int what = corners_kind(kinds);
    return what == ROUGH || what == BLOCKED ? what : SLOPE;
}

// A cell's four corners painted
static __forceinline void paint(int kind, int x, int y)
{
    lay_corner_kind(kind, 0, x, y);
    lay_corner_kind(kind, 0, x + 1, y);
    lay_corner_kind(kind, 0, x + 1, y + 1);
    lay_corner_kind(kind, 0, x, y + 1);
}

static __forceinline void clear_kind(int x, int y)
{
    g_terrain_kinds[y][x] &= 0xf8;
    tell_map(CHANGED_KIND, x, y, 0);
}

static __forceinline int is_blocked(int x, int y) { return cell_is(g_tiles[y][x]) == BLOCKED; }

static __forceinline int is_over(int x, int y, int height) { return g_ground_height[y][x] > height; }

// Whether a cell is under a slope one can't go over: one next to it, with a
// corner of theirs over all of the cell's
static __forceinline int is_under(const RECT &edges, int x, int y, int height)
{
    int before = x > edges.left, after = x + 1 < edges.right;
    int up = y > edges.top, down = y + 1 < edges.bottom;
    return before && up && is_blocked(x - 1, y - 1) && is_over(x - 1, y - 1, height)
        || up && is_blocked(x, y - 1) && (is_over(x, y - 1, height) || is_over(x + 1, y - 1, height))
        || up && after && is_blocked(x + 1, y - 1) && is_over(x + 2, y - 1, height)
        || after && is_blocked(x + 1, y) && (is_over(x + 2, y, height) || is_over(x + 2, y + 1, height))
        || after && down && is_blocked(x + 1, y + 1) && is_over(x + 2, y + 2, height)
        || down && is_blocked(x, y + 1) && (is_over(x, y + 2, height) || is_over(x + 1, y + 2, height))
        || before && down && is_blocked(x - 1, y + 1) && is_over(x - 1, y + 2, height)
        || before && is_blocked(x - 1, y) && (is_over(x - 1, y, height) || is_over(x - 1, y + 1, height));
}

// How deep the ground is under water at a corner: below 0
static __forceinline int over_water(int x, int y)
{
    return g_ground_height[y][x] - (g_water_height[y][x] & 0x1fff);
}

// A way from a cell under water, if the one it leads to can be gone over
static __forceinline void set_way(DWORD *cell, int to, DWORD way, int bare)
{
    if (cell_is(cell[to]) != BLOCKED && cell_is(cell[to]) != BUILT && bare)
        *cell |= way;
    else
        *cell &= ~way;
}

// A cell's way on the surface closed; its bit is where is_open looks for it
static __forceinline void close_way(int x, int y, int way)
{
    if (way == 1 || way == 6)
        x++;
    if (way == 7)
        x--;
    if (way == 7 || way == 2 || way == 6)
        y++;
    g_tiles[y][x] &= ~(1 << (way % 2 + (way / 4 + 2) * 2));
}

// A cell's corners' heights, around it, and which is the highest and the lowest
struct Cell_heights {
    int height[4];
    int highest;
    int lowest;

    __forceinline void take(int x, int y)
    {
        int i;
        const WORD *ground = &g_ground_height[y][x];
        height[0] = ground[0];
        height[1] = ground[1];
        height[2] = ground[0x101];
        height[3] = ground[0x100];
        highest = 0;
        lowest = 0;
        for (i = 1; i < 4; i++)
            if (height[highest] < height[i])
                highest = i;
        for (i = 1; i < 4; i++)
            if (height[i] < height[lowest])
                lowest = i;
    }
};

// The tiles there are for a cell's corners: how many. Without any its corners
// are painted, one of them if that helps
static __forceinline int find_candidates(int x, int y, int *kinds, const Cell_heights &corners, int second,
                                         WORD *candidates)
{
    int direction = 0;
    if (alike(kinds, 1)) {
        int highest = corners.highest;
        int before = highest - 1 < 0 ? 3 : highest - 1;
        direction = corners.height[highest + 1 & 3] < corners.height[before] ? before : highest;
    }
    int count = tiles_for_corners(kinds, second, candidates, direction);
    if (count == 0 && second)
        count = tiles_for_corners(kinds, 0, candidates, direction);
    if (count == 0) {
        if (lay_corner_kind(kinds[1], 0, x, y) || lay_corner_kind(kinds[2], 0, x + 1, y)
            || lay_corner_kind(kinds[3], 0, x + 1, y + 1)
            || lay_corner_kind(kinds[0], 0, x, y + 1))
            kinds_around(x, y, kinds);
        else {
            clear_kind(x, y);
            clear_kind(x + 1, y);
            clear_kind(x + 1, y + 1);
            clear_kind(x, y + 1);
            kinds[0] = kinds[1] = kinds[2] = kinds[3] = 0;
        }
        count = tiles_for_corners(kinds, 0, candidates, direction);
    }
    return count;
}

// One of the tiles by chance (at the edges the original takes one more than
// there are)
static __forceinline int candidate_by_chance(int count)
{
    int random = land_random();
    int step = 0x7fff / count;
    int chosen = 0;
    for (int reached = step; reached <= random; reached += step)
        chosen++;
    return chosen >= count ? 0 : chosen;
}

// A cell cut between the corners that are high and those that are low, by how
// the one before it is
static __forceinline void turn_cut(int &turn, const Cell_heights &corners)
{
    int low = corners.height[corners.lowest], high = corners.height[corners.highest];
    int lows = 0;
    for (int i = 0; i < 4; i++)
        if (magnitude(corners.height[i] - low) <= magnitude(corners.height[i] - high))
            lows |= 1 << i;
    switch (lows) {
    case 1:
    case 4:
    case 11:
    case 14:
        turn = 3;
        break;
    case 3:
    case 6:
    case 9:
    case 12:
        if (!(turn & 1))
            turn = ~turn & 3;
        turn |= 1;
        break;
    case 5:
    case 10:
        if (!(turn & 1))
            turn = ~turn & 3;
        turn &= ~1;
        break;
    default:
        turn = 1;
    }
}

// A cell shown with a tile, cut one way or the other
static __forceinline void show_tile(int x, int y, WORD tile, int turn)
{
    if (turn & 2) {
        g_cell_tiles[y][x] = tile | 0x8000;
        g_terrain_kinds[y][x] |= 0x80;
    } else {
        g_cell_tiles[y][x] = tile;
        g_terrain_kinds[y][x] &= 0x7f;
    }
}

// Whether one can go over a cell, by its slope and its corners' kinds
static __forceinline void set_passable(const Level *level, int x, int y, int *kinds, int low, int high,
                                       int some, int most)
{
    const RECT &edges = level->edges;
    if (high - low > some)
        set_cell(x, y, high - low > most ? BLOCKED : slope(kinds));
    else if (g_paints_blocked_ground && corners_kind(kinds) == BLOCKED)
        set_cell(x, y, GROUND);
    else
        set_cell(x, y, corners_kind(kinds));
    if (g_paints_blocked_ground && is_blocked(x, y) && !alike(kinds, 1)) {
        paint(1, x, y);
        kinds[0] = kinds[1] = kinds[2] = kinds[3] = 1;
    }
    if (can_leave(g_tiles[y][x]) && is_under(edges, x, y, high)) {
        set_cell(x, y, slope(kinds));
        if (g_paints_blocked_ground && !alike(kinds, 3))
            paint(2, x, y);
    }
    if (y <= edges.top + level->border || y >= edges.bottom - level->border - 1
        || x <= edges.left + level->border || x >= edges.right - level->border - 1)
        set_cell(x, y, OUTSIDE);
}

// What the ground of some tiles is, on a layer: the tunnels' only their
// walls. Whether anything has changed that others need to know.
extern "C" int __stdcall ground_changed_in(Level *level, RECT tiles, int layer)
{
    const RECT &edges = level->edges;
    // All of it: then each cell gets another tile
    int whole = tiles.left == edges.left && tiles.top == edges.top && tiles.right == edges.right
        && tiles.bottom == edges.bottom;
    at_most(tiles.right, edges.right - 1);
    at_most(tiles.bottom, edges.bottom - 1);
    if (layer == 1) {
        // (the original ors a variable to it that it hasn't set)
        int changed = make_tunnel_walls(tiles.left, tiles.top, tiles.right, tiles.bottom);
        return leave_ways_in_area(&tiles, 1) | changed;
    }

    int most = g_most_tile_rise, some = g_most_flat_tile_rise;
    int x, y, i;
    for (y = tiles.top; y < tiles.bottom; y++) {
        int turn = 0;                   // how the cell is cut: goes on from the one before it
        for (x = tiles.left; x < tiles.right; x++) {
            int second = g_terrain_kinds[y][x] & 8;
            int kinds[4];
            kinds_around(x, y, kinds);
            Cell_heights corners;
            corners.take(x, y);
            WORD candidates[16];
            int count = find_candidates(x, y, kinds, corners, second, candidates);

            // The one it has, or another by chance, not that of a cell next to it
            DWORD *shown = &g_cell_tiles[y][x];
            WORD tile = (WORD)*shown & 0x7fff;
            // (without any even now the original divides by 0)
            if (count && (whole || !is_among(candidates, count, tile))) {
                int chosen = candidate_by_chance(count);
                if (x > edges.left && y > edges.top) {
                    int least = 10;
                    for (i = 0; i < count; i++) {
                        if (chosen >= count)
                            chosen = 0;
                        int same = 0;
                        if ((shown[-0x101] & 0x7fff) == candidates[chosen])
                            same++;
                        if ((shown[-1] & 0x7fff) == candidates[chosen])
                            same++;
                        if ((shown[-0x100] & 0x7fff) == candidates[chosen])
                            same++;
                        if (same < least) {
                            least = same;
                            turn = chosen;      // the original's: it has one variable for both
                        }
                        if (same == 0)
                            break;
                        chosen++;
                    }
                    chosen = turn;
                }
                tile = candidates[chosen];
            }

            turn_cut(turn, corners);
            show_tile(x, y, tile, turn);
            if (cell_is(g_tiles[y][x]) != BUILT)
                set_passable(level, x, y, kinds, corners.height[corners.lowest], corners.height[corners.highest],
                             some, most);
        }
    }
    int changed = mark_steep_cells(tiles);
    remove_water_under_dry_ground(tiles);

    // The water, within the border
    at_least(tiles.top, edges.top + level->border + 1);
    at_least(tiles.left, edges.left + level->border + 1);
    at_most(tiles.right, edges.right - level->border - 1);
    at_most(tiles.bottom, edges.bottom - level->border - 1);
    int bare = level->header.liquid != LAVA;
    for (y = tiles.top; y <= tiles.bottom; y++)
        for (x = tiles.left; x <= tiles.right; x++) {
            DWORD *cell = &g_tiles[y][x];
            if (cell_is(*cell) == BUILT)
                continue;
            int a = over_water(x, y), b = over_water(x + 1, y);
            int c = over_water(x + 1, y + 1), d = over_water(x, y + 1);
            if (a < 0 && b < 0 && c < 0 && d < 0) {
                if (y > tiles.top)
                    set_way(cell, -0x100, NORTH, bare);
                if (x > tiles.left)
                    set_way(cell, -1, WEST, bare);
                if (y > tiles.top && x > tiles.left)
                    set_way(cell, -0x101, NORTH_WEST, bare);
                if (y > tiles.top && x < tiles.right)
                    set_way(cell, -0xff, NORTH_EAST, bare);
                set_cell(x, y, -lower(lower(lower(a, b), c), d) < g_deep_water_depth ? SHALLOW : DEEP);
            } else if ((a < 0 || b < 0 || c < 0 || d < 0) && cell_is(*cell) != BLOCKED) {
                set_cell(x, y, bare ? SHORE : BLOCKED);
                if (!bare)
                    for (int way = 0; way < 8; way++)
                        close_way(x, y, way);
            }
        }
    mark_roomy_cells(tiles, level->roomy_square_size);
    if (tiles.top >= tiles.bottom || tiles.left >= tiles.right)
        return changed;
    changed |= block_small_ground(tiles);
    changed |= leave_ways_in_area(&tiles, layer);
    settle_all_in(&tiles, layer);
    return changed;
}

// --- redrawn by the map editor --------------------------------------------------------

// The tiles a cell shows for its corners' kinds, another one if there's none
// of them now: by chance, but the one the fewest next to it have
static __forceinline WORD choose_tile(const RECT &edges, int x, int y, const WORD *candidates, int count,
                                      int &turn)
{
    const DWORD *shown = &g_cell_tiles[y][x];
    WORD tile = (WORD)*shown & 0x7fff;
    if (count == 0 || is_among(candidates, count, tile))
        return tile;
    int chosen = candidate_by_chance(count);
    if (x > edges.left && x < edges.right && y > edges.top) {
        int least = 10;
        for (int i = 0; i < count; i++, chosen++) {
            if (chosen >= count)
                chosen = 0;
            int same = 0;
            if ((shown[-0x101] & 0x7fff) == candidates[chosen])
                same++;
            if ((shown[-1] & 0x7fff) == candidates[chosen])
                same++;
            if ((shown[-0x100] & 0x7fff) == candidates[chosen])
                same++;
            if ((shown[-0xff] & 0x7fff) == candidates[chosen])
                same++;
            if (same < least) {
                least = same;
                turn = chosen;          // the original's: it has one variable for both
            }
            if (same == 0)
                break;
        }
        chosen = turn;
    }
    return candidates[chosen];
}

// What the water over a cell makes of it, and which ways from it are under
// water too
static __forceinline void set_water_cell(const RECT &tiles, int x, int y, int bare)
{
    DWORD *cell = &g_tiles[y][x];
    if (cell_is(*cell) == BUILT)
        return;
    int a = over_water(x, y), b = over_water(x + 1, y);
    int c = over_water(x + 1, y + 1), d = over_water(x, y + 1);
    if (a < 0 && b < 0 && c < 0 && d < 0) {
        if (y > tiles.top)
            set_way(cell, -0x100, NORTH, bare);
        if (x > tiles.left)
            set_way(cell, -1, WEST, bare);
        if (y > tiles.top && x > tiles.left)
            set_way(cell, -0x101, NORTH_WEST, bare);
        if (y > tiles.top && x < tiles.right)
            set_way(cell, -0xff, NORTH_EAST, bare);
        if (-lower(lower(lower(a, b), c), d) < g_deep_water_depth)
            set_cell(x, y, bare ? SHALLOW : BLOCKED);
        else
            set_cell(x, y, bare ? DEEP : BLOCKED);
    } else if ((a < 0 || b < 0 || c < 0 || d < 0) && cell_is(*cell) != BLOCKED) {
        set_cell(x, y, bare ? SHORE : BLOCKED);
        if (!bare)
            for (int way = 0; way < 8; way++)
                close_way(x, y, way);
    }
}

// Tiles the editor has changed, worked out again: by the bits their kinds and
// heights, what's too steep (8), the water (0x10), which are roomy
// (2), the ways between them (4), and first the ground's light (0x40)
void MapEditor::redraw_tiles(RECT tiles, unsigned what)
{
    Level *level = g_current_level;
    const RECT &edges = level->edges;
    int x, y;
    if (what & REDRAW_LIGHT)
        level->find_ground_normal_scales(&tiles, 0);
    at_most(tiles.right, edges.right - 1);
    at_most(tiles.bottom, edges.bottom - 1);
    if (what & (REDRAW_GROUND | REDRAW_HEIGHTS)) {
        int most = g_most_tile_rise, some = g_most_flat_tile_rise;
        for (y = tiles.top; y < tiles.bottom; y++) {
            int turn = 0;               // how the cell is cut: goes on from the one before it
            for (x = tiles.left; x < tiles.right; x++) {
                int second = g_terrain_kinds[y][x] & 8;
                int kinds[4];
                kinds_around(x, y, kinds);
                Cell_heights corners;
                corners.take(x, y);
                WORD candidates[16];
                int count = find_candidates(x, y, kinds, corners, second, candidates);
                WORD tile = choose_tile(edges, x, y, candidates, count, turn);
                turn_cut(turn, corners);
                ::show_tile(x, y, tile, turn);
                if (cell_is(g_tiles[y][x]) != BUILT)
                    set_passable(level, x, y, kinds, corners.height[corners.lowest],
                                 corners.height[corners.highest], some, most);
            }
        }
    }
    if (what & REDRAW_STEEP) {
        mark_steep_cells(tiles);
        leave_ways_in_area(&tiles, 0);
    }
    if (what & REDRAW_WATER) {
        int bare = level->header.liquid != LAVA;
        remove_water_under_dry_ground(tiles);
        tiles.top--;
        tiles.left--;
        tiles.right++;
        tiles.bottom++;
        at_least(tiles.top, edges.top + level->border + 1);
        at_least(tiles.left, edges.left + level->border + 1);
        at_most(tiles.right, edges.right - level->border - 1);
        at_most(tiles.bottom, edges.bottom - level->border - 1);
        for (y = tiles.top; y <= tiles.bottom; y++)
            for (x = tiles.left; x <= tiles.right; x++)
                set_water_cell(tiles, x, y, bare);
    }
    if (what & REDRAW_ROOMY)
        mark_roomy_cells(tiles, level->roomy_square_size);
    if (what & REDRAW_WAYS)
        block_small_ground(tiles);
    settle_all_in(&tiles, 0);
}
