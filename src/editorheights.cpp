// The map editor's brush on the ground's heights (MapEditor::change_heights).
#include <windows.h>
#include <stdlib.h>
#include "editor.h"

extern "C" int g_picked_height;             // the height that was picked, or -1
extern "C" int g_last_sunk_x;               // where the ground was sunk last
extern "C" int g_last_sunk_y;

extern "C" void __stdcall mark_steep_cells(RECT tiles);
extern "C" int __stdcall is_all_water(int left, int top, int right, int bottom);
extern "C" void __stdcall find_water(int left, int top, int right, int bottom);

enum { LEFT_BUTTON = 1, RIGHT_BUTTON = 2 };

// What the brush does to the ground (MapEditor's ground_kind in this mode)
enum {
    SHAPE_HILL,                             // raised, or lowered with the right button, by a hill,
    SHAPE_CONE,                             // a cone,
    SHAPE_ROUGH_HILL,                       // a hill of random heights
    SHAPE_FLAT,                             // or the same everywhere
    SHAPE_LEVEL,                            // brought to its highest point, or to its lowest
    SHAPE_SMOOTH,                           // each point nearer to the mean of those beside it
    SHAPE_CONTRAST,                         // away from the mean height, or towards it
    SHAPE_ROUGH_SLOPES,                     // a rough hill, but only where there's nothing flat
    SHAPE_PICKED,                           // brought to the height the right button picked
    SHAPE_SUNK,                             // three points each way sunk
    SHAPE_LIMITED                           // its slopes limited
};

const int ROUGH_MIDDLE = 100;               // what the rough shapes have for no change
const int SUNK_BY = 0x400;
const int MOST_TILES = 24;                  // of the brush, each way

static __forceinline int in_edges(const RECT &edges, int x, int y)
{
    return y >= edges.top && x >= edges.left && y < edges.bottom && x < edges.right;
}

static __forceinline void clip(RECT &tiles)
{
    if (tiles.left <= g_current_level->edges.left)
        tiles.left = g_current_level->edges.left;
    if (tiles.right >= g_current_level->edges.right)
        tiles.right = g_current_level->edges.right;
    if (tiles.top <= g_current_level->edges.top)
        tiles.top = g_current_level->edges.top;
    if (tiles.bottom >= g_current_level->edges.bottom)
        tiles.bottom = g_current_level->edges.bottom;
}

// The brush on some tiles of the level
struct Brush {
    __forceinline Brush(MapEditor *editor, const RECT &tiles)
        : editor(editor), tiles(tiles), edges(g_current_level->edges) {}

    __forceinline int shape(int x, int y) const
    {
        return (signed char)editor->brush_shape[y - tiles.top][x - tiles.left];
    }

    // A height within its bounds: if it isn't and the ground's heights take up
    // all the room there is (g_editor_bits' bit 1), the bound, and otherwise
    // the whole ground is seen to and the point left. Whether to set it
    __forceinline int not_above(int &height) const
    {
        if (height > HIGHEST) {
            if (!(g_editor_bits & 2)) {
                editor->bound_heights(2);
                return 0;
            }
            height = HIGHEST;
        }
        return 1;
    }
    __forceinline int not_below(int &height) const
    {
        if (height < LOWEST) {
            if (!(g_editor_bits & 2)) {
                editor->bound_heights(2);
                return 0;
            }
            height = LOWEST;
        }
        return 1;
    }
    __forceinline int bounded(int &height) const
    {
        return height > HIGHEST ? not_above(height) : not_below(height);
    }

    MapEditor *editor;
    RECT tiles;
    RECT edges;
};

// Each of the brush's points that's in the level, with what's done there
#define EACH_POINT(brush, x, y)                                                \
    for (int y = (brush).tiles.top; y < (brush).tiles.bottom; y++)             \
        for (int x = (brush).tiles.left; x < (brush).tiles.right; x++)         \
            if (in_edges((brush).edges, x, y))

// And of those only the ones its shape has something at
#define EACH_POINT_UNDER(brush, x, y)                                          \
    EACH_POINT(brush, x, y)                                                    \
        if ((brush).shape(x, y))

static __forceinline void raise(const Brush &brush)
{
    EACH_POINT(brush, x, y) {
        int height = g_ground_height[y][x] + brush.shape(x, y);
        if (brush.not_above(height))
            set_ground(x, y, height);
    }
}

static __forceinline void lower(const Brush &brush)
{
    EACH_POINT(brush, x, y) {
        int height = g_ground_height[y][x] - brush.shape(x, y);
        if (brush.not_below(height))
            set_ground(x, y, height);
    }
}

static __forceinline void roughen(const Brush &brush, int sign)
{
    EACH_POINT_UNDER(brush, x, y) {
        int height = g_ground_height[y][x] + sign * (brush.shape(x, y) - ROUGH_MIDDLE);
        if (brush.bounded(height))
            set_ground(x, y, height);
    }
}

static __forceinline void make_level(const Brush &brush, int height)
{
    EACH_POINT_UNDER(brush, x, y)
        set_ground(x, y, height);
}

static __forceinline int highest_point(const Brush &brush)
{
    int highest = -100;
    EACH_POINT_UNDER(brush, x, y)
        if (highest < g_ground_height[y][x])
            highest = g_ground_height[y][x];
    return highest;
}

static __forceinline int lowest_point(const Brush &brush)
{
    int lowest = 1000000;
    EACH_POINT_UNDER(brush, x, y)
        if (lowest > g_ground_height[y][x])
            lowest = g_ground_height[y][x];
    return lowest;
}

static __forceinline int sum_of_points(const Brush &brush, int &count)
{
    int sum = 0;
    count = 0;
    EACH_POINT_UNDER(brush, x, y) {
        sum += g_ground_height[y][x];
        count++;
    }
    return sum;
}

// The four points beside one, itself for those out of the level, on the mean
static __forceinline int mean_beside(const RECT &edges, int x, int y)
{
    int sum = g_ground_height[y > edges.top ? y - 1 : y][x];
    sum += g_ground_height[y < edges.bottom - 1 ? y + 1 : y][x];
    sum += g_ground_height[y][x > edges.left ? x - 1 : x];
    sum += g_ground_height[y][x < edges.right - 1 ? x + 1 : x];
    return sum / 4;
}

static __forceinline void smooth(const Brush &brush)
{
    int heights[MOST_TILES][MOST_TILES];    // the new ones, or -1
    const RECT &tiles = brush.tiles;
    float force = brush.editor->noise_force * 0.036f - 0.13f;
    int x, y;
    for (y = tiles.top; y < tiles.bottom; y++)
        for (x = tiles.left; x < tiles.right; x++) {
            int &height = heights[y - tiles.top][x - tiles.left];
            height = -1;
            if (brush.shape(x, y) && in_edges(brush.edges, x, y)) {
                int old = g_ground_height[y][x];
                height = (int)((mean_beside(brush.edges, x, y) - old) * force + old);
            }
        }
    for (y = tiles.top; y < tiles.bottom; y++)
        for (x = tiles.left; x < tiles.right; x++) {
            int height = heights[y - tiles.top][x - tiles.left];
            if (height >= 0 && brush.bounded(height))
                set_ground(x, y, height);
        }
}

// Each point away from the mean height by what the brush has there (sign 1),
// or towards it (-1)
static __forceinline void draw_apart(const Brush &brush, int mean, int sign)
{
    EACH_POINT_UNDER(brush, x, y) {
        int height = g_ground_height[y][x];
        if (height < mean)
            height -= sign * brush.shape(x, y);
        else if (height > mean)
            height += sign * brush.shape(x, y);
        if (brush.bounded(height))
            set_ground(x, y, height);
    }
}

// A rough hill, taken back if every tile it's on is under water or a slope
// beside it; the tiles are then one more each way
static __forceinline void roughen_slopes(Brush &brush, RECT &tiles)
{
    roughen(brush, 1);
    tiles.left--;
    tiles.right++;
    tiles.top--;
    tiles.bottom++;
    mark_steep_cells(tiles);
    if (!is_all_water(tiles.left, tiles.top, tiles.right, tiles.bottom))
        roughen(brush, -1);
}

static __forceinline void pick_height(const Brush &brush)
{
    g_picked_height = -1;
    int count;
    int sum = sum_of_points(brush, count);
    if (count)
        g_picked_height = sum / count;
}

static __forceinline void put_picked(const Brush &brush)
{
    if (g_picked_height <= 0)
        return;
    brush.bounded(g_picked_height);
    EACH_POINT_UNDER(brush, x, y)
        set_ground(x, y, g_picked_height);
}

// Whether at most one of the nine points round one is far below their mean
static __forceinline int is_even(int x, int y)
{
    int sum = 0, far_below = 0;
    int i, j;
    for (i = -1; i < 2; i++)
        for (j = -1; j < 2; j++)
            sum += g_ground_height[y + i][x + j];
    int mean = sum / 9;
    for (i = -1; i < 2; i++)
        for (j = -1; j < 2; j++)
            if (mean - g_ground_height[y + i][x + j] > SUNK_BY)
                far_below++;
    return far_below <= 1;
}

static __forceinline void clear_kinds_round(int x, int y)
{
    for (int i = -1; i < 2; i++)
        for (int j = -1; j < 2; j++)
            set_kind(x + j, y + i, 0);
}

static __forceinline int sunk(int x, int y)
{
    int height = g_ground_height[y][x] - SUNK_BY;
    return height < LOWEST ? LOWEST : height;
}

// A point sunk, or again with the right button: one between it and the last
// one too, if that's two tiles away
static __forceinline void sink(int x, int y, int keys)
{
    if (keys & LEFT_BUTTON) {
        if (!is_even(x, y))
            return;
        int from_x = x, from_y = y;
        int right = x - g_last_sunk_x, down = y - g_last_sunk_y;
        if (abs(right) > 2 || abs(down) > 2)
            right = down = 0;
        if (abs(right) > 1 || abs(down) > 1) {
            from_x += (g_last_sunk_x - from_x) / 2;
            from_y += (g_last_sunk_y - from_y) / 2;
            set_ground(from_x, from_y, sunk(from_x, from_y));
            clear_kinds_round(from_x, from_y);
        }
        clear_kinds_round(x, y);
        set_ground(x, y, sunk(from_x, from_y));
        g_last_sunk_x = from_x;
        g_last_sunk_y = from_y;
    } else if (keys & RIGHT_BUTTON) {
        clear_kinds_round(x, y);
        set_ground(x, y, sunk(x, y));
        g_last_sunk_x = x;
        g_last_sunk_y = y;
    }
}

void MapEditor::change_heights(RECT tiles, int keys)
{
    Brush brush(this, tiles);
    switch (ground_kind) {
    case SHAPE_HILL:
    case SHAPE_CONE:
    case SHAPE_FLAT:
        if (keys & LEFT_BUTTON)
            raise(brush);
        else if (keys & RIGHT_BUTTON)
            lower(brush);
        break;
    case SHAPE_ROUGH_HILL:
        if (keys & LEFT_BUTTON)
            roughen(brush, 1);
        else if (keys & RIGHT_BUTTON)
            roughen(brush, -1);
        break;
    case SHAPE_LEVEL: {
        int height = 0;
        if (keys & LEFT_BUTTON)
            height = highest_point(brush);
        else if (keys & RIGHT_BUTTON)
            height = lowest_point(brush);
        if (!keys)
            return;
        make_level(brush, height);
        break;
    }
    case SHAPE_SMOOTH:
        if (!keys)
            return;
        smooth(brush);
        break;
    case SHAPE_CONTRAST: {
        int count;
        int sum = sum_of_points(brush, count);
#ifdef PORT                                 // a brush with no point in the level
        if (!count)
            return;
#endif
        int mean = sum / count;
        if (keys & LEFT_BUTTON)
            draw_apart(brush, mean, 1);
        else if (keys & RIGHT_BUTTON)
            draw_apart(brush, mean, -1);
        break;
    }
    case SHAPE_ROUGH_SLOPES:
        if (keys & LEFT_BUTTON)
            roughen_slopes(brush, tiles);
        break;
    case SHAPE_PICKED:
        if (keys & RIGHT_BUTTON)
            pick_height(brush);
        else if (keys & LEFT_BUTTON)
            put_picked(brush);
        break;
    case SHAPE_SUNK: {
        int middle = brush_tiles / 2;
        int x = tiles.left + middle, y = tiles.top + middle;
        if (x > g_current_level->edges.left && x < g_current_level->edges.right - 1
            && y > g_current_level->edges.top && y < g_current_level->edges.bottom - 1)
            sink(x, y, keys);
        break;
    }
    case SHAPE_LIMITED:
        clip(tiles);
        limit_slopes(tiles, 0, 0x200);
        break;
    }
    if (!keys)
        return;
    tiles.left--;
    tiles.top--;
    tiles.right += 2;
    tiles.bottom += 2;
    clip(tiles);
    settle_objects(&tiles);
    clip(tiles);
    find_water(tiles.left, tiles.top, tiles.right, tiles.bottom);
    redraw_tiles(tiles, REDRAW_WATER | REDRAW_HEIGHTS | REDRAW_LIGHT);
}
