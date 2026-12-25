// A player's part in a level, PlayerPart (src/player.h): its tick,
// which carries out the orders src/arrays.cpp's functions keep for it; a level
// gone; and the groups made of several units, with their names. The rest of the part is src/part.cpp.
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
#include "objectflags.h"

extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

extern "C" unsigned g_world_tick;        // the game's time, in ticks

static __forceinline Building *building_at(ObjectArray *list, int index)
{
    return static_cast<Building *>(list->elements[index]);
}

// --- arrays a function keeps between its calls ------------------------------

// The orders being carried out (FUN_004c86b0's), made at its first call
extern "C" PendingOrderArray g_carried_out_orders;
extern "C" BYTE DAT_0076cfd4;           // bit 0 once it is
// FUN_004cc940's: how many units have each name, and which numbers are taken
extern "C" NumberArray g_unit_name_numbers;
extern "C" NumberArray DAT_0076cf90;
extern "C" BYTE DAT_0076cfbc;           // bits 0 and 1 for the two
// The same of FUN_004cce50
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
    set_vftable(array, &NumberArrayBase::vftable);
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
    destruct_words(&g_unit_name_numbers);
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

static __forceinline void remove_all(PendingOrderArray *orders)
{
    if (orders->count > 0) {
        PendingOrder *gone = orders->elements;
        for (int count = orders->count; count; count--, gone++)
            gone->deleting_destructor(0);
        orders->count = 0;
    }
}

// 0 to 100 by the time of day, as PlayerPart::light_of_day has it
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

int PlayerPart::FUN_004c86b0(int bits)
{
    if (!player)
        return 0;
    int i;
    if (has_waiting_order) {
        if (!(DAT_0076cfd4 & 1)) {
            DAT_0076cfd4 |= 1;
            construct_array(&g_carried_out_orders);
            register_exit(FUN_004c8f10);
        }
        remove_all(&g_carried_out_orders);
        g_carried_out_orders.set_size(pending_orders.count, -1, 1);
        PendingOrder *from = pending_orders.elements;
        PendingOrder *to = g_carried_out_orders.elements;
        for (int count = pending_orders.count; count--; )
            (to++)->FUN_004c7260(from++);
        remove_all(&pending_orders);
        has_waiting_order = 0;
        int orders = g_carried_out_orders.count;
        for (int k = 0; k < orders; k++)
            switch (g_carried_out_orders.elements[k].kind) {
            case 0: {
                UnitCommand *command = g_carried_out_orders.elements[k].command;
                if (command->type >= 0x151 && command->type <= 0x167) {
                    switch (command->type) {
                    case COMMAND_CREATE_PLATOON:
                    case 0x15d:
                    case 0x15f:
                    case COMMAND_ADD_UNIT_TO_SPECIAL_TAB:
                    case COMMAND_REMOVE_UNIT_FROM_SPECIAL_TAB:
                        FUN_004c9910(command, &g_carried_out_orders.elements[k].objects);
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
                        carry_out_player_command(command);
                        break;
                    }
                } else {
                    int objects = g_carried_out_orders.elements[k].objects.count;
                    for (int n = 0; n < objects; n++) {
                        CActive *object = (CActive *)
                            g_carried_out_orders.elements[k].objects.elements[n];
                        if (object->flags & FLAG_EXISTS) {
                            __try {
                                if (object->player_part()->player->player_bit == player->player_bit)
                                    ((CActive *)g_carried_out_orders.elements[k].objects.elements[n])
                                        ->take_command(command);
                            } __except (1) {
                            }
                        }
                    }
                }
                break;
            }
            case 1:
                player->FUN_0046f830(&g_carried_out_orders.elements[k].record);
                break;
            case 2:
                player->FUN_0046f870(&g_carried_out_orders.elements[k].record);
                break;
            }
        if (g_carried_out_orders.count > 0) {
            PendingOrder *gone = g_carried_out_orders.elements;
            for (int count = g_carried_out_orders.count; count; count--, gone++)
                gone->destruct();
            g_carried_out_orders.count = 0;
        }
    }
    if (player->race == RACE_LC) {
        int time = g_world_tick >> 6 & 0xff;
        if (time != (int)message_time) {
            message_time = time;
            i = -1;
            while (List<Inline>::next_live(sources, i))
                building_at(sources, i)->FUN_00423250(time, 0);
            int percent = light(time);
            i = -1;
            while (List<Inline>::next_live(sources, i))
                building_at(sources, i)->FUN_00423020(percent, 0);
        }
    }
    i = -1;
    while (List<Inline>::next_live(unit_lists, i)) {
        UnitList *unit = unit_lists->elements[i];
        if (unit)
            ++unit->references;
        if (!unit->tick(bits)) {
            List<ByDeleting>::remove(unit_lists, i);
            i--;
            if (game_interface)
                game_interface->unit_list_removed(unit);
        }
        release(unit);
    }
    LS_004cbf20();
    ai->FUN_0057a430(bits);
    return 1;
}

// --- a level gone -----------------------------------------------------------

// Each object told; one that raises an exception is passed over
#define TELL_EACH(list)                                                     \
    i = -1;                                                                 \
    while (List<ByDeleting>::next_live(list, i)) {                          \
        __try {                                                             \
            ((MapObject *)list->elements[i])->leave_level(level);           \
        } __except (1) {                                                    \
        }                                                                   \
    }

static __forceinline bool has_command(const PendingOrder *order)
{
    return order->kind == 0 && order->command;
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
    TELL_EACH(carried_buildings)
    TELL_EACH(field_34)
    TELL_EACH(field_280)
    TELL_EACH(unit_lists)
    TELL_EACH(vehicles)
    int count = objects_to_supply.count;
    int k;
    for (k = 0; k < count; )
        if (part_of(objects_to_supply.elements[k])->level == level) {
            List<ByDeleting>::remove_at(&objects_to_supply, k);
            count--;
        } else {
            k++;
        }
    count = pending_orders.count;
    for (k = 0; k < count; )
        if (has_command(&pending_orders.elements[k]) && pending_orders.elements[k].command->target_object
            && part_of(pending_orders.elements[k].command->target_object)
            && part_of(pending_orders.elements[k].command->target_object)->level == level) {
            pending_orders.remove_at(k);
            count--;
        } else {
            for (int n = 0; n < pending_orders.elements[k].objects.count; )
                if (part_of(pending_orders.elements[k].objects.elements[n])->level == level)
                    List<Inline>::remove_at(&pending_orders.elements[k].objects, n);
                else
                    n++;
            k++;
        }
    if (ai)
        ai->FUN_00579ca0(level);
}

// --- a player's things in the level shown ------------------------------------

extern "C" Level *g_current_level;          // the level shown
extern "C" void __stdcall kill_area(Level *level, int a, int x, int y, int layer,
                                    int b);

// A player's things in the level shown, over all of it and on both layers
// (kill_area is KillArea's), after its part's scripts are told
void __stdcall clear_player_from_level(int player)
{
    Level *level = g_current_level;
    if (!level || player >= 16 || !g_players[player])
        return;
    if (g_players[player]->part_in(level_index(level)))
        g_players[player]->part_in(level_index(level))->ai->FUN_005881b0();
    kill_area(level, 1 << player,
              level->edges.left + (level->edges.right - level->edges.left) / 2,
              level->edges.top + (level->edges.bottom - level->edges.top) / 2, 0, 0xff);
    kill_area(level, 1 << player,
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
        register_exit(destroy);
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
    make_words(&g_unit_name_numbers, DAT_0076cfbc, 1, FUN_004cce10);
    make_words(&DAT_0076cf90, DAT_0076cfbc, 2, FUN_004ccdd0);
    remove_all(&g_unit_name_numbers);
    remove_all(&DAT_0076cf90);
    *id = g_parameters.FUN_004ba710(units_group(player->race));
    g_unit_name_numbers.set_size(g_parameters.groups.elements[*id >> 16].entry_count);
    int i;
    for (i = 0; i < g_unit_name_numbers.count; i++)
        g_unit_name_numbers.elements[i] = 0;
    i = -1;
    while (List<ByDeleting>::next_live(unit_lists, i))
        g_unit_name_numbers.elements[unit_lists->elements[i]->entry_id & 0xffff]++;
    int fewest = 0x7fffffff;
    int found = -1;
    for (i = 0; i < g_unit_name_numbers.count; i++)
        if (g_unit_name_numbers.elements[i] < fewest) {
            fewest = g_unit_name_numbers.elements[i];
            found = i;
        }
    *id = (*id & 0xffff0000) + found;
    i = -1;
    while (List<ByDeleting>::next_live_at(unit_lists, i)) {
        UnitList *unit = unit_lists->elements[i];
        if ((int)unit->entry_id == *id && unit->list_number >= 0) {
            int taken = unit->list_number;
            if (taken >= DAT_0076cf90.count)
                DAT_0076cf90.set_size_called(taken + 1, -1, 1);
            DAT_0076cf90.elements[taken] = 1;
        }
    }
    for (i = 0; i < DAT_0076cf90.count; i++)
        if (!DAT_0076cf90.elements[i])
            break;
    *number = i;
    remove_all(&g_unit_name_numbers);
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
        if ((int)unit->entry_id == *id && unit->units.count > 0 && unit->list_number >= 0) {
            int taken = unit->list_number;
            if (taken >= DAT_0076cf60.count)
                DAT_0076cf60.set_size_called(taken + 1, -1, 1);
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
    if (IS_A(first, OBJECT_BUILDING))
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
                if (IS_A(object, OBJECT_UNIT_LIST)) {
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
                unit->FUN_004c1560(like->entry_id, like->list_number);
            } else {
                FUN_004cce50(&id, &number);
                if ((unsigned)id != unit->entry_id || number != unit->list_number)
                    unit->FUN_004c1560(id, number);
            }
            unit->set_up(-1);
            add_group(unit);
            UnitCommand *command = (UnitCommand *)allocate_command(sizeof(UnitCommand));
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
