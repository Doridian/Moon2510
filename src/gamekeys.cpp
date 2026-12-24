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
#include "buildingkind.h"
#include "command.h"
#include "commandnumbers.h"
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
#include "turnflags.h"
#include "race.h"
#include "gamestate.h"
#include "objectkind.h"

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
    if (is_kind(object, OBJECT_UNIT_LIST))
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
    if (g_turn_flags & TURNS_NETWORK && !field_86c)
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
    if (!(building && is_kind(building, OBJECT_BUILDING) && is_own(this, building)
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
    if (building && is_kind(building, OBJECT_BUILDING) && is_own(this, building)
        && (building->FUN_0042ea00() || building->building_kind == BUILDING_SUPPLY_CENTER
        || building->building_kind == BUILDING_TRANSPORT_CENTER
        || building->building_kind == BUILDING_TELEPORT
        || building->building_kind == BUILDING_TUNNEL_ENTRANCE)) {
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
        if (!is_kind(object, OBJECT_BUILDING) && !is_kind(object, OBJECT_TRANSPORT)) {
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
        if (is_kind(object, OBJECT_TRANSPORTER)) {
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
        if (is_kind(object, OBJECT_TRANSPORTER)) {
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
    if (is_kind(groups.elements[group].objects.elements[0], OBJECT_TRANSPORT)) {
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
    if (part->player->race == RACE_LC) {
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
            const CommandType *type = FUN_00458a60(COMMAND_BUILD);
            order_marks.FUN_00539510(entry, type ? type->field_5 : 3);
            mouse_state = 4;
            field_210 = 7;
            click_command = COMMAND_BUILD;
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
    if (g_turn_flags & TURNS_NETWORK)
        return;
    WideText text;
    text.init();
    if (g_game_state == 1 || (g_game_state == GAME_CAMPAIGN && levels_open() == 1)) {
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

// The dialog that's shown let go of, before another is made
static __forceinline void drop_dialog(GameInterface *game)
{
    if (game->dialog)
        game->dialog->release_reference();
    game->dialog = 0;
}

static __forceinline void show_dialog(GameInterface *game, Dialog *dialog)
{
    if (game->dialog)
        game->dialog->release_reference();
    game->dialog = dialog;
}

static __forceinline void open_dialog_0x87(GameInterface *game)
{
    if (!dialog_open(game) && game->FUN_0048d520()) {
        game->FUN_00483400();
        drop_dialog(game);
        Class_00734abc *dialog = make(&Class_00734abc::construct);
        dialog->FUN_00516d90();
        show_dialog(game, dialog);
    }
}

static __forceinline void open_units_script(GameInterface *game)
{
    if ((!(g_turn_flags & TURNS_NETWORK) || game->field_86c) && !dialog_open(game)
        && game->FUN_0047f640()) {
        game->FUN_00483400();
        drop_dialog(game);
        Class_00734fbc *dialog = make(&Class_00734fbc::construct);
        dialog->FUN_00523550();
        show_dialog(game, dialog);
    }
}

static __forceinline void open_save_dialog(GameInterface *game, int loads)
{
    if (!(g_turn_flags & TURNS_NETWORK) && !dialog_open(game)) {
        game->FUN_00483400();
        show_dialog(game, FUN_00520950(loads, -1, 0));
    }
}

static __forceinline void save_quickly()
{
    if (!(g_turn_flags & TURNS_NETWORK) && FUN_004679e0()) {
        START_STATIC(DAT_0076c154, DAT_0076c158, 1, FUN_00484c10)
        if (DAT_0076c154.buffer->length == 0)
            look_up_text(&DAT_0076c154, "translateConsoleQuickSaveMessage");
        show_message(DAT_0076c154.buffer->text);
    }
}

// The view to where the selected teleport leads
static __forceinline void show_teleport_destination(GameInterface *game)
{
    Building *building = (Building *)game->FUN_0047edd0();
    if (building && is_kind(building, OBJECT_BUILDING)
        && building->building_kind == BUILDING_TELEPORT && building->FUN_00430d00()) {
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
            game->FUN_0048b4b0(place.x, place.y, place.z);
        }
    }
}

static __forceinline void show_selected_unit(GameInterface *game)
{
    int index = -1;
    if (game->selected[game->level_index].next(&index))
        game->FUN_0048b330(game->selected[game->level_index].array->elements[index]);
}

// What's told to the units recorded, to be done again: whether it is, in
// field_28c (1, or 2 while the quick one's key is held), and on the page
static __forceinline void show_recording(GameInterface *game, int on)
{
    if (game->selection_page)
        game->selection_page->FUN_004e2ae0(on);
}

static __forceinline void show_quick_recording(GameInterface *game, int on)
{
    if (game->selection_page)
        game->selection_page->FUN_004e2b20(on);
}

static __forceinline void show_no_recording(GameInterface *game)
{
    if (game->selection_page) {
        game->selection_page->FUN_004e2b20(0);
        game->selection_page->FUN_004e2ae0(0);
    }
}

static __forceinline void record(GameInterface *game)
{
    if (game->field_28c) {
        game->FUN_00489c30();
        game->field_28c = 0;
        show_recording(game, 0);
    } else if (game->FUN_0047f640()) {
        game->FUN_00489bd0();
        game->field_28c = 1;
        show_recording(game, 1);
    }
}

static __forceinline void record_quickly(GameInterface *game, int pressed)
{
    if (!pressed) {
        if (game->field_28c) {
            game->FUN_00489cf0();
            game->field_28c = 0;
            show_quick_recording(game, 0);
        }
    } else if (game->FUN_0047f640()) {
        game->FUN_00489c90();
        game->field_28c = 2;
        show_quick_recording(game, 1);
    }
}

static __forceinline void repeat_recorded(GameInterface *game)
{
    if (game->field_28c) {
        game->FUN_00489d50();
        show_no_recording(game);
        game->field_28c = 0;
    }
}

static __forceinline void carry_out_recorded(GameInterface *game)
{
    game->FUN_00489db0();
    show_no_recording(game);
    game->field_28c = 0;
}

// The platoon of a number selected, and shown once it's asked for again
static __forceinline void select_platoon(GameInterface *game, int index)
{
    if ((short)(game->field_38 >> 16) == index)
        game->FUN_0048c1b0(index);
    else
        game->FUN_0048c030(index, 0, 0);
    game->field_38 = (index << 16) + 0xffff;
}

static __forceinline void show_second_base(GameInterface *game)
{
    int found = 0;
    int i;
    for (i = 0; i < LEVELS; i++)
        if (game->part->player->part_in(i)
            && game->part->player->part_in(i)->is_base == 2) {
            if (found == 1)
                break;
            found++;
        }
    show_level(i);
}

// The first and the last of ten commands, and those between them
#define TEN(first)                                                              \
    case first: case first + 1: case first + 2: case first + 3: case first + 4: \
    case first + 5: case first + 6: case first + 7: case first + 8: case first + 9

void GameInterface::FUN_00483e00(int command, int pressed, int a)
{
    switch (command) {
    case COMMAND_ROTATE_BUILDING: order_marks.FUN_0053b390(); return;
    case 0x87: open_dialog_0x87(this); return;
    case COMMAND_CHANGE_UNITS_SCRIPT: open_units_script(this); return;
    case COMMAND_TRANSPORTER_SHOW_GET_POINT: LS_004891d0(); return;
    case COMMAND_TRANSPORTER_SHOW_PUT_POINT: LS_00489400(); return;
    case COMMAND_SAVE:
    case COMMAND_LOAD: open_save_dialog(this, command == COMMAND_LOAD); return;
    case COMMAND_QUICK_SAVE: save_quickly(); return;
    case COMMAND_CONSTRUCTION:
        if (!(LSDAT_009f1b1c & 2))
            FUN_00484c40();
        return;
    case COMMAND_RESEARCH:
        if (!(LSDAT_009f1b1c & 1))
            FUN_00484e20(a);
        return;
    case COMMAND_CHANGE_WEAPON:
        if (!(LSDAT_009f1b1c & 4))
            FUN_00485360();
        return;
    case COMMAND_ALLIANCES: FUN_004855d0(); return;
    case 0x9c: FUN_00485740(); return;
    case COMMAND_GIVE_MONEY: FUN_004858a0(); return;
    case COMMAND_SHOW_ASSEMBLY_POINT: FUN_00485a20(); return;
    case COMMAND_SHOW_TELEPORT_DESTINATION: show_teleport_destination(this); return;
    case COMMAND_POWER_NETWORK: order_marks.FUN_0053dc90(); return;
    case COMMAND_COMMAND_SELECTION: order_marks.FUN_0053e6f0(); return;
    case COMMAND_EXTENDED_COMMAND_SELECTION: order_marks.FUN_0053e7d0(); return;
    case COMMAND_TUNNEL_SELECTION: order_marks.FUN_0053e480(); return;
    case COMMAND_SHOW_LAST_TALK_EVENT: FUN_00485c70(); return;
    case COMMAND_FOLLOW: FUN_00485f70(); return;
    case COMMAND_SHOW_SELECTED_UNIT: show_selected_unit(this); return;
    case COMMAND_SHOW_NORTH: FUN_005fc1e0(-1, -1, -1, 0, -1, -1); return;
    case COMMAND_PAUSE: FUN_00486110(); return;
    case COMMAND_INCREASE_SPEED: FUN_004862a0(); return;
    case COMMAND_DECREASE_SPEED: FUN_004863b0(); return;
    case COMMAND_DEFAULT_SPEED: FUN_004864c0(); return;
    case COMMAND_RECORD: record(this); return;
    case COMMAND_QUICK_RECORD: record_quickly(this, pressed); return;
    case COMMAND_REPEAT: repeat_recorded(this); return;
    case COMMAND_EXECUTE: carry_out_recorded(this); return;
    TEN(COMMAND_CREATE_GROUP_1): FUN_00486720(command - COMMAND_CREATE_GROUP_1); return;
    TEN(COMMAND_SELECT_GROUP_1): FUN_00486b40(command - COMMAND_SELECT_GROUP_1); return;
    TEN(COMMAND_SELECT_PLATOON_1): select_platoon(this, command - COMMAND_SELECT_PLATOON_1); return;
    case COMMAND_SELECT_VISIBLE: select_all(this, 0); return;
    case COMMAND_SELECT_AIR_VISIBLE: select_all(this, 2); return;
    case COMMAND_SELECT_GROUND_VISIBLE: select_all(this, 1); return;
    case COMMAND_SELECT_MILITARY_VISIBLE: select_all(this, 3); return;
    case COMMAND_SELECT_CIVIL_VISIBLE: select_all(this, 4); return;
    case COMMAND_TOGGLE_MAP: FUN_00652810(~g_panels_shown >> 6 & 1); return;
    case COMMAND_TOGGLE_PANEL: FUN_00652910(~g_panels_shown >> 4 & 1); return;
    case COMMAND_TOGGLE_TUNNELS: FUN_00484b70(!FUN_00404130(-1), -1, 0); return;
    case COMMAND_NEXT_WORLD: FUN_00654250(); return;
    case COMMAND_GO_TO_MISSION: show_level(level_of_kind(this, 0)); return;
    case COMMAND_GO_TO_MAIN_BASE: show_level(level_of_kind(this, 1)); return;
    case COMMAND_GO_TO_BASE_1: show_level(level_of_kind(this, 2)); return;
    case COMMAND_GO_TO_BASE_2: show_second_base(this); return;
    case COMMAND_VIEW_MODE: FUN_00652b50(~g_panels_shown >> 7 & 1); return;
    case COMMAND_SELECT_SELECTED_TAB:
        if (selection_page && g_panels_shown & 0x10)
            FUN_0048ba70(field_358[0]);
        return;
    case COMMAND_SELECT_BUILD_TAB:
        if (field_348 && g_panels_shown & 0x10)
            FUN_0048ba70(field_358[1]);
        return;
    case COMMAND_SELECT_BUILDINGS_TAB: LS_00487cb0(); return;
    case COMMAND_SELECT_PLATOONS_TAB: LS_00487cd0(); return;
    case COMMAND_SELECT_UNITS_TAB: LS_00487cf0(); return;
    case COMMAND_NEXT_PANEL_TAB: FUN_00486e40(); return;
    case COMMAND_NEXT_BUILDER_TAB: FUN_00486f30(); return;
    case COMMAND_SCROLL_HORZ_PREV: FUN_00487250(); return;
    case COMMAND_SCROLL_HORZ_NEXT: FUN_004873d0(); return;
    case COMMAND_SCROLL_VERT_PREV: LS_00488190(); return;
    case COMMAND_SCROLL_VERT_NEXT: LS_00488330(); return;
    case COMMAND_GO_TO_NEXT_UNIT: LS_00488e90(); return;
    TEN(COMMAND_CREATE_MARKER_1): LS_00488a20(command - COMMAND_CREATE_MARKER_1); return;
    TEN(COMMAND_SELECT_MARKER_1): LS_00488d00(command - COMMAND_SELECT_MARKER_1); return;
    // a building by its kind
    case COMMAND_BUILD_POWER_PLANT: FUN_00487550(BUILDING_POWER_PLANT, 0); return;
    case COMMAND_BUILD_ENERGY_TRANSMITTER: FUN_00487550(BUILDING_ENERGY_TRANSMITTER, 0); return;
    case COMMAND_BUILD_ENERGY_BATTERY: FUN_00487550(BUILDING_ENERGY_BATTERY, 0); return;
    case COMMAND_BUILD_BASE: FUN_00487550(BUILDING_BASE, 0); return;
    case COMMAND_BUILD_FACTORY: FUN_00487550(BUILDING_FACTORY, 0); return;
    case COMMAND_BUILD_WATER_BASE: FUN_00487550(BUILDING_WATER_BASE, 0); return;
    case COMMAND_BUILD_SUPPLY_CENTER: FUN_00487550(BUILDING_SUPPLY_CENTER, 0); return;
    case COMMAND_BUILD_MINE: FUN_00487550(BUILDING_MINE, 0); return;
    case COMMAND_BUILD_REFINERY: FUN_00487550(BUILDING_REFINERY, 0); return;
    case COMMAND_BUILD_RESOURCE_TRANSPORT_BASE:
        FUN_00487550(BUILDING_RESOURCE_TRANSPORT_BASE, 0);
        return;
    case COMMAND_BUILD_RESEARCH_CENTER: FUN_00487550(BUILDING_RESEARCH_CENTER, 0); return;
    case COMMAND_BUILD_HEADQUARTERS: FUN_00487550(BUILDING_HEADQUARTERS, 0); return;
    case COMMAND_BUILD_BALLISTIC_CONTROL: FUN_00487550(BUILDING_BALLISTIC_CONTROL, 0); return;
    case COMMAND_BUILD_PLASMA_CONTROL: FUN_00487550(BUILDING_PLASMA_CONTROL, 0); return;
    case COMMAND_BUILD_TELEPORT: FUN_00487550(BUILDING_TELEPORT, 0); return;
    case COMMAND_BUILD_SDI_DEFENCE: FUN_00487550(BUILDING_SDI_DEFENCE, 0); return;
    case COMMAND_BUILD_SHADOW_TOWER: FUN_00487550(BUILDING_SHADOW_TOWER, 0); return;
    case COMMAND_BUILD_RADAR: FUN_00487550(BUILDING_RADAR, 0); return;
    case COMMAND_BUILD_WEATHER_CONTROL: FUN_00487550(BUILDING_WEATHER_CONTROL, 0); return;
    case COMMAND_BUILD_TUNNEL_ENTRANCE: FUN_00487550(BUILDING_TUNNEL_ENTRANCE, 0); return;
    case COMMAND_BUILD_TRANSPORT_CENTER: FUN_00487550(BUILDING_TRANSPORT_CENTER, 0); return;
    case COMMAND_BUILD_RECYCLE_CENTER: FUN_00487550(BUILDING_RECYCLE_CENTER, 0); return;
    case COMMAND_BUILD_SMALL_TOWER: FUN_00487550(BUILDING_DEFENCE, 0); return;
    case COMMAND_BUILD_MEDIUM_TOWER: FUN_00487550(BUILDING_DEFENCE, 1); return;
    case COMMAND_BUILD_BIG_TOWER: FUN_00487550(BUILDING_DEFENCE, 2); return;
    case COMMAND_BUILD_LASER_WALL: FUN_00487550(BUILDING_LASER_WALL, 0); return;
    }
}
