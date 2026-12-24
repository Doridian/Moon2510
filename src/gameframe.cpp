// The interface (GameInterface, src/game.h) made, destroyed, saved and
// loaded, with what's a game's own menu; and what's of a level it forgets
// when that one goes.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "interface.h"
#include "levels.h"
#include "lists.h"
#include "menu.h"
#include "mission.h"
#include "pages.h"
#include "params.h"
#include "part.h"
#include "production.h"
#include "serial.h"
#include "stream.h"
#include "turnflags.h"

#pragma inline_depth(255)

extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_frame_count;           // the tick
extern "C" const GUID g_no_guid;        // no id
extern "C" int *DAT_0076cbbc;           // the objects a command is for (src/orders.cpp),
extern "C" int DAT_0076cbc0;            // and how many there's room for
extern "C" const Class_0072eaac::Values DAT_0072e914;
extern "C" const Class_0072eaac::Values DAT_0072e9e0;
extern "C" int __stdcall FUN_00495e00(const MenuCommand *a, const MenuCommand *b);
extern "C" void FUN_00519300();         // the money given: the first amount again

// What the panel's pages show (src/pagestatics.cpp)
extern "C" CountedObject *g_selected_object;
extern "C" ObjectArray DAT_00781060;
const int VEHICLE_LISTS = 14;
extern "C" VehicleArray g_vehicles_by_sort[VEHICLE_LISTS];
extern "C" PageArray<Type_00780ee4, Class_00734390> DAT_00780ee0;
extern "C" Building *g_production_building;
extern "C" CountedObject *DAT_00780ecc;
extern "C" ObjectArray g_models_shown;
extern "C" MapObject *DAT_00780e0c;
extern "C" ObjectArray g_dialog_objects;

const int LEVELS = 4;
const int PLAYERS = 16;
const int NOT_SHOWN = 0x80000000;

// The menus in the executable's resources
const int MENU_LEVELS = 0x2000;         // of a game in more than one level
const int MENU_ALONE = 0x2001;
const int MENU_MACHINES = 0x2002;
const int MENU_CAMPAIGN = 0x2003;

// A counted object let go of, its variable emptied
template <class T>
static __forceinline void let_go_slot(T *&slot)
{
    T *gone = slot;
    if (gone)
        gone->give_up();
    slot = 0;
}

template <class T>
static __forceinline void let_go_shown(T *&slot)
{
    T *gone = slot;
    if (gone)
        gone->give_up();
    slot = 0;
}

// A list emptied, its room kept: its elements let go of by their deleting
// destructor, inline, or by their destructor
template <class A>
static __forceinline void empty_deleting(A &list)
{
    if (list.count > 0) {
        Type_00404820 *gone = (Type_00404820 *)list.elements;
        for (int count = list.count; count; count--, gone++)
            gone->FUN_00404820(0);
        list.count = 0;
    }
}

template <class A>
static __forceinline void empty(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            let_go(*gone);
        list.count = 0;
    }
}

template <class A>
static __forceinline void empty_calling(A &list)
{
    if (list.count > 0) {
        CountedObject **gone = list.elements;
        for (int count = list.count; count; count--, gone++)
            FUN_00497010(gone);
        list.count = 0;
    }
}

static __forceinline void construct(NumberBlock *numbers)
{
    numbers->field_0 = 0;
    numbers->field_4 = 0;
    numbers->numbers = 0;
}

static __forceinline void destroy(NumberBlock *numbers)
{
    if (numbers->numbers)
        deallocate(numbers->numbers);
}

// The players' files as none has come
static __forceinline void forget_files(Type_00493d70 *files)
{
    files->field_0 = 0;
    files->field_4 = 0;
    if (files->field_8.count > 0)
        files->field_8.count = 0;
    files->field_1c = g_no_guid;
    files->field_2c = g_no_guid;
}

// The tip closed and let go of
static __forceinline void close_tip(GameInterface *game)
{
    game->field_394 = 0;
    let_go_slot(game->field_320);
    if (game->field_388 && game->field_388->FUN_00546c50_s3())
        game->field_388->FUN_0063aa60();
    if (game->field_388)
        game->field_388->release_reference();
    game->field_388 = 0;
}

static __forceinline int levels_open()
{
    int open = 0;
    for (int i = 0; i < LEVELS; i++)
        if (g_levels[i])
            open++;
    return open;
}

// Whether a level but the first is open
static __forceinline int other_levels()
{
    for (int i = 1; i < LEVELS; i++)
        if (g_levels[i])
            return 1;
    return 0;
}

static __forceinline MenuWindow *make_menu(int id)
{
    MenuWindow *menu = (MenuWindow *)allocate_cleared(sizeof(MenuWindow));
    return menu ? menu->construct(LoadMenuA(0, MAKEINTRESOURCE(id))) : 0;
}

static __forceinline MenuWindow *game_menu()
{
    if (levels_open() >= 2 || other_levels())
        return make_menu(MENU_LEVELS);
    if (g_turn_flags & TURNS_NETWORK)
        return make_menu(MENU_MACHINES);
    if (DAT_009d0944)
        return make_menu(MENU_CAMPAIGN);
    return make_menu(MENU_ALONE);
}

GameInterface *GameInterface::construct()
{
    int i;
    SavedObject::construct();
    for (i = 0; i < LEVELS; i++)
        selected[i].array = 0;
    construct_array(&groups);
    order_marks.construct();
    construct_array(&field_e8);
    field_fc.construct();
    field_22c.x = 0;
    field_22c.y = 0;
    field_22c.z = 0;
    field_232.x = 0;
    field_232.y = 0;
    field_232.z = 0;
    field_240.construct(FUN_00495e00);
    set_vftable(&field_240, &SelectionCommandArray::vftable);
    construct_array(&field_258);
    field_298.x = 0;
    field_298.y = 0;
    field_298.z = 0;
    field_2a4.construct();
    for (i = 0; i < LEVELS; i++)
        field_2cc[i].init();
    field_2dc.construct();
    field_320 = 0;
    dialog = 0;
    selection_page = 0;
    field_348 = 0;
    field_34c = 0;
    field_350 = 0;
    field_354 = 0;
    field_380.init();
    field_388 = 0;
    construct_array(&field_398);
    ::construct(&field_3b4);
    ::construct(&field_3c0);
    ::construct(&field_3cc);
    for (i = 0; i < PLAYERS; i++)
        ::construct(&field_3e8[i]);
    field_4a8.array = 0;
    for (i = 0; i < PLAYERS; i++) {
        field_4ac[i].field_0 = 0;
        field_4ac[i].field_4 = 0;
        construct_array(&field_4ac[i].field_8);
        field_4ac[i].field_1c = g_no_guid;
        field_4ac[i].field_2c = g_no_guid;
    }
    set_vftable(this, &GameInterface::vftable);

    field_38 = -1;
    field_338 = -1;
    field_220 = -1;
    part = 0;
    field_20 = 1;
    mouse_state = 0;
    field_205 = 0;
    click_command = 2;
    let_go_shown(selection_page);
    let_go_shown(field_348);
    let_go_shown(field_34c);
    let_go_shown(field_350);
    let_go_shown(field_354);
    field_340 = 0;
    field_28c = 0;
    field_290 = 0;
    field_294 = -1;
    field_298.z = 0xffff;
    field_2a0 = -1;
    let_go_shown(dialog);
    field_374 = NOT_SHOWN;
    field_37c = NOT_SHOWN;
    field_378 = NOT_SHOWN;
    field_224 = -1;
    field_228 = -1;
    field_27c = 0;
    field_280 = 0;
    field_36c = -1;
    field_370 = -1;
    field_385 = 0xff;
    field_384 = 0xff;
    field_284 = 15;
    field_288 = 0;
    field_218 = 0;
    field_21c = 0;
    field_23c = 0;
    field_1fc = g_frame_count - 10000;
    field_200 = 0;
    field_394 = 0;
    let_go_slot(field_320);
    let_go_shown(field_388);
    field_390 = 0;
    field_38c = 0;
    field_3d8 = 0;
    field_3dc = 0;
    field_3e0 = 0;
    field_3e4 = 0;
    field_3ac = 0;
    field_3b0 = 0;
    field_324 = 0;
    field_328 = 0;
    field_32c = -1;
    field_330 = 0;
    field_334 = 0;
    field_26c[0] = -1;
    field_26c[1] = -1;
    field_26c[2] = -1;
    field_26c[3] = -1;
    for (i = 0; i < PLAYERS; i++)
        field_3e8[i].field_4 = 0;
    for (i = 0; i < PLAYERS; i++)
        forget_files(&field_4ac[i]);
    field_86c = 0;
    return this;
}

void GameInterface::destruct()
{
    int i;
    set_vftable(this, &GameInterface::vftable);
    if (field_340) {
        field_340->FUN_00669b20();
        field_340 = 0;
    }
    if (field_394 > 0)
        close_tip(this);
    let_go_slot(g_selected_object);
    empty_deleting(DAT_00781060);
    for (i = 0; i < VEHICLE_LISTS; i++)
        empty_deleting(g_vehicles_by_sort[i]);
    if (DAT_00780ee0.count > 0) {
        Type_00780ee4 *gone = DAT_00780ee0.elements;
        for (int count = DAT_00780ee0.count; count; count--, gone++)
            gone->deleting_destructor(0);
        DAT_00780ee0.count = 0;
    }
    let_go_slot(g_production_building);
    let_go_slot(DAT_00780ecc);
    empty_deleting(g_models_shown);
    let_go_slot(DAT_00780e0c);
    empty_deleting(g_dialog_objects);
    let_go_slot(field_320);
    FUN_00519300();
    field_398.FUN_004970f0(0, -1, 1);
    if (field_3d8)
        deallocate(field_3d8);
    if (field_3e0)
        deallocate(field_3e0);
    if (DAT_0076cbbc)
        deallocate(DAT_0076cbbc);
    DAT_0076cbbc = 0;
    DAT_0076cbc0 = 0;

    for (i = PLAYERS - 1; i >= 0; i--)
        field_4ac[i].field_8.destruct();
    if (field_4a8.array)
        FUN_0056d130(&field_4a8.array);
    for (i = PLAYERS - 1; i >= 0; i--)
        field_3e8[i].destruct();
    destroy(&field_3cc);
    destroy(&field_3c0);
    destroy(&field_3b4);
    set_vftable(&field_398, &Class_00731014::vftable);
    if (field_398.elements) {
        Type_00497460 *gone = field_398.elements;
        for (int count = field_398.count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(field_398.elements);
        field_398.elements = 0;
    }
    set_vftable(&field_398, &ArrayRoot::vftable);
    if (field_388)
        field_388->release_reference();
    field_380.release();
    field_380.buffer = 0;
    if (field_354)
        field_354->release_reference();
    if (field_350)
        field_350->release_reference();
    if (field_34c)
        field_34c->release_reference();
    if (field_348)
        field_348->release_reference();
    if (selection_page)
        selection_page->release_reference();
    if (dialog)
        dialog->release_reference();
    if (field_320)
        field_320->give_up();
    field_2dc.destruct();
    for (i = LEVELS - 1; i >= 0; i--) {
        field_2cc[i].release();
        field_2cc[i].buffer = 0;
    }
    field_2a4.destruct();
    field_258.destruct();
    field_240.destruct();
    field_fc.destruct();
    field_e8.destruct();
    order_marks.destruct();
    groups.destruct();
    for (i = LEVELS - 1; i >= 0; i--)
        if (selected[i].array)
            FUN_0056d130(&selected[i].array);
    set_vftable(this, &ArrayRoot::vftable);
}

void GameInterface::FUN_0047c130()
{
    if (part)
        FUN_0048a8d0();
    if (!field_340)
        field_340 = game_menu();
    if (levels_open() < 2)
        FUN_00490f90();
    if (g_turn_flags & TURNS_NETWORK) {
        for (int i = 0; i < PLAYERS; i++) {
            forget_files(&field_4ac[i]);
            if (g_players[i] && g_players[i]->field_4c == 1)
                field_4ac[i].field_0 = 1;
        }
        field_86c = 0;
    }
}

// --- saved games ----------------------------------------------------------------

template <class T>
static __forceinline T *part_of(T *part)
{
    return part;                        // so that its slot is called through its table
}

#define STREAM_PART(part, slot) \
    if (!part_of(&part)->slot(stream)) \
        stream->status = STATUS_MISUSE

int GameInterface::FUN_0047c300(Stream *stream)
{
    int i;
    if (!SavedObject::FUN_006ffb90(stream))
        return 0;
    stream->read_object((CountedObject **)&part);
    for (i = 0; i < LEVELS; i++)
        STREAM_PART(selected[i], FUN_00497040);
    read_value(stream, level_index);
    read_value(stream, field_20);
    STREAM_PART(groups, FUN_004957c0);
    read_value(stream, field_38);
    FUN_00538790(stream, &order_marks);
    STREAM_PART((SavedObject &)field_fc, FUN_006ffb90);
    read_value(stream, field_1fc);
    read_value(stream, field_200);
    read_value(stream, mouse_state);
    read_value(stream, field_205);
    read_value(stream, field_208);
    read_value(stream, field_20c);
    read_value(stream, field_210);
    read_value(stream, click_command);
    read_value(stream, field_218);
    read_value(stream, field_21c);
    read_entry_id(stream, &field_220);
    read_value(stream, field_224);
    read_value(stream, field_228);
    STREAM_PART(field_22c, read);
    STREAM_PART(field_232, read);
    read_value(stream, field_238);
    read_value(stream, field_23c);
    STREAM_PART(field_240, read);
    STREAM_PART(field_258, LS_004973b0);
    for (i = 0; i < 4; i++)
        read_value(stream, field_26c[i]);
    read_value(stream, field_27c);
    read_value(stream, field_280);
    read_value(stream, field_284);
    read_value(stream, field_288);
    read_value(stream, field_28c);
    read_value(stream, field_290);
    read_value(stream, field_294);
    STREAM_PART(field_298, read);
    read_value(stream, field_2a0);
    STREAM_PART(field_2a4, FUN_00526b00);
    for (i = 0; i < LEVELS; i++)
        read_wide_string(stream, &field_2cc[i]);
    STREAM_PART((SavedObject &)field_2dc, FUN_006ffb90);
    read_object(stream, g_selected_object);
    STREAM_PART(DAT_00781060, FUN_004159c0);
    for (i = 0; i < VEHICLE_LISTS; i++)
        STREAM_PART(g_vehicles_by_sort[i], FUN_004159c0);
    STREAM_PART(*(Class_00734390 *)&DAT_00780ee0, FUN_00524800);
    read_object(stream, g_production_building);
    read_object(stream, DAT_00780ecc);
    STREAM_PART(g_models_shown, FUN_004159c0);
    read_object(stream, DAT_00780e0c);
    STREAM_PART(g_dialog_objects, FUN_004159c0);
    read_object(stream, field_320);
    STREAM_PART(field_e8, FUN_00495a60);
    read_value(stream, field_324);
    read_value(stream, field_328);
    read_value(stream, field_32c);
    read_value(stream, field_330);
    read_value(stream, field_334);
    return 1;
}

int GameInterface::FUN_0047c790(Stream *stream)
{
    int i;
    if (!SavedObject::FUN_006ffbb0(stream))
        return 0;
    stream->write_object((CountedObject *)part);
    for (i = 0; i < LEVELS; i++)
        STREAM_PART(selected[i], FUN_004970b0);
    write_value(stream, level_index);
    write_value(stream, field_20);
    STREAM_PART(groups, FUN_004959b0);
    write_value(stream, field_38);
    FUN_00538560(stream, &order_marks);
    STREAM_PART((SavedObject &)field_fc, FUN_006ffbb0);
    write_value(stream, field_1fc);
    write_value(stream, field_200);
    write_value(stream, mouse_state);
    write_value(stream, field_205);
    write_value(stream, field_208);
    write_value(stream, field_20c);
    write_value(stream, field_210);
    write_value(stream, click_command);
    write_value(stream, field_218);
    write_value(stream, field_21c);
    write_entry_id(stream, field_220);
    write_value(stream, field_224);
    write_value(stream, field_228);
    STREAM_PART(field_22c, write);
    STREAM_PART(field_232, write);
    write_value(stream, field_238);
    write_value(stream, field_23c);
    STREAM_PART(field_240, FUN_004954a0);
    STREAM_PART(field_258, LS_004974e0);
    for (i = 0; i < 4; i++)
        write_value(stream, field_26c[i]);
    write_value(stream, field_27c);
    write_value(stream, field_280);
    write_value(stream, field_284);
    write_value(stream, field_288);
    write_value(stream, field_28c);
    write_value(stream, field_290);
    write_value(stream, field_294);
    STREAM_PART(field_298, write);
    write_value(stream, field_2a0);
    STREAM_PART(field_2a4, FUN_00526e50);
    for (i = 0; i < LEVELS; i++)
        write_text(stream, field_2cc[i].buffer->text);
    STREAM_PART((SavedObject &)field_2dc, FUN_006ffbb0);
    stream->write_object(g_selected_object);
    STREAM_PART(DAT_00781060, FUN_00474150);
    for (i = 0; i < VEHICLE_LISTS; i++)
        STREAM_PART(g_vehicles_by_sort[i], FUN_00474150);
    STREAM_PART(*(Class_00734390 *)&DAT_00780ee0, FUN_005249e0);
    stream->write_object(g_production_building);
    stream->write_object(DAT_00780ecc);
    STREAM_PART(g_models_shown, FUN_00474150);
    stream->write_object(DAT_00780e0c);
    STREAM_PART(g_dialog_objects, FUN_00474150);
    stream->write_object(field_320);
    STREAM_PART(field_e8, FUN_00495c30);
    write_value(stream, field_324);
    write_value(stream, field_328);
    write_value(stream, field_32c);
    write_value(stream, field_330);
    write_value(stream, field_334);
    return 1;
}

// One of the buildings' pages let go of
void Type_00780ee4::LS_00498710()
{
    set_vftable(&field_8, &Class_0072b6b0::vftable);
    if (field_8.elements) {
        deallocate(field_8.elements);
        field_8.elements = 0;
    }
    set_vftable(&field_8, &ArrayRoot::vftable);
    if (field_0)
        field_0->give_up();
}

GameInterface *GameInterface::FUN_0047ba20(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a game begins, and a level goes ----------------------------------------------

void GameInterface::FUN_0047cfa0()
{
    order_marks.FUN_005389c0();
    field_340 = game_menu();
    if (levels_open() < 2)
        FUN_00490f90();
    field_1fc = g_frame_count - 10000;
    let_go_slot(g_selected_object);
    empty(DAT_00781060);
    for (int i = 0; i < VEHICLE_LISTS; i++)
        empty(g_vehicles_by_sort[i]);
    if (DAT_00780ee0.count > 0) {
        Type_00780ee4 *gone = DAT_00780ee0.elements;
        for (int count = DAT_00780ee0.count; count; count--, gone++) {
            gone->field_8.FUN_00438a50();
            FUN_00497010(&gone->field_0);
        }
        DAT_00780ee0.count = 0;
    }
    let_go_slot(g_production_building);
    let_go_slot(DAT_00780ecc);
    empty(g_models_shown);
    let_go_slot(DAT_00780e0c);
    empty(g_dialog_objects);
    let_go_slot(field_320);
}

static __forceinline int is_in(CountedObject *object, Level *level)
{
    return ((MapObject *)object)->player_part()->get_level() == level;
}

void GameInterface::FUN_0047d9a0(Level *level, int all)
{
    int i;
    if (!level) {
        if (part) {
            FUN_00480330(0);
            FUN_00489f80(1, 0, 0);
            FUN_004834d0(-1, 1);
        }
    } else {
        int index;
        for (index = 0; index < LEVELS; index++)
            if (g_levels[index] == level)
                goto found;
        index = -1;
found:
        if (part && part->get_level() == level) {
            FUN_00480330(0);
            FUN_00489f80(1, 1, 0);
            FUN_004834d0(index, 1);
            FUN_0047d650(0);
        } else
            FUN_004834d0(index, 0);
    }
    if (field_394 > 0)
        close_tip(this);
    if (!all) {
        order_marks.LS_005398b0(level);
        int count = groups.count;
        for (i = 0; i < count; i++) {
            int left = groups.elements[i].objects.count;
            for (int j = 0; j < left; )
                if (is_in(groups.elements[i].objects.elements[j], level)) {
                    List<ByDestructor>::remove_at(&groups.elements[i].objects, j);
                    left--;
                } else
                    j++;
        }
        count = field_e8.count;
        for (i = 0; i < count; )
            if (is_in(field_e8.elements[i].field_0, level)) {
                field_e8.remove_at_out(i);
                count--;
            } else
                i++;
        if (g_selected_object && is_in(g_selected_object, level)) {
            let_go_slot(g_selected_object);
            if (selection_page)
                selection_page->shown_kind = 0;
        }
        if (DAT_00781060.count > 0 && is_in(DAT_00781060.elements[0], level))
            empty_calling(DAT_00781060);
        for (i = 0; i < VEHICLE_LISTS; i++)
            if (g_vehicles_by_sort[i].count > 0 && is_in(g_vehicles_by_sort[i].elements[0], level))
                empty_calling(g_vehicles_by_sort[i]);
        count = DAT_00780ee0.count;
        for (i = 0; i < count; ) {
            if (DAT_00780ee0.elements[i].field_0
                && is_in(DAT_00780ee0.elements[i].field_0, level)) {
                int move = DAT_00780ee0.count - i - 1;
                DAT_00780ee0.elements[i].LS_00498710();
                if (move)
                    memcpy(&DAT_00780ee0.elements[i], &DAT_00780ee0.elements[i + 1],
                           move * sizeof *DAT_00780ee0.elements);
                DAT_00780ee0.count--;
                count--;
            } else
                i++;
        }
        int gone = 0;
        if (g_production_building && is_in(g_production_building, level)) {
            let_go_slot(g_production_building);
            gone = 1;
        }
        if (DAT_00780ecc && is_in(DAT_00780ecc, level)) {
            let_go_slot(DAT_00780ecc);
            gone = 1;
        }
        if (gone && g_production_panel)
            g_production_panel->FUN_004f4190();
        if (g_models_shown.count > 0 && is_in(g_models_shown.elements[0], level))
            g_models_shown.FUN_0056cee0(0, -1, 1);
        if (DAT_00780e0c && is_in(DAT_00780e0c, level))
            let_go_slot(DAT_00780e0c);
        if (g_dialog_objects.count > 0 && is_in(g_dialog_objects.elements[0], level))
            g_dialog_objects.FUN_0056cee0(0, -1, 1);
        for (i = 0; i < field_258.count; i++) {
            LSType_00488a20 *found = &field_258.elements[i];
            if (found->field_0 && FUN_00469320(found->field_4.x, found->field_4.y) == level)
                field_258.elements[i].field_0 = 0;
        }
        field_26c[0] = -1;
        field_26c[1] = -1;
        field_26c[2] = -1;
        field_26c[3] = -1;
    }
    FUN_00519300();
}

CActive *GameInterface::FUN_0047edd0()
{
    int index = -1;
    ListSlot *selected = &this->selected[level_index];
    if (selected->array) {
        if (!selected->next(&index) && selected->array) {
            selected->array->deleting_destructor(1);
            selected->array = 0;
        }
        if (selected->array) {
            index = -1;
            List<Inline>::next_live(this->selected[level_index].array, index);
            ListSlot *list = &this->selected[level_index];
            CActive *vehicle = (CActive *)list->array->elements[index];
            if (!List<Inline>::next_live(list->array, index))
                return vehicle;
        }
    }
    return 0;
}

// The cursors' numbers, by what's selected and what the mouse is doing: the
// highest each of the vehicles has
void GameInterface::FUN_00481a20()
{
    Class_0072eaac cursors;
    cursors.construct();
    switch (mouse_state) {
    case 0: {
        selected[level_index].FUN_00495e80();
        if (selected[level_index].array) {
            int index = -1;
            selected[level_index].next(&index);
            CActive *vehicle = (CActive *)selected[level_index].array->elements[index];
            if (vehicle->player_part()
                && vehicle->player_part()->player->player_bit == part->player->player_bit) {
                field_fc.field_4 = DAT_0072e914;
                index = -1;
                while (List<Inline>::next_live(selected[level_index].array, index)) {
                    cursors.field_4 = DAT_0072e914;
                    ((CActive *)selected[level_index].array->elements[index])
                        ->FUN_00547ac0_s350(&cursors);
                    field_fc.FUN_0045c270(&cursors);
                }
                break;
            }
        }
        field_fc.field_4 = DAT_0072e9e0;
        break;
    }
    case 1:
        field_fc.FUN_0045c2b0(2);
        break;
    case 2:
    case 3:
        field_fc.FUN_0045c2b0(field_208);
        break;
    case 4:
        field_fc.FUN_0045c2b0(field_20c ? field_208 : 1);
        break;
    }
    cursors.destruct();
}
