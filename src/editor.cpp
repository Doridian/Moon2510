// The map editor's state and its small functions (0x6a12d0 to 0x6c5c90): its
// console commands, its slots and its brushes. What it does to the ground is
// in src/editorland.cpp.
#include <windows.h>
#include <stdlib.h>
#include "editor.h"
#include "console.h"
#include "counted.h"
#include "string.h"
#include "controls.h"
#include "building.h"
#include "lists.h"
#include "mission.h"
#include "gamestate.h"
#include "objectkind.h"

extern "C" int __stdcall FUN_004692a0(Level *level, int a);             // a level drawn again
extern "C" int __stdcall FUN_006a7d10(const char *text);
extern "C" int __stdcall FUN_006a1440();
extern "C" void __stdcall FUN_006baf00();
extern "C" void __stdcall FUN_006c0430();
extern "C" void __stdcall FUN_006b9be0(const char *text);

// --- the console's commands -------------------------------------------------

#define REGISTER(function, done, record, name, handler)                         \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, handler)->add();                          \
    }

REGISTER(FUN_006a12d0, DAT_00a66a18, FUN_006f1080, DAT_00754380, FUN_006a7d10)

extern "C" int g_game_state;            // the game's state: 3 the editor

// The object put with the mouse given to a player, by number
extern "C" int __stdcall LS_006d7470(int number)
{
    if (number < 0 || number >= 16 || !g_players[number] || g_game_state != GAME_EDITOR)
        return 0;
    MapObject *object = (MapObject *)((MapEditor *)g_interface)->held_object;
    if (!object || (object->class_bits() & OBJECT_ACTIVE) != OBJECT_ACTIVE)
        return 0;
    object = (MapObject *)((MapEditor *)g_interface)->held_object;
    object->set_player_part(g_players[number]->part_in(0));
    g_interface->FUN_0047fe00(0);
    MapEditor *editor = (MapEditor *)g_interface;
    let_go(editor->held_object);
    editor->held_object = 0;
    editor = (MapEditor *)g_interface;
    let_go(editor->field_e04);
    editor->field_e04 = 0;
    return 1;
}

extern "C" int LSDAT_00a89a38;
extern "C" void LS_006b8840()
{
    LSDAT_00a89a38 = Command().FUN_006f0ec0("Editor.SetObjectPlayer", LS_006d7470)->add();
}

extern "C" int DAT_00a66a14;
extern "C" const char DAT_00754390[];
extern "C" void FUN_006a1340()
{
    DAT_00a66a14 = Command().add_int(DAT_00754390, DAT_00a66a2c)
                       ->limits(0, 1)->add();
}

REGISTER(FUN_006a13d0, DAT_00a66a10, add_int_function, DAT_007543a4, FUN_006a1440)
REGISTER(FUN_006a1450, DAT_00a66a0c, FUN_006f0600, DAT_007543b4, FUN_006baf00)
REGISTER(FUN_006a14c0, DAT_00a66a08, FUN_006f0600, DAT_007543c8, FUN_006c0430)
REGISTER(FUN_006a1530, DAT_00a66a04, FUN_006f0b40, DAT_007543e0, FUN_006b9be0)

// The level drawn again
extern "C" int __stdcall FUN_006a1440()
{
    return FUN_004692a0(g_current_level, 0);
}

// --- what's there from the program's start to its end -----------------------

extern "C" BYTE DAT_00a669ec;           // those already ended, by bit
extern "C" BYTE DAT_00a469d8;

extern "C" void FUN_006a15d0()
{
    if (!(DAT_00a669ec & 1)) {
        DAT_00a669ec |= 1;
        CountedObject **slot = g_editor_commands + 5;
        int count = 5;
        do {
            let_go(*--slot);
        } while (--count);
    }
}

extern "C" void FUN_006a15a0()
{
    for (int i = 0; i < 5; i++)
        g_editor_commands[i] = 0;
    atexit(FUN_006a15d0);
}

extern "C" void LS_006b8b20()
{
    if (!(DAT_00a469d8 & 1)) {
        DAT_00a469d8 |= 1;
        g_editor_level_name.destroy();
    }
}

extern "C" void LS_006b8b00()
{
    g_editor_level_name.init();
    atexit(LS_006b8b20);
}

extern "C" void LS_006b8b80()
{
    if (!(DAT_00a469d8 & 2)) {
        DAT_00a469d8 |= 2;
        g_editor_file_name.destroy();
    }
}

extern "C" void LS_006b8b60()
{
    g_editor_file_name.init();
    atexit(LS_006b8b80);
}

extern "C" void FUN_006a16e0()
{
    DAT_00a469c8.left = 0;
    DAT_00a469c8.top = 0;
    DAT_00a469c8.right = 0;
    DAT_00a469c8.bottom = 0;
}

extern "C" void FUN_006a1720()
{
    if (!(DAT_00a469d8 & 4)) {
        DAT_00a469d8 |= 4;
        if (g_editor_preview)
            g_editor_preview->give_up();
    }
}

extern "C" void FUN_006a1700()
{
    g_editor_preview = 0;
    atexit(FUN_006a1720);
}

// An array of strings given back
template <class Array>
static __forceinline void end(Array *array)
{
    set_vftable(array, &Array::vftable);
    if (array->elements) {
        destruct_strings(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

// --- its state --------------------------------------------------------------

template <class STRING> static __forceinline void set_empty(STRING &string)
{
    STRING empty;
    empty.init();
    string.ref(&empty);
    empty.release();
}

// Its two strings
static __forceinline void clear_names()
{
    set_empty(g_editor_level_name);
    set_empty(g_editor_file_name);
}

// The editor's defaults, before a game or the editor is started
extern "C" void FUN_006a1760()
{
    g_editor_bits = 0;
    for (int i = 0; i < 5; i++)
        clear(g_editor_commands[i], DAT_0073cd98);
    for (int kind = 0; kind < 8; kind++)
        g_paint_over_kinds[kind] = 1;
    g_brush_size = 2;
    DAT_00a66a20 = 0;
    DAT_00a66a24 = 0;
    DAT_00a469e8 = 0;
    DAT_00a66a28 = 0;
    DAT_00a66a2c = 0;
    DAT_00753b84 = 1;
    g_editor_kinds_set = 0;
    clear_names();
    RECT none;
    none.left = 0;
    none.top = 0;
    none.right = 0;
    none.bottom = 0;
    DAT_00a469c8 = none;
    set_window(g_editor_preview, (Dialog *)DAT_0073cd98);
}

MapEditor *MapEditor::construct()
{
    int i;
    GameInterface::construct();
    memset(&preview_place, 0, sizeof preview_place);
    chosen = 0;
    field_e04 = 0;
    held_object = 0;
    field_1020.FUN_006fff60();
    field_1034.FUN_006fff60();
    field_1048.FUN_006fff60();
    field_105c.FUN_006fff60();
    field_1070.FUN_006fff60();
    field_1084.FUN_006fff60();
    field_1098.FUN_006fff60();
    field_10ac.FUN_006fff60();
    memset(point_objects, 0, sizeof point_objects);
    memset(&field_1118, 0, sizeof field_1118);
    memset(&field_1128, 0, sizeof field_1128);
    memset(&field_1138, 0, sizeof field_1138);
    memset(pages, 0, sizeof pages);
    set_vftable(this, &vftable);
    DAT_0074119c = 8;
    DAT_007411a0 = 250;
    last_x = 0;
    last_y = 0;
    buttons = 0;
    g_editor_bits = EDIT_MIDDLE | 0x100;
    memset(brush_shape, 0, sizeof brush_shape);
    height_shape = 0;
    kind_button = 4;
    ground_kind = 4;
    field_898 = 8;
    object_line = -1;
    unit_line = -1;
    g_brush_size = 2;
    for (i = 0; i < 9; i++)
        set_window(pages[i], (Dialog *)DAT_0073cd98);
    change_brush_size(2);
    change_brush_force(2);
    for (i = 0; i < 5; i++)
        clear(g_editor_commands[i], DAT_0073cd98);
    field_1128.bottom = 0;
    field_1128.top = 0;
    field_1128.right = 0;
    field_1128.left = 0;
    clear(held_object, DAT_0073cd98);
    footprint = 0;
    facing = 0;
    field_870 = 1;
    can_put = 1;
    srand(GetTickCount());
    menu = 0;
    DAT_00753b84 = 1;
    DAT_00a66a24 = 0;
    DAT_00a66a28 = 0;
    clear_names();
    return this;
}

MapEditor *MapEditor::FUN_006a1c00(unsigned flags)
{
    FUN_006a1c30();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" float DAT_007510ac;          // four of the camera's settings
extern "C" float DAT_007510b4;
extern "C" float DAT_007510b8;
extern "C" float DAT_007510bc;

void MapEditor::FUN_006a1c30()
{
    int i;
    set_vftable(this, &vftable);
    for (i = 0; i < 9; i++)
        set_window(pages[i], (Dialog *)DAT_0073cd98);
    if (chosen)
        clear(chosen, DAT_0073cd98);
    if (is_marking || g_editor_bits & 0x400 && race > 0 && object_line >= 0)
        is_marking = 0;
    if (menu) {
        menu->FUN_00669b20();
        menu = 0;
    }
    DAT_007510ac = 16.0f;
    DAT_007510b4 = 1e-4f;
    DAT_007510b8 = 1e-4f;
    DAT_007510bc = 10.0f;
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)DAT_0073cd98);
    }
    for (i = 9; --i >= 0;)
        if (pages[i])
            pages[i]->give_up();
    let_go_all(point_objects, 16);
    field_10ac.FUN_00409700();
    field_1098.FUN_00409700();
    field_1084.FUN_00409700();
    field_1070.FUN_00409700();
    end((Class_0072b690 *)&field_105c);
    end((Class_0072b690 *)&field_1048);
    end((Class_0072b690 *)&field_1034);
    end((Class_0072b690 *)&field_1020);
    let_go(held_object);
    let_go(field_e04);
    let_go(chosen);
    destruct();
}

MenuWindow *MapEditor::FUN_006a1bf0()
{
    return menu;
}

void MapEditor::close_windows()
{
    TabControl *tabs = (TabControl *)child(g_selection_panel, 0x210d);
    for (int page = tabs->labels.count; --page >= 0;)
        tabs->FUN_00639cd0(page);
    if (menu) {
        menu->FUN_00669b20();
        menu = 0;
    }
    if (is_marking) {
        order_marks.FUN_0053b500();
        is_marking = 0;
    }
    for (int i = 0; i < 9; i++)
        set_window(pages[i], (Dialog *)DAT_0073cd98);
}

void MapEditor::drop_chosen_and_marks()
{
    if (g_editor_bits & 0x800) {
        if (is_marking)
            order_marks.FUN_0053b500();
        can_put = 0;
        if (laid_brush == 1)
            order_marks.FUN_005393b0(1);
        else
            order_marks.FUN_00539310(1);
        is_marking = 1;
    } else if (g_editor_bits & 0x80) {
        if (is_marking) {
            order_marks.FUN_0053b500();
            can_put = 0;
            if (tunnel_size <= 1)
                order_marks.FUN_00539490(2);
            else
                order_marks.FUN_00539450(2);
        }
    } else if (held_object) {
        FUN_0047fe90(0, 1);
        clear(held_object, DAT_0073cd98);
        clear(field_e04, DAT_0073cd98);
    }
}

int MapEditor::FUN_006b2760(int a, int b, int c)
{
    return 1;
}

int MapEditor::FUN_006b2770(int a, int b)
{
    if (field_23c) {
        field_23c = 0;
        FUN_0047fe90(0, 1);
        clear(held_object, DAT_0073cd98);
    }
    return 1;
}

// --- its brushes ------------------------------------------------------------

// The brush's force: its bit, and what it adds to heights and resources
__forceinline void MapEditor::set_force(unsigned bit, int heights, int resources)
{
    g_editor_bits = g_editor_bits & ~(EDIT_SMALL | EDIT_MIDDLE | EDIT_LARGE) | bit;
    height_step = heights;
    resource_step = resources;
}

void MapEditor::change_brush_force(int change)
{
    switch (change) {
    case 0:
        if (g_editor_bits & EDIT_SMALL)
            set_force(EDIT_MIDDLE, 15, 10);
        else if (g_editor_bits & EDIT_MIDDLE)
            set_force(EDIT_LARGE, 20, 15);
        else if (g_editor_bits & EDIT_LARGE)
            return;
        break;
    case 1:
        if (g_editor_bits & EDIT_SMALL)
            return;
        if (g_editor_bits & EDIT_MIDDLE)
            set_force(EDIT_SMALL, 10, 5);
        else if (g_editor_bits & EDIT_LARGE)
            set_force(EDIT_MIDDLE, 15, 10);
        break;
    case 2:
        if (g_editor_bits & EDIT_SMALL)
            set_force(EDIT_SMALL, 10, 5);
        else if (g_editor_bits & EDIT_MIDDLE)
            set_force(EDIT_MIDDLE, 15, 10);
        else if (g_editor_bits & EDIT_LARGE)
            set_force(EDIT_LARGE, 20, 15);
        break;
    }
    shape_brush();
}

// The button of the terrain's kind +0x854 pressed or not
#define PRESS(pressed)                                                          \
    ((Button *)pages[0]->control(kind_button + 0x4d8))->set_checked(pressed)

void MapEditor::step_ground_kind(int key)
{
    if (!(g_editor_bits & 0x100))
        return;
    switch (key) {
    case 0x17a:
        if (ground_kind < 7) {
            PRESS(0);
            kind_button = ++ground_kind;
            PRESS(1);
        }
        break;
    case 0x17b:
        if (ground_kind > 0) {
            PRESS(0);
            kind_button = --ground_kind;
            PRESS(1);
        }
        break;
    }
}

extern "C" int DAT_00a30474[63];

void MapEditor::choose_ground_kind(int kind)
{
    if (!(g_editor_bits & 0x100))
        set_mode(0x100);
    PRESS(0);
    int tile = 0;
    ground_kind = kind;
    kind_button = kind;
    switch (kind) {
    case 0: tile = 31; break;
    case 1: tile = 28; break;
    case 2: tile = 29; break;
    case 3: tile = 30; break;
    case 4: tile = 32; break;
    case 5: tile = 34; break;
    case 6: tile = 35; break;
    case 7: tile = 33; break;
    }
    DAT_00a30474[0] = tile;
    PRESS(1);
}

// --- its screen -------------------------------------------------------------

// The screen made again for the mode it's in
static __forceinline void show_mode(MapEditor *editor)
{
    editor->open_preview(0x10000000);
    if (g_editor_bits & 0x400)
        editor->make_chosen();
    else if (g_editor_bits & 0x1000)
        editor->show_chosen();
    else
        editor->button_pressed(0, 0);
}

extern "C" unsigned g_panels_shown;

// The screen's size changed: the dialog closed, and the panel again
void GameInterface::FUN_006c58d0()
{
    MapEditor *editor = (MapEditor *)this;
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)DAT_0073cd98);
    }
    if (g_panels_shown & 0x10
        && (editor->page == 2 || editor->page == 3 && g_editor_bits & 0x1a800))
        show_mode(editor);
}

void MapEditor::FUN_006c5970(int a)
{
    if (page == 2 || page == 3 && g_editor_bits & 0x1a800) {
        if (g_editor_preview)
            g_editor_preview->set_shown(a ? 5 : 0);
        else if (a)
            show_mode(this);
    }
}

// --- its dialogs ------------------------------------------------------------

extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, int a);
extern "C" const WCHAR DAT_007544e0[];   // "!%s"
extern "C" const char DAT_007544e4[];   // "translateEditorInvalidName"
extern "C" const GUID g_no_guid;        // no id

// The procedure of the dialog a level is saved with, by the name in its
// child 0x46c: its .lnd and its .mis. A name that begins with '!' (the
// game's own levels') isn't taken, unless the console's variable allows it
extern "C" int __stdcall save_dialog(Dialog *dialog, unsigned message, int id, int param)
{
    if (message == 0) {
        if (id == 2) {
            dialog->close(-1);
            return default_dialog_procedure(dialog, message, id, param);
        }
        if (id != 1)
            return default_dialog_procedure(dialog, message, id, param);
    } else if (message != 0x501 || id != 0x46c || param != 1)
        return default_dialog_procedure(dialog, message, id, param);
    WideText name;
    name.init();
    dialog->LS_006374c0(0x46c, &name);
    if (!DAT_00a66a2c && name.own_char(0) == '!') {
        WideText invalid;
        invalid.init();
        look_up_text(&invalid, DAT_007544e4);
        format_wide(&name, DAT_007544e0, invalid.buffer->text);
        dialog->FUN_0062afc0(0x46c, &name);
        invalid.release();
    }
    if (name.buffer->length) {
        ByteText land;
        g_current_level->SaveLnd(name.to_bytes(&land)->buffer->text, &g_no_guid, 0);
        land.release();
        ByteText mission;
        SaveMisAndLnd(name.to_bytes(&mission)->buffer->text, &g_no_guid, 0);
        mission.release();
    }
    dialog->close(-1);
    name.release();
    return default_dialog_procedure(dialog, message, id, param);
}

// A window's procedure that does what every dialog's does
extern "C" int __stdcall FUN_006c5050(Dialog *window, unsigned message, int id, int param)
{
    return default_dialog_procedure(window, message, id, param);
}

extern "C" int g_screen_width;          // the screen's width, where the dialogs go
extern "C" int g_screen_height;         // and its height

extern "C" int __stdcall players_window_procedure(Dialog *window, unsigned message, int id, int param);

// The players' window opened: wider with more than 8 of them. Its places are
// for a screen of 640 by 480
extern "C" void open_players_window()
{
    RECT place;
    place.left = 0;
    place.top = 0;
    int players = 0;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            players++;
    int width = 200;
    if (players > 8)
        width = 400;
    place.right = (int)(g_screen_width * width * (1.0f / 640));
    place.bottom = (int)(g_screen_height * 250 * (1.0f / 480));
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    window = window ? window->FUN_00626e10(0x10400801, &place, 0) : 0;
    window->set_procedure(players_window_procedure, players, 1, 0);
    window->give_up();
}

// --- the level's objects ----------------------------------------------------

// The buildings of a player's part that have their +0x118 set, brought up
// to date
void MapEditor::refresh_buildings(PlayerPart *part)
{
    if (part) {
        ObjectArray **list = part->buildings_slot();
        int index = -1;
        while (List<ByDestructor>::next_live(*list, index)) {
            Building *building = (Building *)(*list)->elements[index];
            if (building->field_118)
                building->FUN_00425590();
        }
        list = part->FUN_004cb620();
        index = -1;
        while (List<Inline>::next_live(*list, index)) {
            Building *building = (Building *)(*list)->elements[index];
            if (building->field_118)
                building->FUN_00425590();
        }
    }
}

// What's held, the part shown and the players let go of, as a level goes
void MapEditor::level_left(Level *level, int a)
{
    if (object_line >= 0 && race > 0 && chosen
        && (chosen->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING)
        order_marks.FUN_0053b500();
    FUN_0047fe90(0, 1);
    clear(held_object, DAT_0073cd98);
    FUN_0047d650(0);
    clear(chosen, DAT_0073cd98);
    clear(field_e04, DAT_0073cd98);
    for (int i = 0; i < 16; i++) {
        clear(point_objects[i], DAT_0073cd98);
        if (g_players[i])
            FUN_00468ee0(g_players[i]);
    }
    if (g_editor_preview) {
        g_editor_preview->close(-1);
        set_window(g_editor_preview, (Dialog *)DAT_0073cd98);
    }
}

// --- its functions' statics, ended ------------------------------------------

extern "C" LSClass_0074fc38 DAT_00a40260;   // two arrays of strings 0x6b37e0 fills: UTF-16,
extern "C" Class_0072b690 DAT_00a40278;     // and bytes

extern "C" void FUN_006b4a10()
{
    end(&DAT_00a40260);
}

extern "C" void FUN_006b4a60()
{
    end(&DAT_00a40278);
}
