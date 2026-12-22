// What the keys of a game do (Class_00730f90, src/game.h): each command, by
// its number (0x483e00); the dialogs opened; where the view goes; the groups;
// and what's forgotten of a level.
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
#include "keys.h"
#include "levels.h"
#include "lists.h"
#include "marks.h"
#include "messages.h"
#include "mission.h"
#include "pages.h"
#include "params.h"
#include "part.h"
#include "string.h"
#include "transporter.h"
#include "view.h"
#include "views.h"

#pragma inline_depth(255)

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_00745420;            // 3 and up: no game is shown
extern "C" unsigned DAT_00752078;       // bits: the panels shown
extern "C" int DAT_00745720;            // while the question to start again is shown: what's to
                                        // be done as it closes
extern "C" int DAT_0078145c;            // the research shown last: 1 as the tree, 0 as lists
extern "C" int LSDAT_009f1b1c;          // bits: the dialogs a mission doesn't allow

extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);     // a command's type, or 0
extern "C" int __stdcall FUN_004876f0(Class_0072b6a0 *entries, int kind, int second);
extern "C" int FUN_004679e0();          // the game saved quickly
extern "C" int FUN_00465910();          // the game begun again
extern "C" void __stdcall FUN_005fc100(int camera, Class_0073d150 *object);
extern "C" void __stdcall LS_006072c0(float *x, float *y, float *distance, float *angle,
                                      float *slope, int view);
extern "C" int __stdcall FUN_00404130(int view);    // whether a view shows the surface
extern "C" int __stdcall FUN_00484b70(int a, int view, int b);
extern "C" int __stdcall LS_00485b40(int level, int view, int a);
extern "C" void __stdcall FUN_00652810(int shown);
extern "C" void __stdcall FUN_00652910(int shown);
extern "C" void __stdcall FUN_00652b50(int shown);
extern "C" void FUN_00654250();
extern "C" int __stdcall FUN_005729d0();            // the levels there are, a bit each
extern "C" void FUN_00487250();
extern "C" void FUN_004873d0();
extern "C" void LS_00488190();
extern "C" void LS_00488330();

const int LEVELS = 4;

// --- the pieces -------------------------------------------------------------------

template <class T>
static __forceinline void let_go_shown(T *&slot)
{
    T *gone = slot;
    if (gone)
        gone->give_up();
    slot = 0;
}

// The tip closed and let go of
static __forceinline void close_tip(Class_00730f90 *game)
{
    if (game->field_394 > 0) {
        game->field_394 = 0;
        let_go_shown(game->field_320);
        if (game->field_388 && game->field_388->FUN_00546c50_s3())
            game->field_388->FUN_0063aa60();
        let_go_shown(game->field_388);
    }
}

// Whether a dialog is open
static __forceinline int dialog_open(Class_00730f90 *game)
{
    return game->field_33c && game->field_33c->FUN_00546c50_s3();
}

// A dialog of a class made
template <class T>
static __forceinline T *make(T *(T::*constructor)())
{
    T *dialog = (T *)FUN_006f32e0(sizeof(T));
    return dialog ? (dialog->*constructor)() : 0;
}

// The dialog shown closed and let go of
static __forceinline void close_dialog(Class_00730f90 *game)
{
    game->field_33c->FUN_006278e0(-1);
    let_go_shown(game->field_33c);
}

// Set to a new one, whose reference it takes over
static __forceinline void take_dialog(Class_00730f90 *game, Class_0073b1bc *dialog)
{
    if (game->field_33c)
        game->field_33c->give_up();
    game->field_33c = dialog;
}

static __forceinline int levels_open()
{
    int open = 0;
    for (int i = 0; i < LEVELS; i++)
        if (DAT_00767aac[i])
            open++;
    return open;
}

static __forceinline int other_levels()
{
    for (int i = 1; i < LEVELS; i++)
        if (DAT_00767aac[i])
            return 1;
    return 0;
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    Class_0073c828 *view = current_view();
    if (view)
        return DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_84 == 0;
    return 0;
}

// Whether an object is of a kind
static __forceinline int is_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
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

// And to an object, or the one that holds the unit
static __forceinline void show_object(Class_0073d150 *object)
{
    if (!object)
        return;
    if (is_kind(object, 0x20101))
        object = ((Class_00733594 *)object)->FUN_004c2f70();
    if (!object)
        return;
    const Type_004127b0 *place = &((Class_00730aec *)object)->field_24;
    show_tile(place->field_0 >> 8, place->field_2 >> 8, place->field_4 >> 13);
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

// Whether an object is of the player shown
static __forceinline int is_own(Class_00730f90 *game, Class_0073d150 *object)
{
    return game->field_8->field_8->field_30
        == ((Class_00730aec *)object)->FUN_00477690()->field_8->field_30;
}

// --- a level forgotten ----------------------------------------------------------------

static __forceinline void empty_text(LSType_00715ff0 &to)
{
    LSType_00715ff0 empty;
    empty.init();
    share(to, empty);
    empty.release();
}

static __forceinline void forget_selected(Type_00455890 *list)
{
    if (list->field_0) {
        list->field_0->FUN_0056cee0(0, -1, 1);
        if (list->field_0)
            list->field_0->FUN_00416340(1);
        list->field_0 = 0;
    }
}

void Class_00730f90::FUN_004834d0(int index, int pages)
{
    int i;
    if (pages) {
        field_3c.LS_00539650();
        if (field_344)
            field_344->FUN_004e2a90();
        if (field_348)
            field_348->LS_004ed8e0();
        if (field_34c)
            field_34c->FUN_004eee90();
        if (field_350)
            field_350->LS_004ed8e0();
        if (field_354)
            field_354->FUN_004f1d60();
        if (DAT_00a3d258)
            DAT_00a3d258->FUN_004f2e90();
    }
    if (index == -1) {
        for (i = 0; i < LEVELS; i++) {
            forget_selected(&field_c[i]);
            empty_text(field_2cc[i]);
        }
        empty_text(field_380);
    } else {
        forget_selected(&field_c[index]);
        empty_text(field_2cc[index]);
        empty_text(field_380);
    }

    int left = field_24.field_8;
    for (i = 0; i < left; )
        if (index == -1 || field_24.field_4[i].field_0 == index) {
            Class_0072b384 *group = &field_24.field_4[i].field_4;
            if (group->field_8 > 0) {
                Class_0073d150 **gone = group->field_4;
                for (int count = group->field_8; count; count--, gone++)
                    let_go(*gone);
                group->field_8 = 0;
            }
            left--;
            field_24.field_4[i].field_0 = -1;
        } else
            i++;

    if (index == -1)
        field_e8.FUN_00496850(0, -1, 1);
    else {
        left = field_e8.field_8;
        for (i = 0; i < left; )
            if (((Class_00730aec *)field_e8.field_4[i].field_0)->FUN_00477690()->FUN_004c82c0()
                == index) {
                field_e8.remove_at(i);
                left--;
            } else
                i++;
    }
    close_tip(this);
}

// --- the dialogs ------------------------------------------------------------------------

// The construction dialog, for what's to be built
void Class_00730f90::FUN_00484c40()
{
    if (DAT_00a3ea10 & 4 && !field_86c)
        return;
    if (dialog_open(this)
        && ((field_33c->FUN_00404110() == 10
             && ((Class_00734658 *)field_33c)->FUN_004f83c0())
            || field_33c->FUN_00404110() == 12 || field_33c->FUN_00404110() == 14))
        close_dialog(this);
    if (dialog_open(this))
        return;
    close_tip(this);
    let_go_shown(field_33c);
    Class_00734658 *dialog = make(&Class_00734658::FUN_004f79b0);
    dialog->FUN_004f8210(0, 0);
    take_dialog(this, dialog);
}

// The research, as the tree or as lists, whichever was shown last; with one of
// them open, the other
void Class_00730f90::FUN_00484e20(int item)
{
    if (dialog_open(this) && field_33c->FUN_00404110() == 10)
        close_dialog(this);
    if (!dialog_open(this)) {
        close_tip(this);
        let_go_shown(field_33c);
        if (DAT_0078145c == 0) {
            Class_00734818 *lists = make(&Class_00734818::FUN_0050b520);
            lists->FUN_0050b580(0, 0, item);
            take_dialog(this, lists);
        } else {
            Class_00734a04 *tree = make(&Class_00734a04::FUN_00511500);
            tree->FUN_00511940(0, 0, item);
            take_dialog(this, tree);
        }
    } else if (field_33c->FUN_00404110() == 12) {
        if (((Class_00734818 *)field_33c)->FUN_0050c7c0())
            return;
        close_tip(this);
        int page = ((Class_00734818 *)field_33c)->FUN_0050c7b0();
        close_dialog(this);
        Class_00734a04 *tree = make(&Class_00734a04::FUN_00511500);
        tree->FUN_00511940(1, page, 0);
        take_dialog(this, tree);
    } else if (field_33c->FUN_00404110() == 14) {
        if (((Class_00734a04 *)field_33c)->FUN_00513dd0())
            return;
        close_tip(this);
        int page = ((Class_00734a04 *)field_33c)->FUN_00513db0();
        close_dialog(this);
        Class_00734818 *lists = make(&Class_00734818::FUN_0050b520);
        lists->FUN_0050b580(1, page, 0);
        take_dialog(this, lists);
    }
}

// The construction dialog, for what's built already: the building selected first
void Class_00730f90::FUN_00485360()
{
    if (dialog_open(this)
        && ((field_33c->FUN_00404110() == 10
             && ((Class_00734658 *)field_33c)->FUN_004f83b0())
            || field_33c->FUN_00404110() == 12 || field_33c->FUN_00404110() == 14))
        close_dialog(this);
    if (dialog_open(this))
        return;
    Class_0072c744 *building = (Class_0072c744 *)only_selected(this);
    if (!(building && is_kind(building, 0x10101) && is_own(this, building)
          && building->field_fc != 0x22 && building->FUN_00434710()))
        building = 0;
    close_tip(this);
    let_go_shown(field_33c);
    Class_00734658 *dialog = make(&Class_00734658::FUN_004f79b0);
    dialog->FUN_004f8210(1, building);
    take_dialog(this, dialog);
}

void Class_00730f90::FUN_004855d0()
{
    if (levels_open() >= 2 || other_levels())
        return;
    if (dialog_open(this))
        return;
    close_tip(this);
    let_go_shown(field_33c);
    Class_00734b54 *dialog = make(&Class_00734b54::FUN_00517220);
    dialog->FUN_00517370();
    take_dialog(this, dialog);
}

void Class_00730f90::FUN_00485740()
{
    if (dialog_open(this))
        return;
    if (field_8->field_8->field_28c && field_8->FUN_004c9000() && FUN_0047f640()) {
        close_tip(this);
        let_go_shown(field_33c);
        Class_00734c84 *dialog = make(&Class_00734c84::FUN_00519270);
        dialog->FUN_00519310(0);
        take_dialog(this, dialog);
    }
}

void Class_00730f90::FUN_004858a0()
{
    if (field_8->FUN_004c9000() && levels_open() < 2 && !dialog_open(this)
        && field_8->field_8->field_290) {
        close_tip(this);
        let_go_shown(field_33c);
        Class_00734c84 *dialog = make(&Class_00734c84::FUN_00519270);
        dialog->FUN_00519310(1);
        take_dialog(this, dialog);
    }
}

// --- where the view goes ----------------------------------------------------------------

void Class_00730f90::FUN_00485a20()
{
    Class_0072c744 *building = (Class_0072c744 *)only_selected(this);
    if (building && is_kind(building, 0x10101) && is_own(this, building)
        && (building->FUN_0042ea00() || building->field_fc == 8 || building->field_fc == 0x1d
            || building->field_fc == 0x10 || building->field_fc == 0x19)) {
        Type_004127b0 place(0, 0, 0);
        building->FUN_004346e0(&place);
        show_tile(place.field_0, place.field_2, place.field_4);
    }
}

// The one before in the three last places
static __forceinline int before(int index)
{
    return index > 0 ? index - 1 : 2;
}

void Class_00730f90::FUN_00485c70()
{
    Class_00733b90 *part = field_8;
    int last = before(part->field_8->field_198);
    if (part->field_8->field_178[last].field_4 == 0xffff)
        return;
    Type_004127b0 place(part->field_8->field_178[last].field_0,
                        part->field_8->field_178[last].field_2,
                        part->field_8->field_178[last].field_4);
    if (place.field_0 == field_298.field_0 && place.field_2 == field_298.field_2
        && place.field_4 == field_298.field_4) {
        // the last one again: the one before the one shown
        if (field_2a0 < 0)
            field_2a0 = before(part->field_8->field_198);
        else
            field_2a0 = before(field_2a0);
        if (part->field_8->field_178[field_2a0].field_4 != 0xffff)
            place.copy(part->field_8->field_178[field_2a0]);
        else
            for (int i = 0; i < 3; i++) {
                field_2a0 = before(field_2a0);
                if (part->field_8->field_178[field_2a0].field_4 != 0xffff) {
                    place.copy(part->field_8->field_178[field_2a0]);
                    break;
                }
            }
    } else {
        field_2a0 = before(part->field_8->field_198);
        field_298.copy(place);
    }
    if (place.field_4 == 0xffff)
        return;
    int x = place.field_0 >> 8;
    int y = place.field_2 >> 8;
    Class_0073a940 *level = FUN_00469320(x, y);
    if (!level)
        return;
    if (level != field_8->FUN_004c82b0() && current_view())
        FUN_00654380(level, current_view(), 0);
    show_tile(x, y, place.field_4 >> 13);
}

void Class_00730f90::FUN_00485f70()
{
    Class_0073c828 *view = current_view();
    if (DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_c0) {
        view = current_view();
        FUN_005fc100(view->field_20[view->field_1c]->field_8, 0);
        return;
    }
    int index = -1;
    if (List<Inline>::next_live(field_c[field_1c].field_0, index)) {
        Class_0073d150 *object = field_c[field_1c].field_0->field_4[0];
        if (!is_kind(object, 0x10101) && !is_kind(object, 0x4040101)) {
            view = current_view();
            FUN_005fc100(view->field_20[view->field_1c]->field_8, object);
        }
    }
}

void Class_00730f90::FUN_0048b330(Class_0073d150 *object)
{
    show_object(object);
}

void Class_00730f90::FUN_0048b4b0(int x, int y, int layer)
{
    show_tile(x, y, layer);
}

static __forceinline void construct_elements(LSType_00488a20 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        ::new ((void *)elements) LSType_00488a20;
}

void Class_00730f90::LS_00488a20(int number)
{
    float x, y, distance, angle, slope;
    LS_006072c0(&x, &y, &distance, &angle, &slope, -1);
    WORD left = (WORD)x;
    WORD top = (WORD)y;
    Type_004127b0 place(left, top, !view_surface());
    if (number >= field_258.field_8)
        array_set_size(&field_258, number + 1);
    LSType_00488a20 *to = &field_258.field_4[number];
    to->field_0 = 1;
    to->field_4.copy(place);
    to->field_c = distance;
    to->field_10 = angle;
    to->field_14 = slope;
}

void Class_00730f90::LS_00488d00(int number)
{
    if (number < 0 || number >= field_258.field_8)
        return;
    LSType_00488a20 *kept = &field_258.field_4[number];
    if (!kept->field_0)
        return;
    Class_0073a940 *level = FUN_00469320(kept->field_4.field_0, kept->field_4.field_2);
    if (!level)
        return;
    if (level != field_8->FUN_004c82b0() && current_view())
        FUN_00654380(level, current_view(), 0);
    if (field_258.field_4[number].field_4.field_4 != !view_surface()) {
        int surface = view_surface();
        if (current_view())
            FUN_006544c0(!surface, current_view(), 0);
    }
    kept = &field_258.field_4[number];
    FUN_005fc1e0(kept->field_4.field_0, kept->field_4.field_2, kept->field_c, kept->field_10,
                 kept->field_14, -1);
}

void Class_00730f90::LS_00488e90()
{
    Class_00733c50 **units = field_8->FUN_004cd390();
    if (!List<Inline>::next_live(*units, field_26c[field_1c])) {
        field_26c[field_1c] = -1;
        if (!List<Inline>::next_live(*units, field_26c[field_1c]))
            return;
    }
    Class_0073d150 *unit = (*units)->field_4[field_26c[field_1c]];
    if (unit && unit->field_4 & 2
        && ((Class_00730aec *)unit)->FUN_00477690()->FUN_004c82b0() == field_8->FUN_004c82b0())
        show_object(unit);
}

void Class_00730f90::LS_004891d0()
{
    int index = -1;
    while (List<Inline>::next_live(field_c[field_1c].field_0, index)) {
        Class_0073d150 *object = field_c[field_1c].field_0->field_4[index];
        if (is_kind(object, 0x40c00101)) {
            LSClass_00754f10 *transporter = (LSClass_00754f10 *)object;
            if (transporter->LS_005522c0()) {
                Type_004127b0 place(0, 0, 0);
                transporter->LS_005522d0(&place);
                show_tile(place.field_0, place.field_2, place.field_4);
                return;
            }
        }
    }
}

void Class_00730f90::LS_00489400()
{
    int index = -1;
    while (List<Inline>::next_live(field_c[field_1c].field_0, index)) {
        Class_0073d150 *object = field_c[field_1c].field_0->field_4[index];
        if (is_kind(object, 0x40c00101)) {
            LSClass_00754f10 *transporter = (LSClass_00754f10 *)object;
            if (transporter->LS_00552300()) {
                Type_004127b0 place(0, 0, 0);
                transporter->LS_00552310(&place);
                show_tile(place.field_0, place.field_2, place.field_4);
                return;
            }
        }
    }
}

// --- the groups ---------------------------------------------------------------------------

static __forceinline void construct_elements(Type_004957c0 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->field_4.FUN_00486b20();
            elements->field_0 = -1;
        }
}

static __forceinline void destruct_elements(Type_004957c0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00497350(0);
}

void Class_00730f90::FUN_00486720(int group)
{
    if (FUN_00490300(group))
        return;
    field_c[field_1c].FUN_00495e80();
    if (!field_c[field_1c].field_0)
        return;
    int index = -1;
    field_c[field_1c].FUN_00455890(&index);
    Class_00730aec *object = (Class_00730aec *)field_c[field_1c].field_0->field_4[index];
    if (!object->FUN_00477690() || !is_own(this, object))
        return;
    if (group >= field_24.field_8)
        array_set_size(&field_24, group + 1);
    field_24.field_4[group].field_0 = field_1c;
    Class_0072b384 *selected = (Class_0072b384 *)field_c[field_1c].field_0;
    if (selected) {
        Class_0072b384 *to = &field_24.field_4[group].field_4;
        to->FUN_0056cee0(selected->field_8, -1, 1);
        Class_0073d150 **slot = to->field_4;
        Class_0073d150 **from = selected->field_4;
        for (int count = selected->field_8; count; count--, slot++, from++) {
            Class_0073d150 *old = *slot;
            *slot = *from;
            if (*slot)
                (*slot)->field_8++;
            if (old)
                old->give_up();
        }
    } else {
        Class_0072b384 *to = &field_24.field_4[group].field_4;
        if (to->field_8 > 0) {
            Class_0073d150 **gone = to->field_4;
            for (int count = to->field_8; count; count--, gone++)
                let_go(*gone);
            to->field_8 = 0;
        }
    }
    field_38 = group - 0x10000;
}

void Class_00730f90::FUN_00486b40(int group)
{
    if (group >= field_24.field_8)
        return;
    if (field_24.field_4[group].field_0 == -1 || field_24.field_4[group].field_4.field_8 == 0)
        return;
    // a flying one alone may have gone to another level
    if (is_kind(field_24.field_4[group].field_4.field_4[0], 0x4040101)) {
        Class_00730aec *first = (Class_00730aec *)field_24.field_4[group].field_4.field_4[0];
        if (!(first->field_4 & 4))
            return;
        if (first->FUN_00477690()->FUN_004c82c0() != field_24.field_4[group].field_0)
            field_24.field_4[group].field_0
                = ((Class_00730aec *)field_24.field_4[group].field_4.field_4[0])
                      ->FUN_00477690()->FUN_004c82c0();
    }
    int elsewhere = 0;
    if (field_24.field_4[group].field_0 != field_1c) {
        Class_0073a940 *level = DAT_00767aac[field_24.field_4[group].field_0];
        if (!level || !current_view() || !FUN_00654380(level, current_view(), 0))
            return;
        elsewhere = 1;
    }
    if ((field_38 & 0xffff) != group) {
        int count = field_24.field_4[group].field_4.field_8;
        FUN_00489e10(0);
        FUN_00480330(0);
        for (int i = 0; i < count; i++)
            if (((Class_00730aec *)field_24.field_4[group].field_4.field_4[i])->FUN_00477690()
                == field_8)
                FUN_0047fed0((Class_0072b6fc *)field_24.field_4[group].field_4.field_4[i], 1,
                             field_1c);
        FUN_00489f80(1, 0, 0);
        if (!elsewhere) {
            field_38 = group - 0x10000;
            return;
        }
    }
    show_object(field_24.field_4[group].field_4.field_4[0]);
    field_38 = group - 0x10000;
}

// --- a building chosen to be put somewhere ----------------------------------------------------

void Class_00730f90::FUN_00487550(int kind, int second)
{
    if (field_8->field_8->field_2c == 3) {
        if (field_348) {
            Class_0072b6a0 *entries = (Class_0072b6a0 *)&field_348->field_25c;
            int index = FUN_004876f0(entries, kind, second);
            if (index != -1)
                FUN_0048c410(field_348->field_25c.field_4[index]);
        }
        return;
    }
    if (!DAT_00a3d258 || DAT_00a3d258->field_90 != 1 || !DAT_00a3d258->field_94)
        return;
    Class_0073b520 *tabs = DAT_00a3d258->field_94;
    for (int i = 0;; i++) {
        Class_0073b1bc *page = i < tabs->field_68.field_8 ? tabs->field_68.field_4[i] : 0;
        if (!page)
            return;
        if (page->FUN_00404110() != 9)
            continue;
        Class_00734550 *buildings = (Class_00734550 *)page;
        int index = FUN_004876f0((Class_0072b6a0 *)&buildings->field_260, kind, second);
        if (index != -1) {
            int entry = buildings->field_260.field_4[index];
            field_218 = 0;
            field_21c = 0;
            if (field_204 == 1) {
                field_224 = -1;
                field_228 = -1;
                field_3c.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            } else if (field_204 == 4)
                field_3c.FUN_0053b500();
            const Type_004589d0 *type = FUN_00458a60(0x20);
            field_3c.FUN_00539510(entry, type ? type->field_5 : 3);
            field_204 = 4;
            field_210 = 7;
            field_214 = 0x20;
            field_208 = 0x15;
            field_20c = 0;
            FUN_004891f0(0);
            FUN_004834c0();
            return;
        }
    }
}

// --- the question to start again ------------------------------------------------------------------

extern "C" int __stdcall FUN_006299b0(Class_0073b1bc *window, unsigned message, int id, int param);

// Its procedure: as it closes after yes, the game begins again
extern "C" int __stdcall FUN_004877d0(Class_0073b1bc *window, unsigned message, int id, int param)
{
    switch (message) {
    case 0:
        DAT_00745720 = id;
        break;
    case 1:
        DAT_00745720 = 7;
        break;
    case 2:
        if (DAT_00745720 == 6) {
            DAT_00745720 = 7;
            if (DAT_00767a68)
                FUN_00465910();
        }
        break;
    }
    return FUN_006299b0(window, message, id, param);
}

extern "C" LSType_00715ff0 DAT_0076c124;
extern "C" LSType_00715ff0 DAT_0076c128;
extern "C" LSType_00715ff0 DAT_0076c12c;
extern "C" BYTE DAT_0076c130;
extern "C" void FUN_00487a30();
extern "C" void FUN_00487a60();
extern "C" void FUN_00487a90();

extern "C" void FUN_00487870()
{
    if (DAT_00a3ea10 & 4)
        return;
    LSType_00715ff0 text;
    text.init();
    if (DAT_00745420 == 1 || (DAT_00745420 == 0 && levels_open() == 1)) {
        START_STATIC(DAT_0076c12c, DAT_0076c130, 1, FUN_00487a90)
        if (DAT_0076c12c.field_0->field_8 == 0)
            look_up_text(&DAT_0076c12c, "translateRestartGameSingleMessage");
        share(text, DAT_0076c12c);
    } else if (!DAT_00767aac[0]) {
        START_STATIC(DAT_0076c124, DAT_0076c130, 4, FUN_00487a30)
        if (DAT_0076c124.field_0->field_8 == 0)
            look_up_text(&DAT_0076c124, "translateRestartBaseMessage");
        share(text, DAT_0076c124);
    } else {
        START_STATIC(DAT_0076c128, DAT_0076c130, 2, FUN_00487a60)
        if (DAT_0076c128.field_0->field_8 == 0)
            look_up_text(&DAT_0076c128, "translateRestartMissionMessage");
        share(text, DAT_0076c128);
    }
    FUN_006279d0(text.field_0->field_c, 0x1004, FUN_004877d0, 0, 0, 0, 0);
    text.release();
}

// --- a command, by its number ----------------------------------------------------------------------

extern "C" LSType_00715ff0 DAT_0076c154;
extern "C" BYTE DAT_0076c158;
extern "C" void FUN_00484c10();

// DirectInput's keys, by DAT_00a3d420's place
const int KEY_CONTROL = 0x1d;
const int KEY_CONTROL_RIGHT = 0x9d;
const int KEY_ALT = 0x38;
const int KEY_ALT_RIGHT = 0xb8;

static __forceinline int key_down(int key)
{
    return DAT_00a3d420[key] & 0x80;
}

// How what's selected changes: 1 with control, 2 with alt, or 0
static __forceinline BYTE keys_down()
{
    if (key_down(KEY_CONTROL) || key_down(KEY_CONTROL_RIGHT))
        return 1;
    if (key_down(KEY_ALT) || key_down(KEY_ALT_RIGHT))
        return 2;
    return 0;
}

static __forceinline void select_all(Class_00730f90 *game, BYTE by)
{
    BYTE how = keys_down();
    game->FUN_00489e10(0);
    game->FUN_004814f0(by, how, 0);
    game->FUN_00489f80(1, 0, 0);
}

// The first level whose part is of a kind, or as many as there's room for
static __forceinline int level_of_kind(Class_00730f90 *game, int kind)
{
    int i;
    for (i = 0; i < LEVELS; i++)
        if (game->field_8->field_8->FUN_0046ded0(i)
            && game->field_8->field_8->FUN_0046ded0(i)->field_24 == kind)
            break;
    return i;
}

static __forceinline void show_level(int level)
{
    if (level < LEVELS && DAT_00767aac[level] && FUN_005729d0() & 1 << level)
        LS_00485b40(level, -1, 0);
}

void Class_00730f90::FUN_00483e00(int command, int pressed, int a)
{
    switch (command) {
    case 0x86:
        field_3c.FUN_0053b390();
        return;
    case 0x87:
        if (!dialog_open(this) && FUN_0048d520()) {
            FUN_00483400();
            if (field_33c)
                field_33c->FUN_00462c20();
            field_33c = 0;
            Class_00734abc *dialog = make(&Class_00734abc::FUN_00516d10);
            dialog->FUN_00516d90();
            if (field_33c)
                field_33c->FUN_00462c20();
            field_33c = dialog;
        }
        return;
    case 0x88:
        if ((!(DAT_00a3ea10 & 4) || field_86c) && !dialog_open(this) && FUN_0047f640()) {
            FUN_00483400();
            if (field_33c)
                field_33c->FUN_00462c20();
            field_33c = 0;
            Class_00734fbc *dialog = make(&Class_00734fbc::FUN_005234d0);
            dialog->FUN_00523550();
            if (field_33c)
                field_33c->FUN_00462c20();
            field_33c = dialog;
        }
        return;
    case 0x89:
        LS_004891d0();
        return;
    case 0x8a:
        LS_00489400();
        return;
    case 0x95:
    case 0x96:
        if (!(DAT_00a3ea10 & 4) && !dialog_open(this)) {
            FUN_00483400();
            Class_00734f14 *dialog = FUN_00520950(command == 0x96, -1, 0);
            if (field_33c)
                field_33c->FUN_00462c20();
            field_33c = dialog;
        }
        return;
    case 0x97:
        if (!(DAT_00a3ea10 & 4) && FUN_004679e0()) {
            START_STATIC(DAT_0076c154, DAT_0076c158, 1, FUN_00484c10)
            if (DAT_0076c154.field_0->field_8 == 0)
                look_up_text(&DAT_0076c154, "translateConsoleQuickSaveMessage");
            FUN_006595b0(DAT_0076c154.field_0->field_c);
        }
        return;
    case 0x98:
        if (!(LSDAT_009f1b1c & 2))
            FUN_00484c40();
        return;
    case 0x99:
        if (!(LSDAT_009f1b1c & 1))
            FUN_00484e20(a);
        return;
    case 0x9a:
        if (!(LSDAT_009f1b1c & 4))
            FUN_00485360();
        return;
    case 0x9b:
        FUN_004855d0();
        return;
    case 0x9c:
        FUN_00485740();
        return;
    case 0x9d:
        FUN_004858a0();
        return;
    case 0x9e:
        FUN_00485a20();
        return;
    case 0x9f: {
        Class_0072c744 *building = (Class_0072c744 *)FUN_0047edd0();
        if (building && is_kind(building, 0x10101) && building->field_fc == 0x10
            && building->FUN_00430d00()) {
            Type_004127b0 place(0, 0, 0);
            Class_0072c744 *other = building->FUN_00430d00();
            if (other) {
                Type_004127b0 tile(0, 0, 0);
                Type_004127b0 found(0, 0, 0);
                tile.FUN_0042cb30(&other->field_24);
                tile.field_4 >>= 13;
                tile.field_0 = tile.field_0 >> 8;
                tile.field_2 = tile.field_2 >> 8;
                found.FUN_0042cb30(&tile);
                place.FUN_00413220(&found);
                FUN_0048b4b0(place.field_0, place.field_2, place.field_4);
            }
        }
        return;
    }
    case 0xa0:
        field_3c.FUN_0053dc90();
        return;
    case 0xa1:
        field_3c.FUN_0053e6f0();
        return;
    case 0xa2:
        field_3c.FUN_0053e7d0();
        return;
    case 0xa3:
        field_3c.FUN_0053e480();
        return;
    case 0xa4:
        FUN_00485c70();
        return;
    case 0xa5:
        FUN_00485f70();
        return;
    case 0xa6: {
        int index = -1;
        if (field_c[field_1c].FUN_00455890(&index))
            FUN_0048b330(field_c[field_1c].field_0->field_4[index]);
        return;
    }
    case 0xa7:
        FUN_005fc1e0(-1, -1, -1, 0, -1, -1);
        return;
    case 0xa8:
        FUN_00486110();
        return;
    case 0xa9:
        FUN_004862a0();
        return;
    case 0xaa:
        FUN_004863b0();
        return;
    case 0xab:
        FUN_004864c0();
        return;
    case 0xaf:
        if (field_28c) {
            FUN_00489c30();
            field_28c = 0;
            if (field_344)
                field_344->FUN_004e2ae0(0);
        } else if (FUN_0047f640()) {
            FUN_00489bd0();
            field_28c = 1;
            if (field_344)
                field_344->FUN_004e2ae0(1);
        }
        return;
    case 0xb0:
        if (!pressed) {
            if (field_28c) {
                FUN_00489cf0();
                field_28c = 0;
                if (field_344)
                    field_344->FUN_004e2b20(0);
            }
        } else if (FUN_0047f640()) {
            FUN_00489c90();
            field_28c = 2;
            if (field_344)
                field_344->FUN_004e2b20(1);
        }
        return;
    case 0xb1:
        if (field_28c) {
            FUN_00489d50();
            if (field_344) {
                field_344->FUN_004e2b20(0);
                field_344->FUN_004e2ae0(0);
            }
            field_28c = 0;
        }
        return;
    case 0xb2:
        FUN_00489db0();
        if (field_344) {
            field_344->FUN_004e2b20(0);
            field_344->FUN_004e2ae0(0);
        }
        field_28c = 0;
        return;
    case 0xb3: case 0xb4: case 0xb5: case 0xb6: case 0xb7:
    case 0xb8: case 0xb9: case 0xba: case 0xbb: case 0xbc:
        FUN_00486720(command - 0xb3);
        return;
    case 0xbd: case 0xbe: case 0xbf: case 0xc0: case 0xc1:
    case 0xc2: case 0xc3: case 0xc4: case 0xc5: case 0xc6:
        FUN_00486b40(command - 0xbd);
        return;
    case 0xc7: case 0xc8: case 0xc9: case 0xca: case 0xcb:
    case 0xcc: case 0xcd: case 0xce: case 0xcf: case 0xd0: {
        int index = command - 0xc7;
        if ((short)(field_38 >> 16) == index)
            FUN_0048c1b0(index);
        else
            FUN_0048c030(index, 0, 0);
        field_38 = (index << 16) + 0xffff;
        return;
    }
    case 0xd1:
        select_all(this, 0);
        return;
    case 0xd2:
        select_all(this, 2);
        return;
    case 0xd3:
        select_all(this, 1);
        return;
    case 0xd4:
        select_all(this, 3);
        return;
    case 0xd5:
        select_all(this, 4);
        return;
    case 0xd6:
        FUN_00652810(~DAT_00752078 >> 6 & 1);
        return;
    case 0xd7:
        FUN_00652910(~DAT_00752078 >> 4 & 1);
        return;
    case 0xd8:
        FUN_00484b70(!FUN_00404130(-1), -1, 0);
        return;
    case 0xd9:
        FUN_00654250();
        return;
    case 0xda:
        show_level(level_of_kind(this, 0));
        return;
    case 0xdb:
        show_level(level_of_kind(this, 1));
        return;
    case 0xdc:
        show_level(level_of_kind(this, 2));
        return;
    case 0xdd: {
        int found = 0;
        int i;
        for (i = 0; i < LEVELS; i++)
            if (field_8->field_8->FUN_0046ded0(i)
                && field_8->field_8->FUN_0046ded0(i)->field_24 == 2) {
                if (found == 1)
                    break;
                found++;
            }
        show_level(i);
        return;
    }
    case 0xde:
        FUN_00652b50(~DAT_00752078 >> 7 & 1);
        return;
    case 0xdf:
        if (field_344 && DAT_00752078 & 0x10)
            FUN_0048ba70(field_358[0]);
        return;
    case 0xe0:
        if (field_348 && DAT_00752078 & 0x10)
            FUN_0048ba70(field_358[1]);
        return;
    case 0xe1:
        LS_00487cb0();
        return;
    case 0xe2:
        LS_00487cd0();
        return;
    case 0xe3:
        LS_00487cf0();
        return;
    case 0xe4:
        FUN_00486e40();
        return;
    case 0xe5:
        FUN_00486f30();
        return;
    case 0xe6:
        FUN_00487250();
        return;
    case 0xe7:
        FUN_004873d0();
        return;
    case 0xe8:
        LS_00488190();
        return;
    case 0xe9:
        LS_00488330();
        return;
    case 0xeb:
        LS_00488e90();
        return;
    case 0xec: case 0xed: case 0xee: case 0xef: case 0xf0:
    case 0xf1: case 0xf2: case 0xf3: case 0xf4: case 0xf5:
        LS_00488a20(command - 0xec);
        return;
    case 0xf6: case 0xf7: case 0xf8: case 0xf9: case 0xfa:
    case 0xfb: case 0xfc: case 0xfd: case 0xfe: case 0xff:
        LS_00488d00(command - 0xf6);
        return;
    // a building by its kind
    case 0x100:
        FUN_00487550(1, 0);
        return;
    case 0x101:
        FUN_00487550(3, 0);
        return;
    case 0x102:
        FUN_00487550(4, 0);
        return;
    case 0x103:
        FUN_00487550(5, 0);
        return;
    case 0x104:
        FUN_00487550(6, 0);
        return;
    case 0x105:
        FUN_00487550(7, 0);
        return;
    case 0x106:
        FUN_00487550(8, 0);
        return;
    case 0x107:
        FUN_00487550(9, 0);
        return;
    case 0x108:
        FUN_00487550(10, 0);
        return;
    case 0x109:
        FUN_00487550(0xb, 0);
        return;
    case 0x10a:
        FUN_00487550(0xc, 0);
        return;
    case 0x10b:
        FUN_00487550(0xd, 0);
        return;
    case 0x10c:
        FUN_00487550(0xe, 0);
        return;
    case 0x10d:
        FUN_00487550(0xf, 0);
        return;
    case 0x10e:
        FUN_00487550(0x10, 0);
        return;
    case 0x10f:
        FUN_00487550(0x11, 0);
        return;
    case 0x110:
        FUN_00487550(0x12, 0);
        return;
    case 0x111:
        FUN_00487550(0x13, 0);
        return;
    case 0x112:
        FUN_00487550(0x18, 0);
        return;
    case 0x113:
        FUN_00487550(0x19, 0);
        return;
    case 0x114:
        FUN_00487550(0x1d, 0);
        return;
    case 0x115:
        FUN_00487550(0x1e, 0);
        return;
    case 0x116:
        FUN_00487550(0, 0);
        return;
    case 0x117:
        FUN_00487550(0, 1);
        return;
    case 0x118:
        FUN_00487550(0, 2);
        return;
    case 0x119:
        FUN_00487550(0x1b, 0);
        return;
    }
}
