// What's chosen in the map editor's panel put on a tile (MapEditor::put_chosen): a
// building, an artefact, a point, a unit, or one of the things put one by one.
#include <windows.h>
#include "editor.h"
#include "building.h"
#include "lists.h"
#include "params.h"
#include "string.h"
#include "editorplayers.h"
#include "editorpoints.h"

extern "C" const char g_object_line_format[];  // "%d, %d "
extern "C" const char g_unit_line_format[];  // eight numbers
extern "C" CountedObject *__stdcall make_object_from_text(const char *text);  // an object made of a text
extern "C" void __stdcall remove_scenery_at(int x, int y);

const unsigned POWER_SWITCHED = 0x1b;   // a building's type (its entry's value 31) that's switched on

// The names in the panel's list: a race's buildings or nobody's, and its units
static __forceinline const ByteTextArray *building_names(const MapEditor *editor)
{
    switch (editor->race) {
    case 0: return &editor->neutral_objects;
    case 1: return &editor->race_1_buildings;
    case 2: return &editor->race_2_buildings;
    case 3: return &editor->race_3_buildings;
    }
    return 0;
}

static __forceinline const ByteTextArray *unit_names(const MapEditor *editor)
{
    switch (editor->race) {
    case 1: return &editor->race_1_units;
    case 2: return &editor->race_2_units;
    case 3: return &editor->race_3_units;
    }
    return 0;
}

// A line of a list added to the text an object is made of, and it's made
static __forceinline MapObject *make_of(ByteText &text, const ByteText &name)
{
    ByteText line;
    line.copy(&name);
    text.append(line.buffer->text);
    line.release();
    return (MapObject *)make_object_from_text(text.buffer->text);
}

static __forceinline void switch_on(MapObject *object)
{
    if (object->flags & 1 && is_kind(object, 0x10101) && object->entry_values[31] == POWER_SWITCHED)
        ((Building *)object)->switch_power(1);
}

static __forceinline void show_to_all(MapObject *object)
{
    ((PlacedObject *)object)->set_seen_by(0xffff);
}

// An entry's object made for nobody and put
static __forceinline void put_entry(const char *name, const Position &tile, int facing)
{
    MapObject *made = make_map_object(g_parameters.find_entry(name), 0, 1);
    show_to_all(made);
    made->put_at_tile(tile.x, tile.y, tile.z, facing << 6, 1);
    let_go(made);
}

// The player to put with made, if there's none: every other's friend, which
// sees the whole level, and its starting point on the tile
__forceinline void MapEditor::add_player(const Position &tile)
{
    Player *made = make_game_player(player, player, race ? race : 1, 0, 0, 0, 0);
    make_friends();
    const RECT &edges = g_current_level->edges;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = edges.right >> 2, bottom = edges.bottom >> 2;
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                if (!object->parent)
                    ((PlacedObject *)object)->set_seen_by_player(1);
            }
            show_cell(made, x, y, 0);
            show_cell(made, x, y, 1);
        }
    put_start_of_player(g_current_level, tile.x, tile.y);
    set_start(g_current_level, player, tile.x, tile.y);
}

// 0 if there's nothing to put or it can't be there
__forceinline int MapEditor::put_with_text(const Position &tile, ByteText &text)
{
    if (chosen && is_kind(chosen, 0x10101))
        can_put = ((Building *)chosen)->can_stand_at(&tile, facing, 0);
    if (!can_put)
        return 0;
    if ((chosen && !is_kind(chosen, 0x201) && !(g_editor_bits & EDIT_KEEP) || g_editor_bits & MODE_UNITS)
        && !g_players[player])
        add_player(tile);
    if (g_editor_bits & MODE_OBJECTS) {
        if (chosen && is_kind(chosen, 0x10101)) {
            const ByteTextArray *names = building_names(this);
            if (!names)
                return 0;
            format_bytes(&text, g_unit_line_format, tile.x, tile.y, facing << 6, player, life, 0, alive_share,
                         -1);
            if (object_line >= names->count)
                return 0;
            MapObject *object = make_of(text, names->elements[object_line]);
            if (object) {
                if (object->player_part())
                    refresh_buildings(object->player_part());
                switch_on(object);
                show_to_all(object);
            }
        } else if (chosen && is_kind(chosen, 0x201)) {
            const ByteTextArray *names = building_names(this);
            if (!names)
                return 0;
            if (g_editor_bits & PUT_ARTEFACTS)
                names = &artefacts;
            if (object_line >= names->count)
                return 0;
            ByteText name;
            name.copy(&names->elements[object_line]);
            MapObject *made = make_map_object(g_parameters.find_entry(name.buffer->text), 0, 1);
            name.release();
            show_to_all(made);
            made->put_at_tile(tile.x, tile.y, tile.z, facing << 6, 1);
            let_go(made);
        } else if (chosen && is_kind(chosen, 0x80101))
            put_point(tile);
        else {
            const ByteTextArray *names = building_names(this);
            if (!names)
                return 0;
            format_bytes(&text, g_object_line_format, tile.x, tile.y);
            if (object_line >= names->count)
                return 0;
            MapObject *object = make_of(text, names->elements[object_line]);
            if (object)
                show_to_all(object);
        }
    } else if (g_editor_bits & MODE_UNITS) {
        if (!brush_tiles)
            return 0;
        const ByteTextArray *names = unit_names(this);
        if (!names)
            return 0;
        format_bytes(&text, g_unit_line_format, tile.x, tile.y, facing << 6, player, life, 0, alive_share,
                     -1);
        MapObject *object = make_of(text, names->elements[unit_line]);
        if (object)
            switch_on(object);
    } else if (g_editor_bits & MODE_SINGLE) {
        if (single_counts[single] <= 0)
            return 0;
        remove_scenery_at(tile.x, tile.y);
        int random = land_random();
        put_entry(single_names[single].names[(int)((float)single_counts[single] * random * (float)(1 / 32767.0f))], tile, facing);
    }
    return 1;
}

int MapEditor::put_chosen(Position tile)
{
    ByteText text;
    text.init();
    int put = put_with_text(tile, text);
    text.release();
    return put;
}
