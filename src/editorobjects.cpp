// The map editor's objects (MapEditor::object_clicked, MapEditor::show_points): the
// one clicked on taken away or picked up, a player gone with all it has, a
// building with those it carries.
#include <windows.h>
#include <stdlib.h>
#include "editor.h"
#include "building.h"
#include "lists.h"
#include "mission.h"
#include "points.h"
#include "editorpoints.h"
#include "params.h"
#include "widgets.h"
#include "objectkind.h"

extern "C" BYTE g_left_shift_key;       // bit 7: the left shift key is down
extern "C" int g_tile_under_mouse_x;    // the tile the mouse is over
extern "C" int g_tile_under_mouse_y;
extern "C" int __stdcall put_on_ground(Position *position);         // the ground's height there

// The number of a map object's entry that says what it does (0x10, 0x19 and
// 0x1b here: kinds of building that go together with another)
static __forceinline unsigned building_type(MapObject *object)
{
    return object->entry_values[31];
}

// Whether two objects are of the same player's part, the first one asked first
static __forceinline int same_part(MapObject *first, MapObject *second)
{
    PlayerPart *part = first->player_part();
    return second->player_part() == part;
}

// --- the marks at the mouse -------------------------------------------------

// What's held or shown at the mouse marked at a tile, and whether it may be
// put there
__forceinline void MapEditor::mark_at(int x, int y)
{
    g_editor_mouse_is_off_map = 0;
    if (is_marking
        || g_editor_bits & 0x400 && race > 0 && object_line >= 0 && chosen
           && is_kind(chosen, OBJECT_BUILDING)) {
        can_put = !g_editor_mouse_is_off_map;
        if (can_put)
            can_put = order_marks.place_over_tile(x, y, !shown_surface(), 0, 1, player);
    }
}

// --- taken away -------------------------------------------------------------

extern "C" ObjectArray g_removed_cargo;     // those a building carried, held while they go
extern "C" BYTE g_removed_cargo_statics;    // bit 0: it's made

extern "C" void destruct_removed_cargo()
{
    set_vftable(&g_removed_cargo, &HeldObjectArrayBase::vftable);
    if (g_removed_cargo.elements) {
        destruct_elements((CountedObject **)g_removed_cargo.elements, g_removed_cargo.count);
        deallocate(g_removed_cargo.elements);
        g_removed_cargo.elements = 0;
    }
    set_vftable(&g_removed_cargo, &ArrayRoot::vftable);
}

void MapEditor::remove_building(Building *building)
{
    if (!building || !is_kind(building, OBJECT_BUILDING))
        return;
    ++building->references;
    building->leave_supply();
    if (!(g_removed_cargo_statics & 1)) {
        g_removed_cargo_statics |= 1;
        construct_array(&g_removed_cargo);
        atexit(destruct_removed_cargo);
    }
    ObjectArray *gone = &g_removed_cargo;
    int i;
    if (gone->count > 0) {
        CountedObject **slot = (CountedObject **)gone->elements;
        for (int count = gone->count; count; count--, slot++)
            FUN_004048d0(slot);
        gone->count = 0;
    }
    gone->set_size(building->carried.count, -1, 1);
    int carried = building->carried.count;
    CountedObject **from = (CountedObject **)building->carried.elements;
    for (CountedObject **to = (CountedObject **)gone->elements; carried; carried--, to++, from++)
        hold(*to, *from);
    for (i = 0; i < gone->count; i++) {
        ((Building *)gone->elements[i])->leave_supply();
        ((Building *)gone->elements[i])->leave_map(0);
    }
    if (gone->count > 0) {
        destruct_elements((CountedObject **)gone->elements, gone->count);
        gone->count = 0;
    }
    building->leave_map(0);
    refresh_buildings(building->player_part());
    mark_at((WORD)g_tile_under_mouse_x, (WORD)g_tile_under_mouse_y);
    building->give_up();
}

void MapEditor::remove_player(int player)
{
    Level *level = g_current_level;
    if (!g_players[player])
        return;
    for (int y = level->edges.top >> 2; y < level->edges.bottom >> 2; y++)
        for (int x = level->edges.left >> 2; x < level->edges.right >> 2; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                if (is_kind(object, OBJECT_ACTIVE) && object->get_player_number() == player) {
                    object->leave_map(0);
                    index = -1;
                }
            }
        }
    if (starting_x(level, player) >= 0) {
        level->header.set_start(player, -1, -1);
        ((MapObject *)point_objects[player])->leave_map(0);
        clear(point_objects[player], g_null_object_editor);
    }
    if (chosen
        && g_players[player]->part_in(0)
           == ((MapObject *)chosen)->player_part()) {
        clear(chosen, g_null_object_editor);
        make_chosen();
    }
    destroy_player(g_players[player]);
}

// The left button on an object. With the left shift key and a mode that puts
// objects it's taken away: a point of the level (kind 0x80101) with its
// number, but not a player's starting point; a building with those it
// carries. Else it's held, or given up if it was
void MapEditor::object_clicked(Held<MapObject> clicked)
{
    MapObject *object = clicked.object;
    if (g_left_shift_key & 0x80 && g_editor_bits & 0x3c00) {
        if (is_kind(object, OBJECT_STARTING_POINT)) {
            if (point_objects[object->get_player_number()] == object)
                return;
            Level *level = g_current_level;
            int x = object->position.tile_x(), y = object->position.tile_y();
            unsigned point = -1;
            int point_x = -1, point_y = -1;
            unsigned z;
            WORD w;
            PointTable::Entry *entry = level->first_numbered_point();
            while (entry && (x != point_x || y != point_y))
                entry = level->next_numbered_point(entry, &point, &point_x, &point_y, &z, &w);
            if (g_editor_bits & 0x400 && g_editor_bits & 4) {
                int line = -1;          // the point's line in the list
                for (int i = 0; i <= (int)point; i++)
                    if (level->numbered_point(i, &point_x, &point_y, &z, &w))
                        line++;
                ((ListControl *)pages[2]->control(0x528))->remove_line(line);
            }
            remove_point(level->points, point);
            object->leave_map(0);
            return;
        }
        Building *building = (Building *)object;
        if (held_object == object) {
            if (held_object == last_joined_building)
                clear(last_joined_building, g_null_object_editor);
            building = (Building *)held_object;
            if (is_kind(building, OBJECT_BUILDING) && building_type(building) == 0x19
                && building->get_linked_building())
                building->get_linked_building()->leave_map(0);
            if (is_kind(building, OBJECT_BUILDING))
                remove_building(building);
            else
                building->leave_map(0);
            clear(held_object, g_null_object_editor);
        } else {
            if (is_kind(building, OBJECT_BUILDING) && building_type(building) == 0x19
                && building->get_linked_building())
                building->get_linked_building()->leave_map(0);
            if (is_kind(building, OBJECT_BUILDING))
                remove_building(building);
            else
                building->leave_map(0);
        }
        return;
    }
    if (is_kind(object, OBJECT_ACTIVE)) {
        if (held_object != object) {
            Building *building = (Building *)object;
            Building *held = (Building *)held_object;
            if (is_kind(object, OBJECT_BUILDING)) {
                // Two of the player's that belong together, one after the other
                if (building_type(building) == 0x1b && held && is_kind(held, OBJECT_BUILDING)
                    && building_type(held) == 0x1b
                    && same_part(held, building)) {
                    building->toggle_join(held);
                    hold(last_joined_building, (CountedObject *)building);
                } else if (building_type(building) == 0x10 && held && is_kind(held, OBJECT_BUILDING)
                           && building_type(held) == 0x10
                           && same_part(held, building))
                    held->link_and_mark_tile(building);
            }
            select_only(object, 1);
            hold(held_object, (CountedObject *)object);
        } else {
            select_only(0, 1);
            clear(held_object, g_null_object_editor);
            clear(last_joined_building, g_null_object_editor);
        }
    }
    if (g_editor_bits & 0x800 && can_put) {
        if (order_marks.give_place(g_tile_under_mouse_x, g_tile_under_mouse_y, !shown_surface())) {
            // The way from one tile to the other, of the wall or the pipe chosen
            Position from(0, 0, 0), to(0, 0, 0);
            order_marks.get_ends(&from, &to);
            const char *name = laid_entry_names[laid];
            if (laid_brush == 1)
                make_narrow_bridge((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                                   (BYTE)to.y, g_parameters.find_entry(name));
            else
                make_wide_bridge((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                                 (BYTE)to.y, g_parameters.find_entry(name));
            if (laid_brush == 1)
                order_marks.begin_narrow_bridge(1);
            else
                order_marks.begin_wide_bridge(1);
            can_put = 0;
        } else
            brush_tiles = 0;
    }
}

// The objects of the kind 0x201 on some tiles taken away
extern "C" void __stdcall clear_things(int left, int top, int right, int bottom)
{
    Level *level = g_current_level;
    if (right >= level->edges.right - 1)
        right = level->edges.right - 1;
    if (bottom >= level->edges.bottom - 1)
        bottom = level->edges.bottom - 1;
    WORD first_y = top;
    int columns = 0, rows = 0;
    for (int cell_y = top >> 2; cell_y <= bottom >> 2; cell_y++) {
        WORD first_x = left;
        for (int cell_x = left >> 2; cell_x <= right >> 2; cell_x++) {
            CellArray *&cell = g_cells[cell_y * GRID_WIDTH + cell_x];
            rows = 0;
            for (int y = first_y; y >> 2 == cell_y && y < bottom; y++) {
                columns = 0;
                for (int x = first_x; x >> 2 == cell_x && x < right; x++) {
                    int index = -1;
                    while (List<Inline>::next_live(cell, index)) {
                        MapObject *object = (MapObject *)cell->elements[index];
                        if (is_kind(object, OBJECT_SCENERY)) {
                            WORD at_x = object->position.x, at_y = object->position.y;
                            if (at_x >> 8 == x && at_y >> 8 == y) {
                                object->leave_map(0);
                                break;          // one a tile
                            }
                        }
                    }
                    columns++;
                }
                rows++;
            }
            first_x += columns;
        }
        first_y += rows;
    }
}

// What stands on some tiles of a layer, by bit: 1 a kind 0x201, 2 a kind
// 0xc00101, 4 a kind 0x1020201 (they have the bits of the first too: never)
// and 8 a building
extern "C" int __stdcall things_on_tiles(const RECT *tiles, int layer)
{
    int found = 0;
    for (int cell_y = tiles->top >> 2; cell_y <= tiles->bottom >> 2; cell_y++)
        for (int cell_x = tiles->left >> 2; cell_x <= tiles->right >> 2; cell_x++) {
            CellArray *&cell = g_cells[cell_y * GRID_WIDTH + cell_x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                Position position(0, 0, 0);
                position.copy(object->position);
                int x = position.tile_x(), y = position.tile_y();
                if (position.layer() != layer || x < tiles->left || x >= tiles->right
                    || y < tiles->top || y >= tiles->bottom)
                    continue;
                if (is_kind(object, OBJECT_SCENERY))
                    found |= 1;
                else if (is_kind(object, OBJECT_VEHICLE))
                    found |= 2;
                else if (is_kind(object, 0x1020201))
                    found |= 4;
                else if (is_kind(object, OBJECT_BUILDING))
                    found |= 8;
            }
        }
    return found;
}

// Every object of the level that's on the surface put on the ground again
extern "C" void __stdcall editor_repair_buildings_command()
{
    Level *level = g_current_level;
    for (int y = level->edges.top >> 2; y < level->edges.bottom >> 2; y++)
        for (int x = level->edges.left >> 2; x < level->edges.right >> 2; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                Position position(0, 0, 0);
                position.copy(object->position);
                if (position.layer() == 0) {
                    BYTE directions[3];
                    directions[0] = object->heading;
                    directions[1] = object->tilt;
                    directions[2] = object->roll;
                    position.z = 0;
                    position.z = put_on_ground(&position);
                    object->place_at(&position, directions, 0);
                }
            }
        }
}

// --- the points -------------------------------------------------------------

void MapEditor::show_points()
{
    unsigned bits = g_editor_bits;
    Level *level = g_current_level;
    g_editor_bits = bits | EDIT_KEEP;
    PointTable::Entry *entry = level->first_numbered_point();
    while (entry) {
        unsigned point, z;
        int x, y;
        WORD w;
        entry = level->next_numbered_point(entry, &point, &x, &y, &z, &w);
        make_map_object(point_entry, get_part(), 1)->put_at_tile(x, y, z, 0, 1);
    }
    g_editor_bits = bits;
    if (bits & EDIT_KEEP)
        list_entries(((ComboBox *)pages[2]->control(0x52b))->list->selection(),
                     race);
}

// The tiles in marked_tiles marked before a view changes, where tunnels are and
// it shows the surface; else their marks taken away
void MapEditor::view_changes()
{
    for (int y = marked_tiles.top; y < marked_tiles.bottom; y++)
        for (int x = marked_tiles.left; x < marked_tiles.right; x++) {
            DWORD &tile = g_tiles[y][x];
            View *view;
            if (marks_tunnels && (view = current_view()) != 0 && surface(view->get_camera(-1))
                && tile & TUNNEL) {
                int shift = !surface(camera(get_view(-1))) * 5 + 22;
                tile = tile & ~(0x1f << shift) | 3 << shift;
            } else
                tile &= 0x3fffff;
        }
}
