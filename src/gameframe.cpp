// The interface (Class_00730f90, src/game.h) made, destroyed, saved and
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

#pragma inline_depth(255)

extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_00759f2c;            // the tick
extern "C" const GUID DAT_0073ded8;     // no id
extern "C" int *DAT_0076cbbc;           // the objects a command is for (src/orders.cpp),
extern "C" int DAT_0076cbc0;            // and how many there's room for
extern "C" const Class_0072eaac::Values DAT_0072e914;
extern "C" const Class_0072eaac::Values DAT_0072e9e0;
extern "C" int __stdcall FUN_00495e00(const Type_0047ae00 *a, const Type_0047ae00 *b);
extern "C" void FUN_00519300();         // the money given: the first amount again

// What the panel's pages show (src/pagestatics.cpp)
extern "C" Class_0073d150 *DAT_00781414;
extern "C" Class_0072bcd4 DAT_00781060;
const int VEHICLE_LISTS = 14;
extern "C" Class_00733c50 DAT_00780f10[VEHICLE_LISTS];
extern "C" PageArray<Type_00780ee4, Class_00734390> DAT_00780ee0;
extern "C" Class_0072c744 *DAT_00780ed4;
extern "C" Class_0073d150 *DAT_00780ecc;
extern "C" Class_0072bcd4 DAT_00780e18;
extern "C" Class_00730aec *DAT_00780e0c;
extern "C" Class_0072bcd4 DAT_00780df8;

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
    if (list.field_8 > 0) {
        Type_00404820 *gone = (Type_00404820 *)list.field_4;
        for (int count = list.field_8; count; count--, gone++)
            gone->FUN_00404820(0);
        list.field_8 = 0;
    }
}

template <class A>
static __forceinline void empty(A &list)
{
    if (list.field_8 > 0) {
        Class_0073d150 **gone = list.field_4;
        for (int count = list.field_8; count; count--, gone++)
            let_go(*gone);
        list.field_8 = 0;
    }
}

template <class A>
static __forceinline void empty_calling(A &list)
{
    if (list.field_8 > 0) {
        Class_0073d150 **gone = list.field_4;
        for (int count = list.field_8; count; count--, gone++)
            FUN_00497010(gone);
        list.field_8 = 0;
    }
}

static __forceinline void construct(Type_00491420 *numbers)
{
    numbers->field_0 = 0;
    numbers->field_4 = 0;
    numbers->field_8 = 0;
}

static __forceinline void destroy(Type_00491420 *numbers)
{
    if (numbers->field_8)
        FUN_0071e2bc(numbers->field_8);
}

// The players' files as none has come
static __forceinline void forget_files(Type_00493d70 *files)
{
    files->field_0 = 0;
    files->field_4 = 0;
    if (files->field_8.field_8 > 0)
        files->field_8.field_8 = 0;
    files->field_1c = DAT_0073ded8;
    files->field_2c = DAT_0073ded8;
}

// The tip closed and let go of
static __forceinline void close_tip(Class_00730f90 *game)
{
    game->field_394 = 0;
    let_go_slot(game->field_320);
    if (game->field_388 && game->field_388->FUN_00546c50_s3())
        game->field_388->FUN_0063aa60();
    if (game->field_388)
        game->field_388->FUN_00462c20();
    game->field_388 = 0;
}

static __forceinline int levels_open()
{
    int open = 0;
    for (int i = 0; i < LEVELS; i++)
        if (DAT_00767aac[i])
            open++;
    return open;
}

// Whether a level but the first is open
static __forceinline int other_levels()
{
    for (int i = 1; i < LEVELS; i++)
        if (DAT_00767aac[i])
            return 1;
    return 0;
}

static __forceinline Class_0073ca8c *make_menu(int id)
{
    Class_0073ca8c *menu = (Class_0073ca8c *)FUN_006f32e0(sizeof(Class_0073ca8c));
    return menu ? menu->FUN_0066a300(LoadMenuA(0, MAKEINTRESOURCE(id))) : 0;
}

static __forceinline Class_0073ca8c *game_menu()
{
    if (levels_open() >= 2 || other_levels())
        return make_menu(MENU_LEVELS);
    if (DAT_00a3ea10 & 4)
        return make_menu(MENU_MACHINES);
    if (DAT_009d0944)
        return make_menu(MENU_CAMPAIGN);
    return make_menu(MENU_ALONE);
}

Class_00730f90 *Class_00730f90::FUN_0047b4b0()
{
    int i;
    FUN_006ffb60();
    for (i = 0; i < LEVELS; i++)
        field_c[i].field_0 = 0;
    construct_array(&field_24);
    field_3c.FUN_005381f0();
    construct_array(&field_e8);
    field_fc.FUN_0045c1e0();
    field_22c.field_0 = 0;
    field_22c.field_2 = 0;
    field_22c.field_4 = 0;
    field_232.field_0 = 0;
    field_232.field_2 = 0;
    field_232.field_4 = 0;
    field_240.FUN_00495e50(FUN_00495e00);
    set_vftable(&field_240, &Class_00731024::vftable);
    construct_array(&field_258);
    field_298.field_0 = 0;
    field_298.field_2 = 0;
    field_298.field_4 = 0;
    field_2a4.FUN_005269f0();
    for (i = 0; i < LEVELS; i++)
        field_2cc[i].init();
    field_2dc.FUN_004b85d0();
    field_320 = 0;
    field_33c = 0;
    field_344 = 0;
    field_348 = 0;
    field_34c = 0;
    field_350 = 0;
    field_354 = 0;
    field_380.init();
    field_388 = 0;
    construct_array(&field_398);
    construct(&field_3b4);
    construct(&field_3c0);
    construct(&field_3cc);
    for (i = 0; i < PLAYERS; i++)
        construct(&field_3e8[i]);
    field_4a8.field_0 = 0;
    for (i = 0; i < PLAYERS; i++) {
        field_4ac[i].field_0 = 0;
        field_4ac[i].field_4 = 0;
        construct_array(&field_4ac[i].field_8);
        field_4ac[i].field_1c = DAT_0073ded8;
        field_4ac[i].field_2c = DAT_0073ded8;
    }
    set_vftable(this, &Class_00730f90::vftable);

    field_38 = -1;
    field_338 = -1;
    field_220 = -1;
    field_8 = 0;
    field_20 = 1;
    field_204 = 0;
    field_205 = 0;
    field_214 = 2;
    let_go_shown(field_344);
    let_go_shown(field_348);
    let_go_shown(field_34c);
    let_go_shown(field_350);
    let_go_shown(field_354);
    field_340 = 0;
    field_28c = 0;
    field_290 = 0;
    field_294 = -1;
    field_298.field_4 = 0xffff;
    field_2a0 = -1;
    let_go_shown(field_33c);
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
    field_1fc = DAT_00759f2c - 10000;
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

void Class_00730f90::FUN_0047bbd0()
{
    int i;
    set_vftable(this, &Class_00730f90::vftable);
    if (field_340) {
        field_340->FUN_00669b20();
        field_340 = 0;
    }
    if (field_394 > 0)
        close_tip(this);
    let_go_slot(DAT_00781414);
    empty_deleting(DAT_00781060);
    for (i = 0; i < VEHICLE_LISTS; i++)
        empty_deleting(DAT_00780f10[i]);
    if (DAT_00780ee0.field_8 > 0) {
        Type_00780ee4 *gone = DAT_00780ee0.field_4;
        for (int count = DAT_00780ee0.field_8; count; count--, gone++)
            gone->FUN_004972e0(0);
        DAT_00780ee0.field_8 = 0;
    }
    let_go_slot(DAT_00780ed4);
    let_go_slot(DAT_00780ecc);
    empty_deleting(DAT_00780e18);
    let_go_slot(DAT_00780e0c);
    empty_deleting(DAT_00780df8);
    let_go_slot(field_320);
    FUN_00519300();
    field_398.FUN_004970f0(0, -1, 1);
    if (field_3d8)
        FUN_0071e2bc(field_3d8);
    if (field_3e0)
        FUN_0071e2bc(field_3e0);
    if (DAT_0076cbbc)
        FUN_0071e2bc(DAT_0076cbbc);
    DAT_0076cbbc = 0;
    DAT_0076cbc0 = 0;

    for (i = PLAYERS - 1; i >= 0; i--)
        field_4ac[i].field_8.FUN_00496260();
    if (field_4a8.field_0)
        FUN_0056d130(&field_4a8.field_0);
    for (i = PLAYERS - 1; i >= 0; i--)
        field_3e8[i].FUN_00491410();
    destroy(&field_3cc);
    destroy(&field_3c0);
    destroy(&field_3b4);
    set_vftable(&field_398, &Class_00731014::vftable);
    if (field_398.field_4) {
        Type_00497460 *gone = field_398.field_4;
        for (int count = field_398.field_8; count; count--, gone++)
            gone->FUN_00497460(0);
        FUN_0071e2bc(field_398.field_4);
        field_398.field_4 = 0;
    }
    set_vftable(&field_398, &Class_0072b394::vftable);
    if (field_388)
        field_388->FUN_00462c20();
    field_380.release();
    field_380.field_0 = 0;
    if (field_354)
        field_354->FUN_00462c20();
    if (field_350)
        field_350->FUN_00462c20();
    if (field_34c)
        field_34c->FUN_00462c20();
    if (field_348)
        field_348->FUN_00462c20();
    if (field_344)
        field_344->FUN_00462c20();
    if (field_33c)
        field_33c->FUN_00462c20();
    if (field_320)
        field_320->give_up();
    field_2dc.FUN_004b8620();
    for (i = LEVELS - 1; i >= 0; i--) {
        field_2cc[i].release();
        field_2cc[i].field_0 = 0;
    }
    field_2a4.FUN_00526aa0();
    field_258.LS_004983b0();
    field_240.FUN_00495fe0();
    field_fc.FUN_0054f920();
    field_e8.FUN_00496b70();
    field_3c.FUN_00538460();
    field_24.FUN_004967b0();
    for (i = LEVELS - 1; i >= 0; i--)
        if (field_c[i].field_0)
            FUN_0056d130(&field_c[i].field_0);
    set_vftable(this, &Class_0072b394::vftable);
}

void Class_00730f90::FUN_0047c130()
{
    if (field_8)
        FUN_0048a8d0();
    if (!field_340)
        field_340 = game_menu();
    if (levels_open() < 2)
        FUN_00490f90();
    if (DAT_00a3ea10 & 4) {
        for (int i = 0; i < PLAYERS; i++) {
            forget_files(&field_4ac[i]);
            if (DAT_00767a6c[i] && DAT_00767a6c[i]->field_4c == 1)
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
        stream->field_8 = STATUS_MISUSE

int Class_00730f90::FUN_0047c300(Class_0073d078 *stream)
{
    int i;
    if (!Class_0073d138::FUN_006ffb90(stream))
        return 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_8);
    for (i = 0; i < LEVELS; i++)
        STREAM_PART(field_c[i], FUN_00497040);
    read_value(stream, field_1c);
    read_value(stream, field_20);
    STREAM_PART(field_24, FUN_004957c0);
    read_value(stream, field_38);
    FUN_00538790(stream, &field_3c);
    STREAM_PART((Class_0073d138 &)field_fc, FUN_006ffb90);
    read_value(stream, field_1fc);
    read_value(stream, field_200);
    read_value(stream, field_204);
    read_value(stream, field_205);
    read_value(stream, field_208);
    read_value(stream, field_20c);
    read_value(stream, field_210);
    read_value(stream, field_214);
    read_value(stream, field_218);
    read_value(stream, field_21c);
    FUN_00476ea0(stream, &field_220);
    read_value(stream, field_224);
    read_value(stream, field_228);
    STREAM_PART(field_22c, FUN_006ff8e0);
    STREAM_PART(field_232, FUN_006ff8e0);
    read_value(stream, field_238);
    read_value(stream, field_23c);
    STREAM_PART(field_240, FUN_004951f0);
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
    STREAM_PART(field_298, FUN_006ff8e0);
    read_value(stream, field_2a0);
    STREAM_PART(field_2a4, FUN_00526b00);
    for (i = 0; i < LEVELS; i++)
        LS_00716a40(stream, &field_2cc[i]);
    STREAM_PART((Class_0073d138 &)field_2dc, FUN_006ffb90);
    read_object(stream, DAT_00781414);
    STREAM_PART(DAT_00781060, FUN_004159c0);
    for (i = 0; i < VEHICLE_LISTS; i++)
        STREAM_PART(DAT_00780f10[i], FUN_004159c0);
    STREAM_PART(*(Class_00734390 *)&DAT_00780ee0, FUN_00524800);
    read_object(stream, DAT_00780ed4);
    read_object(stream, DAT_00780ecc);
    STREAM_PART(DAT_00780e18, FUN_004159c0);
    read_object(stream, DAT_00780e0c);
    STREAM_PART(DAT_00780df8, FUN_004159c0);
    read_object(stream, field_320);
    STREAM_PART(field_e8, FUN_00495a60);
    read_value(stream, field_324);
    read_value(stream, field_328);
    read_value(stream, field_32c);
    read_value(stream, field_330);
    read_value(stream, field_334);
    return 1;
}

int Class_00730f90::FUN_0047c790(Class_0073d078 *stream)
{
    int i;
    if (!Class_0073d138::FUN_006ffbb0(stream))
        return 0;
    stream->FUN_006ef0b0((Class_0073d150 *)field_8);
    for (i = 0; i < LEVELS; i++)
        STREAM_PART(field_c[i], FUN_004970b0);
    write_value(stream, field_1c);
    write_value(stream, field_20);
    STREAM_PART(field_24, FUN_004959b0);
    write_value(stream, field_38);
    FUN_00538560(stream, &field_3c);
    STREAM_PART((Class_0073d138 &)field_fc, FUN_006ffbb0);
    write_value(stream, field_1fc);
    write_value(stream, field_200);
    write_value(stream, field_204);
    write_value(stream, field_205);
    write_value(stream, field_208);
    write_value(stream, field_20c);
    write_value(stream, field_210);
    write_value(stream, field_214);
    write_value(stream, field_218);
    write_value(stream, field_21c);
    FUN_00476f40(stream, field_220);
    write_value(stream, field_224);
    write_value(stream, field_228);
    STREAM_PART(field_22c, FUN_006ff930);
    STREAM_PART(field_232, FUN_006ff930);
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
    STREAM_PART(field_298, FUN_006ff930);
    write_value(stream, field_2a0);
    STREAM_PART(field_2a4, FUN_00526e50);
    for (i = 0; i < LEVELS; i++)
        write_text(stream, field_2cc[i].field_0->field_c);
    STREAM_PART((Class_0073d138 &)field_2dc, FUN_006ffbb0);
    stream->FUN_006ef0b0(DAT_00781414);
    STREAM_PART(DAT_00781060, FUN_00474150);
    for (i = 0; i < VEHICLE_LISTS; i++)
        STREAM_PART(DAT_00780f10[i], FUN_00474150);
    STREAM_PART(*(Class_00734390 *)&DAT_00780ee0, FUN_005249e0);
    stream->FUN_006ef0b0(DAT_00780ed4);
    stream->FUN_006ef0b0(DAT_00780ecc);
    STREAM_PART(DAT_00780e18, FUN_00474150);
    stream->FUN_006ef0b0(DAT_00780e0c);
    STREAM_PART(DAT_00780df8, FUN_00474150);
    stream->FUN_006ef0b0(field_320);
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
    if (field_8.field_4) {
        FUN_0071e2bc(field_8.field_4);
        field_8.field_4 = 0;
    }
    set_vftable(&field_8, &Class_0072b394::vftable);
    if (field_0)
        field_0->give_up();
}

Class_00730f90 *Class_00730f90::FUN_0047ba20(unsigned flags)
{
    FUN_0047bbd0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- a game begins, and a level goes ----------------------------------------------

void Class_00730f90::FUN_0047cfa0()
{
    field_3c.FUN_005389c0();
    field_340 = game_menu();
    if (levels_open() < 2)
        FUN_00490f90();
    field_1fc = DAT_00759f2c - 10000;
    let_go_slot(DAT_00781414);
    empty(DAT_00781060);
    for (int i = 0; i < VEHICLE_LISTS; i++)
        empty(DAT_00780f10[i]);
    if (DAT_00780ee0.field_8 > 0) {
        Type_00780ee4 *gone = DAT_00780ee0.field_4;
        for (int count = DAT_00780ee0.field_8; count; count--, gone++) {
            gone->field_8.FUN_00438a50();
            FUN_00497010(&gone->field_0);
        }
        DAT_00780ee0.field_8 = 0;
    }
    let_go_slot(DAT_00780ed4);
    let_go_slot(DAT_00780ecc);
    empty(DAT_00780e18);
    let_go_slot(DAT_00780e0c);
    empty(DAT_00780df8);
    let_go_slot(field_320);
}

static __forceinline int is_in(Class_0073d150 *object, Class_0073a940 *level)
{
    return ((Class_00730aec *)object)->FUN_00477690()->FUN_004c82b0() == level;
}

void Class_00730f90::FUN_0047d9a0(Class_0073a940 *level, int all)
{
    int i;
    if (!level) {
        if (field_8) {
            FUN_00480330(0);
            FUN_00489f80(1, 0, 0);
            FUN_004834d0(-1, 1);
        }
    } else {
        int index;
        for (index = 0; index < LEVELS; index++)
            if (DAT_00767aac[index] == level)
                goto found;
        index = -1;
found:
        if (field_8 && field_8->FUN_004c82b0() == level) {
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
        field_3c.LS_005398b0(level);
        for (i = 0; i < field_24.field_8; i++) {
            Class_0072b384 *group = &field_24.field_4[i].field_4;
            for (int j = 0; j < group->field_8; )
                if (is_in(group->field_4[j], level))
                    List<ByDestructor>::remove_at(group, j);
                else
                    j++;
        }
        for (i = 0; i < field_e8.field_8; )
            if (is_in(field_e8.field_4[i].field_0, level))
                field_e8.remove_at_out(i);
            else
                i++;
        if (DAT_00781414 && is_in(DAT_00781414, level)) {
            let_go_slot(DAT_00781414);
            if (field_344)
                field_344->field_1d8 = 0;
        }
        if (DAT_00781060.field_8 > 0 && is_in(DAT_00781060.field_4[0], level))
            empty_calling(DAT_00781060);
        for (i = 0; i < VEHICLE_LISTS; i++)
            if (DAT_00780f10[i].field_8 > 0 && is_in(DAT_00780f10[i].field_4[0], level))
                empty_calling(DAT_00780f10[i]);
        for (i = 0; i < DAT_00780ee0.field_8; ) {
            Type_00780ee4 *shown = &DAT_00780ee0.field_4[i];
            if (shown->field_0 && is_in(shown->field_0, level)) {
                int move = DAT_00780ee0.field_8 - i - 1;
                shown->LS_00498710();
                if (move)
                    memcpy(&DAT_00780ee0.field_4[i], &DAT_00780ee0.field_4[i + 1],
                           move * sizeof *shown);
                DAT_00780ee0.field_8--;
            } else
                i++;
        }
        int gone = 0;
        if (DAT_00780ed4 && is_in(DAT_00780ed4, level)) {
            let_go_slot(DAT_00780ed4);
            gone = 1;
        }
        if (DAT_00780ecc && is_in(DAT_00780ecc, level)) {
            let_go_slot(DAT_00780ecc);
            gone = 1;
        }
        if (gone && DAT_00a3d258)
            DAT_00a3d258->FUN_004f4190();
        if (DAT_00780e18.field_8 > 0 && is_in(DAT_00780e18.field_4[0], level))
            DAT_00780e18.FUN_0056cee0(0, -1, 1);
        if (DAT_00780e0c && is_in(DAT_00780e0c, level))
            let_go_slot(DAT_00780e0c);
        if (DAT_00780df8.field_8 > 0 && is_in(DAT_00780df8.field_4[0], level))
            DAT_00780df8.FUN_0056cee0(0, -1, 1);
        for (i = 0; i < field_258.field_8; i++) {
            LSType_00488a20 *found = &field_258.field_4[i];
            if (found->field_0 && FUN_00469320(found->field_4.field_0, found->field_4.field_2) == level)
                field_258.field_4[i].field_0 = 0;
        }
        field_26c[0] = -1;
        field_26c[1] = -1;
        field_26c[2] = -1;
        field_26c[3] = -1;
    }
    FUN_00519300();
}

Class_0072b6fc *Class_00730f90::FUN_0047edd0()
{
    int index = -1;
    Type_00455890 *selected = &field_c[field_1c];
    if (selected->field_0) {
        if (!selected->FUN_00455890(&index) && selected->field_0) {
            selected->field_0->FUN_00416340(1);
            selected->field_0 = 0;
        }
        if (selected->field_0) {
            index = -1;
            List<Inline>::next_live(field_c[field_1c].field_0, index);
            Type_00455890 *list = &field_c[field_1c];
            Class_0072b6fc *vehicle = (Class_0072b6fc *)list->field_0->field_4[index];
            if (!List<Inline>::next_live(list->field_0, index))
                return vehicle;
        }
    }
    return 0;
}

// The cursors' numbers, by what's selected and what the mouse is doing: the
// highest each of the vehicles has
void Class_00730f90::FUN_00481a20()
{
    Class_0072eaac cursors;
    cursors.FUN_0045c1e0();
    switch (field_204) {
    case 0: {
        field_c[field_1c].FUN_00495e80();
        if (field_c[field_1c].field_0) {
            int index = -1;
            field_c[field_1c].FUN_00455890(&index);
            Class_0072b6fc *vehicle = (Class_0072b6fc *)field_c[field_1c].field_0->field_4[index];
            if (vehicle->FUN_00477690()
                && vehicle->FUN_00477690()->field_8->field_30 == field_8->field_8->field_30) {
                field_fc.field_4 = DAT_0072e914;
                index = -1;
                while (List<Inline>::next_live(field_c[field_1c].field_0, index)) {
                    cursors.field_4 = DAT_0072e914;
                    ((Class_0072b6fc *)field_c[field_1c].field_0->field_4[index])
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
    cursors.FUN_0054f920();
}
