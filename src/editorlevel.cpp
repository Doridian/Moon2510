// The map editor's level (MapEditor::level_shown, MapEditor::check_starting_points,
// MapEditor::check_objects): one shown, and what it's checked for before it's saved.
#include <windows.h>
#include <stdio.h>
#include "editor.h"
#include "string.h"
#include "lists.h"
#include "levels.h"
#include "views.h"
#include "region.h"
#include "editorplayers.h"

extern "C" const char g_editor_wrong_objects_key[];  // "translateEditorWrongObjects"
extern "C" const char g_editor_starting_point_required_key[];  // "translateEditorStartingPointRequired"
extern "C" int __stdcall set_map_player(Player *player);

// --- players ----------------------------------------------------------------

// A player made for the editor, which sees the whole level
static __forceinline Player *make_player(int number, int race)
{
    Player *player = make_game_player(number, number, race, 0, 0, 0, 0);
    for (int y = g_current_level->edges.top >> 2; y < g_current_level->edges.bottom >> 2; y++)
        for (int x = g_current_level->edges.left >> 2; x < g_current_level->edges.right >> 2; x++) {
            show_cell(player, x, y, 0);
            show_cell(player, x, y, 1);
        }
    return player;
}

// A starting point's object put at a tile, and the level told
__forceinline void MapEditor::put_start(Level *level, Player *player, int number,
                                        int x, int y)
{
    MapObject *object = make_map_object(starting_point_entry, player->part_in(0), 1);
    let_go(point_objects[number]);
    point_objects[number] = object;
    object->put_at_tile(x, y, 0, 0, 1);
    set_start(level, number, x, y);
}

// --- shown ------------------------------------------------------------------

__forceinline void MapEditor::count_resources()
{
    WideText text;
    text.init();
    resources = 0;
    for (int y = g_current_level->edges.top; y < g_current_level->edges.bottom; y++)
        for (int x = g_current_level->edges.left; x < g_current_level->edges.right; x++)
            resources += g_resources[y][x];
    text.release();
}

void MapEditor::level_shown(Level *level)
{
    int i;
    for (i = 0; i < 16; i++) {
        const MissionHeader::Start &start = level->header.starting_points[i];
        if (start.start_flags & 1) {
            int x = level->edges.left + start.x;
            int y = level->edges.top + start.y;
            int race = (!(start.start_flags & 1) ? -1 : start.x) < 0 ? -1 : start.start_flags >> 2 & 3;
            put_start(level, make_player(i, race > 0 ? race : 1), i, x, y);
        }
    }
    count_resources();
    WideText text;
    text.init();
    format_wide(&text, L"%u", (unsigned)(resources * g_money_per_load) / g_resource_load);
    pages[3]->set_wide_text(0x52d, &text);
    bound_heights(0);
    check_starting_points(0);
    if (!get_part()) {
        for (i = 0; i < 16; i++)
            if (g_players[i] && level->header.starting_points[i].start_flags & 1) {
                show_part(g_players[i]->part_in(0));
                g_edited_player = i;
                break;
            }
    }
    if (!get_part()) {
        Player *player = make_game_player(0, 0, 1, 0, 0, 0, 0);
        show_part(player->part_in(0));
        put_start(level, player, 0,
                  level->edges.left + (level->edges.right - level->edges.left) / 2,
                  level->edges.top + (level->edges.bottom - level->edges.top) / 2);
        g_edited_player = 0;
    }
    make_friends();
    RECT &edges = g_current_level->edges;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = edges.right >> 2, bottom = edges.bottom >> 2;
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                if (!object->parent)
                    ((PlacedObject *)object)->set_seen_by_player(1);
            }
        }
    set_map_player(get_part()->player);
    unsigned mode = g_editor_bits & 0x3ffc0;
    set_mode(0);
    set_mode(mode);
    if (g_editor_bits & 0x1400)
        combo_chosen(pages[2], 0x52b);
    marked_tiles.left = marked_tiles.right = marked_tiles.top = marked_tiles.bottom = 0;
    text.release();
}

// --- checked before it's saved ----------------------------------------------

// The part shown changed: what's at the mouse was the one's before
__forceinline void MapEditor::drop_held()
{
    if (chosen) {
        clear(chosen, g_null_object_editor);
        make_chosen();
    }
}

// Whether a tile isn't a cliff and has a way out
static __forceinline int can_start(int x, int y)
{
    if ((int)(g_tiles[y][x] & 0xf) >= 8)
        return 0;
    for (int way = 0; way <= 7; way++)
        if (is_open(x, y, 0, way))
            return 1;
    return 0;
}

// A starting point under water or on a slope put on the nearest tile it can
// be on, around it ring by ring. With none in the level it's taken away, and 0
int MapEditor::move_start_to_dry_tile(int player)
{
    Level *level = g_current_level;
    const MissionHeader::Start &start = level->header.starting_points[player];
    int x = player, y = player;             // the original's own, if it isn't set
    if (start.start_flags & 1) {
        x = level->edges.left + start.x;
        y = level->edges.top + start.y;
    }
    if (g_ground_height[y][x] > (g_water_height[y][x] & 0x1fff)) {
        int slope = g_tiles[y][x] & 0xf;
        if (slope != 0xb && slope != 0xc)
            return 1;
    }
    int inside;
    int side = 2;
    do {
        x--;
        y--;
        inside = 0;
        int i = 0;
        if (y >= g_current_level->edges.top) {
            inside = 1;
            for (; i < side; i++, x++)
                if (x >= g_current_level->edges.left && x < g_current_level->edges.right && can_start(x, y))
                    goto found;
        } else {
            x += side;
            i += side;
        }
        if (x < g_current_level->edges.right) {
            inside = 1;
            for (; i < 2 * side; i++, y++)
                if (y >= g_current_level->edges.top && y < g_current_level->edges.bottom && can_start(x, y))
                    goto found;
        } else {
            y += side;
            i += side;
        }
        if (y < g_current_level->edges.bottom) {
            inside = 1;
            for (; i < 3 * side; i++, x--)
                if (x >= g_current_level->edges.left && x < g_current_level->edges.right && can_start(x, y))
                    goto found;
        } else {
            x -= side;
            i += side;
        }
        if (x >= g_current_level->edges.left) {
            inside = 1;
            for (; i < 4 * side; i++, y--)
                if (y >= g_current_level->edges.top && y < g_current_level->edges.bottom && can_start(x, y))
                    goto found;
        } else {
            y -= side;
        }
        side += 2;
    } while (inside);
    ((MapObject *)point_objects[player])->leave_map(0);
    level->header.set_start(player, -1, -1);
    return 0;
found:
    int kept = this->player;
    unsigned mode = g_editor_bits;
    this->player = player;
    g_editor_bits |= 1;
    put_point(Position(x, y, 0));
    this->player = kept;
    g_editor_bits = mode;
    return 1;
}

// Players without a unit taken away, another one's part shown if it was
// theirs. Then with says_missing, 0 and a message if one left has no starting point
int MapEditor::check_starting_points(int says_missing)
{
    Level *level = g_current_level;
    int changed = 0;
    int units[16] = {0};
    int i;
    for (int y = level->edges.top >> 2; y < level->edges.bottom >> 2; y++)
        for (int x = level->edges.left >> 2; x < level->edges.right >> 2; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (List<ByDeleting>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                if (is_kind(object, 0x101))
                    units[object->get_player_number()]++;
            }
        }
    int players = 0;
    for (i = 0; i < 16; i++)
        if (g_players[i])
            players++;
    if (players > 1) {
        for (i = 0; i < 16; i++) {
            if (!g_players[i] || units[i])
                continue;
            PlayerPart *part = g_players[i]->part_in(0);
            if (get_part() != part) {
                destroy_player(g_players[i]);
                continue;
            }
            show_part(0);
            destroy_player(g_players[i]);
            int other;
            for (other = 0; other < 16; other++)
                if (g_players[other]) {
                    show_part(g_players[other]->part_in(0));
                    g_edited_player = other;
                    changed = 1;
                    drop_held();
                    break;
                }
            if (other == 16) {
                show_part(make_player(0, 1)->part_in(0));
                g_edited_player = 0;
                drop_held();
            }
        }
        make_friends();
        if (changed)
            set_map_player(get_part()->player);
    }
    if (says_missing) {
        WideText format, text;
#ifdef PORT
        WCHAR missing[48];              // the original's 32 are too few for 14 players and more
#else
        WCHAR missing[32];
#endif
        WCHAR *end = missing;
        format.init();
        text.init();
        missing[0] = 0;
        for (i = 0; i < 16; i++)
            if (g_players[i]
                && !(g_current_level->header.starting_points[i].start_flags & 1
                     && move_start_to_dry_tile(i))) {
#ifdef PORT                              // whose swprintf has 32-bit characters
                char number[8];
                sprintf(number, "%d,", i);
                for (int at = 0; !at || number[at - 1]; at++)
                    end[at] = number[at];
#else
                swprintf(end, L"%d,", i);
#endif
                end += wcslen(end);
            }
        if (wcslen(missing)) {
            end[-1] = 0;
            look_up_text(&format, g_editor_starting_point_required_key);
            format_wide(&text, format.buffer->text, missing);
            show_message_box(text.buffer->text, 0, 0, 0, 0, 0, 0);
            text.release();
            format.release();
            return 0;
        }
        text.release();
        format.release();
    }
    return 1;
}

// Objects where they can't be: a building under water that isn't of kind 7, a
// thing not made for water or for land. Taken away with removes, else 0 and a question
int MapEditor::check_objects(int removes)
{
    int found = 0;
    RECT all = g_current_level->edges;
    if (g_editor_bits & 0x400000)
        return 0;
    settle_objects(&all);
    RECT &edges = g_current_level->edges;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = edges.right >> 2, bottom = edges.bottom >> 2;
    for (int cell_y = top; cell_y < bottom; cell_y++)
        for (int cell_x = left; cell_x < right; cell_x++) {
            CellArray *&cell = g_cells[cell_y * GRID_WIDTH + cell_x];
            int index = -1;
            while (List<ByDestructor>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                Position at = object->position;
                int x = at.x >> 8, y = at.y >> 8;
                if (g_ground_height[y][x] <= (g_water_height[y][x] & 0x1fff)) {
                    if (is_kind(object, 0x10101) && object->entry_values[31] != 7) {
                        if (removes)
                            remove_building((Building *)object);
                        found = 1;
                    } else if (is_kind(object, 0xc00101)) {
                        unsigned way = object->entry_values[38] >> 3 & 7;
                        if (way != 1 && way != 2) {
                            found = 1;
                            if (removes)
                                object->leave_map(0);
                        }
                    }
                } else if (is_kind(object, 0xc00101)) {
                    unsigned way = object->entry_values[38] >> 3 & 7;
                    if (way != 3 && way != 4 && way != 5) {
                        int slope = g_tiles[y][x] & 0xf;
                        if (slope == 0xb || slope == 0xc) {
                            found = 1;
                            if (removes)
                                object->leave_map(0);
                        }
                    }
                }
            }
        }
    if (!removes && found) {
        WideText text;
        text.init();
        look_up_text(&text, g_editor_wrong_objects_key);
        question_answer = -1;
        show_message_box(text.buffer->text, 1, 0, &question_answer, 0, 0, 0);
        g_editor_bits |= 0x400000;
        text.release();
        return 0;
    }
    return 1;
}
