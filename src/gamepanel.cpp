// The panel of a game (GameInterface, src/game.h): its pages made again, what
// the windows of a game ask (0x48a3a0), and what an item of a page does when
// it's pressed: an object selected or looked at, a building chosen to be put
// somewhere, a command begun.
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "dialog.h"
#include "interface.h"
#include "levels.h"
#include "lists.h"
#include "marks.h"
#include "pages.h"
#include "params.h"
#include "part.h"
#include "string.h"
#include "view.h"
#include "commandnumbers.h"
#include "turnflags.h"
#include "race.h"
#include "objectkind.h"

#pragma inline_depth(255)

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" unsigned g_panels_shown;     // bits: the panels shown

extern "C" int is_paused();             // whether the game is paused
extern "C" void FUN_00487870();         // whether to start again asked
extern "C" int __stdcall FUN_004f28d0(ProductionPanel *panel, unsigned message, int id, int param);
extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's type, or 0
extern "C" int __stdcall FUN_00404130(int view);    // whether a view shows the surface
extern "C" int __stdcall FUN_00484b70(int a, int view, int b);

extern "C" void FUN_0048af00();
extern "C" WideText DAT_0076c11c;
extern "C" BYTE DAT_0076c120;

// The messages this answers: Windows', and two of the game's own
const unsigned MADE = 1;                // WM_CREATE
const unsigned GONE = 2;                // WM_DESTROY
const unsigned TIPS = 0x14;
const unsigned OPENED = 0x110;          // WM_INITDIALOG
const unsigned CHOSEN = 0x111;          // WM_COMMAND
const unsigned TAB_CHANGED = 0xfffffdd8;

// The ids of the menu's items
const int MENU_SAVE = 0x2001;
const int MENU_LOAD = 0x2002;
const int MENU_AGAIN = 0x2004;
const int MENU_ALLIES = 0x2007;

// The tabs in the panel, and its two texts of money
const int TABS = 0x210d;
const int MONEY = 0x2110;
const int INCOME = 0x2111;

// The kinds of its pages
const int PAGE_SELECTED = 1;

template <class T>
static __forceinline Window *child(T *window, int id)
{
    return window ? window->control(id) : 0;
}

static __forceinline TabControl *tabs()
{
    return (TabControl *)child(g_selection_panel, TABS);
}

static __forceinline int is_open(Window *window)
{
    return window && window->FUN_00546c50_s3();
}

static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

template <class T>
static __forceinline T *make(T *(T::*constructor)())
{
    T *page = (T *)allocate_cleared(sizeof(T));
    return page ? (page->*constructor)() : 0;
}

template <class T, class U>
static __forceinline void take_page(T *&slot, U *page)
{
    if (slot)
        slot->release_reference();
    slot = page;
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_84 == 0;
    return 0;
}

// The view gone to a tile of its level, on the layer
static __forceinline void show_tile(int x, int y, int layer)
{
    if (layer != !view_surface()) {
        int surface = view_surface();
        if (current_view())
            FUN_006544c0(!surface, current_view(), 0);
    }
    View *view = current_view();
    if (view && view->cameras[view->camera_index])
        view->cameras[view->camera_index]->FUN_0065b060(x, y, 1);
}

// The object, or the one that holds the unit
static __forceinline CountedObject *outermost(CountedObject *object)
{
    if (is_kind(object, OBJECT_UNIT_LIST))
        return ((UnitList *)object)->FUN_004c2f70();
    return object;
}

static __forceinline void show_object(CountedObject *object)
{
    if (!object)
        return;
    object = outermost(object);
    if (!object)
        return;
    const Position *place = &((MapObject *)object)->position;
    show_tile(place->x >> 8, place->y >> 8, place->z >> 13);
}

// A live element by its place among them, or 0
template <class A>
static __forceinline CountedObject *live_at(A *&list, int place)
{
    int seen = 0;
    int index = -1;
    while (List<Inline>::next_live(list, index)) {
        if (seen == place)
            return list->elements[index];
        seen++;
    }
    return 0;
}

// The one object selected, or 0
static __forceinline CountedObject *only_selected(GameInterface *game)
{
    game->selected[game->level_index].FUN_00495e80();
    if (!game->selected[game->level_index].array)
        return 0;
    int index = -1;
    game->selected[game->level_index].next(&index);
    CountedObject *object = game->selected[game->level_index].array->elements[index];
    if (game->selected[game->level_index].next(&index))
        return 0;
    return object;
}

// --- the pages ----------------------------------------------------------------------------

void GameInterface::FUN_0048a8d0()
{
    if (!g_selection_panel || !g_selection_panel->control(TABS))
        return;
    TabControl *pages = tabs();
    for (int i = pages->labels.count; --i >= 0; )
        pages->FUN_00639cd0(i);
    take_page(selection_page, make(&SelectionPage::construct));
    int tab = 0;
    field_358[0] = tab++;
    selection_page->FUN_004d38e0(tabs(), field_358[0]);
    if (part->player->race == RACE_LC) {
        take_page(field_348, make(&Class_00733ed4::construct));
        field_358[1] = tab++;
        field_348->FUN_004edee0(tabs(), field_358[1]);
    } else {
        field_358[1] = -1;
        take_page(field_348, (Class_00733ed4 *)0);
    }
    take_page(field_34c, make(&Class_00733fdc::construct));
    field_358[2] = tab++;
    field_34c->FUN_004eeab0(tabs(), field_358[2]);
    take_page(field_350, make(&Class_007340e4::construct));
    field_358[3] = tab++;
    field_350->FUN_004efc50(tabs(), field_358[3]);
    take_page(field_354, make(&Class_007341ec::construct));
    field_358[4] = tab++;
    field_354->FUN_004f08d0(tabs(), field_358[4]);
    selection_page->FUN_004e3fa0();

    if (field_290 >= tabs()->labels.count)
        field_290 = 0;
    if (tabs()->page_index != -1 && tabs()->page_index != field_290) {
        // the tab shown left, and the one kept chosen
        if (tabs()->current()->class_bits() == PAGE_SELECTED)
            ((SelectionPage *)tabs()->current())->FUN_004e3240(1, 0);
        else
            ((ItemPage *)tabs()->current())->FUN_004e6260(1, 0);
        if (tabs()->page(field_290)) {
            if (tabs()->page(field_290)->class_bits() == PAGE_SELECTED)
                ((SelectionPage *)tabs()->page(field_290))->FUN_004e3240(0, 1);
            else
                ((ItemPage *)tabs()->page(field_290))->FUN_004e6260(0, 1);
        }
    }
    tabs()->FUN_00639e80(field_290);

    field_36c = part->money;
    START_STATIC(DAT_0076c11c, DAT_0076c120, 1, FUN_0048af00)
    format_wide(&DAT_0076c11c, L"%d", field_36c);
    ((Control *)child(g_top_bar, MONEY))->set_text(&DAT_0076c11c);
    field_370 = part->FUN_004ce120();
    format_wide(&DAT_0076c11c, L"%d", field_370);
    ((Control *)child(g_top_bar, INCOME))->set_text(&DAT_0076c11c);
    field_374 = 0x80000000;
    field_378 = 0x80000000;
    field_37c = 0x80000000;
    field_385 = 0xff;
    field_384 = 0xff;
    WideText empty;
    empty.init();
    share(field_380, empty);
    empty.release();
}

// The procedure of the game's windows
int GameInterface::FUN_0048a3a0(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case MADE:
        return 1;
    case OPENED:
        if (part && window->class_bits() == 6)
            FUN_0048a8d0();
        return 1;
    case GONE:
        if (!window)
            return 1;
        if (window->class_bits() == 7)
            FUN_004f28d0((ProductionPanel *)window, GONE, id, param);
        else if (window->class_bits() == 6) {
            if (selection_page)
                selection_page->FUN_004e2b60(GONE, id, param);
            if (field_348)
                field_348->FUN_004e5c90(GONE, id, param);
            if (field_34c)
                field_34c->FUN_004e5c90(GONE, id, param);
            if (field_350)
                field_350->FUN_004e5c90(GONE, id, param);
            if (field_354)
                field_354->FUN_004e5c90(GONE, id, param);
        }
        return 1;
    case TIPS:
        if (!g_selection_panel)
            return 1;
        if (is_open(selection_page))
            selection_page->FUN_004e30a0();
        if (is_open(field_348))
            field_348->FUN_004e62e0();
        if (is_open(field_34c))
            field_34c->FUN_004e62e0();
        if (is_open(field_350))
            field_350->FUN_004e62e0();
        if (is_open(field_354))
            field_354->FUN_004e62e0();
        return 1;
    case CHOSEN: {
        int load;
        switch (id) {
        case MENU_SAVE:
            if (g_turn_flags & TURNS_NETWORK || is_open(dialog))
                return 1;
            FUN_00483400();
            load = 1;
            break;
        case MENU_LOAD:
            if (g_turn_flags & TURNS_NETWORK || is_open(dialog))
                return 1;
            FUN_00483400();
            load = 0;
            break;
        case MENU_AGAIN:
            FUN_00487870();
            return 1;
        case MENU_ALLIES:
            FUN_004855d0();
            return 1;
        default:
            return 1;
        }
        Dialog *dialog = FUN_00520950(load, -1, 0);
        if (this->dialog)
            this->dialog->release_reference();
        this->dialog = dialog;
        return 1;
    }
    case TAB_CHANGED: {
        Dialog *page = tabs()->current();
        int kind = page ? page->class_bits() : -1;
        if (is_open(selection_page))
            selection_page->FUN_004e3240(kind == 1, param == field_358[0]);
        if (is_open(field_348))
            field_348->FUN_004e6260(kind == 2, param == field_358[1]);
        if (is_open(field_34c))
            field_34c->FUN_004e6260(kind == 3, param == field_358[2]);
        if (is_open(field_350))
            field_350->FUN_004e6260(kind == 4, param == field_358[3]);
        if (is_open(field_354))
            field_354->FUN_004e6260(kind == 5, param == field_358[4]);
        field_290 = param;
        return 1;
    }
    }

    if (is_paused() && g_turn_flags & TURNS_NETWORK)
        return 1;
    Dialog *page = tabs()->current();
    if (!page)
        return 0;
    if (page->class_bits() == 1)
        return selection_page->FUN_004e2b60(message, id, param);
    if (page->class_bits() == 2)
        return field_348->FUN_004e5c90(message, id, param);
    if (page->class_bits() == 3)
        return field_34c->FUN_004e5c90(message, id, param);
    if (page->class_bits() == 4)
        return field_350->FUN_004e5c90(message, id, param);
    if (page->class_bits() == 5)
        return field_354->FUN_004e5c90(message, id, param);
    return 0;
}

// --- an object pressed --------------------------------------------------------------------

// One of those selected, by its place: selected alone
void GameInterface::FUN_0048b1c0(int place)
{
    int seen = 0;
    int index = -1;
    for (;; seen++) {
        if (!List<Inline>::next_live(selected[level_index].array, index))
            return;
        if (seen == place)
            break;
    }
    FUN_00489e10(0);
    CountedObject *object = selected[level_index].array->elements[index];
    if (!object)
        return;
    object = outermost(object);
    if (!object)
        return;
    FUN_00480330(0);
    FUN_0047fed0((CActive *)object, 1, level_index);
    FUN_00489f80(1, 0, 0);
}

// And looked at
void GameInterface::FUN_0048b5c0(int place)
{
    // As live_at(), with the group's list looked up again each time: letting go of one that's gone
    // may change which group is shown
    int seen = 0;
    int index = -1;
    while (List<Inline>::next_live(selected[level_index].array, index)) {
        if (seen == place) {
            show_object(selected[level_index].array->elements[index]);
            return;
        }
        seen++;
    }
}

// The first one looked at
void GameInterface::FUN_0048b820()
{
    int index = -1;
    if (List<Inline>::next_live(selected[level_index].array, index))
        show_object(selected[level_index].array->elements[0]);
}

// Whether an object is all that's selected
__forceinline int GameInterface::is_alone(CountedObject *object)
{
    int index = -1;
    if (!List<ByDestructor>::next_live(selected[level_index].array, index))
        return 0;
    ListSlot *selected = &this->selected[level_index];
    if (selected->array->elements[0] != object)
        return 0;
    index = 0;
    return !List<ByDestructor>::next_live(selected->array, index);
}

static __forceinline void look_at(CountedObject *object)
{
    object = outermost(object);
    if (!object)
        return;
    const Position *place = &((MapObject *)object)->position;
    int x = place->x >> 8;
    int y = place->y >> 8;
    int layer = place->z >> 13;
    if (layer != !FUN_00404130(-1))
        FUN_00484b70(!FUN_00404130(-1), -1, 0);
    View *view = current_view();
    if (view && view->cameras[view->camera_index])
        view->cameras[view->camera_index]->FUN_0065b060(x, y, 1);
}

void GameInterface::FUN_0048c030(int place, int tab, int ctrl)
{
    UnitListArray **units = part->FUN_004cc930();
    int seen = 0;
    int index = -1;
    for (;; seen++) {
        if (!List<Inline>::next_live(*units, index))
            return;
        if (seen == place)
            break;
    }
    CActive *unit = ((UnitList *)(*units)->elements[index])->FUN_004c2f70();
    if (!unit)
        return;
    FUN_00489e10(0);
    if (!ctrl)
        FUN_00480330(0);
    FUN_0047fed0(unit, 1, level_index);
    FUN_00489f80(1, 0, 0);
    if (tab && selection_page && g_panels_shown & 0x10)
        FUN_0048ba70(field_358[0]);
}

void GameInterface::FUN_0048c1b0(int place)
{
    UnitListArray **units = part->FUN_004cc930();
    show_object(live_at(*units, place));
}

// --- a command begun ----------------------------------------------------------------------

// What a drag or an order's place was, no longer shown
__forceinline void GameInterface::leave_order()
{
    field_218 = 0;
    field_21c = 0;
    switch (mouse_state) {
    case 1:
        field_224 = -1;
        field_228 = -1;
        order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
        break;
    case 4:
        order_marks.FUN_0053b500();
        break;
    }
}

// A building of an entry put by the race that has no builders
void GameInterface::FUN_0048c410(int id)
{
    leave_order();
    int kind = g_parameters.values_by_id(id)[0x7c / 4].word;
    field_218 = 1;
    mouse_state = 4;
    if (kind == 0x1b) {
        field_220 = id;
        field_21c = 1;
        field_210 = 1;
        click_command = 0x161;
        field_208 = 0x18;
        order_marks.FUN_00539290(1, 0x161);
    } else {
        field_210 = 7;
        click_command = COMMAND_BUILD_FROM_ORBIT;
        field_208 = 0x15;
        order_marks.FUN_00539510(id, 1);
        field_20c = 0;
        FUN_004891f0(0);
    }
    FUN_004834c0();
}

// And one by a builder
void GameInterface::FUN_0048c550(int id)
{
    leave_order();
    const CommandType *type = FUN_00458a60(COMMAND_BUILD);
    order_marks.FUN_00539510(id, type ? type->field_5 : 3);
    mouse_state = 4;
    field_210 = 7;
    click_command = COMMAND_BUILD;
    field_208 = 0x15;
    field_20c = 0;
    FUN_004891f0(0);
    FUN_004834c0();
}

// Where an order in the queue of the first unit selected goes: looked at
void GameInterface::FUN_0048c620(int order)
{
    int index = -1;
    if (!List<ByDeleting>::next_live(selected[level_index].array, index))
        return;
    CActive *unit = (CActive *)selected[level_index].array->elements[0];
    if (!unit || !unit->player_part()
        || unit->player_part()->player->player_bit != part->player->player_bit
        || (!is_kind(unit, OBJECT_VEHICLE) && !is_kind(unit, OBJECT_UNIT_LIST)))
        return;
    UnitList *vehicle = (UnitList *)unit;
    if (order < 0 || order >= vehicle->commands.count)
        return;
    const CommandType *type = FUN_00458a60(vehicle->commands.elements[order]->type);
    if (!type)
        return;
    int x, y, layer;
    if (type->field_6 == 3) {
        CActive *target = (CActive *)vehicle->commands.elements[order]->target_object;
        if (!target || !(target->flags & 2) || !(target->flags & 4)
            || !target->FUN_0054b6c0(part->player->player_bit))
            return;
        target = (CActive *)vehicle->commands.elements[order]->target_object;
        x = high_byte(target->position.x);
        y = high_byte(target->position.y);
        layer = target->position.z >> 13;
    } else if (type->field_6 >= 4 && type->field_6 <= 6) {
        const UnitCommand *command = vehicle->commands.elements[order];
        x = command->parameters[0];
        y = command->parameters[1];
        layer = command->parameters[2];
    } else
        return;
    show_tile(x, y, layer);
}

// The next click gives a command: at a place of a kind, with marks of its own
#define BEGIN(place)                                                            \
    mouse_state = 4;                                                            \
    field_210 = place;                                                          \
    click_command = command->command_type;                                      \
    field_208 = type->field_8

// A command of the menu chosen, by its place in it: one of the interface's own
// done, one without a target given, and another begun
void GameInterface::FUN_0048c900(MenuCommand *command, int index)
{
    if (command->command_type >= 0x86 && command->command_type <= 0x119) {
        FUN_00483e00(command->command_type, 1, 0);
        return;
    }
    const CommandType *type = FUN_00458a60(command->command_type);
    if (!type)
        return;
    leave_order();
    switch (type->field_4) {
    case 0: {
        mouse_state = 0;
        click_command = 2;
        UnitCommand *given = (UnitCommand *)FUN_004614b0(sizeof(UnitCommand));
        given = given ? given->construct(command->command_type) : 0;
        if (type->field_6 == 1) {
            // one that's on or off: turned round
            given->parameters[0] = command->field_8 ? 0 : 0xff;
            give_command(given, 0);
            if (!(g_turn_flags & TURNS_NETWORK))
                field_284 = 0;
        } else {
            if (type->field_6 == 2 && index < field_240.count)
                given->parameters[0] = (BYTE)field_240.elements[index].field_18;
            give_command(given, 0);
        }
        if (given)
            ((CountedObject *)given)->give_up();
        break;
    }
    case 1:
        mouse_state = 2;
        field_208 = type->field_8;
        click_command = command->command_type;
        break;
    case 2:
        mouse_state = 3;
        click_command = command->command_type;
        field_208 = type->field_8;
        break;
    case 3:
        BEGIN(0);
        order_marks.FUN_00539180(type->field_5, type->field_c, command->command_type);
        break;
    case 4:
        BEGIN(1);
        order_marks.FUN_00539290(type->field_5, command->command_type);
        break;
    case 5:
        BEGIN(1);
        order_marks.FUN_005392d0(type->field_5, command->command_type);
        break;
    case 6: {
        // a builder's: for one alone that can carry more
        CActive *builder = (CActive *)only_selected(this);
        if (builder && is_kind(builder, OBJECT_BUILDING)
            && !((Building *)builder)->FUN_0041ef80()
            && ((Building *)builder)->FUN_0041ea40()) {
            BEGIN(8);
            order_marks.FUN_00539600(builder, type->field_5);
            field_20c = 0;
            FUN_004891f0(0);
            FUN_004834c0();
        }
        break;
    }
    case 7:
        BEGIN(6);
        order_marks.FUN_005394d0(type->field_5, command->command_type);
        break;
    case 8:
        BEGIN(2);
        order_marks.FUN_00539310(type->field_5);
        break;
    case 9:
        BEGIN(3);
        order_marks.FUN_005393b0(type->field_5);
        break;
    case 10:
        BEGIN(4);
        order_marks.FUN_00539450(type->field_5);
        break;
    case 11:
        BEGIN(5);
        order_marks.FUN_00539490(type->field_5);
        break;
    }
    FUN_004834c0();
}
