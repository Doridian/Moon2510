// A player's part in a level, Class_00733b90 (src/player.h): its tick
// (0x4c86b0), which carries out the orders src/arrays.cpp's functions keep
// for it, a level gone (0x4caaa0), and the units made of several objects
// (0x4ca340). The rest of the part is src/part.cpp.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "params.h"
#include "game.h"
#include "lists.h"
#include "arrays.h"

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

extern "C" unsigned DAT_00767a50;        // the game's time, in ticks

static __forceinline Class_0072c744 *building_at(Class_0072bcd4 *list, int index)
{
    return static_cast<Class_0072c744 *>(list->field_4[index]);
}

// --- arrays a function keeps between its calls ------------------------------

// The orders being carried out: 0x4c86b0's, made at its first call
extern "C" Class_00733bb4 DAT_0076cfc0;
extern "C" BYTE DAT_0076cfd4;           // bit 0 once it is
// 0x4cc940's: how many units have each name, and which numbers are taken
extern "C" Class_0072b6a0 DAT_0076cfa8;
extern "C" Class_0072b6a0 DAT_0076cf90;
extern "C" BYTE DAT_0076cfbc;           // bits 0 and 1 for the two
// 0x4cce50's
extern "C" Class_0072b6a0 DAT_0076cf78;
extern "C" Class_0072b6a0 DAT_0076cf60;
extern "C" BYTE DAT_0076cf8c;

void __cdecl FUN_004c8f10();           // src/arrays.cpp
void __cdecl FUN_004ccdd0();
void __cdecl FUN_004cce10();
void __cdecl FUN_004cd310();
void __cdecl FUN_004cd350();

static __forceinline void destruct_words(Class_0072b6a0 *array)
{
    set_vftable(array, &Class_0072b6b0::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

void __cdecl FUN_004ccdd0()
{
    destruct_words(&DAT_0076cf90);
}

void __cdecl FUN_004cce10()
{
    destruct_words(&DAT_0076cfa8);
}

void __cdecl FUN_004cd310()
{
    destruct_words(&DAT_0076cf60);
}

void __cdecl FUN_004cd350()
{
    destruct_words(&DAT_0076cf78);
}

// --- the tick ---------------------------------------------------------------

static __forceinline void remove_all(Class_00733bb4 *orders)
{
    if (orders->field_8 > 0) {
        Type_004c99a0 *gone = orders->field_4;
        for (int count = orders->field_8; count; count--, gone++)
            gone->FUN_004d2ad0(0);
        orders->field_8 = 0;
    }
}

// 0 to 100 by the time of day, as 0x4c95d0 has it
static __forceinline int light(int time)
{
    if (time > 0x46 && time <= 0x5f)
        return (time - 0x46) * 100 / 25;
    if (time > 0xb4 && time <= 0xd2)
        return (0xd2 - time) * 100 / 30;
    if (time > 0x5f && time <= 0xb4)
        return 100;
    return 0;
}

int Class_00733b90::FUN_004c86b0(int a)
{
    if (!field_8)
        return 0;
    int i;
    if (field_108) {
        if (!(DAT_0076cfd4 & 1)) {
            DAT_0076cfd4 |= 1;
            construct_array(&DAT_0076cfc0);
            FUN_0071e4c5(FUN_004c8f10);
        }
        remove_all(&DAT_0076cfc0);
        DAT_0076cfc0.FUN_004d22b0(field_10c.field_8, -1, 1);
        Type_004c99a0 *from = field_10c.field_4;
        Type_004c99a0 *to = DAT_0076cfc0.field_4;
        for (int count = field_10c.field_8; count--; )
            (to++)->FUN_004c7260(from++);
        remove_all(&field_10c);
        field_108 = 0;
        int orders = DAT_0076cfc0.field_8;
        for (int k = 0; k < orders; k++)
            switch (DAT_0076cfc0.field_4[k].field_0) {
            case 0: {
                Class_0072dd94 *command = DAT_0076cfc0.field_4[k].field_4;
                if (command->field_c >= 0x151 && command->field_c <= 0x167) {
                    switch (command->field_c) {
                    case 0x151:
                    case 0x15d:
                    case 0x15f:
                    case 0x166:
                    case 0x167:
                        FUN_004c9910(command, &DAT_0076cfc0.field_4[k].field_8);
                        break;
                    case 0x152:
                    case 0x153:
                    case 0x154:
                    case 0x155:
                    case 0x156:
                    case 0x157:
                    case 0x158:
                    case 0x159:
                    case 0x15a:
                    case 0x15b:
                    case 0x15c:
                    case 0x15e:
                    case 0x160:
                    case 0x161:
                    case 0x162:
                    case 0x163:
                    case 0x164:
                    case 0x165:
                        FUN_004c96e0(command);
                        break;
                    }
                } else {
                    int objects = DAT_0076cfc0.field_4[k].field_8.field_8;
                    for (int n = 0; n < objects; n++) {
                        Class_0072b6fc *object = (Class_0072b6fc *)
                            DAT_0076cfc0.field_4[k].field_8.field_4[n];
                        if (object->field_4 & 2) {
                            __try {
                                if (object->FUN_00477690()->field_8->field_30 == field_8->field_30)
                                    ((Class_0072b6fc *)DAT_0076cfc0.field_4[k].field_8.field_4[n])
                                        ->FUN_0040df70(command);
                            } __except (1) {
                            }
                        }
                    }
                }
                break;
            }
            case 1:
                field_8->FUN_0046f830(&DAT_0076cfc0.field_4[k].field_1c);
                break;
            case 2:
                field_8->FUN_0046f870(&DAT_0076cfc0.field_4[k].field_1c);
                break;
            }
        if (DAT_0076cfc0.field_8 > 0) {
            Type_004c99a0 *gone = DAT_0076cfc0.field_4;
            for (int count = DAT_0076cfc0.field_8; count; count--, gone++)
                gone->FUN_004c9c50();
            DAT_0076cfc0.field_8 = 0;
        }
    }
    if (field_8->field_2c == 3) {
        int time = DAT_00767a50 >> 6 & 0xff;
        if (time != (int)field_4c) {
            field_4c = time;
            i = -1;
            while (List<Inline>::next_live(field_28, i))
                building_at(field_28, i)->FUN_00423250(time, 0);
            int percent = light(time);
            i = -1;
            while (List<Inline>::next_live(field_28, i))
                building_at(field_28, i)->FUN_00423020(percent, 0);
        }
    }
    i = -1;
    while (List<Inline>::next_live(field_38, i)) {
        Class_00733594 *unit = field_38->field_4[i];
        if (unit)
            ++unit->field_8;
        if (!unit->FUN_004776d0(a)) {
            List<ByDeleting>::remove(field_38, i);
            i--;
            if (field_14)
                field_14->FUN_004895c0(unit);
        }
        release(unit);
    }
    int waiting = field_e0.field_8;
    for (int k = 0; k < waiting; )
        if (field_e0.field_4[k].field_4-- <= 0) {
            if (field_d8)
                FUN_006755b0(field_d8, field_e0.field_4[k].field_0);
            field_e0.remove_at(k);
            waiting--;
        } else {
            k++;
        }
    field_12c->FUN_0057a430(a);
    return 1;
}

// --- a level gone -----------------------------------------------------------

// Each object told; one that raises an exception is passed over
#define TELL_EACH(list)                                                     \
    i = -1;                                                                 \
    while (List<ByDeleting>::next_live(list, i)) {                          \
        __try {                                                             \
            ((Class_00730aec *)list->field_4[i])->FUN_00547ac0_s15(level);  \
        } __except (1) {                                                    \
        }                                                                   \
    }

static __forceinline bool has_command(const Type_004c99a0 *order)
{
    return order->field_0 == 0 && order->field_4;
}

static __forceinline Class_00733b90 *part_of(Class_0073d150 *object)
{
    return ((Class_00730aec *)object)->FUN_00477690();
}

// Its objects told, and what's of the level's parts out of the objects
// waiting for a building and out of the orders
void Class_00733b90::FUN_004caaa0(Class_0073a940 *level)
{
    int i;
    TELL_EACH(field_2c)
    TELL_EACH(field_30)
    TELL_EACH(field_34)
    TELL_EACH(field_280)
    TELL_EACH(field_38)
    TELL_EACH(field_40)
    int count = field_f4.field_8;
    int k;
    for (k = 0; k < count; )
        if (part_of(field_f4.field_4[k])->field_c == level) {
            List<ByDeleting>::remove_at(&field_f4, k);
            count--;
        } else {
            k++;
        }
    count = field_10c.field_8;
    for (k = 0; k < count; )
        if (has_command(&field_10c.field_4[k]) && field_10c.field_4[k].field_4->field_24
            && part_of(field_10c.field_4[k].field_4->field_24)
            && part_of(field_10c.field_4[k].field_4->field_24)->field_c == level) {
            field_10c.remove_at(k);
            count--;
        } else {
            for (int n = 0; n < field_10c.field_4[k].field_8.field_8; )
                if (part_of(field_10c.field_4[k].field_8.field_4[n])->field_c == level)
                    List<Inline>::remove_at(&field_10c.field_4[k].field_8, n);
                else
                    n++;
            k++;
        }
    if (field_12c)
        field_12c->FUN_00579ca0(level);
}

// --- a player's things in the level shown ------------------------------------

extern "C" Class_0073a940 *DAT_00767abc;    // the level shown
extern "C" void __stdcall FUN_004d0920(Class_0073a940 *level, int a, int x, int y, int layer,
                                       int b);

// A player's things in the level shown, over all of it and on both layers
// (0x4d0920 is KillArea's), after its part's scripts are told
void __stdcall FUN_004d1ab0(int player)
{
    Class_0073a940 *level = DAT_00767abc;
    if (!level || player >= 16 || !DAT_00767a6c[player])
        return;
    if (DAT_00767a6c[player]->FUN_0046ded0(level_index(level)))
        DAT_00767a6c[player]->FUN_0046ded0(level_index(level))->field_12c->FUN_005881b0();
    FUN_004d0920(level, 1 << player,
                 level->field_8.left + (level->field_8.right - level->field_8.left) / 2,
                 level->field_8.top + (level->field_8.bottom - level->field_8.top) / 2, 0, 0xff);
    FUN_004d0920(level, 1 << player,
                 level->field_8.left + (level->field_8.right - level->field_8.left) / 2,
                 level->field_8.top + (level->field_8.bottom - level->field_8.top) / 2, 1, 0xff);
}

// --- a unit made of several objects -----------------------------------------

static __forceinline void make_words(Class_0072b6a0 *array, BYTE &made, BYTE bit,
                                     void (__cdecl *destroy)())
{
    if (!(made & bit)) {
        made |= bit;
        construct_array(array);
        FUN_0071e4c5(destroy);
    }
}

static __forceinline void remove_all(Class_0072b6a0 *array)
{
    if (array->field_8 > 0)
        array->field_8 = 0;
}

// The parameters' group of the units with lists, by the player's race
static __forceinline int units_group(int race)
{
    switch (race) {
    case 1:
        return 6;
    case 2:
        return 5;
    case 3:
        return 7;
    }
    return 5;
}

void Class_00733b90::FUN_004cc940(int *id, int *number)
{
    make_words(&DAT_0076cfa8, DAT_0076cfbc, 1, FUN_004cce10);
    make_words(&DAT_0076cf90, DAT_0076cfbc, 2, FUN_004ccdd0);
    remove_all(&DAT_0076cfa8);
    remove_all(&DAT_0076cf90);
    *id = DAT_00767ac0.FUN_004ba710(units_group(field_8->field_2c));
    DAT_0076cfa8.set_size(DAT_00767ac0.field_4.field_4[*id >> 16].field_c);
    int i;
    for (i = 0; i < DAT_0076cfa8.field_8; i++)
        DAT_0076cfa8.field_4[i] = 0;
    i = -1;
    while (List<ByDeleting>::next_live(field_38, i))
        DAT_0076cfa8.field_4[field_38->field_4[i]->field_c & 0xffff]++;
    int fewest = 0x7fffffff;
    int found = -1;
    for (i = 0; i < DAT_0076cfa8.field_8; i++)
        if (DAT_0076cfa8.field_4[i] < fewest) {
            fewest = DAT_0076cfa8.field_4[i];
            found = i;
        }
    *id = (*id & 0xffff0000) + found;
    i = -1;
    while (List<ByDeleting>::next_live_at(field_38, i)) {
        Class_00733594 *unit = field_38->field_4[i];
        if ((int)unit->field_c == *id && unit->field_158 >= 0) {
            int taken = unit->field_158;
            if (taken >= DAT_0076cf90.field_8)
                DAT_0076cf90.FUN_006c5cd0(taken + 1, -1, 1);
            DAT_0076cf90.field_4[taken] = 1;
        }
    }
    for (i = 0; i < DAT_0076cf90.field_8; i++)
        if (!DAT_0076cf90.field_4[i])
            break;
    *number = i;
    remove_all(&DAT_0076cfa8);
    remove_all(&DAT_0076cf90);
}

void Class_00733b90::FUN_004cce50(int *id, int *number)
{
    make_words(&DAT_0076cf78, DAT_0076cf8c, 1, FUN_004cd350);
    make_words(&DAT_0076cf60, DAT_0076cf8c, 2, FUN_004cd310);
    remove_all(&DAT_0076cf78);
    remove_all(&DAT_0076cf60);
    *id = DAT_00767ac0.FUN_004ba710(units_group(field_8->field_2c));
    DAT_0076cf78.set_size(DAT_00767ac0.field_4.field_4[*id >> 16].field_c);
    int i;
    for (i = 0; i < DAT_0076cf78.field_8; i++)
        DAT_0076cf78.field_4[i] = 0;
    i = -1;
    while (List<ByDeleting>::next_live(field_38, i))
        if (field_38->field_4[i]->field_114.field_8 > 0)
            DAT_0076cf78.field_4[field_38->field_4[i]->field_c & 0xffff]++;
    int fewest = 0x7fffffff;
    int found = -1;
    for (i = 0; i < DAT_0076cf78.field_8; i++)
        if (DAT_0076cf78.field_4[i] < fewest) {
            fewest = DAT_0076cf78.field_4[i];
            found = i;
        }
    remove_all(&DAT_0076cf78);
    *id = (*id & 0xffff0000) + found;
    *number = fewest;
    i = -1;
    while (List<ByDeleting>::next_live(field_38, i)) {
        Class_00733594 *unit = field_38->field_4[i];
        if ((int)unit->field_c == *id && unit->field_114.field_8 > 0 && unit->field_158 >= 0) {
            int taken = unit->field_158;
            if (taken >= DAT_0076cf60.field_8)
                DAT_0076cf60.FUN_006c5cd0(taken + 1, -1, 1);
            DAT_0076cf60.field_4[taken] = 1;
        }
    }
    for (i = 0; i < DAT_0076cf60.field_8; i++)
        if (!DAT_0076cf60.field_4[i])
            break;
    *number = i;
    remove_all(&DAT_0076cf78);
    remove_all(&DAT_0076cf60);
}

// The command 0x115: a unit with a list made of the objects given, unless
// the first is a building, or they're another player's, or none can be in one
void Class_00733b90::FUN_004ca340(Class_0072b384 *objects)
{
    if (objects->field_8 == 0)
        return;
    Class_0072b6fc *first = (Class_0072b6fc *)objects->field_4[0];
    if ((first->FUN_00404110() & 0x10101) == 0x10101)
        return;
    if (first->FUN_00477690()
        && first->FUN_00477690()->field_8->field_30 != field_8->field_30)
        return;
    int count = objects->field_8;
    for (int k = 0; k < count; k++)
        if (!((Class_0072b6fc *)objects->field_4[k])->IsMoving()) {
            int id, number;
            int commanded = 0;
            int kinds = 0;
            Class_00733594 *unit = (Class_00733594 *)FUN_006f32e0(sizeof(Class_00733594));
            unit = unit ? unit->FUN_004c12d0() : 0;
            FUN_004cc940(&id, &number);
            unit->FUN_004c1520(id, number);
            unit->FUN_004c1820(0);
            unit->FUN_004776b0(this);
            FUN_004cb420(0xd, 0);
            Class_0072b6fc *object = 0;
            Class_00733594 *like = 0;
            int count = objects->field_8;
            for (int i = 0; i < count; i++) {
                Class_0072b6fc *before = object;
                object = (Class_0072b6fc *)objects->field_4[i];
                if (object)
                    ++object->field_8;
                release(before);
                if ((object->FUN_00404110() & 0x20101) == 0x20101) {
                    if (!commanded) {
                        commanded = 1;
                        kinds |= 1 << object->FUN_00410c30();
                    }
                    object->FUN_0040df00(unit, 1);
                    if (!like && ((Class_00733594 *)object)->field_114.field_8 == 0) {
                        like = (Class_00733594 *)object;
                        if (like)
                            ++like->field_8;
                    }
                } else {
                    if (!commanded)
                        kinds |= 1 << object->FUN_00410c30();
                    object->FUN_0040df00(unit, 1);
                }
            }
            if (like) {
                unit->FUN_004c1560(like->field_c, like->field_158);
            } else {
                FUN_004cce50(&id, &number);
                if ((unsigned)id != unit->field_c || number != unit->field_158)
                    unit->FUN_004c1560(id, number);
            }
            unit->FUN_00547ac0(-1);
            FUN_004cd3a0(unit);
            Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
            command = command ? command->FUN_00455b50(0x2c) : 0;
            switch (kinds) {
            case 1:
                command->field_10[0] = 0;
                break;
            case 2:
                command->field_10[0] = 1;
                break;
            case 4:
                command->field_10[0] = 2;
                break;
            default:
                command->field_10[0] = 0;
            }
            unit->FUN_005463a0_s346(command);
            release(command);
            release(like);
            release(object);
            release(unit);
            return;
        }
}
