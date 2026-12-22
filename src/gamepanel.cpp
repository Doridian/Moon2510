// The panel of a game (Class_00730f90, src/game.h): its pages made again, what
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

#pragma inline_depth(255)

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" unsigned DAT_00752078;       // bits: the panels shown

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void FUN_00487870();         // whether to start again asked
extern "C" int __stdcall FUN_004f28d0(Class_007343b0 *panel, unsigned message, int id, int param);
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // a command's type, or 0
extern "C" int __stdcall FUN_00404130(int view);    // whether a view shows the surface
extern "C" int __stdcall FUN_00484b70(int a, int view, int b);

extern "C" void FUN_0048af00();
extern "C" LSType_00715ff0 DAT_0076c11c;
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
static __forceinline Class_0073c8d0 *child(T *window, int id)
{
    return window ? window->FUN_0062a140(id) : 0;
}

static __forceinline Class_0073b520 *tabs()
{
    return (Class_0073b520 *)child(DAT_00a3d25c, TABS);
}

static __forceinline int is_open(Class_0073c8d0 *window)
{
    return window && window->FUN_00546c50_s3();
}

static __forceinline int is_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

template <class T>
static __forceinline T *make(T *(T::*constructor)())
{
    T *page = (T *)FUN_006f32e0(sizeof(T));
    return page ? (page->*constructor)() : 0;
}

template <class T, class U>
static __forceinline void take_page(T *&slot, U *page)
{
    if (slot)
        slot->FUN_00462c20();
    slot = page;
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    Class_0073c828 *view = current_view();
    if (view)
        return DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_84 == 0;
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
    Class_0073c828 *view = current_view();
    if (view && view->field_20[view->field_1c])
        view->field_20[view->field_1c]->FUN_0065b060(x, y, 1);
}

// The object, or the one that holds the unit
static __forceinline Class_0073d150 *outermost(Class_0073d150 *object)
{
    if (is_kind(object, 0x20101))
        return ((Class_00733594 *)object)->FUN_004c2f70();
    return object;
}

static __forceinline void show_object(Class_0073d150 *object)
{
    if (!object)
        return;
    object = outermost(object);
    if (!object)
        return;
    const Type_004127b0 *place = &((Class_00730aec *)object)->field_24;
    show_tile(place->field_0 >> 8, place->field_2 >> 8, place->field_4 >> 13);
}

// A live element by its place among them, or 0
template <class A>
static __forceinline Class_0073d150 *live_at(A *&list, int place)
{
    int seen = 0;
    int index = -1;
    while (List<Inline>::next_live(list, index)) {
        if (seen == place)
            return list->field_4[index];
        seen++;
    }
    return 0;
}

// The one object selected, or 0
static __forceinline Class_0073d150 *only_selected(Class_00730f90 *game)
{
    game->field_c[game->field_1c].FUN_00495e80();
    if (!game->field_c[game->field_1c].field_0)
        return 0;
    int index = -1;
    game->field_c[game->field_1c].FUN_00455890(&index);
    Class_0073d150 *object = game->field_c[game->field_1c].field_0->field_4[index];
    if (game->field_c[game->field_1c].FUN_00455890(&index))
        return 0;
    return object;
}

// --- the pages ----------------------------------------------------------------------------

void Class_00730f90::FUN_0048a8d0()
{
    if (!DAT_00a3d25c || !DAT_00a3d25c->FUN_0062a140(TABS))
        return;
    Class_0073b520 *pages = tabs();
    for (int i = pages->field_7c.field_8; --i >= 0; )
        pages->FUN_00639cd0(i);
    take_page(field_344, make(&Class_00733ce4::FUN_004d3360));
    int tab = 0;
    field_358[0] = tab++;
    field_344->FUN_004d38e0(tabs(), field_358[0]);
    if (field_8->field_8->field_2c == 3) {
        take_page(field_348, make(&Class_00733ed4::FUN_004eddf0));
        field_358[1] = tab++;
        field_348->FUN_004edee0(tabs(), field_358[1]);
    } else {
        field_358[1] = -1;
        take_page(field_348, (Class_00733ed4 *)0);
    }
    take_page(field_34c, make(&Class_00733fdc::FUN_004ee950));
    field_358[2] = tab++;
    field_34c->FUN_004eeab0(tabs(), field_358[2]);
    take_page(field_350, make(&Class_007340e4::FUN_004efc00));
    field_358[3] = tab++;
    field_350->FUN_004efc50(tabs(), field_358[3]);
    take_page(field_354, make(&Class_007341ec::FUN_004f0680));
    field_358[4] = tab++;
    field_354->FUN_004f08d0(tabs(), field_358[4]);
    field_344->FUN_004e3fa0();

    if (field_290 >= tabs()->field_7c.field_8)
        field_290 = 0;
    if (tabs()->field_90 != -1 && tabs()->field_90 != field_290) {
        // the tab shown left, and the one kept chosen
        if (tabs()->current()->FUN_00404110() == PAGE_SELECTED)
            ((Class_00733ce4 *)tabs()->current())->FUN_004e3240(1, 0);
        else
            ((Class_00733da8 *)tabs()->current())->FUN_004e6260(1, 0);
        if (tabs()->page(field_290)) {
            if (tabs()->page(field_290)->FUN_00404110() == PAGE_SELECTED)
                ((Class_00733ce4 *)tabs()->page(field_290))->FUN_004e3240(0, 1);
            else
                ((Class_00733da8 *)tabs()->page(field_290))->FUN_004e6260(0, 1);
        }
    }
    tabs()->FUN_00639e80(field_290);

    field_36c = field_8->field_48;
    START_STATIC(DAT_0076c11c, DAT_0076c120, 1, FUN_0048af00)
    FUN_00408c50(&DAT_0076c11c, L"%d", field_36c);
    ((Class_0073badc *)child(DAT_00a3d254, MONEY))->FUN_0062b8c0(&DAT_0076c11c);
    field_370 = field_8->FUN_004ce120();
    FUN_00408c50(&DAT_0076c11c, L"%d", field_370);
    ((Class_0073badc *)child(DAT_00a3d254, INCOME))->FUN_0062b8c0(&DAT_0076c11c);
    field_374 = 0x80000000;
    field_378 = 0x80000000;
    field_37c = 0x80000000;
    field_385 = 0xff;
    field_384 = 0xff;
    LSType_00715ff0 empty;
    empty.init();
    share(field_380, empty);
    empty.release();
}

// The procedure of the game's windows
int Class_00730f90::FUN_0048a3a0(Class_0073b1bc *window, unsigned message, int id, int param)
{
    switch (message) {
    case MADE:
        return 1;
    case OPENED:
        if (field_8 && window->FUN_00404110() == 6)
            FUN_0048a8d0();
        return 1;
    case GONE:
        if (!window)
            return 1;
        if (window->FUN_00404110() == 7)
            FUN_004f28d0((Class_007343b0 *)window, GONE, id, param);
        else if (window->FUN_00404110() == 6) {
            if (field_344)
                field_344->FUN_004e2b60(GONE, id, param);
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
        if (!DAT_00a3d25c)
            return 1;
        if (is_open(field_344))
            field_344->FUN_004e30a0();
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
            if (DAT_00a3ea10 & 4 || is_open(field_33c))
                return 1;
            FUN_00483400();
            load = 1;
            break;
        case MENU_LOAD:
            if (DAT_00a3ea10 & 4 || is_open(field_33c))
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
        Class_0073b1bc *dialog = FUN_00520950(load, -1, 0);
        if (field_33c)
            field_33c->FUN_00462c20();
        field_33c = dialog;
        return 1;
    }
    case TAB_CHANGED: {
        Class_0073b1bc *page = tabs()->current();
        int kind = page ? page->FUN_00404110() : -1;
        if (is_open(field_344))
            field_344->FUN_004e3240(kind == 1, param == field_358[0]);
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

    if (FUN_0040b030() && DAT_00a3ea10 & 4)
        return 1;
    Class_0073b1bc *page = tabs()->current();
    if (!page)
        return 0;
    if (page->FUN_00404110() == 1)
        return field_344->FUN_004e2b60(message, id, param);
    if (page->FUN_00404110() == 2)
        return field_348->FUN_004e5c90(message, id, param);
    if (page->FUN_00404110() == 3)
        return field_34c->FUN_004e5c90(message, id, param);
    if (page->FUN_00404110() == 4)
        return field_350->FUN_004e5c90(message, id, param);
    if (page->FUN_00404110() == 5)
        return field_354->FUN_004e5c90(message, id, param);
    return 0;
}

// --- an object pressed --------------------------------------------------------------------

// One of those selected, by its place: selected alone
void Class_00730f90::FUN_0048b1c0(int place)
{
    int seen = 0;
    int index = -1;
    for (;; seen++) {
        if (!List<Inline>::next_live(field_c[field_1c].field_0, index))
            return;
        if (seen == place)
            break;
    }
    FUN_00489e10(0);
    Class_0073d150 *object = field_c[field_1c].field_0->field_4[index];
    if (!object)
        return;
    object = outermost(object);
    if (!object)
        return;
    FUN_00480330(0);
    FUN_0047fed0((Class_0072b6fc *)object, 1, field_1c);
    FUN_00489f80(1, 0, 0);
}

// And looked at
void Class_00730f90::FUN_0048b5c0(int place)
{
    show_object(live_at(field_c[field_1c].field_0, place));
}

// The first one looked at
void Class_00730f90::FUN_0048b820()
{
    int index = -1;
    if (List<Inline>::next_live(field_c[field_1c].field_0, index))
        show_object(field_c[field_1c].field_0->field_4[0]);
}

// Whether an object is all that's selected
__forceinline int Class_00730f90::is_alone(Class_0073d150 *object)
{
    int index = -1;
    if (!List<ByDestructor>::next_live(field_c[field_1c].field_0, index))
        return 0;
    Type_00455890 *selected = &field_c[field_1c];
    if (selected->field_0->field_4[0] != object)
        return 0;
    index = 0;
    return !List<ByDestructor>::next_live(selected->field_0, index);
}

void Class_00730f90::FUN_0048bc80(Class_0073d150 *object, int tab, int ctrl, int shift,
                                  int anothers)
{
    Class_00730aec *shown = (Class_00730aec *)object;
    if (!(shown->field_4 & 4) && !is_kind(shown, 0x20101))
        return;
    if (shown->field_10[0x4c / 4] & 0x10)
        return;
    if (shown->FUN_00477690() == field_8) {
        if (!is_alone(shown) || shift) {
            FUN_00489e10(0);
            if (ctrl)
                FUN_0047fed0((Class_0072b6fc *)shown, 1, field_1c);
            else if (shift)
                FUN_00480330((Class_0072b6fc *)shown);
            else {
                FUN_00480330(0);
                FUN_0047fed0((Class_0072b6fc *)shown, 1, field_1c);
            }
            FUN_00489f80(1, 0, 0);
        }
    } else {
        if (!anothers || shift)
            return;
        Class_0073a940 *level = DAT_00767aac[shown->FUN_00477690()->FUN_004c82c0()];
        if (!level || !current_view() || !FUN_00654380(level, current_view(), 0))
            return;
        if (!is_alone(shown)) {
            FUN_00489e10(0);
            FUN_00480330(0);
            FUN_0047fed0((Class_0072b6fc *)shown, 1, field_1c);
            FUN_00489f80(1, 0, 0);
        }
    }
    if (tab && field_344 && DAT_00752078 & 0x10)
        FUN_0048ba70(field_358[0]);
}

static __forceinline void look_at(Class_0073d150 *object)
{
    object = outermost(object);
    if (!object)
        return;
    const Type_004127b0 *place = &((Class_00730aec *)object)->field_24;
    int x = place->field_0 >> 8;
    int y = place->field_2 >> 8;
    int layer = place->field_4 >> 13;
    if (layer != !FUN_00404130(-1))
        FUN_00484b70(!FUN_00404130(-1), -1, 0);
    Class_0073c828 *view = current_view();
    if (view && view->field_20[view->field_1c])
        view->field_20[view->field_1c]->FUN_0065b060(x, y, 1);
}

void Class_00730f90::FUN_0048bea0(Class_0073d150 *object, int anothers)
{
    if (object && ((Class_00730aec *)object)->FUN_00477690() == field_8) {
        look_at(object);
        return;
    }
    if (!anothers)
        return;
    Class_0073a940 *level
        = DAT_00767aac[((Class_00730aec *)object)->FUN_00477690()->FUN_004c82c0()];
    if (level && current_view() && FUN_00654380(level, current_view(), 0))
        look_at(object);
}

void Class_00730f90::FUN_0048c030(int place, int tab, int ctrl)
{
    Class_00733c60 **units = field_8->FUN_004cc930();
    int seen = 0;
    int index = -1;
    for (;; seen++) {
        if (!List<Inline>::next_live(*units, index))
            return;
        if (seen == place)
            break;
    }
    Class_0072b6fc *unit = ((Class_00733594 *)(*units)->field_4[index])->FUN_004c2f70();
    if (!unit)
        return;
    FUN_00489e10(0);
    if (!ctrl)
        FUN_00480330(0);
    FUN_0047fed0(unit, 1, field_1c);
    FUN_00489f80(1, 0, 0);
    if (tab && field_344 && DAT_00752078 & 0x10)
        FUN_0048ba70(field_358[0]);
}

void Class_00730f90::FUN_0048c1b0(int place)
{
    Class_00733c60 **units = field_8->FUN_004cc930();
    show_object(live_at(*units, place));
}

// --- a command begun ----------------------------------------------------------------------

// What a drag or an order's place was, no longer shown
__forceinline void Class_00730f90::leave_order()
{
    field_218 = 0;
    field_21c = 0;
    switch (field_204) {
    case 1:
        field_224 = -1;
        field_228 = -1;
        field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
        break;
    case 4:
        field_3c.FUN_0053b500();
        break;
    }
}

// A building of an entry put by the race that has no builders
void Class_00730f90::FUN_0048c410(int id)
{
    leave_order();
    int kind = DAT_00767ac0.values_by_id(id)[0x7c / 4].word;
    field_218 = 1;
    field_204 = 4;
    if (kind == 0x1b) {
        field_220 = id;
        field_21c = 1;
        field_210 = 1;
        field_214 = 0x161;
        field_208 = 0x18;
        field_3c.FUN_00539290(1, 0x161);
    } else {
        field_210 = 7;
        field_214 = 0x160;
        field_208 = 0x15;
        field_3c.FUN_00539510(id, 1);
        field_20c = 0;
        FUN_004891f0(0);
    }
    FUN_004834c0();
}

// And one by a builder
void Class_00730f90::FUN_0048c550(int id)
{
    leave_order();
    const Type_004589d0 *type = FUN_00458a60(0x20);
    field_3c.FUN_00539510(id, type ? type->field_5 : 3);
    field_204 = 4;
    field_210 = 7;
    field_214 = 0x20;
    field_208 = 0x15;
    field_20c = 0;
    FUN_004891f0(0);
    FUN_004834c0();
}

// Where an order in the queue of the first unit selected goes: looked at
void Class_00730f90::FUN_0048c620(int order)
{
    int index = -1;
    if (!List<ByDeleting>::next_live(field_c[field_1c].field_0, index))
        return;
    Class_0072b6fc *unit = (Class_0072b6fc *)field_c[field_1c].field_0->field_4[0];
    if (!unit || !unit->FUN_00477690()
        || unit->FUN_00477690()->field_8->field_30 != field_8->field_8->field_30
        || (!is_kind(unit, 0xc00101) && !is_kind(unit, 0x20101)))
        return;
    Class_00733594 *vehicle = (Class_00733594 *)unit;
    if (order < 0 || order >= vehicle->field_dc.field_8)
        return;
    const Type_004589d0 *type = FUN_00458a60(vehicle->field_dc.field_4[order]->field_c);
    if (!type)
        return;
    int x, y, layer;
    if (type->field_6 == 3) {
        Class_0072b6fc *target = (Class_0072b6fc *)vehicle->field_dc.field_4[order]->field_24;
        if (!target || !(target->field_4 & 2) || !(target->field_4 & 4)
            || !target->FUN_0054b6c0(field_8->field_8->field_30))
            return;
        target = (Class_0072b6fc *)vehicle->field_dc.field_4[order]->field_24;
        x = high_byte(target->field_24.field_0);
        y = high_byte(target->field_24.field_2);
        layer = target->field_24.field_4 >> 13;
    } else if (type->field_6 >= 4 && type->field_6 <= 6) {
        const Class_0072dd94 *command = vehicle->field_dc.field_4[order];
        x = command->field_10[0];
        y = command->field_10[1];
        layer = command->field_10[2];
    } else
        return;
    show_tile(x, y, layer);
}

// The next click gives a command: at a place of a kind, with marks of its own
#define BEGIN(place)                                                            \
    field_204 = 4;                                                              \
    field_210 = place;                                                          \
    field_214 = command->field_0;                                               \
    field_208 = type->field_8

// A command of the menu chosen, by its place in it: one of the interface's own
// done, one without a target given, and another begun
void Class_00730f90::FUN_0048c900(Type_0047ae00 *command, int index)
{
    if (command->field_0 >= 0x86 && command->field_0 <= 0x119) {
        FUN_00483e00(command->field_0, 1, 0);
        return;
    }
    const Type_004589d0 *type = FUN_00458a60(command->field_0);
    if (!type)
        return;
    leave_order();
    switch (type->field_4) {
    case 0: {
        field_204 = 0;
        field_214 = 2;
        Class_0072dd94 *given = make_command(command->field_0);
        if (type->field_6 == 1) {
            // one that's on or off: turned round
            given->field_10[0] = command->field_8 ? 0 : 0xff;
            FUN_00491770(given, 0);
            if (!(DAT_00a3ea10 & 4))
                field_284 = 0;
        } else {
            if (type->field_6 == 2 && index < field_240.field_8)
                given->field_10[0] = (BYTE)field_240.field_4[index].field_18;
            FUN_00491770(given, 0);
        }
        if (given)
            ((Class_0073d150 *)given)->give_up();
        break;
    }
    case 1:
        field_204 = 2;
        field_208 = type->field_8;
        field_214 = command->field_0;
        break;
    case 2:
        field_204 = 3;
        field_214 = command->field_0;
        field_208 = type->field_8;
        break;
    case 3:
        BEGIN(0);
        field_3c.FUN_00539180(type->field_5, type->field_c, command->field_0);
        break;
    case 4:
        BEGIN(1);
        field_3c.FUN_00539290(type->field_5, command->field_0);
        break;
    case 5:
        BEGIN(1);
        field_3c.FUN_005392d0(type->field_5, command->field_0);
        break;
    case 6: {
        // a builder's: for one alone that can carry more
        Class_0072b6fc *builder = (Class_0072b6fc *)only_selected(this);
        if (builder && is_kind(builder, 0x10101)
            && !((Class_0072c744 *)builder)->FUN_0041ef80()
            && ((Class_0072c744 *)builder)->FUN_0041ea40()) {
            BEGIN(8);
            field_3c.FUN_00539600(builder, type->field_5);
            field_20c = 0;
            FUN_004891f0(0);
            FUN_004834c0();
        }
        break;
    }
    case 7:
        BEGIN(6);
        field_3c.FUN_005394d0(type->field_5, command->field_0);
        break;
    case 8:
        BEGIN(2);
        field_3c.FUN_00539310(type->field_5);
        break;
    case 9:
        BEGIN(3);
        field_3c.FUN_005393b0(type->field_5);
        break;
    case 10:
        BEGIN(4);
        field_3c.FUN_00539450(type->field_5);
        break;
    case 11:
        BEGIN(5);
        field_3c.FUN_00539490(type->field_5);
        break;
    }
    FUN_004834c0();
}
