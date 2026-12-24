// The tiles under the map editor's brush marked (0x6aa750), and whether what's
// held may be put there.
#include <windows.h>
#include "editor.h"
#include "building.h"
#include "region.h"

extern "C" int __stdcall FUN_006c5a00(const RECT *tiles, int layer);

// A tile's marks: five bits for the surface and five for the tunnels
enum {
    MARK_NONE = 0,
    MARK_FREE = 1,                      // it can be put there,
    MARK_TAKEN = 2,                     // or not
    MARK_TUNNEL = 3,
    MARK_BITS = 0x1f
};
const int MARK_SHIFT = 22, MARK_WIDTH = 5;

const int FOOTPRINT_SIDE = 4;           // a mesh's place: 4 by 4 tiles, the first its highest bit
const int FOOTPRINT_FIRST = 0x8000;

// The layer the current view shows: 0 the surface, 1 the tunnels
static __forceinline int shown_layer()
{
    return !shown_surface();
}

static __forceinline void set_mark(int x, int y, int mark)
{
    int shift = shown_layer() * MARK_WIDTH + MARK_SHIFT;
    DWORD &tile = g_tiles[y][x];
    tile = tile & ~(MARK_BITS << shift) | mark << shift;
}

static __forceinline int inside(const RECT &edges, int x, int y)
{
    return x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom;
}

// The marks of the brush's last place taken away: with the tunnels' mode those
// of the tunnels come back
__forceinline void MapEditor::remove_marks()
{
    int x, y;
    if (g_editor_bits & MODE_KINDS && DAT_00a66a28)
        set_mark(field_1128.left, field_1128.top, MARK_NONE);
    else if (g_editor_bits & MODE_TUNNELS) {
        for (y = field_1128.top; y < field_1128.bottom; y++)
            for (x = field_1128.left; x < field_1128.right; x++)
                if (field_f8c && shown_surface() && g_tiles[y][x] & TUNNEL)
                    set_mark(x, y, MARK_TUNNEL);
                else
                    g_tiles[y][x] &= (1 << MARK_SHIFT) - 1;
    } else
        for (y = field_1128.top; y < field_1128.bottom; y++)
            for (x = field_1128.left; x < field_1128.right; x++)
                set_mark(x, y, MARK_NONE);
}

// Whether a player can start on a tile: on the surface, above the water, not on
// the two steepest slopes, and with a way out
static __forceinline int can_start_at(int x, int y)
{
    if (!shown_surface() || g_ground_height[y][x] < (g_water_height[y][x] & 0x1fff))
        return 0;
    int slope = g_tiles[y][x] & 0xf;
    if (slope == 0xb || slope == 0xc)
        return 0;
    for (int way = 0; way <= 7; way++)
        if (is_open(x, y, 0, way))
            return 1;
    return 0;
}

// Whether nothing stands on the tiles of a footprint that are in the level
static __forceinline int is_free(const RECT &tiles, const int &footprint)
{
    int bit = FOOTPRINT_FIRST;
    for (int y = tiles.top; y < tiles.bottom; y++)
        for (int x = tiles.left; x < tiles.right; x++, bit >>= 1)
            if (footprint & bit && inside(g_current_level->edges, x, y)
                && g_tiles[y][x] >> (shown_layer() + 4) * 3 & 7)
                return 0;
    return 1;
}

// Whether something small can be put on the first of some tiles
static __forceinline int is_free_tile(const RECT &tiles)
{
    int x = tiles.left, y = tiles.top;
    if (!inside(g_current_level->edges, x, y) || FUN_006c5a00(&tiles, shown_layer()))
        return 0;
    int layer = shown_layer();
    DWORD tile = g_tiles[y][x];
    if (layer ? !(tile >> (layer + 18) & 1) : (tile & 0xf) == 0xf)
        return 0;
    return shown_layer() || (tile & 0xf) != 0xb;
}

// The tiles become those round what's held, and can_put whether it may be
// put there
__forceinline void MapEditor::place_footprint(RECT &tiles)
{
    int across = footprint >> 30 & 3, down = footprint >> 28 & 3;
    if (g_editor_bits & MODE_OBJECTS && !(g_editor_bits & PUT_ARTEFACTS)) {
        tiles.left -= across;
        tiles.top -= down;
        tiles.right = tiles.left + FOOTPRINT_SIDE;
        tiles.bottom = tiles.top + FOOTPRINT_SIDE;
        if (g_editor_bits & PUT_MARKERS)
            can_put = 1;
        else if (g_editor_bits & PUT_POINTS) {
            can_put = 0;
            if (can_start_at(tiles.left, tiles.top + FOOTPRINT_SIDE - 1))
                can_put = 1;
        } else if (chosen && is_kind(chosen, 0x10101)) {
            Position at(tiles.left, tiles.top, shown_layer());
            can_put = ((Building *)chosen)->FUN_00428600(&at, facing, 0);
        } else
            can_put = is_free(tiles, footprint);
    } else {
        can_put = is_free_tile(tiles);
        tiles.left -= across;
        tiles.top -= down;
        tiles.right = tiles.left + FOOTPRINT_SIDE;
        tiles.bottom = tiles.top + FOOTPRINT_SIDE;
    }
}

// The tiles of what's held marked: those too near the level's edges as taken,
// and then it can't be put
__forceinline void MapEditor::mark_footprint(const RECT &tiles)
{
    int mark = can_put ? MARK_FREE : MARK_TAKEN;
    int bit = FOOTPRINT_FIRST;
    for (int y = tiles.top; y < tiles.bottom; y++)
        for (int x = tiles.left; x < tiles.right; x++, bit >>= 1) {
            const RECT &edges = g_current_level->edges;
            if (!(footprint & bit) || !inside(edges, x, y))
                continue;
            int border = g_current_level->border;
            if (x > edges.left + border && y > edges.top + border
                && x < edges.right - border - 1 && y < edges.bottom - border - 1)
                set_mark(x, y, mark);
            else {
                set_mark(x, y, MARK_TAKEN);
                can_put = 0;
            }
        }
}

// The marks moved to some tiles: the brush's, or those of what's held to put,
// which has its middle there
void MapEditor::FUN_006aa750(RECT tiles)
{
    RECT edges = g_current_level->edges;
    int skipped_x = 0, skipped_y = 0;   // of the brush's shape, outside the level
    remove_marks();
    if (!(g_editor_bits & MODE_ALL))
        return;
    order_marks.FUN_0053d5a0();
    if (DAT_00a66a24)
        return;
    if (g_editor_bits & MODE_HEIGHTS) {
        tiles.right--;
        tiles.bottom--;
        field_1128.left = tiles.left;
        if (tiles.left < edges.left) {
            skipped_x = edges.left - tiles.left;
            field_1128.left += skipped_x;
        }
        field_1128.top = tiles.top;
        if (tiles.top < edges.top) {
            skipped_y = edges.top - tiles.top;
            field_1128.top += skipped_y;
        }
    } else if (g_editor_bits & (MODE_KINDS | MODE_LAID | MODE_WATER | MODE_GROUP_A | MODE_GROUP_B | 0x20000
                                | MODE_RESOURCES | MODE_TUNNELS)) {
        field_1128.left = max(edges.left, tiles.left);
        field_1128.top = max(edges.top, tiles.top);
    } else {
        if (g_editor_bits & MODE_OBJECTS && race > 0 && (!chosen || is_kind(chosen, 0x10101))) {
            field_1128.left = field_1128.right = field_1128.top = field_1128.bottom = 0;
            return;
        }
        if (g_editor_bits & (MODE_OBJECTS | MODE_UNITS | MODE_SINGLE)) {
            tiles.left += brush_tiles >> 1;
            tiles.top += brush_tiles >> 1;
            if (field_870 && footprint)
                place_footprint(tiles);
            field_1128.left = max(tiles.left, edges.left);
            field_1128.top = max(tiles.top, edges.top);
            field_1128.right = min(tiles.right, edges.right - 1);
            field_1128.bottom = min(tiles.bottom, edges.bottom - 1);
            mark_footprint(tiles);
            return;
        }
    }
    field_1128.right = min(tiles.right, edges.right - 1);
    field_1128.bottom = min(tiles.bottom, edges.bottom - 1);

    int x, y;
    if (g_editor_bits & MODE_HEIGHTS) {
        for (y = field_1128.top; y < field_1128.bottom; y++)
            for (x = field_1128.left; x < field_1128.right; x++) {
                const BYTE *corner = &brush_shape[y - field_1128.top + skipped_y][x - field_1128.left + skipped_x];
                if (corner[0] && corner[1] && corner[sizeof *brush_shape] && corner[sizeof *brush_shape + 1])
                    set_mark(x, y, MARK_FREE);
            }
    } else if (g_editor_bits & MODE_KINDS && DAT_00a66a28)
        set_mark(field_1128.left, field_1128.top, MARK_FREE);
    else
        for (y = field_1128.top; y < field_1128.bottom; y++)
            for (x = field_1128.left; x < field_1128.right; x++)
                if (inside(g_current_level->edges, x, y))
                    set_mark(x, y, can_put ? MARK_FREE : MARK_TAKEN);
}
