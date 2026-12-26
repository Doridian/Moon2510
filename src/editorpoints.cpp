// The level's points put with the mouse in the map editor: a player's
// starting point or a marker (MapEditor::put_point), and the panel's list of them.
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
#include "editorlists.h"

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

// A starting point's or a marker's object taken away from a tile, if one's there
static __forceinline int remove_point_object(int x, int y)
{
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int index = -1;
    while (List<ByDestructor>::next_live(cell, index)) {
        MapObject *object = (MapObject *)cell->elements[index];
        if (is_kind(object, 0x80101)) {
            Position at = object->position;
            if (at.tile_x() == x && at.tile_y() == y) {
                object->leave_map(0);
                return 1;
            }
        }
    }
    return 0;
}

// By the mode the player's starting point put on a tile, if it can be there,
// or the marker with the number chosen: the one there was goes, and the
// panel's list is made again
void MapEditor::put_point(Position tile)
{
    Level *level = g_current_level;
    WideText line;
    line.init();
    if (g_editor_bits & PUT_POINTS) {
        int x = tile.x, y = tile.y;
        if (is_start(x, y)) {
            put_start_of_player(level, x, y);
            set_start(level, player, x, y);
            list_starts(Page_entries(pages[2]), line, player);
        }
    } else if (g_editor_bits & PUT_MARKERS) {
        int x, y;
        unsigned z;
        WORD w;
        if (level->numbered_point(marker, &x, &y, &z, &w) && remove_point_object(x, y)) {
            entries(pages[2])->remove_line(markers_up_to(level, marker));
            remove_point(level->points, marker);
        }
        MapObject *made = make_map_object(point_entry, get_part(), 1);
        made->put_at_tile(tile.x, tile.y, tile.z, 0, 1);
        level->set_numbered_point(marker, tile.x, tile.y, tile.z, 0);
        list_markers(Page_entries(pages[2]), level, line, marker);
    }
    line.release();
}
