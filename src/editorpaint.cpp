// The map editor's painting of the ground's kinds (MapEditor::paint_kinds, MapEditor::paint_over_all).
#include <windows.h>
#include "editor.h"

extern "C" int __stdcall corners_kind(const int *corners);

// The four corners of a cell, as tiles_for_corners takes them: round it, from its first
static __forceinline void corners_of(int *corners, int x, int y)
{
    corners[0] = kind_at(x, y);
    corners[1] = kind_at(x + 1, y);
    corners[2] = kind_at(x + 1, y + 1);
    corners[3] = kind_at(x, y + 1);
}

// The kinds of some cells' corners that are to be painted over made another;
// tiles_for_corners says what each becomes, where no tile has them
static __forceinline void paint(int left, int top, int right, int bottom, int kind)
{
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            int corners[4];
            WORD tiles[16];
            corners_of(corners, x, y);
            for (int i = 0; i < 4; i++)
                if (g_paint_over_kinds[corners[i]])
                    corners[i] = kind;
            tiles_for_corners(corners, 0, tiles, 0);
            set_kind(x, y, corners[0]);
            set_kind(x + 1, y, corners[1]);
            set_kind(x + 1, y + 1, corners[2]);
            set_kind(x, y + 1, corners[3]);
        }
}

// A corner of what was painted made its old kind again, if no tile has the
// four kinds of the cell beyond it
static __forceinline void mend(int cell_x, int cell_y, int x, int y, int before)
{
    int corners[4];
    WORD tiles[16];
    corners_of(corners, cell_x, cell_y);
    if (!tiles_for_corners(corners, 0, tiles, 0))
        set_kind(x, y, before);
}

// A tile within the brush, at random
static __forceinline int within(int size)
{
    return (int)((float)(size + 1) * land_random() * 3.0518509e-05f);
}

// Some tiles painted: with the left button the kind chosen, with
// the right one sand (3). With the state's bit 0x10 it's the second layer of a
// point's ground, and with g_brush_is_corner set one point alone
void MapEditor::paint_kinds(RECT tiles, int keys)
{
    Level *level = g_current_level;
    if (tiles.right >= level->edges.right - 1)
        tiles.right = level->edges.right - 1;
    if (tiles.bottom >= level->edges.bottom - 1)
        tiles.bottom = level->edges.bottom - 1;
    if (g_editor_bits & 0x10) {
        if (keys & MK_LBUTTON) {
            int x = 0, y = 0;
            if (kinds_brush > 1) {
                x = within(kinds_brush);
                y = within(kinds_brush);
            }
            x += tiles.left;
            y += tiles.top;
            if (x < tiles.right && y < tiles.bottom)
                lay_corner_kind(-1, 1, x, y);
        } else if (keys & MK_RBUTTON) {
            if (g_brush_is_corner) {
                lay_corner_kind(-1, 0, tiles.left, tiles.top);
                return;
            }
            for (int y = tiles.top; y < tiles.bottom; y++)
                for (int x = tiles.left; x < tiles.right; x++)
                    lay_corner_kind(-1, 0, x, y);
        }
    } else {
        int before[4];                  // the corners of it all, as they were
        if (keys & (MK_LBUTTON | MK_RBUTTON)) {
            int kind = keys & MK_LBUTTON ? ground_kind : 3;
            if (g_brush_is_corner) {
                lay_corner_kind(kind, 0, tiles.left, tiles.top);
                return;
            }
            before[0] = kind_at(tiles.left, tiles.top);
            before[1] = kind_at(tiles.right, tiles.top);
            before[2] = kind_at(tiles.right, tiles.bottom);
            before[3] = kind_at(tiles.left, tiles.bottom);
            paint(tiles.left, tiles.top, tiles.right, tiles.bottom, kind);
        }
#ifdef PORT                                 // nothing painted, and no corners as they were
        else
            return;
#endif
        if (tiles.left > level->edges.left && tiles.top > level->edges.top)
            mend(tiles.left - 1, tiles.top - 1, tiles.left, tiles.top, before[0]);
        if (tiles.right + 1 < level->edges.right && tiles.top > level->edges.top)
            mend(tiles.right, tiles.top - 1, tiles.right, tiles.top, before[1]);
        if (tiles.right + 1 < level->edges.right && tiles.bottom + 1 < level->edges.bottom)
            mend(tiles.right, tiles.bottom, tiles.right, tiles.bottom, before[2]);
        if (tiles.left > level->edges.left && tiles.bottom + 1 < level->edges.bottom)
            mend(tiles.left - 1, tiles.bottom, tiles.left, tiles.bottom, before[3]);
    }
    if (keys) {
        level = g_current_level;
        RECT round;
        round.left = tiles.left - 1;
        round.top = tiles.top - 1;
        round.right = tiles.right + 1;
        round.bottom = tiles.bottom + 1;
        if (round.left <= level->edges.left)
            round.left = level->edges.left;
        if (round.right >= level->edges.right)
            round.right = level->edges.right;
        if (round.top <= level->edges.top)
            round.top = level->edges.top;
        if (round.bottom >= level->edges.bottom)
            round.bottom = level->edges.bottom;
        redraw_tiles(round, 1);
    }
}

// Every cell of the level painted, the kinds that are to be painted over
void MapEditor::paint_over_all()
{
    Level *level = g_current_level;
    for (int y = level->edges.top; y < level->edges.bottom - 1; y++)
        for (int x = level->edges.left; x < level->edges.right - 1; x++) {
            int corners[4];
            WORD tiles[16];
            corners_of(corners, x, y);
            for (int i = 0; i < 4; i++)
                if (g_paint_over_kinds[corners[i]])
                    corners[i] = ground_kind;
            int count = tiles_for_corners(corners, 0, tiles, 0);
            set_kind(x, y, corners[0]);
            set_kind(x + 1, y, corners[1]);
            set_kind(x + 1, y + 1, corners[2]);
            set_kind(x, y + 1, corners[3]);
            // One of the tiles that have them, at random
            g_cell_tiles[y][x]
                = tiles[-(int)((land_random() - 1) * count * -3.0518509e-05f)];
            g_tiles[y][x] = g_tiles[y][x] & ~15 | corners_kind(corners);
            tell_map(1, x, y, 0);
        }
    redraw_tiles(level->edges, 0x29);
}
