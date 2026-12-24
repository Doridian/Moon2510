// A player's part in a level, PlayerPart (src/player.h): its tick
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
#include "commandnumbers.h"
#include "race.h"
#include "objectkind.h"

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

extern "C" unsigned g_world_tick;        // the game's time, in ticks

static __forceinline Building *building_at(ObjectArray *list, int index)
{
    return static_cast<Building *>(list->elements[index]);
}

// --- arrays a function keeps between its calls ------------------------------

// The orders being carried out: 0x4c86b0's, made at its first call
extern "C" Class_00733bb4 DAT_0076cfc0;
extern "C" BYTE DAT_0076cfd4;           // bit 0 once it is
// 0x4cc940's: how many units have each name, and which numbers are taken
extern "C" NumberArray DAT_0076cfa8;
extern "C" NumberArray DAT_0076cf90;
extern "C" BYTE DAT_0076cfbc;           // bits 0 and 1 for the two
// 0x4cce50's
extern "C" NumberArray DAT_0076cf78;
extern "C" NumberArray DAT_0076cf60;
extern "C" BYTE DAT_0076cf8c;

void __cdecl FUN_004c8f10();           // src/arrays.cpp
void __cdecl FUN_004ccdd0();
void __cdecl FUN_004cce10();
void __cdecl FUN_004cd310();
void __cdecl FUN_004cd350();

static __forceinline void destruct_words(NumberArray *array)
{
    set_vftable(array, &Class_0072b6b0::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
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
    if (orders->count > 0) {
        PendingOrder *gone = orders->elements;
        for (int count = orders->count; count; count--, gone++)
            gone->deleting_destructor(0);
        orders->count = 0;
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

int PlayerPart::FUN_004c86b0(int a)
{
    if (!player)
        return 0;
    int i;
    if (field_108) {
        if (!(DAT_0076cfd4 & 1)) {
            DAT_0076cfd4 |= 1;
            construct_array(&DAT_0076cfc0);
            FUN_0071e4c5(FUN_004c8f10);
        }
        remove_all(&DAT_0076cfc0);
        DAT_0076cfc0.FUN_004d22b0(pending_orders.count, -1, 1);
        PendingOrder *from = pending_orders.elements;
        PendingOrder *to = DAT_0076cfc0.elements;
        for (int count = pending_orders.count; count--; )
            (to++)->FUN_004c7260(from++);
        remove_all(&pending_orders);
        field_108 = 0;
        int orders = DAT_0076cfc0.count;
        for (int k = 0; k < orders; k++)
            switch (DAT_0076cfc0.elements[k].field_0) {
            case 0: {
                UnitCommand *command = DAT_0076cfc0.elements[k].field_4;
                if (command->type >= 0x151 && command->type <= 0x167) {
                    switch (command->type) {
                    case COMMAND_CREATE_PLATOON:
                    case 0x15d:
                    case 0x15f:
                    case COMMAND_ADD_UNIT_TO_SPECIAL_TAB:
                    case COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB:
                        FUN_004c9910(command, &DAT_0076cfc0.elements[k].field_8);
                        break;
                    case COMMAND_RESEARCH_ITEM:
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
                    case COMMAND_BUILD_FROM_ORBIT:
                    case 0x161:
                    case 0x162:
                    case 0x163:
                    case 0x164:
                    case 0x165:
                        FUN_004c96e0(command);
                        break;
                    }
                } else {
                    int objects = DAT_0076cfc0.elements[k].field_8.count;
                    for (int n = 0; n < objects; n++) {
                        CActive *object = (CActive *)
                            DAT_0076cfc0.elements[k].field_8.elements[n];
                        if (object->flags & 2) {
                            __try {
                                if (object->player_part()->player->player_bit == player->player_bit)
                                    ((CActive *)DAT_0076cfc0.elements[k].field_8.elements[n])
                                        ->FUN_0040df70(command);
                            } __except (1) {
                            }
                        }
                    }
                }
                break;
            }
            case 1:
                player->FUN_0046f830(&DAT_0076cfc0.elements[k].field_1c);
                break;
            case 2:
                player->FUN_0046f870(&DAT_0076cfc0.elements[k].field_1c);
                break;
            }
        if (DAT_0076cfc0.count > 0) {
            PendingOrder *gone = DAT_0076cfc0.elements;
            for (int count = DAT_0076cfc0.count; count; count--, gone++)
                gone->destruct();
            DAT_0076cfc0.count = 0;
        }
    }
    if (player->race == RACE_LC) {
        int time = g_world_tick >> 6 & 0xff;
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
    while (List<Inline>::next_live(unit_lists, i)) {
        UnitList *unit = unit_lists->elements[i];
        if (unit)
            ++unit->references;
        if (!unit->FUN_004776d0(a)) {
            List<ByDeleting>::remove(unit_lists, i);
            i--;
            if (game_interface)
                game_interface->FUN_004895c0(unit);
        }
        release(unit);
    }
    LS_004cbf20();
    ai->FUN_0057a430(a);
    return 1;
}

// --- a level gone -----------------------------------------------------------

// Each object told; one that raises an exception is passed over
#define TELL_EACH(list)                                                     \
    i = -1;                                                                 \
    while (List<ByDeleting>::next_live(list, i)) {                          \
        __try {                                                             \
            ((MapObject *)list->elements[i])->FUN_00547ac0_s15(level);      \
        } __except (1) {                                                    \
        }                                                                   \
    }

static __forceinline bool has_command(const PendingOrder *order)
{
    return order->field_0 == 0 && order->field_4;
}

static __forceinline PlayerPart *part_of(CountedObject *object)
{
    return ((MapObject *)object)->player_part();
}

// Its objects told, and what's of the level's parts out of the objects
// waiting for a building and out of the orders
void PlayerPart::FUN_004caaa0(Level *level)
{
    int i;
    TELL_EACH(buildings)
    TELL_EACH(field_30)
    TELL_EACH(field_34)
    TELL_EACH(field_280)
    TELL_EACH(unit_lists)
    TELL_EACH(vehicles)
    int count = field_f4.count;
    int k;
    for (k = 0; k < count; )
        if (part_of(field_f4.elements[k])->level == level) {
            List<ByDeleting>::remove_at(&field_f4, k);
            count--;
        } else {
            k++;
        }
    count = pending_orders.count;
    for (k = 0; k < count; )
        if (has_command(&pending_orders.elements[k]) && pending_orders.elements[k].field_4->target_object
            && part_of(pending_orders.elements[k].field_4->target_object)
            && part_of(pending_orders.elements[k].field_4->target_object)->level == level) {
            pending_orders.remove_at(k);
            count--;
        } else {
            for (int n = 0; n < pending_orders.elements[k].field_8.count; )
                if (part_of(pending_orders.elements[k].field_8.elements[n])->level == level)
                    List<Inline>::remove_at(&pending_orders.elements[k].field_8, n);
                else
                    n++;
            k++;
        }
    if (ai)
        ai->FUN_00579ca0(level);
}

// --- a player's things in the level shown ------------------------------------

extern "C" Level *g_current_level;          // the level shown
extern "C" void __stdcall FUN_004d0920(Level *level, int a, int x, int y, int layer,
                                       int b);

// A player's things in the level shown, over all of it and on both layers
// (0x4d0920 is KillArea's), after its part's scripts are told
void __stdcall FUN_004d1ab0(int player)
{
    Level *level = g_current_level;
    if (!level || player >= 16 || !g_players[player])
        return;
    if (g_players[player]->part_in(level_index(level)))
        g_players[player]->part_in(level_index(level))->ai->FUN_005881b0();
    FUN_004d0920(level, 1 << player,
                 level->edges.left + (level->edges.right - level->edges.left) / 2,
                 level->edges.top + (level->edges.bottom - level->edges.top) / 2, 0, 0xff);
    FUN_004d0920(level, 1 << player,
                 level->edges.left + (level->edges.right - level->edges.left) / 2,
                 level->edges.top + (level->edges.bottom - level->edges.top) / 2, 1, 0xff);
}

// --- a unit made of several objects -----------------------------------------

static __forceinline void make_words(NumberArray *array, BYTE &made, BYTE bit,
                                     void (__cdecl *destroy)())
{
    if (!(made & bit)) {
        made |= bit;
        construct_array(array);
        FUN_0071e4c5(destroy);
    }
}

static __forceinline void remove_all(NumberArray *array)
{
    if (array->count > 0)
        array->count = 0;
}

// The parameters' group of the units with lists, by the player's race
static __forceinline int units_group(int race)
{
    switch (race) {
    case RACE_UCS:
        return 6;
    case RACE_ED:
        return 5;
    case RACE_LC:
        return 7;
    }
    return 5;
}

void PlayerPart::FUN_004cc940(int *id, int *number)
{
    make_words(&DAT_0076cfa8, DAT_0076cfbc, 1, FUN_004cce10);
    make_words(&DAT_0076cf90, DAT_0076cfbc, 2, FUN_004ccdd0);
    remove_all(&DAT_0076cfa8);
    remove_all(&DAT_0076cf90);
    *id = g_parameters.FUN_004ba710(units_group(player->race));
    DAT_0076cfa8.set_size(g_parameters.groups.elements[*id >> 16].entry_count);
    int i;
    for (i = 0; i < DAT_0076cfa8.count; i++)
        DAT_0076cfa8.elements[i] = 0;
    i = -1;
    while (List<ByDeleting>::next_live(unit_lists, i))
        DAT_0076cfa8.elements[unit_lists->elements[i]->entry_id & 0xffff]++;
    int fewest = 0x7fffffff;
    int found = -1;
    for (i = 0; i < DAT_0076cfa8.count; i++)
        if (DAT_0076cfa8.elements[i] < fewest) {
            fewest = DAT_0076cfa8.elements[i];
            found = i;
        }
    *id = (*id & 0xffff0000) + found;
    i = -1;
    while (List<ByDeleting>::next_live_at(unit_lists, i)) {
        UnitList *unit = unit_lists->elements[i];
        if ((int)unit->entry_id == *id && unit->field_158 >= 0) {
            int taken = unit->field_158;
            if (taken >= DAT_0076cf90.count)
                DAT_0076cf90.FUN_006c5cd0(taken + 1, -1, 1);
            DAT_0076cf90.elements[taken] = 1;
        }
    }
    for (i = 0; i < DAT_0076cf90.count; i++)
        if (!DAT_0076cf90.elements[i])
            break;
    *number = i;
    remove_all(&DAT_0076cfa8);
    remove_all(&DAT_0076cf90);
}

void PlayerPart::FUN_004cce50(int *id, int *number)
{
    make_words(&DAT_0076cf78, DAT_0076cf8c, 1, FUN_004cd350);
    make_words(&DAT_0076cf60, DAT_0076cf8c, 2, FUN_004cd310);
    remove_all(&DAT_0076cf78);
    remove_all(&DAT_0076cf60);
    *id = g_parameters.FUN_004ba710(units_group(player->race));
    DAT_0076cf78.set_size(g_parameters.groups.elements[*id >> 16].entry_count);
    int i;
    for (i = 0; i < DAT_0076cf78.count; i++)
        DAT_0076cf78.elements[i] = 0;
    i = -1;
    while (List<ByDeleting>::next_live(unit_lists, i))
        if (unit_lists->elements[i]->units.count > 0)
            DAT_0076cf78.elements[unit_lists->elements[i]->entry_id & 0xffff]++;
    int fewest = 0x7fffffff;
    int found = -1;
    for (i = 0; i < DAT_0076cf78.count; i++)
        if (DAT_0076cf78.elements[i] < fewest) {
            fewest = DAT_0076cf78.elements[i];
            found = i;
        }
    remove_all(&DAT_0076cf78);
    *id = (*id & 0xffff0000) + found;
    *number = fewest;
    i = -1;
    while (List<ByDeleting>::next_live(unit_lists, i)) {
        UnitList *unit = unit_lists->elements[i];
        if ((int)unit->entry_id == *id && unit->units.count > 0 && unit->field_158 >= 0) {
            int taken = unit->field_158;
            if (taken >= DAT_0076cf60.count)
                DAT_0076cf60.FUN_006c5cd0(taken + 1, -1, 1);
            DAT_0076cf60.elements[taken] = 1;
        }
    }
    for (i = 0; i < DAT_0076cf60.count; i++)
        if (!DAT_0076cf60.elements[i])
            break;
    *number = i;
    remove_all(&DAT_0076cf78);
    remove_all(&DAT_0076cf60);
}

// The command 0x115: a unit with a list made of the objects given, unless
// the first is a building, or they're another player's, or none can be in one
void PlayerPart::FUN_004ca340(OrderArray *objects)
{
    if (objects->count == 0)
        return;
    CActive *first = (CActive *)objects->elements[0];
    if ((first->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING)
        return;
    if (first->player_part()
        && first->player_part()->player->player_bit != player->player_bit)
        return;
    int count = objects->count;
    for (int k = 0; k < count; k++)
        if (!((CActive *)objects->elements[k])->IsMoving()) {
            int id, number;
            int commanded = 0;
            int kinds = 0;
            UnitList *unit = (UnitList *)allocate_cleared(sizeof(UnitList));
            unit = unit ? unit->construct() : 0;
            FUN_004cc940(&id, &number);
            unit->FUN_004c1520(id, number);
            unit->FUN_004c1820(0);
            unit->set_player_part(this);
            say(0xd, 0);
            CActive *object = 0;
            UnitList *like = 0;
            int count = objects->count;
            for (int i = 0; i < count; i++) {
                CActive *before = object;
                object = (CActive *)objects->elements[i];
                if (object)
                    ++object->references;
                release(before);
                if ((object->class_bits() & OBJECT_UNIT_LIST) == OBJECT_UNIT_LIST) {
                    if (!commanded) {
                        commanded = 1;
                        kinds |= 1 << object->FUN_00410c30();
                    }
                    object->set_leader(unit, 1);
                    if (!like && ((UnitList *)object)->units.count == 0) {
                        like = (UnitList *)object;
                        if (like)
                            ++like->references;
                    }
                } else {
                    if (!commanded)
                        kinds |= 1 << object->FUN_00410c30();
                    object->set_leader(unit, 1);
                }
            }
            if (like) {
                unit->FUN_004c1560(like->entry_id, like->field_158);
            } else {
                FUN_004cce50(&id, &number);
                if ((unsigned)id != unit->entry_id || number != unit->field_158)
                    unit->FUN_004c1560(id, number);
            }
            unit->FUN_00547ac0(-1);
            FUN_004cd3a0(unit);
            UnitCommand *command = (UnitCommand *)FUN_004614b0(sizeof(UnitCommand));
            command = command ? command->construct(0x38) : 0;
            switch (kinds) {
            case 1:
                command->parameters[0] = 0;
                break;
            case 2:
                command->parameters[0] = 1;
                break;
            case 4:
                command->parameters[0] = 2;
                break;
            default:
                command->parameters[0] = 0;
            }
            unit->give_command(command);
            release(command);
            release(like);
            release(object);
            release(unit);
            return;
        }
}
