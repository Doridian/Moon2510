// What the map editor puts on the ground: what's held made again, what
// stands on changed ground put at its height, and things put at random under
// the brush (MapEditor::put_point).
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "editor.h"
#include "lists.h"
#include "string.h"
#include "editorshown.h"
#include "race.h"
#include "objectkind.h"

extern "C" int __stdcall put_on_ground(Position *position);         // the ground's height there

// --- after the ground's height has changed ----------------------------------

static __forceinline int inside(int x, int y)
{
    const RECT &edges = g_current_level->edges;
    return x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom;
}

static __forceinline int water_at(const Position &position)
{
    return g_water_height[position.y >> 8][position.x >> 8] & 0x1fff;
}

// The tiles become those with all that was changed: whole cells around them
// if a building's place was levelled
void MapEditor::settle_objects(RECT *tiles)
{
    int levelled = 0;
    BYTE directions[3] = {0, 0, 0};
    Position position(0, 0, 0);
    Level *level = g_current_level;
    tiles->left = max(level->edges.left, tiles->left - 1);
    tiles->right = min(level->edges.right, tiles->right + 1);
    tiles->top = max(level->edges.top, tiles->top - 1);
    tiles->bottom = min(level->edges.bottom, tiles->bottom + 1);
    for (int cell_y = tiles->top >> 2; cell_y < tiles->bottom >> 2; cell_y++)
        for (int cell_x = tiles->left >> 2; cell_x < tiles->right >> 2; cell_x++) {
            CellArray *&cell = g_cells[cell_y * GRID_WIDTH + cell_x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                if (!is_kind(object, OBJECT_ACTIVE)
                    && !(is_kind(object, OBJECT_SCENERY) && !(object->entry_values[21] & 0x100)))
                    continue;
                position = object->position;
                if (position.z & 0xe000)            // in a tunnel
                    continue;
                directions[0] = object->heading;
                directions[1] = object->tilt;
                directions[2] = object->roll;
                if (is_kind(object, OBJECT_BUILDING)) {
                    // A building: the corners of all its tiles at their mean
                    int cells = object->mesh->turned_footprints[directions[0] >> 6];
                    int left = (position.x >> 8) - (cells >> 30 & 3);
                    int top = (position.y >> 8) - (cells >> 28 & 3);
                    int bit = 0x8000;
                    int total = 0, corners = 0;
                    int x, y;
                    for (y = top; y < top + 4; y++)
                        for (x = left; x < left + 4; x++, bit >>= 1)
                            if (cells & bit && inside(x, y)) {
                                total += g_ground_height[y][x] + g_ground_height[y][x + 1] + g_ground_height[y + 1][x]
                                         + g_ground_height[y + 1][x + 1];
                                corners += 4;
                                set_kind(x, y, 3);
                                set_kind(x + 1, y, 3);
                                set_kind(x, y + 1, 3);
                                set_kind(x + 1, y + 1, 3);
                            }
                    if (corners <= 0)
                        continue;
                    levelled = 1;
                    int height = total / corners;
                    bit = 0x8000;
                    for (y = top; y < top + 4; y++)
                        for (x = left; x < left + 4; x++, bit >>= 1)
                            if (cells & bit && inside(x, y)) {
                                set_ground(x, y, height);
                                set_ground(x + 1, y, height);
                                set_ground(x, y + 1, height);
                                set_ground(x + 1, y + 1, height);
                            }
                    position.z = height;
                } else if (is_kind(object, OBJECT_SCENERY)
                    || is_kind(object, OBJECT_STARTING_POINT))
                    put_on_ground(&position);
                else {
                    switch (object->entry_values[38] >> 3 & 7) {
                    case 2:             // on the water,
                        position.z = water_at(position);
                        break;
                    case 1: {           // or on whichever is higher
                        int water = water_at(position);
                        if (put_on_ground(&position) > water)
                            position.z = put_on_ground(&position);
                        else
                            position.z = water_at(position);
                        break;
                    }
                    default:
                        put_on_ground(&position);
                        break;
                    }
                }
                object->place_at(&position, directions, 0);
            }
        }
    if (levelled) {
        RECT cells = {(tiles->left & ~3) - 4, (tiles->top & ~3) - 4, (tiles->right & ~3) + 4,
                      (tiles->bottom & ~3) + 4};
        if (cells.left < tiles->left)
            tiles->left = cells.left;
        if (cells.right > tiles->right)
            tiles->right = cells.right;
        if (cells.top < tiles->top)
            tiles->top = cells.top;
        if (cells.bottom > tiles->bottom)
            tiles->bottom = cells.bottom;
    }
}

// --- things at random -------------------------------------------------------

// The last picks, for nothing that's found to read them
extern "C" int g_last_group_b_pick;
extern "C" int g_last_group_a_pick;
extern "C" int g_last_large_pick;
extern "C" int g_last_small_pick;

// One of so many at random, each as often
static __forceinline int pick(int count)
{
    int drawn = land_random();
    int share = 0x7fff / count;
    int picked = 0;
    for (int at = share; at <= drawn; at += share)
        picked++;
    return picked;
}

// How many things out of 0x8000 tiles, by the brush's force
const int OFTEN = 0x1999, SELDOM = 0xfff, RARELY = 0xaaa, ALWAYS = 0x8000;

// In some of the tiles whatever of the kind stood there is taken away and
// another put: by the mode one of the kinds pressed, and one of its entries.
// The first four of the mode 0x8000's are the small ones, for the small brush
void MapEditor::sow_things(RECT tiles)
{
    MapObject *put = 0;
    char name[0x40];
    srand(GetTickCount());
    int chance;
    if (g_editor_bits & EDIT_SMALL)
        chance = RARELY;
    else
        chance = g_editor_bits & EDIT_MIDDLE ? SELDOM : OFTEN;
    Level *level = g_current_level;
    if (tiles.right >= level->edges.right - 1)
        tiles.right = level->edges.right - 1;
    if (tiles.bottom >= level->edges.bottom - 1)
        tiles.bottom = level->edges.bottom - 1;
    if (tiles.left <= level->edges.left + 1)
        tiles.left = level->edges.left + 1;
    if (tiles.top <= level->edges.top + 1)
        tiles.top = level->edges.top + 1;
    if (g_brush_size == 1)
        chance = ALWAYS;
    WORD first_y = (WORD)tiles.top;
    int columns = 0, rows = 0;
    for (int cell_y = tiles.top >> 2; cell_y <= tiles.bottom >> 2; cell_y++) {
        WORD first_x = (WORD)tiles.left;
        for (int cell_x = tiles.left >> 2; cell_x <= tiles.right >> 2; cell_x++) {
            CellArray *&cell = g_cells[cell_y * GRID_WIDTH + cell_x];
            rows = 0;
            for (int y = first_y; y >> 2 == cell_y && y < tiles.bottom; y++) {
                columns = 0;
                for (int x = first_x; x >> 2 == cell_x && x < tiles.right; x++, columns++) {
                    if (land_random() > chance)
                        continue;
                    int index = -1, taken = 0;
                    while (List<Inline>::next_live(cell, index)) {
                        MapObject *object = (MapObject *)cell->elements[index];
                        if (is_kind(object, OBJECT_SCENERY)) {
                            Position at = object->position;
                            if (at.x >> 8 == x && at.y >> 8 == y) {
                                object->leave_map(0);
                                break;
                            }
                        } else if (is_kind(object, OBJECT_STARTING_POINT)) {
                            Position at = object->position;
                            if (at.x >> 8 == x && at.y >> 8 == y) {
                                taken = 1;
                                break;
                            }
                        }
                    }
                    if (taken || g_tiles[y][x] & 0x7000)
                        continue;
                    if (g_editor_bits & MODE_GROUP_B) {
                        if (!group_b_pressed)
                            goto done;
                        int kind = random_bit(group_b_pressed);
                        g_last_group_b_pick = pick(group_b_counts[kind]);
                        strcpy(name, group_b_names[kind].names[g_last_group_b_pick]);
                    } else {
                        if (!group_a_pressed) {
                            land_random();
                            goto done;
                        }
                        int kind = random_bit(group_a_pressed);
                        int count = group_a_counts[kind];
                        int small_ones;
                        switch (g_brush_size) {
                        case 1:
                            g_last_group_a_pick = pick(count);
                            strcpy(name, group_a_names[kind].names[g_last_group_a_pick]);
                            break;
                        case 2:
                        case 3:
                        case 4:
                            if (g_brush_size == 2)
                                small_ones = land_random() > 0x3fff || count <= 4;
                            else
                                small_ones = count <= 4;
                            if (small_ones) {
                                g_last_small_pick = pick(count);
                                if (count <= g_last_small_pick)
                                    g_last_small_pick = 0;
                                strcpy(name, group_a_names[kind].names[g_last_small_pick]);
                            } else {
                                g_last_large_pick = pick(count);
                                if (count <= g_last_large_pick + 4)
                                    g_last_large_pick = 0;
                                strcpy(name, group_a_names[kind].names[g_last_large_pick + 4]);
                            }
                            break;
                        }
                    }
                    MapObject *made = make_map_object(g_parameters.find_entry(name), 0, 1);
                    let_go(put);
                    put = made;
                    made->put_at_tile(x, y, 0, 0, 1);
                }
                rows++;
            }
            first_x += columns;
        }
        first_y += rows;
    }
done:
    let_go(put);
}

// --- tunnels ----------------------------------------------------------------

extern "C" WORD g_tunnel_heights[256][256];  // the tunnels' heights: 0x200 more where there's none
extern "C" BYTE g_tunnel_tile_looks[256][256];  // their looks: 0x40 none, 0x41 marked
extern "C" int __stdcall make_tunnel_walls(int left, int top, int right, int bottom);  // their walls again


const int DEPTH = 0x200;

// With the left button tunnels dug on some tiles, with one of the looks
// chosen, and with the right one filled again, what stands in them taken
// away. While the button 0x52c is pressed the tiles without one are only
// marked, or no longer
void MapEditor::dig_tunnels(RECT tiles, int keys)
{
    int x, y;
    if (keys & MK_LBUTTON) {
        if (only_marks_tunnels) {
            for (y = tiles.top; y < tiles.bottom; y++)
                for (x = tiles.left; x < tiles.right; x++)
                    if (!(g_tiles[y][x] & TUNNEL))
                        g_tunnel_tile_looks[y][x] = 0x41;
            return;
        }
        if (!tunnel_looks)
            return;
        Level *level = g_current_level;
        int border = level->border;
        if (tiles.left <= level->edges.left + border || tiles.top <= level->edges.top + border
            || tiles.right >= level->edges.right - border - 1
            || tiles.bottom >= level->edges.bottom - border - 1)
            return;
        for (y = tiles.top; y < tiles.bottom; y++)
            for (x = tiles.left; x < tiles.right; x++) {
                if (!(g_tiles[y][x] & TUNNEL)) {
                    g_tiles[y][x] |= TUNNEL;
                    tell_map(1, x, y, 1);
                    tell_map(1, x, y, 1);
                    g_tunnel_heights[y][x] -= DEPTH;
                }
                int look = random_bit(tunnel_looks);
                g_tunnel_tile_looks[y][x] = (BYTE)((tunnel_set << 4) + look);
            }
        make_tunnel_walls(tiles.left - 1, tiles.top - 1, tiles.right + 1, tiles.bottom + 1);
    } else if (keys & MK_RBUTTON) {
        for (y = tiles.top; y < tiles.bottom; y++)
            for (x = tiles.left; x < tiles.right; x++) {
                if (!only_marks_tunnels && g_tiles[y][x] & TUNNEL) {
                    g_tiles[y][x] &= ~TUNNEL;
                    tell_map(1, x, y, 1);
                    tell_map(1, x, y, 1);
                    g_tunnel_heights[y][x] += DEPTH;
                    g_tunnel_tile_looks[y][x] = 0x40;
                } else if (g_tunnel_tile_looks[y][x] == 0x41)
                    g_tunnel_tile_looks[y][x] = 0x40;
            }
        for (int cell_y = tiles.top >> 2; cell_y <= tiles.bottom >> 2; cell_y++)
            for (int cell_x = tiles.left >> 2; cell_x <= tiles.right >> 2; cell_x++) {
                CellArray *&cell = g_cells[cell_y * GRID_WIDTH + cell_x];
                int index = -1;
                while (List<Inline>::next_live(cell, index)) {
                    MapObject *object = (MapObject *)cell->elements[index];
                    Position at = object->position;
                    if ((at.z & 0xe000) == 0x2000
                        && at.x >> 8 >= tiles.left && at.x >> 8 < tiles.right
                        && at.y >> 8 >= tiles.top && at.y >> 8 < tiles.bottom)
                        object->leave_map(0);
                }
            }
        make_tunnel_walls(tiles.left - 1, tiles.top - 1, tiles.right + 1, tiles.bottom + 1);
    }
}

// --- what's held to put -----------------------------------------------------

extern "C" const char g_mark_point_name[];  // MARKPOINT

// What's chosen in the panel made, to put with the mouse, and shown in the
// window beside the panel: a building or an artefact with the parts its line
// names, or a point
int MapEditor::make_chosen()
{
    ByteText name;
    ByteTextArray *lines = 0;
    int entry, i;
    name.init();
    if (g_editor_preview && !(g_editor_bits & PUT_POINTS) && !(g_editor_bits & PUT_MARKERS) && object_line < 0) {
        MeshButton *view = (MeshButton *)g_editor_preview->control(0x3e8);
        if (view)
            show_nothing(view);
    }
    if (g_editor_bits & PUT_POINTS) {
        entry = starting_point_entry;
        name.assign(g_mark_point_name);
    } else if (g_editor_bits & PUT_MARKERS) {
        entry = point_entry;
        name.assign(g_mark_point_name);
    } else if (g_editor_bits & PUT_ARTEFACTS) {
        if (object_line < 0 || object_line >= artefacts.count) {
            name.release();
            return 0;
        }
        entry = g_parameters.find_entry(artefacts.elements[object_line].buffer->text);
        name.ref(&artefacts.elements[object_line]);
        lines = &artefacts;
        brush_tiles = 1;
    } else {
        if (object_line < 0) {
            clear(chosen, g_null_object_editor);
            name.release();
            return 0;
        }
        switch (race) {
        case 0: lines = &neutral_objects; break;
        case RACE_UCS: lines = &race_1_buildings; break;
        case RACE_ED: lines = &race_2_buildings; break;
        case RACE_LC: lines = &race_3_buildings; break;
        default:
            name.release();
            return 0;
        }
        int length;
        if (!first_word(lines, object_line, length)) {
            name.release();
            return 0;
        }
        ByteText line, word;
        line.copy(&lines->elements[object_line]);
        entry = g_parameters.find_entry(line.left(&word, length)->buffer->text);
        word.release();
        line.release();
        ByteText again, part;
        again.copy(&lines->elements[object_line]);
        name.ref(again.left(&part, length));
        part.release();
        again.release();
    }
    MapObject *object = make_map_object(entry, get_part(), 1);
    if (!object) {
        name.release();
        return 0;
    }
    let_go(chosen);
    chosen = object;
    if (!g_editor_preview)
        open_preview(0x10000000);
    if (entry == -1) {
        g_editor_preview->set_shown(0);
        name.release();
        return 1;
    }
    MeshButton *view = (MeshButton *)g_editor_preview->control(0x3e8);
    NineMeshes meshes;
    int own_parts = 0;                  // whether the entry's own weapons are shown
    int parts = 1;
    if (!lines && object_line >= 0) {
        meshes.drop();
        name.release();
        return 0;
    }
    const ParameterValue *values = g_parameters.values_by_id(entry);
    const float *look = shown_look(values);
    float distance = look[2];
    if (!race) {                        // nobody's: farther for a high one
        distance += 3;
        WORD height = object->mesh->footprint_heights[0];
        if (height > 200)
            distance += 3;
        if (height > 500)
            distance += 3;
    }
    for (i = 0; i < 5; i++)
        view->remove_mesh(i);
    char names[5][0x20];
    for (i = 0; i < 5; i++)
        names[i][0] = 0;
    if (object_line < 0)
        strcpy(names[0], g_parameters.entry_by_id(entry)->name);
    else {
        ByteText line;
        line.copy(&lines->elements[object_line]);
        parts = sscanf(line.buffer->text, g_editor_line_format, names[0], names[1], names[2], names[3],
                       names[4]);
        line.release();
    }
    int own[5];                         // the entry's own parts, from the second on
    own[0] = 0;
    if ((values[0].word & OBJECT_BUILDING) == OBJECT_BUILDING && parts == 1) {
        own[1] = values[35].word;
        own[2] = values[37].word;
        own[3] = values[39].word;
        own[4] = values[41].word;
        own_parts = 1;
    }
    int count = 0;
    for (i = 0; i < 5; i++) {
        if (strlen(names[i]))
            add_named_mesh(meshes, count, names[i]);
        else if (own_parts && own[i] != -1)
            hold_mesh(meshes.meshes[count++], g_parameters.values_by_id(own[i])[1].text);
    }
    view->set_meshes(meshes.meshes, 0, distance, look[0], look[1], look[3], look[4]);
    view->set_turning(-0.1f, 0, 0);
    g_editor_preview->set_shown(5);
    meshes.drop();
    name.release();
    return 1;
}
