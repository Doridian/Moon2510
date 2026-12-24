// The map editor's tick (0x6a3c20): the marks at the mouse brought to its
// tile, and one of the commands waiting done.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "string.h"
#include "controls.h"
#include "names.h"
#include "marks.h"
#include "terrain.h"
#include "widgets.h"
#include "building.h"
#include "editorcontrols.h"
#include "editorlists.h"
#include "editorplayers.h"

extern "C" BYTE g_mouse_buttons;            // bits: the mouse's buttons down
extern "C" BYTE DAT_00a3d44a;               // shift's state
extern "C" float DAT_00a30570[3];           // a light's colour: red, green, blue
extern "C" int DAT_00a308b4;                // the terrain's light is to be made again
extern "C" const char DAT_00754418[];       // teren%d
extern "C" const char g_empty_text[];

extern "C" int __stdcall FUN_00404130(int view);    // whether a view shows the surface
extern "C" int __stdcall FUN_0056b430(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall FUN_00569bb0(Player *player);
extern "C" void __stdcall FUN_00652810(int shown);
extern "C" void __stdcall FUN_00652910(int shown);
extern "C" void __stdcall show_tunnels(int on);
extern "C" Level *__stdcall FUN_00469370(int width, int height);
extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...);
extern "C" int __stdcall LoadTerrainDat(const GUID *id);
extern "C" int __stdcall LoadMisAndLnd(const GUID *id, RunningScript *script, unsigned version,
                                       int index, int players);
extern "C" int __stdcall FUN_00468bf0(const GUID *id, RunningScript *script);

enum { NAME_TILES = 0x1104, NAME_LND = 0x1301, NAME_MIS = 0x1302 };     // of the resources
enum { GATE = 0x1b };                       // a kind of building

const float DAY_RED = 0.0078431377f, DAY_GREEN = 0.8f, DAY_BLUE = 0.32156864f;

static __forceinline void tell_whole_map(Level *level)
{
    if (g_map_level == level)
        FUN_0056b430(-1, -1, -1, -1, -1, 1);
}

static __forceinline void name_button(Dialog *page, int id, const char *key)
{
    Control *button = (Control *)page->control(id);
    WideText text;
    text.buffer = 0;
    look_up_text(&text, key);
    button->set_text(&text);
    text.release();
}

// The page of the water has its buttons' names by what the level has: water
// or lava
static __forceinline void name_water_buttons(Dialog *page)
{
    if (!page)
        return;
    switch (g_current_level->header.field_14) {
    case 0:
    case 1:
        name_button(page, BUTTON_WATER, "translateEditorWater");
        name_button(page, BUTTON_WATER_BACK, "translateEditorUndoWater");
        name_button(page, BUTTON_NO_WATER, "translateEditorRemoveWater");
        break;
    case 2:
        name_button(page, BUTTON_WATER, "translateEditorLava");
        name_button(page, BUTTON_WATER_BACK, "translateEditorUndoLava");
        name_button(page, BUTTON_NO_WATER, "translateEditorRemoveLava");
        break;
    }
}

// Both layers of the level hidden no longer from the player it's edited as
__forceinline void MapEditor::show_level()
{
    for (int y = g_current_level->edges.top >> 2; y < g_current_level->edges.bottom >> 2; y++)
        for (int x = g_current_level->edges.left >> 2; x < g_current_level->edges.right >> 2; x++) {
            show_cell_to(get_part()->player, x, y, 0);
            show_cell_to(get_part()->player, x, y, 1);
        }
}

static __forceinline void hold_object(CountedObject *&slot, MapObject *object)
{
    let_go(slot);
    slot = object;
}

// --- the commands -----------------------------------------------------------

// A level shown first: its player's starting point put in its middle if it
// has none
__forceinline void MapEditor::begin_level()
{
    DAT_00a30570[0] = DAY_RED;
    DAT_00a30570[1] = DAY_GREEN;
    DAT_00a30570[2] = DAY_BLUE;
    DAT_00a308b4 = 1;
    FUN_00618870(12);
    set_mode(MODE_KINDS);
    show_level();
    FUN_00569bb0(get_part()->player);
    shows_tunnels = !shown_surface();
    resources = 0;
    field_8f8 = 0;
    bound_heights(0);
    int number = get_part()->player->colour;
    if (starting_x(g_current_level, number) >= 0) {
        hold_object(point_objects[number],
                    make_map_object(field_1100, g_players[number]->part_in(0), 1));
        int y = starting_y(g_current_level, number);
        ((MapObject *)point_objects[number])->FUN_0049bd80(starting_x(g_current_level, number), y,
                                                           0, 0, 1);
    } else {
        hold_object(point_objects[number],
                    make_map_object(field_1100, g_players[number]->part_in(0), 1));
        const RECT &edges = g_current_level->edges;
        int x = edges.left + (edges.right - edges.left) / 2;
        int y = edges.top + (edges.bottom - edges.top) / 2;
        // The original's mistake: the first player's, whichever was made
        ((MapObject *)point_objects[0])->FUN_0049bd80(x, y, 0, 0, 1);
        set_start(g_current_level, number, x, y);
        DAT_00a469e8 = number;
    }
    g_current_level->header.field_14 = 1;
    tell_whole_map(g_current_level);
    FUN_00652810(1);
    FUN_00652910(1);
}

__forceinline void MapEditor::make_map(New_map *map)
{
    Level *level = FUN_00469370(map->width, map->height);
    LoadTerrainDat(FUN_00465e80(NAME_TILES, g_empty_text, map->tiles));
    level->field_2c = map->base;
    tell_whole_map(level);
    if (g_editor_level_name.buffer->length)
        name_level(g_current_level);
    g_current_level->header.field_14 = (BYTE)map->kind;
    tell_whole_map(g_current_level);
    order_marks.FUN_0053d720();
    deallocate(map);
    show_level();
    resources = 0;
    field_8f8 = 0;
    if (starting_x(g_current_level, player) >= 0) {
        if (point_objects[player])
            ((MapObject *)point_objects[player])->FUN_00476a20(0);
        else
            hold_object(point_objects[player],
                        make_map_object(field_1100, g_players[player]->part_in(0), 1));
        int y = starting_y(g_current_level, player);
        ((MapObject *)point_objects[player])->FUN_0049bd80(starting_x(g_current_level, player), y,
                                                           0, 0, 1);
    }
    name_water_buttons(pages[3]);
}

// The gates of a map that's opened switched on
static __forceinline void switch_gates_on()
{
    RECT &edges = g_current_level->edges;
    int left = edges.left >> 2, top = edges.top >> 2;
    int right = edges.right >> 2, bottom = edges.bottom >> 2;
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                if (is_kind(object, 0x10101) && ((Building *)object)->building_kind == GATE)
                    ((Building *)object)->switch_power(1);
            }
        }
}

// A map opened: its mission, or its land alone if there's none
__forceinline void MapEditor::open_map(char *name)
{
    ByteText file;
    int loaded = LoadMisAndLnd(id_of(resource_name(&file, NAME_MIS, g_empty_text, name)->buffer->text),
                               0, 15, 0, -1);
    file.release();
    if (!loaded) {
        FUN_00468bf0(id_of(resource_name(&file, NAME_LND, g_empty_text, name)->buffer->text), 0);
        file.release();
    }
    show_points();
    g_editor_file_name.assign(name);
    ByteText title;
    title.make(g_current_level->field_18.buffer->text);
    WideText wide;
    g_editor_level_name.ref(title.to_wide(&wide));
    wide.release();
    title.release();
    g_editor_kinds_set = kinds_set_in_use();
    deallocate(name);
    switch_gates_on();
    name_water_buttons(pages[3]);
}

// Another set of the ground's textures: teren1 to teren8
__forceinline void MapEditor::change_kinds_set(int set)
{
    if (g_editor_kinds_set != set) {
        char name[0x20];
        sprintf(name, DAT_00754418, set + 1);
        GUID id = *FUN_00465e80(NAME_TILES, g_empty_text, name);
        if (memcmp(&id, &g_no_guid, sizeof id)) {
            LoadTerrainDat(&id);
            unsigned mode = g_editor_bits & MODE_ALL;
            g_editor_kinds_set = ((UnitCommand *)g_editor_commands[0])->field_18;
            order_marks.FUN_0053d720();
            set_mode(0);
            set_mode(mode);
            show_chosen();
        }
    }
    name_water_buttons(pages[3]);
}

// Players removed, by bit, but never the last one. The one the level's edited
// as gives way to the first that stays
__forceinline void MapEditor::remove_players(int removed)
{
    int left = 0;
    for (Player **player = g_players; player < g_players + 16; player++)
        if (*player)
            left++;
    for (int i = 0; i < 16; i++) {
        if (!(removed & 1 << i) || left <= 1)
            continue;
        if (i == DAT_00a469e8) {
            if (chosen) {
                clear(chosen, 0);
                make_chosen();
            }
            int other;
            for (other = 0; other < 16; other++)
                if (g_players[other] && other != DAT_00a469e8 && !(removed & 1 << other)) {
                    FUN_0047d650(g_players[other]->part_in(0));
                    DAT_00a469e8 = other;
                    FUN_00569bb0(get_part()->player);
                    break;
                }
            if (other == 16)
                continue;
            show_points();
        }
        remove_player(i);
        left--;
    }
    if (g_editor_bits & PUT_POINTS) {
        WideText line;
        line.init();
        list_starts(Page_entries(pages[2]), line, NONE_SELECTED);
        line.release();
    }
}

__forceinline void MapEditor::do_command(UnitCommand *command)
{
    switch (command->type) {
    case COMMAND_ADD:
        if (g_editor_bits & 0x10)
            g_editor_bits &= ~0x10;
        else
            g_editor_bits |= 0x10;
        ((Button *)pages[0]->control(BUTTON_ADD))->set_checked(g_editor_bits & 0x10);
        break;
    case COMMAND_KEEP:
        DAT_00a66a20 = !DAT_00a66a20;
        break;
    case COMMAND_SWITCH:
        DAT_00753b84 = !DAT_00753b84;
        break;
    case COMMAND_PAINT_OVER:
        g_paint_over_kinds[command->field_18] = 1 - g_paint_over_kinds[command->field_18];
        break;
    case COMMAND_MODE:
        set_mode(command->field_18);
        break;
    case COMMAND_TOOL:
        choose_height_shape(command->field_18);
        break;
    case COMMAND_KIND:
        choose_ground_kind(command->field_18);
        break;
    case COMMAND_NEXT_KIND:
    case COMMAND_KIND_BEFORE:
        step_ground_kind(command->type);
        break;
    case COMMAND_LARGER:
        change_brush_size(0);
        field_870 = 1;
        break;
    case COMMAND_SMALLER:
        change_brush_size(1);
        field_870 = 1;
        break;
    case COMMAND_STRONGER:
        change_brush_force(0);
        break;
    case COMMAND_WEAKER:
        change_brush_force(1);
        break;
    case COMMAND_BEGIN:
        begin_level();
        break;
    case COMMAND_NEW_MAP:
        make_map(WORD_ADDRESS(New_map *, command->field_18));
        break;
    case COMMAND_OPEN_MAP:
        open_map(WORD_ADDRESS(char *, command->field_18));
        break;
    case COMMAND_KINDS:
        change_kinds_set(command->field_18);
        break;
    case COMMAND_PLAYERS:
        remove_players(command->field_18);
        break;
    }
}

// --- the tick ---------------------------------------------------------------

// The command that's done let go of, and the others each one place on
static __forceinline void next_command()
{
    clear(g_editor_commands[0], 0);
    int i;
    for (i = 0; i < 4; i++) {
        CountedObject *done = g_editor_commands[i];
        g_editor_commands[i] = g_editor_commands[i + 1];
        if (g_editor_commands[i])
            g_editor_commands[i]->references++;
        if (done)
            done->release_reference();
    }
    clear(g_editor_commands[i], 0);
}

int MapEditor::FUN_006a3c20(int a)
{
    int x = DAT_009dcd8c, y = DAT_009dcd90;
    int pressed;                            // as in mouse_over_tile
    if (g_mouse_buttons & 2)
        pressed = 0;
    else
        pressed = g_mouse_buttons & 1 ? (DAT_00a3d44a & 0x80 ? 1 : 0) + 1 : 0;
    RECT tiles = {x, y, x, y};
    if (x >= 0 && y >= 0)
        DAT_00a66a24 = 0;
    else {
        DAT_00a66a24 = 1;
        x = y = -10;
    }
    if (last_x != x || last_y != y) {
        if (is_marking
            || g_editor_bits & MODE_OBJECTS && race > 0 && object_line >= 0 && chosen
               && is_kind(chosen, 0x10101)) {
            can_put = !DAT_00a66a24;
            if (can_put)
                can_put = order_marks.FUN_00539a20(x, y, !FUN_00404130(-1), 0, 0, player);
        }
        field_870 = 1;
    }
    if (g_editor_bits & MODE_HEIGHTS) {
        tiles.left -= (brush_tiles - 1) >> 1;
        tiles.top -= (brush_tiles - 1) >> 1;
        tiles.right = tiles.left + brush_tiles;
        tiles.bottom = tiles.top + brush_tiles;
    } else if (g_editor_bits & MODE_ALL) {
        tiles.left -= brush_tiles >> 1;
        tiles.top -= brush_tiles >> 1;
        tiles.right = tiles.left + brush_tiles;
        tiles.bottom = tiles.top + brush_tiles;
    }
    FUN_006aa750(tiles);
    if (g_editor_bits & MODE_RESOURCES)
        show_resources();
    if (shows_tunnels == shown_surface()) {
        shows_tunnels = !shown_surface();
        if (g_editor_bits & MODE_TUNNELS && field_f8c)
            show_tunnels(shows_tunnels ? 0 : 1);
    }
    if (g_editor_bits & 0x400000 && field_1500 != -1) {     // the question answered
        g_editor_bits &= ~0x400000;
        if (field_1500 == 1)
            check_objects(1);
        field_1500 = -1;
    }
    UnitCommand *command = (UnitCommand *)g_editor_commands[0];
    if (command) {
        if (command->type == COMMAND_CHANGED) {
            keep_within(tiles);
            g_current_level->ground_changed(&tiles, 0);
        } else
            do_command(command);
        next_command();
    }
    last_x = x;
    last_y = y;
    buttons = pressed;
    return 0;
}
