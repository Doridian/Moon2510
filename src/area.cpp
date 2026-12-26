// What happens to an area of a level: the console's commands' and the
// natives KillArea, DamageArea, ShowArea and HideArea's work (kill_area,
// damage_area, show_area, hide_area). An area is a point, in tiles, and a radius
// around it; the map's grid (src/array.h) is walked by cells of four tiles.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "lists.h"
#include "arrays.h"
#include "objectkind.h"
#include "angles.h"

extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

extern "C" WORD g_player_stakes[GRID_WIDTH * GRID_WIDTH];  // by cell, the players' bits with
                                        // something in it
extern "C" void __stdcall redraw_map_cell(int x, int y, int layer);
extern "C" void __stdcall redraw_map_area(int left, int top, int right, int bottom, int layer, int now);

// The distances' measure: the longer side and half the shorter
static __forceinline int length(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

static __forceinline int cells(int radius)
{
    return radius % 4 ? (radius >> 2) + 1 : radius >> 2;
}

// --- arrays a function keeps between its calls ------------------------------

extern "C" CellArray g_area_cell_objects;   // kill_area's: a cell's objects
extern "C" BYTE g_kill_area_statics;
extern "C" CellArray g_area_objects;        // damage_area's, and their positions
extern "C" PositionArray g_area_object_positions;
extern "C" BYTE g_damage_area_statics;      // bits 0 and 1 for the two

#define DESTRUCT_ARRAY(array, base, T)                                      \
    set_vftable(&array, &base::vftable);                                    \
    if (array.elements) {                                                   \
        T *gone = (T *)array.elements;                                      \
        int count = array.count;                                            \
        if (count)                                                          \
            for (; count; count--, gone++)                                         \
                gone->destroy();                                                \
        deallocate(array.elements);                                         \
        array.elements = 0;                                                 \
    }                                                                       \
    set_vftable(&array, &ArrayRoot::vftable);

void __cdecl destruct_area_cell_objects()
{
    DESTRUCT_ARRAY(g_area_cell_objects, CellArrayBase, Reference)
}

void __cdecl destruct_area_object_positions()
{
    destruct_array(&g_area_object_positions, &PositionArrayBase::vftable, g_area_object_positions.elements);
}

void __cdecl destruct_area_objects()
{
    DESTRUCT_ARRAY(g_area_objects, CellArrayBase, Reference)
}

// MFC's RemoveAll of an array that's a variable of its own: given a pointer
// to it instead, VC6 no longer sees that nothing else changes its count
#define REMOVE_ALL(array, release)                                          \
    if (array.count > 0) {                                                  \
        CountedObject **gone = (CountedObject **)array.elements;            \
        int count = array.count;                                            \
        if (count)                                                          \
            for (; count; count--, gone++)                                         \
                release::let_go(gone);                                          \
        array.count = 0;                                                    \
    }

static __forceinline void remove_all(PositionArray *array)
{
    if (array->count > 0)
        array->count = 0;
}

// Whether an area takes in an object: one of the players' given, or with
// bit 15 one of nobody's that can be hit, if its slot 332 says so too
static __forceinline bool is_for(MapObject *object, WORD players)
{
    return (object->player_part() && (object->player_part()->player->player_bit & players))
        || (IS_A(object, OBJECT_SCENERY)
            && ((PlacedObject *)object)->can_be_hit() && (players & 0x8000));
}

// The objects in an area destroyed, a cell at a time
extern "C" void __stdcall kill_area(Level *level, WORD players, int x, int y, int layer,
                                    int radius)
{
    if (!(g_kill_area_statics & 1)) {
        g_kill_area_statics |= 1;
        construct_array(&g_area_cell_objects);
        register_exit(destruct_area_cell_objects);
    }
    REMOVE_ALL(g_area_cell_objects, ByDestructor)
    RECT edges = level->edges;
    int left = (x - radius) >> 2;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = (x + radius) >> 2;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int top = (y - radius) >> 2;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = (y + radius) >> 2;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int cell_x = x >> 2;
    int cell_y = y >> 2;
    int reach = cells(radius);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++)
            if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach) {
                int cell = row * GRID_WIDTH + column;
                if ((g_player_stakes[cell] & players) || (players & 0x8000)) {
                    int i = -1;
                    while (List<ByDestructor>::next_live(g_cells[cell], i)) {
                        MapObject *object = ((MapObject *)
                            g_cells[cell]->elements[i])->vehicle();
                        Position position(object->position.x, object->position.y,
                                          object->position.z);
                        if (is_for(object, players)
                            && position.z >> 13 == layer
                            && length(magnitude((position.x >> 8) - x),
                                      magnitude((position.y >> 8) - y)) <= radius)
                            add(&g_area_cell_objects, object);
                    }
                    for (int k = 0; k < g_area_cell_objects.count; k++)
                        if (g_area_cell_objects.elements[k]->flags & 2)
                            ((MapObject *)g_area_cell_objects.elements[k])->tell_and_destroy(0, 0);
                    REMOVE_ALL(g_area_cell_objects, Inline)
                }
            }
    REMOVE_ALL(g_area_cell_objects, Inline)
}

// The objects in an area hit where they are, for a part of the hit points
// they have, in hundredths
extern "C" void __stdcall damage_area(Level *level, WORD players, int x, int y, int layer,
                                      int radius, int percent)
{
    if (!(g_damage_area_statics & 1)) {
        g_damage_area_statics |= 1;
        construct_array(&g_area_objects);
        register_exit(destruct_area_objects);
    }
    if (!(g_damage_area_statics & 2)) {
        g_damage_area_statics |= 2;
        construct_array(&g_area_object_positions);
        register_exit(destruct_area_object_positions);
    }
    REMOVE_ALL(g_area_objects, ByDestructor)
    remove_all(&g_area_object_positions);
    RECT edges = level->edges;
    int left = (x - radius) >> 2;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = (x + radius) >> 2;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int top = (y - radius) >> 2;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = (y + radius) >> 2;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int cell_x = x >> 2;
    int cell_y = y >> 2;
    int reach = cells(radius);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++)
            if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach) {
                int cell = row * GRID_WIDTH + column;
                if ((g_player_stakes[cell] & players) || (players & 0x8000)) {
                    int i = -1;
                    while (List<ByDestructor>::next_live(g_cells[cell], i)) {
                        MapObject *object = ((MapObject *)
                            g_cells[cell]->elements[i])->vehicle();
                        Position position(object->position.x, object->position.y,
                                          object->position.z);
                        if (is_for(object, players)
                            && position.z >> 13 == layer
                            && length(magnitude((position.x >> 8) - x),
                                      magnitude((position.y >> 8) - y)) <= radius) {
                            add(&g_area_objects, object);
                            int index = g_area_object_positions.count;
                            g_area_object_positions.set_size_called(index + 1, -1, 1);
                            g_area_object_positions.elements[index].copy(position);
                        }
                    }
                    for (int k = 0; k < g_area_objects.count; k++)
                        if (g_area_objects.elements[k]->flags & 2) {
                            int damage = ((MapObject *)g_area_objects.elements[k])->GetHP()
                                         * percent / 100;
                            ((CActive *)g_area_objects.elements[k])
                                ->take_hit(&g_area_object_positions.elements[k], 0, damage, 3);
                        }
                    REMOVE_ALL(g_area_objects, Inline)
                    remove_all(&g_area_object_positions);
                }
            }
    REMOVE_ALL(g_area_objects, Inline)
    remove_all(&g_area_object_positions);
}

// The objects of a cell shown to the players, unless they see them already, by
// their kinds: 1 scenery, 2 a building, 4 a vehicle. Lost Souls' own
#define TELL_OBJECTS                                                           \
    if (kinds) {                                                               \
        int place = row * GRID_WIDTH + column;                                 \
        if (g_player_stakes[place] & held) {                                   \
            int i = -1;                                                        \
            while (List<Inline>::next_live(g_cells[place], i)) {               \
                PlacedObject *object = (PlacedObject *)((MapObject *)                   \
                    g_cells[place]->elements[i])->vehicle();                   \
                if (((kinds & 1 && IS_A(object, OBJECT_SCENERY))    \
                     || (kinds & 2 && IS_A(object, OBJECT_BUILDING))      \
                     || (kinds & 4 && IS_A(object, OBJECT_VEHICLE)))   \
                    && object->position.z >> 13 == layer                       \
                    && !object->is_hidden_from(players))                       \
                    object->seen_by_more(players);                             \
            }                                                                  \
        }                                                                      \
    }

// The cells round a tile, so far away, are seen by these players from now on,
// and the objects in them of these kinds (TELL_OBJECTS). If the view shown is
// one of the players', the map is drawn again there
extern "C" void __stdcall show_area(Level *level, WORD players, int x, int y, int layer,
                                      int radius, int kinds)
{
    WORD others = (WORD)~players;
    int held = 0;
    if (kinds & 6)
        held = 0x7fff;
    if (kinds & 1)
        held |= 0x8000;
    RECT edges = level->edges;
    int reach = cells(radius);
    int cell_x = x >> 2;
    int left = cell_x - reach;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = cell_x + reach;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int cell_y = y >> 2;
    int top = cell_y - reach;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = cell_y + reach;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int row, column;
    if (g_sight_shown_bit & players) {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach) {
                    WORD &cell = g_unseen_cells[layer][row][column];
                    if (cell & players) {
                        cell &= others;
                        redraw_map_cell(column, row, layer);
                    } else {
                        cell &= others;
                    }
                    TELL_OBJECTS
                }
    } else {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++) {
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach)
                    g_unseen_cells[layer][row][column] &= others;
                TELL_OBJECTS
            }
    }
}

// An element of a list by its index, out of line
struct Type_004d3380 {
    CountedObject **FUN_004d2630(const int *index);

    CellArray *field_0;
};

CountedObject **Type_004d3380::FUN_004d2630(const int *index)
{
    return (CountedObject **)&field_0->elements[*index];
}

// The cells of an area hidden from players: their bits put in, and the map
// there drawn again where one's view is shown
extern "C" void __stdcall hide_area(Level *level, WORD players, int x, int y, int layer,
                                    int radius)
{
    RECT edges = level->edges;
    int left = (x - radius) >> 2;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = (x + radius) >> 2;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int top = (y - radius) >> 2;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = (y + radius) >> 2;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int cell_x = x >> 2;
    int cell_y = y >> 2;
    int reach = cells(radius);
    int row, column;
    if (g_sight_shown_bit & players) {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach)
                    g_unseen_cells[layer][row][column] |= players;
        redraw_map_area(left * 4, top * 4, right * 4 + 3, bottom * 4 + 3, -1, 1);
    } else {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach)
                    g_unseen_cells[layer][row][column] |= players;
    }
}
