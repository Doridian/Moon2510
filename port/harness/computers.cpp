// Whole games of computer players against each other (tools/computers.py):
//
//   MOON_COMPUTERS=SCRIPT  every place is the computer's from its first tick on, a person's too, with
//                      this script (of Scripts\AIPlayers); every 1000 ticks how each player
//                      does goes to the log, and what's left when one has nothing left
//   MOON_COMPUTER_MENDS=PLACE:NAMES;...  which of the original's faults (port/runtime/fixes.h)
//                      are mended for the computer player at a place, in its own tick: so mended
//                      ones and others play in one game. NAMES are $MOON_MENDS's
//   MOON_COMPUTER_SEED=N   the world's chance at the first tick, so that games differ and the same
//                      game can be had again
//   MOON_COMPUTER_TARGET=KIND  the scripts' lists of targets filled, which no script of the game's does
//                      with both: the chosen enemy's newest building, and this kind of building
//                      (BuildingKind); where each attack goes is in the log
//
// It counts what PlayerPart tells its computer player, whose methods the linker's --wrap
// sends through here (tools/port.py, COMPUTER_TOLD).
#include <string>                       // (before windows.h, whose max is a macro)
#include "../platform/system.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../runtime/fixes.h"
#include "../../src/ai.h"
#include "../../src/aifeatures.h"
#include "../../src/building.h"
#include "../../src/player.h"
#include "../../src/part.h"
#include "../../src/command.h"
#include "../../src/commandnumbers.h"
#include "../../src/objectflags.h"
#include "../../src/vehicle.h"
#include "../../src/lists.h"
#include "../../src/region.h"
#include "../../src/race.h"
#include "../../src/mission.h"
#include "play/trace.h"

extern "C" unsigned g_world_tick;
extern "C" int g_random_state;
extern "C" int g_ai_enemies_are_computers;   // or else computer players only fight persons
extern "C" WORD region_distance(MapRegion *from, MapRegion *to);
extern "C" int GetStartingPointX(PlayerPart *player);
extern "C" int GetStartingPointY(PlayerPart *player);
extern "C" void SetAIScript(PlayerPart *player, const char *name);
extern "C" void native_add_building_to_attack(PlayerPart *player, CountedObject *object);
extern "C" void native_clear_building_kinds_to_attack(PlayerPart *player);
extern "C" void native_add_building_kind_to_attack(PlayerPart *player, int value);

namespace {

const int PLACES = 16;

struct Told {
    int buildings, buildings_lost, vehicles, vehicles_lost;
    int failed;                         // orders for buildings that couldn't be carried out,
    int no_way;                         // and those for a place that the first builder has no way to
    int hiding, hiding_cost;            // units made that hide their friends, and what they cost
    unsigned may_hide;                  // the tick from which it could make one
    // Every 100 ticks: the groups that attack and have units, and those with one that hides them;
    int groups, groups_with_hiding;
    int in_groups, hidden;              // those groups' units, those of them that are hidden,
    int hidden_seen;                    // and those that somebody sees all the same (by radar)
    int lost_in_groups, lost_hidden;    // of the vehicles lost those of a group, and the hidden ones of these
    int fetches, needless;              // looks at a transporter on its way for a hero, and at one whose
                                        // hero stands at its starting point already
    int stands;                         // looks at a first builder that had nothing to do,
    int looks;                          // of so many
    unsigned gone;                      // the tick at which nothing was left
    bool has_played, is_defeated;       // what the kind of game's script says of it
    unsigned mends;
    bool has_own_mends;
} g_told[PLACES];

// A copy: read_mends changes the environment
std::string environment(const char *name)
{
    const char *const text = getenv(name);
    return text ? text : "";
}

const char *script()
{
    static const std::string name = environment("MOON_COMPUTERS");
    return name.empty() ? 0 : name.c_str();
}

// $MOON_COMPUTER_MENDS, by moon_choose_mends, which reads $MOON_MENDS
void read_mends()
{
    static bool done;
    if (done)
        return;
    done = true;
    const unsigned usual = moon_mends;
    const bool is_set = getenv("MOON_MENDS") != 0;
    const std::string kept = environment("MOON_MENDS");
    std::string left = environment("MOON_COMPUTER_MENDS");
    while (!left.empty()) {
        const size_t end = left.find(';');
        const std::string one = left.substr(0, end);
        left.erase(0, end == std::string::npos ? end : end + 1);
        const size_t colon = one.find(':');
        const int place = atoi(one.c_str());
        if (colon == std::string::npos || place < 0 || place >= PLACES)
            continue;
        platform::os::set_environment("MOON_MENDS", one.substr(colon + 1).c_str());
        if (!moon_choose_mends(false))
            say("MOON_COMPUTER_MENDS has a name that isn't there\n");
        g_told[place].mends = moon_mends;
        g_told[place].has_own_mends = true;
    }
    platform::os::set_environment("MOON_MENDS", is_set ? kept.c_str() : 0);
    moon_mends = usual;
}

// Whether a unit has a way to a tile of the surface, as its movement goes
bool has_way(MapObject *unit, int x, int y)
{
    const int kind = (int)(unit->entry_values[0x98 / 4] >> 3 & 1);
    MapRegion *from = region_at((unit->position.x >> 8) & 0xff, (unit->position.y >> 8) & 0xff, unit->position.z >> 13, kind);
    MapRegion *to = region_at(x, y, 0, kind);
    return from && to && (from == to || region_distance(from, to));
}

// The game's ticks: the world's go on from an earlier one's
unsigned ticks()
{
    static const unsigned first = g_world_tick;
    return g_world_tick - first;
}

Told &told(const PartAi *ai) { return g_told[ai->part->player_number & (PLACES - 1)]; }

int count_live(ListSlot *list)
{
    int count = 0, i = -1;
    while (list->next(&i))
        count++;
    return count;
}

void set_target(PartAi *ai)
{
    static const char *const kind = getenv("MOON_COMPUTER_TARGET");
    static Position last[PLACES];
    if (!kind || ai->chosen_enemy < 0)
        return;
    const int place = ai->part->player_number & (PLACES - 1);
    if (!ai->buildings_to_attack.count) {
        PlayerPart *enemy = g_players[ai->chosen_enemy]->part_in(level_index(ai->part->get_level()));
        ListSlot *list = (ListSlot *)enemy->buildings_slot();
        Building *newest = 0;
        int i = -1;
        while (list->next(&i))
            newest = (Building *)list->array->elements[i];
        if (!newest)
            return;
        native_add_building_to_attack(ai->part, newest);
        native_clear_building_kinds_to_attack(ai->part);
        native_add_building_kind_to_attack(ai->part, atoi(kind));
    }
    const Position &at = ai->attack_point;
    if (at.x == last[place].x && at.y == last[place].y)
        return;
    last[place] = at;
    const MapObject *first = (MapObject *)ai->buildings_to_attack.elements[0];
    char line[200];
    sprintf(line, "computer: tick %u place %d: attack goes to %d,%d; first on the list is %d,%d\n", ticks(), place, at.x, at.y,
            (first->position.x >> 8) & 0xff, (first->position.y >> 8) & 0xff);
    say(line);
}

// Who the kind of game's script has declared defeated: their own computer player's ticks end with that
void look_for_defeated(PartAi *ai)
{
    for (int place = 0; place < PLACES; place++) {
        PlayerPart *part = g_players[place] ? g_players[place]->part_in(level_index(ai->part->get_level())) : 0;
        Told &its = g_told[place];
        const bool plays = part && part->get_ai() && part->get_ai()->features & FEATURE_PLAYS;
        its.has_played |= plays;
        if (plays || !its.has_played || its.is_defeated)
            continue;
        its.is_defeated = true;
        char line[80];
        sprintf(line, "computer: tick %u place %d is defeated\n", ticks(), place);
        say(line);
    }
}

// $MOON_COMPUTER_MAP=TICK: the ground round each first builder then, a letter a tile: B itself, + what
// it has a way to, - what it hasn't, and # where nothing goes
void show_ground(PartAi *ai)
{
    static const char *const when = getenv("MOON_COMPUTER_MAP");
    if (!when || ticks() != (unsigned)atoi(when) || !ai->builders.count || !(ai->builders.elements[0]->flags & 2))
        return;
    MapObject *const builder = (MapObject *)ai->builders.elements[0];
    const int at_x = (builder->position.x >> 8) & 0xff, at_y = (builder->position.y >> 8) & 0xff;
    const int kind = (int)(builder->entry_values[0x98 / 4] >> 3 & 1);
    say(("computer: ground round the builder of place " + std::to_string(ai->part->player_number) + " at "
         + std::to_string(at_x) + "," + std::to_string(at_y) + "\n").c_str());
    for (int y = at_y - 24; y <= at_y + 24; y++) {
        std::string line;
        for (int x = at_x - 36; x <= at_x + 36; x++)
            line += x < 0 || y < 0 || x > 255 || y > 255 ? ' ' : x == at_x && y == at_y ? 'B'
                    : !region_at(x, y, 0, kind) ? '#' : has_way(builder, x, y) ? '+' : '-';
        say((line + "\n").c_str());
    }
}

void look(PartAi *ai)
{
    PlayerPart *part = ai->part;
    Told &its = told(ai);
    const int buildings = count_live((ListSlot *)part->buildings_slot());
    const int vehicles = count_live((ListSlot *)part->vehicles_slot());
    if (ai->builders.count && ai->builders.elements[0]->flags & 2) {
        const ScriptedUnit *builder = (ScriptedUnit *)ai->builders.elements[0];
        its.looks++;
        its.stands += !builder->command_in_hand.object && !builder->command;
    }
    if (ticks() % 100 == 0) {
        const UnitListArray *const kinds[] = {&ai->attack_groups, &ai->air_attack_groups, &ai->ship_attack_groups};
        const WORD others = ~(part->friends | part->lent_view);
        for (const UnitListArray *groups : kinds)
            for (int i = 0; i < groups->count; i++) {
                UnitList *const group = groups->elements[i];
                its.groups += group->units.count != 0;
                its.groups_with_hiding += group->units.count && group->hides_friends();
                for (int j = 0; j < group->units.count; j++) {
                    const CActive *const unit = (CActive *)group->units.elements[j].listed_unit;
                    its.in_groups++;
                    if ((unit->hidden_from | unit->hidden_from_before) & others) {
                        its.hidden++;
                        its.hidden_seen += ((unit->seen_by | unit->seen_by_before) & others) != 0;
                    }
                }
            }
    }
    ResearchAi *const research = part->player->get_research_ai();
    if (!its.may_hide && research->record_by_role[ROLE_SHADOW] != -1)
        its.may_hide = ticks();
    for (int i = 0; i < ai->transporters.count; i++) {
        const ScriptedUnit *transporter = (ScriptedUnit *)ai->transporters.elements[i];
        const UnitCommand *command = (UnitCommand *)transporter->command_in_hand.object;
        if (!(transporter->flags & 2) || !command || command->type != COMMAND_TRANSPORTER_GET_UNIT || !command->target_object)
            continue;
        const MapObject *hero = (MapObject *)command->target_object;
        const int x = GetStartingPointX(part), y = GetStartingPointY(part);
        const int dx = abs(((hero->position.x >> 8) & 0xff) - x), dy = abs(((hero->position.y >> 8) & 0xff) - y);
        its.fetches++;
        its.needless += !(hero->position.z >> 13) && dx <= 1 && dy <= 1;
    }
    const bool is_gone = !buildings && !vehicles && ticks() > 2000;
    if (is_gone ? its.gone != 0 : ticks() % 1000 != 0)
        return;
    if (is_gone)
        its.gone = ticks();
    char work[120] = "none";            // the first builder: where it is, what it does, and where that is
    if (ai->builders.count && ai->builders.elements[0]->flags & 2) {
        const ScriptedUnit *builder = (ScriptedUnit *)ai->builders.elements[0];
        const UnitCommand *command = (UnitCommand *)builder->command_in_hand.object;
        const int at_x = (builder->position.x >> 8) & 0xff, at_y = (builder->position.y >> 8) & 0xff;
        sprintf(work, "at %d,%d command %x for %d,%d state %d way %d", at_x, at_y, command ? command->type : 0,
                command ? command->parameters[0] : 0, command ? command->parameters[1] : 0, builder->action_state,
                command ? has_way((MapObject *)builder, command->parameters[0], command->parameters[1]) : -1);
    }
    char line[720];
    sprintf(line, "computer: tick %u place %d race %d mends %x money %d buildings %d made %d lost %d vehicles %d made %d lost %d "
            "fetches %d/%d failed %d noway %d can fetch %d research %d may hide %u hiding %d for %d "
            "groups %d/%d hidden %d/%d seen %d lost hidden %d/%d idle %d/%d builders %d (%s) plans %d enemy %d%s\n",
            ticks(), part->player_number, part->player->race, its.has_own_mends ? its.mends : moon_mends, part->money, buildings,
            its.buildings, its.buildings_lost, vehicles, its.vehicles, its.vehicles_lost, its.needless,
            its.fetches, its.failed, its.no_way, research->record_by_role[ROLE_TRANSPORTER] != -1,
            part->player->get_research()->researched_items.count, its.may_hide, its.hiding, its.hiding_cost,
            its.groups_with_hiding, its.groups, its.hidden, its.in_groups, its.hidden_seen, its.lost_hidden,
            its.lost_in_groups, its.stands, its.looks, ai->builders.count, work, ai->building_plans.count,
            ai->chosen_enemy, is_gone ? " GONE" : "");
    say(line);
}

}

#define TICK "_ZN6PartAi4tickEi"
#define FAILED "_ZN6PartAi12order_failedEjjiiiP13CountedObject"
#define ORDERED "_ZN6PartAi14order_buildingEiiii"
#define BUILDING_ADDED "_ZN6PartAi14building_addedEP8Building"
#define BUILDING_REMOVED "_ZN6PartAi16building_removedEP8Building"
#define VEHICLE_ADDED "_ZN6PartAi16assign_made_unitEP7CActiveP13CountedObject"
#define VEHICLE_REMOVED "_ZN6PartAi15vehicle_removedEP7CActive"
int tick_goes_on(PartAi *, int) asm("__real_" TICK);
void failure_goes_on(PartAi *, unsigned, unsigned, int, int, int, CountedObject *) asm("__real_" FAILED);
void order_goes_on(PartAi *, int, int, int, int) asm("__real_" ORDERED);
void building_goes_on(PartAi *, Building *) asm("__real_" BUILDING_ADDED);
void loss_goes_on(PartAi *, Building *) asm("__real_" BUILDING_REMOVED);
void vehicle_goes_on(PartAi *, CActive *, CountedObject *) asm("__real_" VEHICLE_ADDED);
void vehicle_loss_goes_on(PartAi *, CActive *) asm("__real_" VEHICLE_REMOVED);

int computer_ticks(PartAi *ai, int unused) asm("__wrap_" TICK);
int computer_ticks(PartAi *ai, int unused)
{
    if (!script() || !ai->part || !ai->part->player)
        return tick_goes_on(ai, unused);
    read_mends();
    static const char *seed = getenv("MOON_COMPUTER_SEED");
    if (seed) {
        g_random_state = atoi(seed) * 7919;
        seed = 0;
    }
    if (ai->features & FEATURE_FIRST_TICK) {
        g_ai_enemies_are_computers = 1;
        ai->part->player->control = 2;
        SetAIScript(ai->part, script());
    }
    const unsigned usual = moon_mends;
    if (told(ai).has_own_mends)
        moon_mends = told(ai).mends;
    const int result = tick_goes_on(ai, unused);
    moon_mends = usual;
    look(ai);
    look_for_defeated(ai);
    show_ground(ai);
    set_target(ai);
    return result;
}

void order_fails(PartAi *, unsigned, unsigned, int, int, int, CountedObject *) asm("__wrap_" FAILED);
void order_fails(PartAi *ai, unsigned x, unsigned y, int layer, int direction, int entry, CountedObject *building)
{
    if (script()) {
        told(ai).failed++;
        char line[120];
        sprintf(line, "computer: tick %u place %d: order failed at %u,%u%s\n", ticks(), ai->part->player_number, x, y,
                building ? ", a part" : "");
        say(line);
    }
    failure_goes_on(ai, x, y, layer, direction, entry, building);
}

void order_comes(PartAi *, int, int, int, int) asm("__wrap_" ORDERED);
void order_comes(PartAi *ai, int x, int y, int entry, int number)
{
    if (script() && ai->part->player->race != RACE_LC && ai->builders.count
        && ai->builders.elements[0]->flags & 2 && !has_way((MapObject *)ai->builders.elements[0], x, y)) {
        const MapObject *builder = (MapObject *)ai->builders.elements[0];
        told(ai).no_way++;
        char line[160];
        sprintf(line, "computer: tick %u place %d: order for %d,%d, to which the builder at %d,%d has no way\n", ticks(),
                ai->part->player_number, x, y, (builder->position.x >> 8) & 0xff, (builder->position.y >> 8) & 0xff);
        say(line);
    }
    order_goes_on(ai, x, y, entry, number);
}

void building_comes(PartAi *, Building *) asm("__wrap_" BUILDING_ADDED);
void building_comes(PartAi *ai, Building *building)
{
    told(ai).buildings++;
    building_goes_on(ai, building);
}

void building_goes(PartAi *, Building *) asm("__wrap_" BUILDING_REMOVED);
void building_goes(PartAi *ai, Building *building)
{
    told(ai).buildings_lost++;
    loss_goes_on(ai, building);
}

void vehicle_comes(PartAi *, CActive *, CountedObject *) asm("__wrap_" VEHICLE_ADDED);
void vehicle_comes(PartAi *ai, CActive *vehicle, CountedObject *maker)
{
    told(ai).vehicles++;
    if (vehicle->hides_friends()) {
        Told &its = told(ai);
        ResearchAi *const research = ai->part->player->get_research_ai();
        const ProductionRecord *const record =
            ai->part->player->get_research()->record_by_id(research->record_by_role[ROLE_SHADOW]);
        its.hiding++;
        its.hiding_cost += record ? record->cost : 0;
        if (script()) {
            char line[120];
            sprintf(line, "computer: tick %u place %d: a unit that hides its friends is made\n", ticks(), ai->part->player_number);
            say(line);
        }
    }
    vehicle_goes_on(ai, vehicle, maker);
}

void vehicle_goes(PartAi *, CActive *) asm("__wrap_" VEHICLE_REMOVED);
void vehicle_goes(PartAi *ai, CActive *vehicle)
{
    Told &its = told(ai);
    its.vehicles_lost++;
    if (vehicle->flags & FLAG_IN_GROUP) {
        its.lost_in_groups++;
        its.lost_hidden += ((vehicle->hidden_from | vehicle->hidden_from_before) & ~(ai->part->friends | ai->part->lent_view)) != 0;
    }
    vehicle_loss_goes_on(ai, vehicle);
}
