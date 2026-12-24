// The computer player's buildings in a level (src/ai.h): the power they
// need, and what its launchers aim at.
#include <windows.h>
#include <string.h>
#include "ai.h"
#include "player.h"
#include "part.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "lists.h"
#include "mission.h"
#include "race.h"

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    g_random_state = g_random_state * 214013 + 2531011;
    return (g_random_state >> 16) & 0x7fff;
}

static __forceinline Building *building_at(ObjectArray *list, int index)
{
    return static_cast<Building *>(list->elements[index]);
}

// The part's building of a number (Building's field_2ec), or 0
static __forceinline Building *numbered(PlayerPart *part, int number)
{
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i)) {
        Building *building = building_at(list->array, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

// How many buildings the part has of a kind, by those numbers: the walk out
// of line, and inline
static __forceinline int count_of(PlayerPart *part, int kind)
{
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int count = 0;
    int i = -1;
    while (list->next(&i))
        if ((building_at(list->array, i)->ai_number & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}
static __forceinline int count_inline(PlayerPart *part, int kind)
{
    ObjectArray **list = part->buildings_slot();
    int count = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(*list, i))
        if ((building_at(*list, i)->ai_number & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

// --- power --------------------------------------------------------------------------

// Something carried by a building meant to be built: count of it
static __forceinline void plan_carried(PartAi *ai, int number, int count)
{
    Type_0058f470 *plan = ai->FUN_0057ceb0(0xff);
    plan->field_0 = 1;
    plan->field_8 = number;
    plan->field_18 = count;
}

// Whether it's one of the kinds that make power or pass it on
static __forceinline int is_supply(int kind)
{
    return kind == 1 || kind == 2 || kind == 0x17 || kind == 0x16;
}

static __forceinline BOOL needs_power(Building *building)
{
    return (unsigned)building->values()->field_d4 > 0;
}

void PartAi::FUN_00586280()
{
    if (features & 0x400) {
        ai_flags |= 0x10;
        ObjectArray **list = part->buildings_slot();
        int i = -1;
        if (part->player->race == RACE_LC) {
            int made = 0, needed = 0, given = 0;
            while (List<ByDeleting>::next_live(*list, i)) {
                Building *building = building_at(*list, i);
                int kind = building->building_kind;
                if (!is_supply(kind)) {
                    if (kind == 4)
                        given += building->values()->field_f0;
                    else
                        needed += building->values()->field_d4;
                } else
                    made += building->FUN_004203c0();
            }
            if (given < needed)
                want_building(5, -1, -1, -1, 0xff);
            if (needed * 2 < made)
                return;
            int number = 0x10000;
            Building *building;
            for (; (building = numbered(part, number)) != 0; number++)
                if (building->FUN_0042efe0() < 7) {
                    plan_carried(this, number, 7);
                    ai_flags &= ~0x10;
                    return;
                }
            number = 0x10000;
            while (FUN_005784a0(number))
                number++;
            plan_carried(this, number, 7);
            want_building(1, number, -1, -1, 0xff);
            ai_flags &= ~0x10;
            return;
        }
        while (List<ByDeleting>::next_live(*list, i)) {
            Building *building = building_at(*list, i);
            if (is_supply(building->building_kind) || !needs_power(building) || building->is_on
                || !building->is_to_be_on)
                continue;
            int n = -1;
            Building *supplier;
            while ((supplier = building->FUN_0041f150(&n).object) != 0) {
                int most = supplier->values()->field_e0;
            if (supplier->FUN_0042efe0() >= most)
                    continue;
                int needed = building->values()->field_d4;
                int most_given = supplier->FUN_00422d30();
                if (most_given - supplier->FUN_00422d70() < needed) {
                    int number = supplier->ai_number;
                    int count = supplier->FUN_0042efe0() + 1;
                    plan_carried(this, number, count);
                    ai_flags &= ~0x10;
                    return;
                }
            }
            switch ((unsigned)count_of(part, 1)) {
            case 0:
            case 1:
                next_random();
            case 2:
                next_random();
            }
            if (next_random() & 1 && part->player->race == RACE_UCS && count_inline(part, 1) > 0)
                want_building(4, -1, high_byte(building->position.x), high_byte(building->position.y),
                              0xff);
            else
                want_building(1, -1, high_byte(building->position.x), high_byte(building->position.y),
                              0xff);
        }
    } else
        ai_flags |= 0x10;
}

// --- its launchers ---------------------------------------------------------------------

// The first of an enemy's buildings in the level of a kind, or of any for -1
static __forceinline Building *enemy_building(PartAi *ai, int kind)
{
    Player *enemy = g_players[ai->field_ec];
    Level *level = ai->part->get_level();
    if (!enemy)
        return 0;
    ListSlot *list
        = (ListSlot *)enemy->part_in(level_index(level))->buildings_slot();
    int i = -1;
    while (list->next(&i)) {
        Building *building = building_at(list->array, i);
        if (building->building_kind == kind || kind < 0)
            return building;
    }
    return 0;
}

// A launcher told to fire at an object's tile
static __forceinline void fire(Building *launcher, int type, Building *target)
{
    UnitCommand *command = make_command(type);
    command->parameters[0] = high_byte(target->position.x);
    command->parameters[1] = high_byte(target->position.y);
    launcher->give_command(command);
    release(command);
}

void PartAi::FUN_00580b30()
{
    if (!(features & 0x80000))
        return;
    FUN_0057e850();
    if (field_ec < 0)
        return;
    for (int number = 0x170000; number < 0x170004; number++) {
        Building *launcher = numbered(part, number);
        if (!launcher)
            continue;
        while (field_20c.count && !(field_20c.elements[0]->flags & 2))
            List<ByDeleting>::remove_at(&field_20c, 0);
        Building *target = 0;
        if (field_20c.count)
            target = (Building *)field_20c.elements[0];
        for (int i = 0; i < field_2b0.count; i++) {
            target = enemy_building(this, field_2b0.elements[i]);
            if (target)
                break;
        }
        if (!target)
            target = enemy_building(this, 1);
        if (!target)
            target = enemy_building(this, 2);
        if (!target)
            target = enemy_building(this, -1);
        if (!target)
            continue;
        if (part->player->race == RACE_LC) {
            if (launcher->FUN_00434a10() && part->get_level()->FUN_00568160())
                fire(launcher, 0x131, target);
            else if (launcher->FUN_00434a10() && part->get_level()->FUN_00568180())
                fire(launcher, 0x132, target);
        } else
            fire(launcher, 0x120, target);
    }
}
