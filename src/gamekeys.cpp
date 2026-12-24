// What the keys of a game do (GameInterface, src/game.h): each command, by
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

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_game_state;            // 3 and up: no game is shown
extern "C" unsigned g_panels_shown;     // bits: the panels shown
extern "C" int DAT_00745720;            // while the question to start again is shown: what's to
                                        // be done as it closes
extern "C" int DAT_0078145c;            // the research shown last: 1 as the tree, 0 as lists

extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's type, or 0
extern "C" int __stdcall FUN_004876f0(NumberArray *entries, int kind, int second);
extern "C" int FUN_004679e0();          // the game saved quickly
extern "C" int FUN_00465910();          // the game begun again
extern "C" void __stdcall FUN_005fc100(int camera, CountedObject *object);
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
static __forceinline void close_tip(GameInterface *game)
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
static __forceinline int dialog_open(GameInterface *game)
{
    return game->dialog && game->dialog->FUN_00546c50_s3();
}

// A dialog of a class made
template <class T>
static __forceinline T *make(T *(T::*constructor)())
{
    T *dialog = (T *)allocate_cleared(sizeof(T));
    return dialog ? (dialog->*constructor)() : 0;
}

// The dialog shown closed and let go of
static __forceinline void close_dialog(GameInterface *game)
{
    game->dialog->close(-1);
    let_go_shown(game->dialog);
}

// Set to a new one, whose reference it takes over
static __forceinline void take_dialog(GameInterface *game, Dialog *dialog)
{
    if (game->dialog)
        game->dialog->give_up();
    game->dialog = dialog;
}

static __forceinline int levels_open()
{
    int open = 0;
    for (int i = 0; i < LEVELS; i++)
        if (g_levels[i])
            open++;
    return open;
}

static __forceinline int other_levels()
{
    for (int i = 1; i < LEVELS; i++)
        if (g_levels[i])
            return 1;
    return 0;
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_84 == 0;
    return 0;
}

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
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

// And to an object, or the one that holds the unit
static __forceinline void show_object(CountedObject *object)
{
    if (!object)
        return;
    if (is_kind(object, 0x20101))
        object = ((UnitList *)object)->FUN_004c2f70();
    if (!object)
        return;
    const Position *place = &((MapObject *)object)->position;
    show_tile(place->x >> 8, place->y >> 8, place->z >> 13);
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

// Whether an object is of the player shown
static __forceinline int is_own(GameInterface *game, CountedObject *object)
{
    return game->part->player->player_bit
        == ((MapObject *)object)->player_part()->player->player_bit;
}

// --- a level forgotten ----------------------------------------------------------------

static __forceinline void empty_text(WideText &to)
{
    WideText empty;
    empty.init();
    share(to, empty);
    empty.release();
}

static __forceinline void forget_selected(ListSlot *list)
{
    if (list->array) {
        list->array->FUN_0056cee0(0, -1, 1);
        if (list->array)
            list->array->deleting_destructor(1);
        list->array = 0;
    }
}

void GameInterface::FUN_004834d0(int index, int pages)
{
    int i;
    if (pages) {
        order_marks.FUN_00538a60();
        if (selection_page)
            selection_page->FUN_004e2a90();
        if (field_348)
            field_348->LS_004ed8e0();
        if (field_34c)
            field_34c->FUN_004eee90();
        if (field_350)
            field_350->LS_004ed8e0();
        if (field_354)
            field_354->FUN_004f1d60();
        if (g_production_panel)
            g_production_panel->FUN_004f2e90();
    }
    if (index == -1) {
        for (i = 0; i < LEVELS; i++) {
            forget_selected(&selected[i]);
            empty_text(field_2cc[i]);
        }
        empty_text(field_380);
    } else {
        forget_selected(&selected[index]);
        empty_text(field_2cc[index]);
        empty_text(field_380);
    }

    int left = groups.count;
    for (i = 0; i < left; )
        if (index == -1 || groups.elements[i].field_0 == index) {
            OrderArray *group = &groups.elements[i].objects;
            if (group->count > 0) {
                CountedObject **gone = group->elements;
                for (int count = group->count; count; count--, gone++)
                    let_go(*gone);
                group->count = 0;
            }
            left--;
            groups.elements[i].field_0 = -1;
        } else
            i++;

    if (index == -1)
        field_e8.FUN_00496850(0, -1, 1);
    else {
        left = field_e8.count;
        for (i = 0; i < left; )
            if (((MapObject *)field_e8.elements[i].field_0)->player_part()->get_level_index()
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
void GameInterface::FUN_00484c40()
{
    if (g_turn_flags & 4 && !field_86c)
        return;
    if (dialog_open(this)
        && ((dialog->class_bits() == 10
             && ((ConstructionDialog *)dialog)->FUN_004f83c0())
            || dialog->class_bits() == 12 || dialog->class_bits() == 14))
        close_dialog(this);
    if (dialog_open(this))
        return;
    close_tip(this);
    let_go_shown(dialog);
    ConstructionDialog *dialog = make(&ConstructionDialog::construct);
    dialog->FUN_004f8210(0, 0);
    take_dialog(this, dialog);
}

// The research, as the tree or as lists, whichever was shown last; with one of
// them open, the other
void GameInterface::FUN_00484e20(int item)
{
    if (dialog_open(this) && dialog->class_bits() == 10)
        close_dialog(this);
    if (!dialog_open(this)) {
        BOOL no_tree = DAT_0078145c == 0;
        close_tip(this);
        let_go_shown(dialog);
        if (no_tree) {
            Class_00734818 *lists = make(&Class_00734818::construct);
            lists->FUN_0050b580(0, 0, item);
            take_dialog(this, lists);
        } else {
            ResearchTree *tree = make(&ResearchTree::construct);
            tree->FUN_00511940(0, 0, item);
            take_dialog(this, tree);
        }
    } else if (dialog->class_bits() == 12) {
        if (((Class_00734818 *)dialog)->FUN_0050c7c0())
            return;
        close_tip(this);
        int page = ((Class_00734818 *)dialog)->FUN_0050c7b0();
        close_dialog(this);
        ResearchTree *tree = make(&ResearchTree::construct);
        tree->FUN_00511940(1, page, 0);
        take_dialog(this, tree);
    } else if (dialog->class_bits() == 14) {
        if (((ResearchTree *)dialog)->FUN_00513dd0())
            return;
        close_tip(this);
        int page = ((ResearchTree *)dialog)->FUN_00513db0();
        close_dialog(this);
        Class_00734818 *lists = make(&Class_00734818::construct);
        lists->FUN_0050b580(1, page, 0);
        take_dialog(this, lists);
    }
}

// The construction dialog, for what's built already: the building selected first
void GameInterface::FUN_00485360()
{
    if (dialog_open(this)
        && ((dialog->class_bits() == 10
             && ((ConstructionDialog *)dialog)->FUN_004f83b0())
            || dialog->class_bits() == 12 || dialog->class_bits() == 14))
        close_dialog(this);
    if (dialog_open(this))
        return;
    Building *building = (Building *)only_selected(this);
    if (!(building && is_kind(building, 0x10101) && is_own(this, building)
          && building->building_kind != 0x22 && building->FUN_00434710()))
        building = 0;
    close_tip(this);
    let_go_shown(dialog);
    ConstructionDialog *dialog = make(&ConstructionDialog::construct);
    dialog->FUN_004f8210(1, building);
    take_dialog(this, dialog);
}

void GameInterface::FUN_004855d0()
{
    if (levels_open() >= 2 || other_levels())
        return;
    if (dialog_open(this))
        return;
    close_tip(this);
    let_go_shown(dialog);
    Class_00734b54 *dialog = make(&Class_00734b54::construct);
    dialog->FUN_00517370();
    take_dialog(this, dialog);
}

void GameInterface::FUN_00485740()
{
    if (dialog_open(this))
        return;
    if (part->player->field_28c && part->FUN_004c9000() && FUN_0047f640()) {
        close_tip(this);
        let_go_shown(dialog);
        Class_00734c84 *dialog = make(&Class_00734c84::construct);
        dialog->FUN_00519310(0);
        take_dialog(this, dialog);
    }
}

void GameInterface::FUN_004858a0()
{
    if (part->FUN_004c9000() && levels_open() < 2 && !dialog_open(this)
        && part->player->field_290) {
        close_tip(this);
        let_go_shown(dialog);
        Class_00734c84 *dialog = make(&Class_00734c84::construct);
        dialog->FUN_00519310(1);
        take_dialog(this, dialog);
    }
}

// --- where the view goes ----------------------------------------------------------------

void GameInterface::FUN_00485a20()
{
    Building *building = (Building *)only_selected(this);
    if (building && is_kind(building, 0x10101) && is_own(this, building)
        && (building->FUN_0042ea00() || building->building_kind == 8 || building->building_kind == 0x1d
            || building->building_kind == 0x10 || building->building_kind == 0x19)) {
        Position place(0, 0, 0);
        building->FUN_004346e0(&place);
        show_tile(place.x, place.y, place.z);
    }
}

// The one before in the three last places
static __forceinline int before(int index)
{
    return index > 0 ? index - 1 : 2;
}

void GameInterface::FUN_00485c70()
{
    PlayerPart *part = this->part;
    int last = before(part->player->field_198);
    if (part->player->field_178[last].z == 0xffff)
        return;
    Position place(part->player->field_178[last].x,
                   part->player->field_178[last].y,
                   part->player->field_178[last].z);
    if (place.x == field_298.x && place.y == field_298.y
        && place.z == field_298.z) {
        // the last one again: the one before the one shown
        if (field_2a0 < 0)
            field_2a0 = before(part->player->field_198);
        else
            field_2a0 = before(field_2a0);
        if (part->player->field_178[field_2a0].z != 0xffff)
            place.copy(part->player->field_178[field_2a0]);
        else
            for (int i = 0; i < 3; i++) {
                field_2a0 = before(field_2a0);
                if (part->player->field_178[field_2a0].z != 0xffff) {
                    place.copy(part->player->field_178[field_2a0]);
                    break;
                }
            }
    } else {
        field_2a0 = before(part->player->field_198);
        field_298.copy(place);
    }
    if (place.z == 0xffff)
        return;
    int x = place.x >> 8;
    int y = place.y >> 8;
    Level *level = FUN_00469320(x, y);
    if (!level)
        return;
    if (level != this->part->get_level() && current_view())
        bring_view_to(level, current_view(), 0);
    show_tile(x, y, place.z >> 13);
}

void GameInterface::FUN_00485f70()
{
    View *view = current_view();
    if (g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_c0) {
        view = current_view();
        FUN_005fc100(view->cameras[view->camera_index]->record_index, 0);
        return;
    }
    int index = -1;
    if (List<Inline>::next_live(selected[level_index].array, index)) {
        CountedObject *object = selected[level_index].array->elements[0];
        if (!is_kind(object, 0x10101) && !is_kind(object, 0x4040101)) {
            view = current_view();
            FUN_005fc100(view->cameras[view->camera_index]->record_index, object);
        }
    }
}

void GameInterface::FUN_0048b330(CountedObject *object)
{
    show_object(object);
}

void GameInterface::FUN_0048b4b0(int x, int y, int layer)
{
    show_tile(x, y, layer);
}

static __forceinline void construct_elements(LSType_00488a20 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        ::new ((void *)elements) LSType_00488a20;
}

void GameInterface::LS_00488a20(int number)
{
    float x, y, distance, angle, slope;
    LS_006072c0(&x, &y, &distance, &angle, &slope, -1);
    WORD left = (WORD)x;
    WORD top = (WORD)y;
    Position place(left, top, !view_surface());
    if (number >= field_258.count)
        array_set_size(&field_258, number + 1);
    LSType_00488a20 *to = &field_258.elements[number];
    to->field_0 = 1;
    to->field_4.copy(place);
    to->field_c = distance;
    to->field_10 = angle;
    to->field_14 = slope;
}

void GameInterface::LS_00488d00(int number)
{
    if (number < 0 || number >= field_258.count)
        return;
    LSType_00488a20 *kept = &field_258.elements[number];
    if (!kept->field_0)
        return;
    Level *level = FUN_00469320(kept->field_4.x, kept->field_4.y);
    if (!level)
        return;
    if (level != part->get_level() && current_view())
        bring_view_to(level, current_view(), 0);
    if (field_258.elements[number].field_4.z != !view_surface()) {
        int surface = view_surface();
        if (current_view())
            FUN_006544c0(!surface, current_view(), 0);
    }
    kept = &field_258.elements[number];
    FUN_005fc1e0(kept->field_4.x, kept->field_4.y, kept->field_c, kept->field_10,
                 kept->field_14, -1);
}

void GameInterface::LS_00488e90()
{
    VehicleArray **units = part->FUN_004cd390();
    if (!List<Inline>::next_live(*units, field_26c[level_index])) {
        field_26c[level_index] = -1;
        if (!List<Inline>::next_live(*units, field_26c[level_index]))
            return;
    }
    CountedObject *unit = (*units)->elements[field_26c[level_index]];
    if (unit && unit->flags & 2
        && ((MapObject *)unit)->player_part()->get_level() == part->get_level())
        show_object(unit);
}

void GameInterface::LS_004891d0()
{
    int index = -1;
    while (List<Inline>::next_live(selected[level_index].array, index)) {
        CountedObject *object = selected[level_index].array->elements[index];
        if (is_kind(object, 0x40c00101)) {
            Transporter *transporter = (Transporter *)object;
            if (transporter->LS_005522c0()) {
                Position place(0, 0, 0);
                transporter->LS_005522d0(&place);
                show_tile(place.x, place.y, place.z);
                return;
            }
        }
    }
}

void GameInterface::LS_00489400()
{
    int index = -1;
    while (List<Inline>::next_live(selected[level_index].array, index)) {
        CountedObject *object = selected[level_index].array->elements[index];
        if (is_kind(object, 0x40c00101)) {
            Transporter *transporter = (Transporter *)object;
            if (transporter->LS_00552300()) {
                Position place(0, 0, 0);
                transporter->LS_00552310(&place);
                show_tile(place.x, place.y, place.z);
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
            elements->objects.FUN_00486b20();
            elements->field_0 = -1;
        }
}

static __forceinline void destruct_elements(Type_004957c0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

void GameInterface::FUN_00486720(int group)
{
    if (FUN_00490300(group))
        return;
    selected[level_index].FUN_00495e80();
    if (!selected[level_index].array)
        return;
    int index = -1;
    selected[level_index].next(&index);
    MapObject *object = (MapObject *)selected[level_index].array->elements[index];
    if (!object->player_part() || !is_own(this, object))
        return;
    if (group >= groups.count)
        array_set_size(&groups, group + 1);
    groups.elements[group].field_0 = level_index;
    OrderArray *selected = (OrderArray *)this->selected[level_index].array;
    if (selected) {
        OrderArray *to = &groups.elements[group].objects;
        to->FUN_0056cee0(selected->count, -1, 1);
        CountedObject **slot = to->elements;
        CountedObject **from = selected->elements;
        for (int count = selected->count; count; count--, slot++, from++) {
            CountedObject *old = *slot;
            *slot = *from;
            if (*slot)
                (*slot)->references++;
            if (old)
                old->give_up();
        }
    } else {
        OrderArray *to = &groups.elements[group].objects;
        if (to->count > 0) {
            CountedObject **gone = to->elements;
            for (int count = to->count; count; count--, gone++)
                let_go(*gone);
            to->count = 0;
        }
    }
    field_38 = group - 0x10000;
}

void GameInterface::FUN_00486b40(int group)
{
    if (group >= groups.count)
        return;
    if (groups.elements[group].field_0 == -1 || groups.elements[group].objects.count == 0)
        return;
    // a flying one alone may have gone to another level
    if (is_kind(groups.elements[group].objects.elements[0], 0x4040101)) {
        MapObject *first = (MapObject *)groups.elements[group].objects.elements[0];
        if (!(first->flags & 4))
            return;
        if (first->player_part()->get_level_index() != groups.elements[group].field_0)
            groups.elements[group].field_0
                = ((MapObject *)groups.elements[group].objects.elements[0])
                      ->player_part()->get_level_index();
    }
    int elsewhere = 0;
    if (groups.elements[group].field_0 != level_index) {
        Level *level = g_levels[groups.elements[group].field_0];
        if (!level || !current_view() || !bring_view_to(level, current_view(), 0))
            return;
        elsewhere = 1;
    }
    if ((field_38 & 0xffff) != group) {
        int count = groups.elements[group].objects.count;
        FUN_00489e10(0);
        FUN_00480330(0);
        for (int i = 0; i < count; i++)
            if (((MapObject *)groups.elements[group].objects.elements[i])->player_part()
                == part)
                FUN_0047fed0((CActive *)groups.elements[group].objects.elements[i], 1,
                             level_index);
        FUN_00489f80(1, 0, 0);
        if (!elsewhere) {
            field_38 = group - 0x10000;
            return;
        }
    }
    show_object(groups.elements[group].objects.elements[0]);
    field_38 = group - 0x10000;
}

// --- a building chosen to be put somewhere ----------------------------------------------------

void GameInterface::FUN_00487550(int kind, int second)
{
    if (part->player->race == 3) {
        if (field_348) {
            NumberArray *entries = (NumberArray *)&field_348->field_25c;
            int index = FUN_004876f0(entries, kind, second);
            if (index != -1)
                FUN_0048c410(field_348->field_25c.elements[index]);
        }
        return;
    }
    if (!g_production_panel || g_production_panel->field_90 != 1 || !g_production_panel->page_tabs)
        return;
    TabControl *tabs = g_production_panel->page_tabs;
    for (int i = 0;; i++) {
        Dialog *page = i < tabs->pages.count ? tabs->pages.elements[i] : 0;
        if (!page)
            return;
        if (page->class_bits() != 9)
            continue;
        Class_00734550 *buildings = (Class_00734550 *)page;
        int index = FUN_004876f0((NumberArray *)&buildings->field_260, kind, second);
        if (index != -1) {
            int entry = buildings->field_260.elements[index];
            field_218 = 0;
            field_21c = 0;
            if (mouse_state == 1) {
                field_224 = -1;
                field_228 = -1;
                order_marks.FUN_0053d860(0, &field_22c, &field_232, field_238, field_205);
            } else if (mouse_state == 4)
                order_marks.FUN_0053b500();
            const CommandType *type = FUN_00458a60(0x20);
            order_marks.FUN_00539510(entry, type ? type->field_5 : 3);
            mouse_state = 4;
            field_210 = 7;
            click_command = 0x20;
            field_208 = 0x15;
            field_20c = 0;
            FUN_004891f0(0);
            FUN_004834c0();
            return;
        }
    }
}

// --- the question to start again ------------------------------------------------------------------

extern "C" int __stdcall FUN_006299b0(Dialog *window, unsigned message, int id, int param);

// Its procedure: as it closes after yes, the game begins again
extern "C" int __stdcall FUN_004877d0(Dialog *window, unsigned message, int id, int param)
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
            if (g_interface)
                FUN_00465910();
        }
        break;
    }
    return FUN_006299b0(window, message, id, param);
}

extern "C" WideText DAT_0076c124;
extern "C" WideText DAT_0076c128;
extern "C" WideText DAT_0076c12c;
extern "C" BYTE DAT_0076c130;
extern "C" void FUN_00487a30();
extern "C" void FUN_00487a60();
extern "C" void FUN_00487a90();

extern "C" void FUN_00487870()
{
    if (g_turn_flags & 4)
        return;
    WideText text;
    text.init();
    if (g_game_state == 1 || (g_game_state == 0 && levels_open() == 1)) {
        START_STATIC(DAT_0076c12c, DAT_0076c130, 1, FUN_00487a90)
        if (DAT_0076c12c.buffer->length == 0)
            look_up_text(&DAT_0076c12c, "translateRestartGameSingleMessage");
        share(text, DAT_0076c12c);
    } else if (!g_levels[0]) {
        START_STATIC(DAT_0076c124, DAT_0076c130, 4, FUN_00487a30)
        if (DAT_0076c124.buffer->length == 0)
            look_up_text(&DAT_0076c124, "translateRestartBaseMessage");
        share(text, DAT_0076c124);
    } else {
        START_STATIC(DAT_0076c128, DAT_0076c130, 2, FUN_00487a60)
        if (DAT_0076c128.buffer->length == 0)
            look_up_text(&DAT_0076c128, "translateRestartMissionMessage");
        share(text, DAT_0076c128);
    }
    show_message_box(text.buffer->text, 0x1004, FUN_004877d0, 0, 0, 0, 0);
    text.release();
}

// --- a command, by its number ----------------------------------------------------------------------

extern "C" WideText DAT_0076c154;
extern "C" BYTE DAT_0076c158;
extern "C" void FUN_00484c10();

// DirectInput's keys, by g_keyboard's place
const int KEY_CONTROL = 0x1d;
const int KEY_CONTROL_RIGHT = 0x9d;
const int KEY_ALT = 0x38;
const int KEY_ALT_RIGHT = 0xb8;

static __forceinline int key_down(int key)
{
    return g_keyboard[key] & 0x80;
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

static __forceinline void select_all(GameInterface *game, BYTE by)
{
    BYTE how = keys_down();
    game->FUN_00489e10(0);
    game->FUN_004814f0(by, how, 0);
    game->FUN_00489f80(1, 0, 0);
}

// The first level whose part is of a kind, or as many as there's room for
static __forceinline int level_of_kind(GameInterface *game, int kind)
{
    int i;
    for (i = 0; i < LEVELS; i++)
        if (game->part->player->part_in(i)
            && game->part->player->part_in(i)->is_base == kind)
            break;
    return i;
}

static __forceinline void show_level(int level)
{
    if (level < LEVELS && g_levels[level] && FUN_005729d0() & 1 << level)
        LS_00485b40(level, -1, 0);
}

void GameInterface::FUN_00483e00(int command, int pressed, int a)
{
    switch (command) {
    case 0x86:
        order_marks.FUN_0053b390();
        return;
    case 0x87:
        if (!dialog_open(this) && FUN_0048d520()) {
            FUN_00483400();
            if (dialog)
                dialog->release_reference();
            dialog = 0;
            Class_00734abc *dialog = make(&Class_00734abc::construct);
            dialog->FUN_00516d90();
            if (this->dialog)
                this->dialog->release_reference();
            this->dialog = dialog;
        }
        return;
    case 0x88:
        if ((!(g_turn_flags & 4) || field_86c) && !dialog_open(this) && FUN_0047f640()) {
            FUN_00483400();
            if (dialog)
                dialog->release_reference();
            dialog = 0;
            Class_00734fbc *dialog = make(&Class_00734fbc::construct);
            dialog->FUN_00523550();
            if (this->dialog)
                this->dialog->release_reference();
            this->dialog = dialog;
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
        if (!(g_turn_flags & 4) && !dialog_open(this)) {
            FUN_00483400();
            Class_00734f14 *dialog = FUN_00520950(command == 0x96, -1, 0);
            if (this->dialog)
                this->dialog->release_reference();
            this->dialog = dialog;
        }
        return;
    case 0x97:
        if (!(g_turn_flags & 4) && FUN_004679e0()) {
            START_STATIC(DAT_0076c154, DAT_0076c158, 1, FUN_00484c10)
            if (DAT_0076c154.buffer->length == 0)
                look_up_text(&DAT_0076c154, "translateConsoleQuickSaveMessage");
            show_message(DAT_0076c154.buffer->text);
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
        Building *building = (Building *)FUN_0047edd0();
        if (building && is_kind(building, 0x10101) && building->building_kind == 0x10
            && building->FUN_00430d00()) {
            Position place(0, 0, 0);
            Building *other = building->FUN_00430d00();
            if (other) {
                Position tile(0, 0, 0);
                Position found(0, 0, 0);
                tile.FUN_0042cb30(&other->position);
                tile.z >>= 13;
                tile.x = tile.x >> 8;
                tile.y = tile.y >> 8;
                found.FUN_0042cb30(&tile);
                place.assign(&found);
                FUN_0048b4b0(place.x, place.y, place.z);
            }
        }
        return;
    }
    case 0xa0:
        order_marks.FUN_0053dc90();
        return;
    case 0xa1:
        order_marks.FUN_0053e6f0();
        return;
    case 0xa2:
        order_marks.FUN_0053e7d0();
        return;
    case 0xa3:
        order_marks.FUN_0053e480();
        return;
    case 0xa4:
        FUN_00485c70();
        return;
    case 0xa5:
        FUN_00485f70();
        return;
    case 0xa6: {
        int index = -1;
        if (selected[level_index].next(&index))
            FUN_0048b330(selected[level_index].array->elements[index]);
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
            if (selection_page)
                selection_page->FUN_004e2ae0(0);
        } else if (FUN_0047f640()) {
            FUN_00489bd0();
            field_28c = 1;
            if (selection_page)
                selection_page->FUN_004e2ae0(1);
        }
        return;
    case 0xb0:
        if (!pressed) {
            if (field_28c) {
                FUN_00489cf0();
                field_28c = 0;
                if (selection_page)
                    selection_page->FUN_004e2b20(0);
            }
        } else if (FUN_0047f640()) {
            FUN_00489c90();
            field_28c = 2;
            if (selection_page)
                selection_page->FUN_004e2b20(1);
        }
        return;
    case 0xb1:
        if (field_28c) {
            FUN_00489d50();
            if (selection_page) {
                selection_page->FUN_004e2b20(0);
                selection_page->FUN_004e2ae0(0);
            }
            field_28c = 0;
        }
        return;
    case 0xb2:
        FUN_00489db0();
        if (selection_page) {
            selection_page->FUN_004e2b20(0);
            selection_page->FUN_004e2ae0(0);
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
        FUN_00652810(~g_panels_shown >> 6 & 1);
        return;
    case 0xd7:
        FUN_00652910(~g_panels_shown >> 4 & 1);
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
            if (part->player->part_in(i)
                && part->player->part_in(i)->is_base == 2) {
                if (found == 1)
                    break;
                found++;
            }
        show_level(i);
        return;
    }
    case 0xde:
        FUN_00652b50(~g_panels_shown >> 7 & 1);
        return;
    case 0xdf:
        if (selection_page && g_panels_shown & 0x10)
            FUN_0048ba70(field_358[0]);
        return;
    case 0xe0:
        if (field_348 && g_panels_shown & 0x10)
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
