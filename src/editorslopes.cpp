// The map editor's slopes limited (MapEditor::limit_slopes): from a point outwards every
// corner of the ground is brought within a step of its neighbours, triangle
// by triangle, as far as anything changes.
#include <windows.h>
#include <string.h>
#include "editor.h"
#include "array.h"

extern "C" int __stdcall keep_near(int *heights, int corner, int step);
extern "C" int __stdcall ground_changed_in(Level *level, RECT tiles, int layer);
extern "C" void __stdcall find_water(int left, int top, int right, int bottom);

// A cell's two triangles, by bit: the one with its north side and the one with
// its south side
enum {
    NORTH_HALF = 1,
    SOUTH_HALF = 2
};

// Where a triangle has its other neighbours, besides the cell's other half
enum {
    BORDERS_WEST = 4,
    BORDERS_EAST = 8,
    BORDERS_NORTH = NORTH_HALF,
    BORDERS_SOUTH = SOUTH_HALF
};

// A half and the side it borders on: which corners of the cell it has
enum {
    NORTH_WEST = NORTH_HALF | BORDERS_WEST,
    NORTH_EAST = NORTH_HALF | BORDERS_EAST,
    SOUTH_WEST = SOUTH_HALF | BORDERS_WEST,
    SOUTH_EAST = SOUTH_HALF | BORDERS_EAST
};

struct Triangle {
    BYTE x;
    BYTE y;
    BYTE half;                          // once it's changed, its shape
    BYTE corner;                        // the one to be moved: 0 to 2
};

// Triangles to look at (0x14 bytes, the class of 0x73ceac)
class Class_0073ceac {
public:
    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        array_construct(this);
    }

    __forceinline void add(const Triangle &triangle)
    {
        int index = count;
        SET_SIZE_BY(WordArray, this, index + 1, -1, 1);
        elements[index] = triangle;
    }

    typedef Triangle Element;
    const Vftable *table;
    Triangle *elements;
    int count;
    int room;
    int grow_by;
};

struct Heights {
    typedef int Element;
    int *elements;
    int count;
    int room;
    int grow_by;
};

// Whether a cell is cut from its north-west to its south-east corner
static __forceinline int is_turned(int x, int y)
{
    return g_terrain_kinds[y][x] >> 7;
}

static __forceinline int shape_of(const Triangle &triangle)
{
    int west = is_turned(triangle.x, triangle.y) ^ (triangle.half & 1);
    return (west ? BORDERS_WEST : BORDERS_EAST) | triangle.half;
}

// A corner of a triangle, in tiles from its cell's
static __forceinline POINT corner_of(int shape, int corner)
{
    static const POINT north_west[3] = {{0, 0}, {1, 0}, {0, 1}};
    static const POINT south_west[3] = {{0, 0}, {1, 1}, {0, 1}};
    static const POINT north_east[3] = {{0, 0}, {1, 0}, {1, 1}};
    static const POINT south_east[3] = {{0, 1}, {1, 0}, {1, 1}};
    switch (shape) {
    case NORTH_WEST: return north_west[corner];
    case SOUTH_WEST: return south_west[corner];
    case NORTH_EAST: return north_east[corner];
    default: return south_east[corner];
    }
}

// The corner of a cell's other half that the first one doesn't have
static __forceinline int far_corner(int shape)
{
    switch (shape) {
    case SOUTH_WEST: return 1;
    case SOUTH_EAST: return 0;
    default: return 2;
    }
}

// The tiles looked at, and which halves of each have been
struct Looked_at {
    RECT tiles;
    int wide;
    BYTE *halves;

    // The halves of a cell that have been looked at
    __forceinline BYTE &seen(BYTE x, BYTE y)
    {
        return halves[(y - tiles.top) * wide - tiles.left + x];
    }

    // A triangle added to the ones to look at next
    __forceinline void put(Class_0073ceac &next, BYTE x, BYTE y, int half, int corner)
    {
        Triangle triangle;
        triangle.x = x;
        triangle.y = y;
        triangle.half = half;
        triangle.corner = corner;
        next.add(triangle);
        seen(x, y) |= half;
    }

    // and unless it has been
    __forceinline void add(Class_0073ceac &next, BYTE x, BYTE y, int half, int corner)
    {
        if (!(seen(x, y) & half))
            put(next, x, y, half, corner);
    }

    // The triangles beside one
    __forceinline void add_neighbours(Class_0073ceac &next, int x, int y, int half, int shape)
    {
        add(next, x, y, half & NORTH_HALF ? SOUTH_HALF : NORTH_HALF, far_corner(shape));
        if (shape & BORDERS_WEST && x > tiles.left)
            add(next, x - 1, y, is_turned((BYTE)(x - 1), y) ? NORTH_HALF : SOUTH_HALF, 0);
        if (shape & BORDERS_NORTH && y > tiles.top)
            add(next, x, y - 1, SOUTH_HALF, !is_turned(x, (BYTE)(y - 1)));
        if (shape & BORDERS_EAST && x < tiles.right - 2)
            add(next, x + 1, y, is_turned((BYTE)(x + 1), y) ? SOUTH_HALF : NORTH_HALF, 1);
        if (shape & BORDERS_SOUTH && y < tiles.bottom - 2)
            add(next, x, y + 1, NORTH_HALF, 2);
    }
};

// Tiles kept within the level's edges
static __forceinline void keep_inside(RECT &tiles)
{
    const RECT &edges = g_current_level->edges;
    tiles.left = max(tiles.left, edges.left);
    tiles.right = min(tiles.right, edges.right);
    tiles.top = max(tiles.top, edges.top);
    tiles.bottom = min(tiles.bottom, edges.bottom);
}

// The slopes round the middle of some tiles made no steeper than a step a
// tile, there or in the whole level: whether any was. What stands on the
// ground that changed is put at its height, and its water and light found
// again
int MapEditor::limit_slopes(RECT tiles, int whole, unsigned step)
{
    int changed = 0, rounds = 0;
    Level *level = g_current_level;
    RECT moved = tiles;                 // the tiles that changed, and those asked for
    int middle_x = (tiles.right - tiles.left) / 2 + tiles.left;
    int middle_y = (tiles.bottom - tiles.top) / 2 + tiles.top;
    int size = max(tiles.right - tiles.left, tiles.bottom - tiles.top);
    if (whole)
        tiles = level->edges;
    Class_0073ceac lists[2];            // the triangles looked at, and those next
    lists[0].construct();
    lists[1].construct();
    int now = 0;
    Heights heights = {0, 0, 0, 0};     // what the corner of each becomes: -1 as it was
    Looked_at looked_at;
    looked_at.tiles = tiles;
    looked_at.wide = tiles.right - tiles.left;
    int cells = (tiles.bottom - tiles.top) * looked_at.wide;
    looked_at.halves = (BYTE *)allocate_cleared(cells);
    if (!looked_at.halves) {
        array_destruct(&lists[1]);
        array_destruct(&lists[0]);
        return 0;
    }
    memset(looked_at.halves, 0, cells);
    looked_at.put(lists[0], (BYTE)middle_x, (BYTE)middle_y, NORTH_HALF, 0);
    int any = 0;
    while (lists[now].count > 0) {
        Class_0073ceac &list = lists[now];
        Class_0073ceac &next = lists[1 - now];
        array_set_size_step(&heights, list.count, -1, 1);
        int i;
        for (i = 0; i < list.count; i++) {
            Triangle triangle = list.elements[i];
            int x = triangle.x, y = triangle.y;
            int shape = shape_of(triangle);
            int corners[3];
            for (int corner = 0; corner < 3; corner++) {
                POINT at = corner_of(shape, corner);
                corners[corner] = g_ground_height[y + at.y][x + at.x];
            }
            if (keep_near(corners, triangle.corner, step)) {
                changed = 1;
                any = 1;
                heights.elements[i] = corners[triangle.corner];
                list.elements[i].half = shape;
            } else
                heights.elements[i] = -1;
            looked_at.add_neighbours(next, x, y, triangle.half, shape);
        }
        for (i = 0; i < list.count; i++) {
            if (heights.elements[i] < 0)
                continue;
            Triangle triangle = list.elements[i];
            int x = triangle.x, y = triangle.y;
            moved.left = min(moved.left, x);
            moved.right = max(moved.right, x + 1);
            moved.top = min(moved.top, y);
            moved.bottom = max(moved.bottom, y + 1);
            POINT at = corner_of(triangle.half, triangle.corner);
            set_ground(x + at.x, y + at.y, heights.elements[i]);
        }
        if (list.count > 0)
            list.count = 0;
        now = 1 - now;
        if (whole && rounds > size && !any)
            break;
        rounds++;
        any = 0;
    }
    for (int i = 0; i < 2; i++) {
        if (lists[i].elements) {
            deallocate(lists[i].elements);
            lists[i].elements = 0;
        }
        lists[i].count = lists[i].room = 0;
    }
    deallocate(looked_at.halves);
    moved.left -= 2;
    moved.top -= 2;
    moved.right += 2;
    moved.bottom += 2;
    keep_inside(moved);
    if (changed) {
        settle_objects(&moved);
        keep_inside(moved);
        find_water(moved.left, moved.top, moved.right, moved.bottom);
        ground_changed_in(level, moved, 0);
        level->FUN_00618500(&moved, 0);
    }
    if (heights.elements)
        deallocate(heights.elements);
    array_destruct(&lists[1]);
    array_destruct(&lists[0]);
    return changed;
}
