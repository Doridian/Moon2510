// The level's points put with the mouse in the map editor: a player's
// starting point or a marker (0x6c33d0), and the panel's list of them.
#include <windows.h>
#include <string.h>
#include "editor.h"
#include "string.h"
#include "lists.h"
#include "region.h"
#include "mission.h"
#include "widgets.h"
#include "editorcontrols.h"
#include "editorpoints.h"

extern "C" const char DAT_007543f8[];   // "translateEditorStartPointPlayer"
extern "C" const char DAT_00754780[];   // "translateEditorMarkPoint"
extern "C" const WCHAR LSDAT_007735cc[];    // %s %d
extern "C" const WCHAR DAT_0075476c[];  // %s: %d (%d,%d,%d)

const int MARKERS = 0x400;              // a marker's number is less

static __forceinline ListControl *entries(Dialog *page)
{
    return (ListControl *)page->control(LIST_ENTRIES);
}

// Whether a unit can start on a tile: above the water, not on the two
// steepest slopes, and with a way out
static __forceinline int is_start(int x, int y)
{
    if (g_ground_height[y][x] <= (g_water_height[y][x] & 0x1fff))
        return 0;
    int slope = g_tiles[y][x] & 0xf;
    if (slope == 0xb || slope == 0xc)
        return 0;
    for (int way = 0; way <= 7; way++)
        if (is_open(x, y, 0, way))
            return 1;
    return 0;
}

// A starting point's or a marker's object taken away from a tile
static __forceinline void remove_point_object(int x, int y)
{
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int index = -1;
    while (List<ByDestructor>::next_live(cell, index)) {
        MapObject *object = (MapObject *)cell->elements[index];
        if (is_kind(object, 0x80101)) {
            Position at = object->position;
            if (at.tile_x() == x && at.tile_y() == y) {
                object->FUN_00476a20(0);
                return;
            }
        }
    }
}

// The panel's list of the players with a starting point, one of them selected
static __forceinline void list_starts(Dialog *page, WideText &line, const int &player)
{
    WideText text;
    entries(page)->clear();
    text.init();
    look_up_text(&text, DAT_007543f8);
    for (int i = 0; i < 16; i++)
        if (starting_x(g_current_level, i) >= 0) {
            format_wide(&line, LSDAT_007735cc, text.buffer->text, i);
            entries(page)->add_last(line.buffer->text);
        }
    entries(page)->select_line(points_up_to(g_current_level, player));
    text.release();
}

// And of the markers, by their numbers, one of them selected
static __forceinline void list_markers(Dialog *page, Level *level, WideText &line, const int &marker)
{
    WideText text;
    WideTextArray lines;
    int line_of[MARKERS];
    text.init();
    look_up_text(&text, DAT_00754780);
    lines.LS_00718670();
    memset(line_of, -1, sizeof line_of);
    entries(page)->clear();
    Class_0073a978::Entry *next = level->FUN_00562a70();
    while (next) {
        unsigned number, z;
        int x, y;
        WORD w;
        next = level->FUN_00562a80(next, &number, &x, &y, &z, &w);
        format_wide(&line, DAT_0075476c, text.buffer->text, number, x, y, z);
        line_of[number] = lines.count;
        lines.add(line.buffer->text);
    }
    for (int i = 0; i < MARKERS; i++)
        if (line_of[i] >= 0)
            entries(page)->add_last(lines.elements[line_of[i]].buffer->text);
    entries(page)->select_line(marker_line(marker));
    lines.destruct();
    text.release();
}

// By the mode the player's starting point put on a tile, if it can be there,
// or the marker with the number chosen: the one there was goes, and the
// panel's list is made again
void MapEditor::FUN_006c33d0(Position tile)
{
    Level *level = g_current_level;
    WideText line;
    line.init();
    if (g_editor_bits & PUT_POINTS) {
        int x = tile.x, y = tile.y;
        if (is_start(x, y)) {
            put_start_of_player(level, x, y);
            set_start(level, player, x, y);
            list_starts(pages[2], line, player);
        }
    } else if (g_editor_bits & PUT_MARKERS) {
        int x, y;
        unsigned z;
        WORD w;
        if (level->FUN_00562890(marker, &x, &y, &z, &w)) {
            remove_point_object(x, y);
            entries(pages[2])->FUN_006331e0(markers_up_to(level, marker));
            remove_point(level->points, marker);
        }
        MapObject *made = make_map_object(field_1104, get_part(), 1);
        made->FUN_0049bd80(tile.x, tile.y, tile.z, 0, 1);
        level->FUN_00562920(marker, tile.x, tile.y, tile.z, 0);
        list_markers(pages[2], level, line, marker);
    }
    line.release();
}
