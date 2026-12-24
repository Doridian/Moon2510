// The map editor's level (0x6b5610, 0x6bf630, 0x6c4cb0): one shown, and what
// it's checked for before it's saved.
#include <windows.h>
#include <stdio.h>
#include "editor.h"
#include "string.h"
#include "lists.h"
#include "levels.h"
#include "views.h"
#include "region.h"

extern "C" const char DAT_00754870[];   // "translateEditorWrongObjects"
extern "C" const char DAT_007547cc[];   // "translateEditorStartingPointRequired"
extern "C" WORD DAT_00767f70[2][GRID_WIDTH][GRID_WIDTH];    // the players a cell is hidden from
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);
extern "C" int __stdcall FUN_00569bb0(Player *player);

// --- players ----------------------------------------------------------------

// A cell of a layer hidden no longer from a player and those whose view it has
static __forceinline void show_cell(Player *player, int x, int y, int layer)
{
    Player *owner = player->part_in(0)->player;
    WORD &cell = DAT_00767f70[layer][y][x];
    WORD bits = cell;
    if ((WORD)((owner->field_42 | owner->field_3e) & bits)) {
        cell = owner->field_44 & owner->field_40 & bits;
        if (DAT_0078b094 & (WORD)((owner->field_42 | owner->field_3e) & bits))
            FUN_0046fa20(x, y, layer);
    }
}

// A player made for the editor, which sees the whole level
static __forceinline Player *make_player(int number, int race)
{
    Player *player = FUN_00469510(number, number, race, 0, 0, 0, 0);
    for (int y = g_current_level->edges.top >> 2; y < g_current_level->edges.bottom >> 2; y++)
        for (int x = g_current_level->edges.left >> 2; x < g_current_level->edges.right >> 2; x++) {
            show_cell(player, x, y, 0);
            show_cell(player, x, y, 1);
        }
    return player;
}

// Every player the friend of all the others
static __forceinline void make_friends()
{
    int all = 0;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            all |= 1 << i;
    for (Player **player = g_players; player < g_players + 16; player++)
        if (*player)
            (*player)->FUN_0046fc70(~(*player)->player_bit & all);
}

// A starting point's object put at a tile, and the level told
__forceinline void MapEditor::put_start(Level *level, Player *player, int number,
                                        int x, int y)
{
    MapObject *object = make_map_object(field_1100, player->part_in(0), 1);
    let_go(point_objects[number]);
    point_objects[number] = object;
    object->FUN_0049bd80(x, y, 0, 0, 1);
    if (x >= 0 && y >= 0) {
        x -= level->edges.left;
        y -= level->edges.top;
    }
    level->header.FUN_00568b00(number, x, y);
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
        if (start.field_4 & 1) {
            int x = level->edges.left + start.field_0;
            int y = level->edges.top + start.field_1;
            int race = (!(start.field_4 & 1) ? -1 : start.field_0) < 0 ? -1 : start.field_4 >> 2 & 3;
            put_start(level, make_player(i, race > 0 ? race : 1), i, x, y);
        }
    }
    count_resources();
    WideText text;
    text.init();
    format_wide(&text, L"%u", (unsigned)(resources * DAT_007411a0) / DAT_0074119c);
    pages[3]->FUN_0062afc0(0x52d, &text);
    bound_heights(0);
    check_starting_points(0);
    if (!get_part()) {
        for (i = 0; i < 16; i++)
            if (g_players[i] && level->header.starting_points[i].field_4 & 1) {
                FUN_0047d650(g_players[i]->part_in(0));
                DAT_00a469e8 = i;
                break;
            }
    }
    if (!get_part()) {
        Player *player = FUN_00469510(0, 0, 1, 0, 0, 0, 0);
        FUN_0047d650(player->part_in(0));
        put_start(level, player, 0,
                  level->edges.left + (level->edges.right - level->edges.left) / 2,
                  level->edges.top + (level->edges.bottom - level->edges.top) / 2);
        DAT_00a469e8 = 0;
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
                    ((PlacedObject *)object)->FUN_00547ac0_s303(1);
            }
        }
    FUN_00569bb0(get_part()->player);
    unsigned mode = g_editor_bits & 0x3ffc0;
    set_mode(0);
    set_mode(mode);
    if (g_editor_bits & 0x1400)
        combo_chosen(pages[2], 0x52b);
    field_1128.left = field_1128.right = field_1128.top = field_1128.bottom = 0;
    text.release();
}

// --- checked before it's saved ----------------------------------------------

// The part shown changed: what's at the mouse was the one's before
__forceinline void MapEditor::drop_held()
{
    if (chosen) {
        clear(chosen, DAT_0073cd98);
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
int MapEditor::FUN_006c5360(int player)
{
    Level *level = g_current_level;
    const MissionHeader::Start &start = level->header.starting_points[player];
    int x = player, y = player;             // the original's own, if it isn't set
    if (start.field_4 & 1) {
        x = level->edges.left + start.field_0;
        y = level->edges.top + start.field_1;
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
    ((MapObject *)point_objects[player])->FUN_00476a20(0);
    level->header.FUN_00568b00(player, -1, -1);
    return 0;
found:
    int kept = this->player;
    unsigned mode = g_editor_bits;
    this->player = player;
    g_editor_bits |= 1;
    FUN_006c33d0(Position(x, y, 0));
    this->player = kept;
    g_editor_bits = mode;
    return 1;
}

// Players without a unit taken away, another one's part shown if it was
// theirs. Then with a, 0 and a message if one left has no starting point
int MapEditor::check_starting_points(int a)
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
                    units[object->FUN_0049bd90_s81()]++;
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
                FUN_00468ee0(g_players[i]);
                continue;
            }
            FUN_0047d650(0);
            FUN_00468ee0(g_players[i]);
            int other;
            for (other = 0; other < 16; other++)
                if (g_players[other]) {
                    FUN_0047d650(g_players[other]->part_in(0));
                    DAT_00a469e8 = other;
                    changed = 1;
                    drop_held();
                    break;
                }
            if (other == 16) {
                FUN_0047d650(make_player(0, 1)->part_in(0));
                DAT_00a469e8 = 0;
                drop_held();
            }
        }
        make_friends();
        if (changed)
            FUN_00569bb0(get_part()->player);
    }
    if (a) {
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
                && !(level->header.starting_points[i].field_4 & 1 && FUN_006c5360(i))) {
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
            look_up_text(&format, DAT_007547cc);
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
// thing not made for water or for land. Taken away with a, else 0 and a question
int MapEditor::check_objects(int a)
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
                        if (a)
                            remove_building((Building *)object);
                        found = 1;
                    } else if (is_kind(object, 0xc00101)) {
                        unsigned way = object->entry_values[38] >> 3 & 7;
                        if (way != 1 && way != 2) {
                            found = 1;
                            if (a)
                                object->FUN_00476a20(0);
                        }
                    }
                } else if (is_kind(object, 0xc00101)) {
                    unsigned way = object->entry_values[38] >> 3 & 7;
                    if (way != 3 && way != 4 && way != 5) {
                        int slope = g_tiles[y][x] & 0xf;
                        if (slope == 0xb || slope == 0xc) {
                            found = 1;
                            if (a)
                                object->FUN_00476a20(0);
                        }
                    }
                }
            }
        }
    if (!a && found) {
        WideText text;
        text.init();
        look_up_text(&text, DAT_00754870);
        field_1500 = -1;
        show_message_box(text.buffer->text, 1, 0, &field_1500, 0, 0, 0);
        g_editor_bits |= 0x400000;
        text.release();
        return 0;
    }
    return 1;
}
