// The map editor's objects (0x6a6680, 0x6bfc50 to 0x6c0430, 0x6c3c90): the
// one clicked on taken away or picked up, a player gone with all it has, a
// building with those it carries.
#include <windows.h>
#include <stdlib.h>
#include "editor.h"
#include "building.h"
#include "lists.h"
#include "mission.h"
#include "points.h"
#include "params.h"
#include "widgets.h"
#include "objectkind.h"

extern "C" BYTE DAT_00a3d44a;           // bit 7: the left shift key is down
extern "C" int DAT_009dcd8c;            // the tile the mouse is over
extern "C" int DAT_009dcd90;
extern "C" int __stdcall FUN_00561e90(Position *position);          // the ground's height there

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
    DAT_00a66a24 = 0;
    if (is_marking
        || g_editor_bits & 0x400 && race > 0 && object_line >= 0 && chosen
           && is_kind(chosen, OBJECT_BUILDING)) {
        can_put = !DAT_00a66a24;
        if (can_put)
            can_put = order_marks.FUN_00539a20(x, y, !shown_surface(), 0, 1, player);
    }
}

// --- taken away -------------------------------------------------------------

extern "C" ObjectArray DAT_00a3ea20;        // those a building carried, held while they go
extern "C" BYTE DAT_00a3ea34;               // bit 0: it's made

extern "C" void FUN_006c01d0()
{
    set_vftable(&DAT_00a3ea20, &Class_0072bce4::vftable);
    if (DAT_00a3ea20.elements) {
        destruct_elements((CountedObject **)DAT_00a3ea20.elements, DAT_00a3ea20.count);
        deallocate(DAT_00a3ea20.elements);
        DAT_00a3ea20.elements = 0;
    }
    set_vftable(&DAT_00a3ea20, &ArrayRoot::vftable);
}

void MapEditor::remove_building(Building *building)
{
    if (!building || !is_kind(building, OBJECT_BUILDING))
        return;
    ++building->references;
    building->FUN_00421990();
    if (!(DAT_00a3ea34 & 1)) {
        DAT_00a3ea34 |= 1;
        construct_array(&DAT_00a3ea20);
        atexit(FUN_006c01d0);
    }
    ObjectArray *gone = &DAT_00a3ea20;
    int i;
    if (gone->count > 0) {
        CountedObject **slot = (CountedObject **)gone->elements;
        for (int count = gone->count; count; count--, slot++)
            FUN_00497010(slot);
        gone->count = 0;
    }
    gone->FUN_0056cee0(building->carried.count, -1, 1);
    int carried = building->carried.count;
    CountedObject **from = (CountedObject **)building->carried.elements;
    for (CountedObject **to = (CountedObject **)gone->elements; carried; carried--, to++, from++)
        hold(*to, *from);
    for (i = 0; i < gone->count; i++) {
        ((Building *)gone->elements[i])->FUN_00421990();
        ((Building *)gone->elements[i])->FUN_00476a20(0);
    }
    if (gone->count > 0) {
        destruct_elements((CountedObject **)gone->elements, gone->count);
        gone->count = 0;
    }
    building->FUN_00476a20(0);
    refresh_buildings(building->player_part());
    mark_at((WORD)DAT_009dcd8c, (WORD)DAT_009dcd90);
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
                if (is_kind(object, OBJECT_ACTIVE) && object->FUN_0049bd90_s81() == player) {
                    object->FUN_00476a20(0);
                    index = -1;
                }
            }
        }
    if (starting_x(level, player) >= 0) {
        level->header.FUN_00568b00(player, -1, -1);
        ((MapObject *)point_objects[player])->FUN_00476a20(0);
        clear(point_objects[player], DAT_0073cd98);
    }
    if (chosen
        && g_players[player]->part_in(0)
           == ((MapObject *)chosen)->player_part()) {
        clear(chosen, DAT_0073cd98);
        make_chosen();
    }
    FUN_00468ee0(g_players[player]);
}

// Every point given back (MFC's RemoveAll, inline)
static __forceinline void empty_points(Class_0073a978 &points)
{
    if (points.field_4)
        deallocate(points.field_4);
    points.field_4 = 0;
    points.field_c = 0;
    points.field_10 = 0;
    points.field_14->free_chain();
    points.field_14 = 0;
}

// A point of the level taken out of its numbers (MFC's RemoveKey, inline)
static __forceinline void remove_point(Class_0073a978 &points, unsigned number)
{
    if (!points.field_4)
        return;
    Class_0073a978::Entry **previous = &points.field_4[(number >> 4) % points.field_8];
    for (Class_0073a978::Entry *entry = *previous; entry; entry = entry->next) {
        if (entry->field_8 == number) {
            *previous = entry->next;
            entry->next = points.field_10;
            points.field_10 = entry;
            if (--points.field_c == 0)
                empty_points(points);
            return;
        }
        previous = &entry->next;
    }
}

// The left button on an object. With the left shift key and a mode that puts
// objects it's taken away: a point of the level (kind 0x80101) with its
// number, but not a player's starting point; a building with those it
// carries. Else it's held, or given up if it was
void MapEditor::object_clicked(Held<MapObject> clicked)
{
    MapObject *object = clicked.object;
    if (DAT_00a3d44a & 0x80 && g_editor_bits & 0x3c00) {
        if (is_kind(object, OBJECT_STARTING_POINT)) {
            if (point_objects[object->FUN_0049bd90_s81()] == object)
                return;
            Level *level = g_current_level;
            int x = object->position.tile_x(), y = object->position.tile_y();
            unsigned point = -1;
            int point_x = -1, point_y = -1;
            unsigned z;
            WORD w;
            Class_0073a978::Entry *entry = level->FUN_00562a70();
            while (entry && (x != point_x || y != point_y))
                entry = level->FUN_00562a80(entry, &point, &point_x, &point_y, &z, &w);
            if (g_editor_bits & 0x400 && g_editor_bits & 4) {
                int line = -1;          // the point's line in the list
                for (int i = 0; i <= (int)point; i++)
                    if (level->FUN_00562890(i, &point_x, &point_y, &z, &w))
                        line++;
                ((ListControl *)pages[2]->control(0x528))->FUN_006331e0(line);
            }
            remove_point(level->points, point);
            object->FUN_00476a20(0);
            return;
        }
        Building *building = (Building *)object;
        if (held_object == object) {
            if (held_object == field_e04)
                clear(field_e04, DAT_0073cd98);
            building = (Building *)held_object;
            if (is_kind(building, OBJECT_BUILDING) && building_type(building) == 0x19
                && building->FUN_00430d00())
                building->FUN_00430d00()->FUN_00476a20(0);
            if (is_kind(building, OBJECT_BUILDING))
                remove_building(building);
            else
                building->FUN_00476a20(0);
            clear(held_object, DAT_0073cd98);
        } else {
            if (is_kind(building, OBJECT_BUILDING) && building_type(building) == 0x19
                && building->FUN_00430d00())
                building->FUN_00430d00()->FUN_00476a20(0);
            if (is_kind(building, OBJECT_BUILDING))
                remove_building(building);
            else
                building->FUN_00476a20(0);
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
                    building->FUN_0042d6a0(held);
                    hold(field_e04, (CountedObject *)building);
                } else if (building_type(building) == 0x10 && held && is_kind(held, OBJECT_BUILDING)
                           && building_type(held) == 0x10
                           && same_part(held, building))
                    held->FUN_00430ba0(building);
            }
            FUN_0047fe90(object, 1);
            hold(held_object, (CountedObject *)object);
        } else {
            FUN_0047fe90(0, 1);
            clear(held_object, DAT_0073cd98);
            clear(field_e04, DAT_0073cd98);
        }
    }
    if (g_editor_bits & 0x800 && can_put) {
        if (order_marks.FUN_0053ae20(DAT_009dcd8c, DAT_009dcd90, !shown_surface())) {
            // The way from one tile to the other, of the wall or the pipe chosen
            Position from(0, 0, 0), to(0, 0, 0);
            order_marks.FUN_0053ba90(&from, &to);
            const char *name = field_f98[laid];
            if (laid_brush == 1)
                FUN_004432b0((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                             (BYTE)to.y, g_parameters.find_entry(name));
            else
                FUN_004421a0((BYTE)from.x, (BYTE)from.y, (BYTE)to.x,
                             (BYTE)to.y, g_parameters.find_entry(name));
            if (laid_brush == 1)
                order_marks.FUN_005393b0(1);
            else
                order_marks.FUN_00539310(1);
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
                                object->FUN_00476a20(0);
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
extern "C" int __stdcall FUN_006c5a00(const RECT *tiles, int layer)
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
extern "C" void __stdcall FUN_006c0430()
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
                    directions[1] = object->field_2b;
                    directions[2] = object->field_2c;
                    position.z = 0;
                    position.z = FUN_00561e90(&position);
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
    Class_0073a978::Entry *entry = level->FUN_00562a70();
    while (entry) {
        unsigned point, z;
        int x, y;
        WORD w;
        entry = level->FUN_00562a80(entry, &point, &x, &y, &z, &w);
        make_map_object(field_1104, get_part(), 1)->FUN_0049bd80(x, y, z, 0, 1);
    }
    g_editor_bits = bits;
    if (bits & EDIT_KEEP)
        FUN_006bd650(((ComboBox *)pages[2]->control(0x52b))->list->selection(),
                     race);
}

// The tiles in +0x1128 marked before a view changes, where tunnels are and
// it shows the surface; else their marks taken away
void MapEditor::view_changes()
{
    for (int y = field_1128.top; y < field_1128.bottom; y++)
        for (int x = field_1128.left; x < field_1128.right; x++) {
            DWORD &tile = g_tiles[y][x];
            View *view;
            if (field_f8c && (view = current_view()) != 0 && surface(view->FUN_004030c0(-1))
                && tile & TUNNEL) {
                int shift = !surface(camera(get_view(-1))) * 5 + 22;
                tile = tile & ~(0x1f << shift) | 3 << shift;
            } else
                tile &= 0x3fffff;
        }
}
