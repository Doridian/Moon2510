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
#include "commandnumbers.h"
#include "race.h"
#include "aifeatures.h"
#include "buildingkind.h"
#ifdef PORT
#include "../port/runtime/fixes.h"
#endif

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

// The part's building of a number (Building::ai_number), or 0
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
    BuildingPlan *plan = ai->add_plan(0xff);
    plan->plan_kind = 1;
    plan->building_number = number;
    plan->wanted_parts = count;
}

// Whether it's one of the kinds that make power or pass it on
static __forceinline int is_supply(int kind)
{
    return kind == BUILDING_POWER_PLANT || kind == BUILDING_SOLAR_POWER_PLANT
        || kind == BUILDING_SOLAR_BATTERY || kind == BUILDING_GENERATOR;
}

static __forceinline BOOL needs_power(Building *building)
{
    return (unsigned)building->values()->power_needed > 0;
}

void PartAi::plan_power()
{
    if (features & FEATURE_POWER) {
        ai_flags |= AI_HAS_POWER;
        ObjectArray **list = part->buildings_slot();
        int i = -1;
        if (part->player->race == RACE_LC) {
            int made = 0, needed = 0, given = 0;
            while (List<ByDeleting>::next_live(*list, i)) {
                Building *building = building_at(*list, i);
                int kind = building->building_kind;
                if (!is_supply(kind)) {
                    if (kind == BUILDING_ENERGY_BATTERY)
                        given += building->values()->battery_room;
                    else
                        needed += building->values()->power_needed;
                } else
                    made += building->power_at_best();
            }
            if (given < needed)
                want_building(AI_ENERGY_BATTERY, -1, -1, -1, 0xff);
            if (needed * 2 < made)
                return;
            int number = AI_POWER_PLANT << 16;
            Building *building;
            for (; (building = numbered(part, number)) != 0; number++)
                if (building->carried_count() < 7) {
                    plan_carried(this, number, 7);
                    ai_flags &= ~AI_HAS_POWER;
                    return;
                }
            number = AI_POWER_PLANT << 16;
            while (building_by_number(number))
                number++;
            plan_carried(this, number, 7);
            want_building(AI_POWER_PLANT, number, -1, -1, 0xff);
            ai_flags &= ~AI_HAS_POWER;
            return;
        }
        while (List<ByDeleting>::next_live(*list, i)) {
            Building *building = building_at(*list, i);
            if (is_supply(building->building_kind) || !needs_power(building) || building->is_on
                || !building->is_to_be_on)
                continue;
            int n = -1;
            Building *supplier;
            while ((supplier = building->next_source(&n).object) != 0) {
                int most = supplier->values()->carried_capacity;
            if (supplier->carried_count() >= most)
                    continue;
                int needed = building->values()->power_needed;
                int most_given = supplier->power_available();
                if (most_given - supplier->power_taken() < needed) {
                    int number = supplier->ai_number;
                    int count = supplier->carried_count() + 1;
                    plan_carried(this, number, count);
                    ai_flags &= ~AI_HAS_POWER;
                    return;
                }
            }
            switch ((unsigned)count_of(part, AI_POWER_PLANT)) {
            case 0:
            case 1:
                next_random();
            case 2:
                next_random();
            }
            if (next_random() & 1 && part->player->race == RACE_UCS
                && count_inline(part, AI_POWER_PLANT) > 0)
                want_building(AI_ENERGY_TRANSMITTER, -1, high_byte(building->position.x),
                              high_byte(building->position.y), 0xff);
            else
                want_building(AI_POWER_PLANT, -1, high_byte(building->position.x),
                              high_byte(building->position.y), 0xff);
        }
    } else
        ai_flags |= AI_HAS_POWER;
}

// --- its launchers ---------------------------------------------------------------------

// The first of an enemy's buildings in the level of a kind, or of any for -1
static __forceinline Building *enemy_building(PartAi *ai, int kind)
{
    Player *enemy = g_players[ai->chosen_enemy];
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

void PartAi::fire_superweapons()
{
    if (!(features & FEATURE_SUPERWEAPON))
        return;
    choose_enemy();
    if (chosen_enemy < 0)
        return;
    for (int number = 0x170000; number < 0x170004; number++) {
        Building *launcher = numbered(part, number);
        if (!launcher)
            continue;
        while (buildings_to_attack.count && !(buildings_to_attack.elements[0]->flags & 2))
            List<ByDeleting>::remove_at(&buildings_to_attack, 0);
        Building *target = 0;
        if (buildings_to_attack.count)
            target = (Building *)buildings_to_attack.elements[0];
        for (int i = 0; i < building_kinds_to_attack.count; i++) {
#ifdef PORT
            if (target && is_mended(MEND_FIRST_TARGET))     // (as in send_attack, src/aiplan.cpp)
                break;
#endif
            target = enemy_building(this, building_kinds_to_attack.elements[i]);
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
            if (launcher->is_weather_ready() && part->get_level()->can_rain())
                fire(launcher, COMMAND_CREATE_RAIN_STORM, target);
            else if (launcher->is_weather_ready() && part->get_level()->can_rain_meteors())
                fire(launcher, COMMAND_CREATE_METEOR_RAIN, target);
        } else
            fire(launcher, COMMAND_BUILDING_SUPER_ATTACK, target);
    }
}
