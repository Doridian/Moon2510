// The computer player's plans in a level (src/ai.h): its tick, what it
// means to build and where it would fit, and the console's commands for it.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ai.h"
#include "player.h"
#include "part.h"
#include "unit.h"
#include "building.h"
#include "vehicle.h"
#include "weapon.h"
#include "command.h"
#include "lists.h"
#include "game.h"
#include "mission.h"
#include "levels.h"
#include "scripterror.h"
#include "string.h"
#include "console.h"
#include "script.h"
#include "params.h"
#include "transport.h"
#include "views.h"
#include "angles.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"
#include "objectkindmore.h"
#include "aifeatures.h"
#ifdef PORT
#include "../port/runtime/fixes.h"
#endif

// --- the console's commands -----------------------------------------------------

extern "C" const char g_ai_load_script_name[];  // the three commands' names
extern "C" const char g_ai_features_name[];
extern "C" const char g_ai_dump_flags_name[];
extern "C" const char g_two_numbers_format[];  // two numbers
extern "C" const char g_ai_flags_format[];  // PartAi::features and features_2, shown
extern "C" const char g_three_numbers_format[];  // three numbers
extern "C" const char g_script_file_ending[]; // the scripts' ending
extern "C" int g_ai_commands_added;     // whether the three commands were added

extern "C" int __cdecl print_console(const char *format, ...);

extern "C" void empty_tiles_to_search()
{
    g_tiles_to_search.read_at = g_tiles_to_search.write_at = 0;
}

void PartAi::set_features(int bits, int set)
{
    if (set)
        features |= bits & 0xfffffff2;
    else
        features &= ~(bits & 0xfffffff2);
}

static __forceinline void enable_features(PlayerPart *part, unsigned features, int enable)
{
    if (g_ai_natives_work) {
        if (enable) {
            part->get_ai()->features |= features & 0xfffffff2;
            return;
        }
        part->get_ai()->features &= ~(features & 0xfffffff2);
        return;
    }
    ReportScriptError_I(g_ai_enable_features_name, part, features);
}

static __forceinline PlayerPart *part_of(int number)
{
    if (number >= 0 && number <= 15)
        return g_players[number]->part_in(level_index(g_current_level));
    return 0;
}

// AIEnableFeatures' for a player by its number
extern "C" int __stdcall ai_features_command(const char *text)
{
    int number, features, enable;
    if (sscanf(text, g_three_numbers_format, &number, &features, &enable) == 3) {
        PlayerPart *part = part_of(number);
        if (part) {
            enable_features(part, features, enable);
            return 1;
        }
    }
    return 0;
}

// A player's AI's features in a level shown
extern "C" int __stdcall ai_dump_flags_command(const char *text)
{
    int level, number;
    if (sscanf(text, g_two_numbers_format, &level, &number) == 2 && g_players[number]) {
        PlayerPart *part = g_players[number]->part_in(level);
        if (part) {
            print_console(g_ai_flags_format, part->get_ai()->features,
                          part->get_ai()->features_2);
            return 1;
        }
    }
    return 0;
}


static __forceinline void set_script(PlayerPart *part, const char *name)
{
    PartAi *ai = part->get_ai();
    ByteText path;
    path.init();
    path.assign(g_ai_scripts_directory);
    path.append(name);
    path.append(g_script_file_ending);
    LoadedScript *script = load_script_by_path(path.buffer->text);
    ScriptOwner owner;
    owner.player = ai->part;
    ai->ai_script = start_script_copy(script, owner);
    tick_script(ai->ai_script);
    if (script)
        script->release_reference();
    path.release();
}

// SetAIScript's for a player by its number, in a level: the script's name
// follows the two numbers
extern "C" void __stdcall ai_load_script_command(const char *text)
{
    int number, level;
    sscanf(text, g_two_numbers_format, &level, &number);
    const char *name = text;
    while (*name && (*name >= '0' && *name <= '9' || *name == ','))
        name++;
    Player *player = g_players[number];
    set_script(player->part_in(level), name);
}

static __forceinline int add_commands()
{
    int added = Command().set_text_function(g_ai_load_script_name, ai_load_script_command)->add();
    if (!added)
        return 0;
    added = Command().set_int_text_function(g_ai_features_name, ai_features_command)->add();
    if (!added)
        return 0;
    added = Command().set_int_text_function(g_ai_dump_flags_name, ai_dump_flags_command)->add();
    if (!added)
        return 0;
    return 1;
}

extern "C" void add_ai_commands()
{
    if (add_commands())
        g_ai_commands_added = 1;
    else
        g_ai_commands_added = 0;
}

// --- where buildings fit ----------------------------------------------------------

// A bit a tile, by y * 256 + x: taken by a building or one ordered, with
// room to pass (PartAi::mark_taken_tiles)
extern "C" unsigned g_tiles_taken[256 * 256 / 32];
extern "C" int g_taken_tiles_shown;     // whether those tiles are shown

static __forceinline int is_taken(int tile)
{
    return g_tiles_taken[tile >> 5] & 1 << (tile & 31);
}

static __forceinline int can_stand(Building *building, const Position *position,
                                   int direction)
{
    return building->can_stand_at(position, direction, 0);
}

// Whether a building can stand at a point, turned as it has to be
// (g_next_building_direction), and off the tiles taken: what Building::can_stand_at says
extern "C" int __stdcall can_building_stand_turned(Building *building, const int *x, const int *y)
{
    ClearedPosition position;
    position.x = *x;
    position.y = *y;
    position.z = 0;
    int result = can_stand(building, (Position *)&position, 0);
    g_next_building_direction = 0;
    if (building->building_kind == BUILDING_WATER_BASE && !result) {
        g_next_building_direction = 1;
        result = can_stand(building, (Position *)&position, 1);
        if (!result) {
            g_next_building_direction = 2;
            result = can_stand(building, (Position *)&position, 2);
            if (!result) {
                g_next_building_direction = 3;
                result = can_stand(building, (Position *)&position, 3);
            }
        }
    }
    if (result)
        for (int dx = -3; dx <= 3; dx++)
            for (int dy = -3; dy <= 3; dy++)
                if (building->stands_on(dx, dy) && is_taken((*y + dy) * 256 + *x + dx))
                    return 0;
    if (result == 1 && building->building_kind == BUILDING_ENERGY_TRANSMITTER)
        result = 0;
    return result;
}

// A building and the one it's for
struct BuildingPair {
    Building *building;
    Building *building_to_join;
};

// What Building::can_carry_at says of a point for them
extern "C" int __stdcall can_carry_pair_at(const BuildingPair *pair, const int *x, const int *y)
{
    return pair->building->can_carry_at(pair->building_to_join, *x, *y, 0, 0, 0);
}

// --- its features -------------------------------------------------------------------

void PartAi::give_waiting_commands()
{
    for (int i = 0; i < waiting_commands.count; i++) {
        ObjectPair *order = &waiting_commands.elements[i];
        if (!order->commanded)
            part->player->carry_out_orbit_order((UnitCommand *)order->command, part);
        else
            ((CActive *)order->commanded)->give_command(
                (UnitCommand *)order->command);
    }
    if (waiting_commands.elements) {
        ObjectPair *gone = waiting_commands.elements;
        for (int count = waiting_commands.count; count; count--, gone++)
            gone->destruct();
        deallocate(waiting_commands.elements);
        waiting_commands.elements = 0;
    }
    waiting_commands.count = waiting_commands.room = 0;
}


void PartAi::be_eliminated()
{
    if (part && part->get_ai()->features & FEATURE_PLAYS) {
        features &= ~FEATURE_PLAYS;
        Player *owner = part->player;
        if (owner && !g_interface->is_defeated) {
            WideText text;
            text.init();
            translate(&text, g_eliminated_message_key, owner->name_characters(), LAST_TEXT);
            // the cast goes when the dialogs take UTF-16
            show_message_box(text.buffer->text, 0, 0, 0, 0, 0, 1);
            text.release();
        }
    }
}

// --- its builders and mounts --------------------------------------------------------

// What the unit's entry stands on: its kind of movement is bits 3 to 5
struct Movement {
    unsigned field_0 : 3;
    unsigned kind : 3;
    unsigned field_6 : 26;
};

static __forceinline unsigned movement_of(MapObject *unit)
{
    return ((Movement *)&unit->entry_values[0x98 / 4])->kind;
}

CountedObject *PartAi::find_free_builder(const PlacedObject *building)
{
    if (part->player->race == RACE_LC) {
        // Not a builder: only whether there's room, for as many as it takes
        if (building->is_one_tile) {
            if (orbital_orders_load + 1 <= 6)
                return (CountedObject *)1;
        } else if (orbital_orders_load + 3 <= 6)
            return (CountedObject *)3;
        return 0;
    }
    for (int i = 0; i < min(builders.count, 1); i++) {
        ScriptedUnit *unit = (ScriptedUnit *)builders.elements[i];
        if (!unit->command_in_hand.object && !unit->command) {
            int layer = unit->position.z >> 13;
            int y = high_byte(unit->position.y);
            int x = high_byte(unit->position.x);
            const unsigned &kind = movement_of(unit);
            const BYTE &number = g_region_numbers[layer][kind & 1][y][x];
            Counted *region
                = (number ? g_sector_regions[y / 16 + layer * 16][x / 16].elements[number - 1]
                          : HeldRegion()).region;
            if (region)
                return builders.elements[i];
            List<Inline>::remove_at(&builders, i);
            i--;
        }
    }
    return 0;
}

static __forceinline int is_mount_802(MapObject *object)
{
    return IS_A(object, OBJECT_EQUIPMENT);
}

void PartAi::improve_mounts(Building *unit)
{
    if (!(unit->flags & 2))
        return;
    for (int slot = 0; slot < 4; slot++) {
        unsigned first, second;
        int number = unit->ai_number;
        part->player->get_research_ai()->choose_parts_for_slot(
            unit, slot, &first, &second, ((number & 0xffff) + ((number >> 16) + slot)) % 2 ? 2 : 1);
        MapObject *mount = unit->child(slot);
        if (mount && is_mount_802(mount))
            continue;
        MapObject *upper = 0;
        if (mount && (upper = mount->child(0)) != 0 && is_mount_802(upper))
            continue;
        if (first != -1 && (!mount || mount->entry_id != first)) {
            UnitCommand *command = make_command(0x157);
            command->parameters[0] = 1;
            if (second != -1 && (!upper || upper->entry_id != second))
                command->parameters[0] |= 2;
            command->parameters[1] = slot;
            command->entry = first;
            command->second_entry = second;
            hold(command->target_object, (CountedObject *)unit);
            unit->player_part()->carry_out_player_command(command);
            release(command);
        } else if (second != -1 && (!upper || upper->entry_id != second)) {
            UnitCommand *command = make_command(0x157);
            command->parameters[0] = 2;
            command->parameters[1] = slot;
            command->entry = second;
            hold(command->target_object, (CountedObject *)unit);
            unit->player_part()->carry_out_player_command(command);
            release(command);
        }
    }
}

// --- what it means to build -----------------------------------------------------------

// The elements made and let go of by calls, as the inline SetSize and
// InsertAt here have them
static __forceinline void construct_plans(BuildingPlan *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}
static __forceinline void destroy_plans(BuildingPlan *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void set_size_plans(BuildingPlanArray *array, int size)
{
    if (size == 0) {
        if (array->elements) {
            destroy_plans(array->elements, array->count);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
    } else if (!array->elements) {
        array->elements = (BuildingPlan *)allocate_cleared(size * sizeof(BuildingPlan));
        construct_plans(array->elements, size);
        array->count = array->room = size;
    } else if (size <= array->room) {
        if (size > array->count)
            construct_plans(&array->elements[array->count], size - array->count);
        else if (array->count > size)
            destroy_plans(&array->elements[size], array->count - size);
        array->count = size;
    } else {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < array->room + grow ? array->room + grow : size;
        BuildingPlan *data = (BuildingPlan *)allocate_cleared(room * sizeof(BuildingPlan));
        memcpy(data, array->elements, array->count * sizeof(BuildingPlan));
        construct_plans(&data[array->count], size - array->count);
        deallocate(array->elements);
        array->elements = data;
        array->count = size;
        array->room = room;
    }
}

// MFC's InsertAt with a count of one
static __forceinline void insert_plan(BuildingPlanArray *array, int index,
                                      const BuildingPlan &plan)
{
    int old_size = array->count;
    if (index >= old_size)
        array->resize(index + 1);
    else {
        array->resize(old_size + 1);
        destroy_plans(&array->elements[old_size], 1);
        move_bytes(&array->elements[index + 1], &array->elements[index],
                   (old_size - index) * sizeof *array->elements);
        construct_plans(&array->elements[index], 1);
    }
    int count = 1;
    for (; count; count--) {
        (index++ + array->elements)->assign_called(plan);
    }
}

BuildingPlan *PartAi::add_plan(int priority)
{
    int index = building_plans.count;
    if (!priority) {
        set_size_plans(&building_plans, index + 1);
        memset((void *)&building_plans.elements[index], 0, sizeof(BuildingPlan));
        return &building_plans.elements[index];
    }
    BuildingPlan plan;
    memset((void *)&plan, 0, sizeof plan);
    if (index > 0) {
        insert_plan(&building_plans, 1, plan);
        memset((void *)&building_plans.elements[1], 0, sizeof plan);
        return &building_plans.elements[1];
    }
    insert_plan(&building_plans, 0, plan);
    memset((void *)&building_plans.elements[0], 0, sizeof plan);
    return &building_plans.elements[0];
}

static __forceinline Building *building_at(ObjectArray **list, int index)
{
    return static_cast<Building *>((*list)->elements[index]);
}

static __forceinline Building *numbered(PlayerPart *part, int number)
{
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Building *building = building_at(list, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

// Whether the player may build a kind of building
static __forceinline int may_build(PartAi *ai, int kind)
{
    if (ai->building_name(kind)) {
        int entry = g_parameters.find_entry(ai->building_name(kind));
        if (ai->part->researched_items()->index_of_called(entry) >= 0)
            return 1;
    }
    return 0;
}

static __forceinline void swap_plans(BuildingPlan &a, BuildingPlan &b)
{
    BuildingPlan moved(a);
    a = b;
    b = moved;
}

// The first of a kind's numbers none of the part's buildings has
static __forceinline int free_number(PartAi *ai, int kind)
{
    int number = kind << 16;
    while (numbered(ai->part, number))
        number++;
    return number;
}

int PartAi::want_building(int kind, int number, int near_x, int near_y, int priority)
{
    if (!may_build(this, kind))
        return 0;
    for (int i = 0; i < building_plans.count; i++) {
        BuildingPlan *plan = &building_plans.elements[i];
        if ((plan->building_number == number || number == -1 && (plan->building_kind == kind
            || plan->building_kind == AI_ENERGY_TRANSMITTER && kind == AI_POWER_PLANT
            || plan->building_kind == AI_POWER_PLANT && kind == AI_ENERGY_TRANSMITTER))
            && plan->plan_kind == 0) {
            if (priority == 0xff && i && building_plans.count > 1) {
                swap_plans(building_plans.elements[i], building_plans.elements[1]);
            }
            return 1;
        }
    }
    if (number == -1)
        number = free_number(this, kind);
    BuildingPlan *plan = add_plan(priority);
    plan->building_number = number;
    plan->plan_kind = 0;
    plan->building_kind = kind;
    plan->wanted_parts = 0;
    plan->near_x = near_x;
    plan->near_y = near_y;
    return 1;
}

// --- its tick ---------------------------------------------------------------------------

// The number of the part's buildings of a kind, by the AI's numbers for them
static __forceinline int buildings_of_kind(PlayerPart *part, int kind)
{
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int count = 0;
    int i = -1;
    while (list->next(&i))
        if ((building_at(&list->array, i)->ai_number & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

static __forceinline int its_turn(PlayerPart *part, unsigned tick)
{
    return (unsigned)part->get_level()->mission_ticks % 200 == tick;
}

int PartAi::tick(int unused)
{
    if (!(features & FEATURE_PLAYS))
        return 1;
    if (features & FEATURE_FIRST_TICK) {
        if (part->player->control != 2) {
            features = 1;
            features_2 = 0x80000000;
        }
        features &= ~FEATURE_FIRST_TICK;
        if (!(part->get_level()->header.starting_points[part->player_number].start_flags & 1))
            features &= ~FEATURE_WHOLE_TICK;
    }
    if (part->player->control == 2 && features & FEATURE_WHOLE_TICK)
        tick_computer_player();
    if (part->player->control != 2) {
        if (its_turn(part, 25))
            defend(0);
        if (its_turn(part, 75) && features & FEATURE_IMPROVES_UNITS) {
            ObjectArray **list = part->buildings_slot();
            int i = -1;
            while (List<ByDeleting>::next_live_at(*list, i))
                improve_mounts(building_at(list, i));
        }
        if (its_turn(part, 125)) {
            if (ai_flags & AI_MAY_MAKE_UNITS && features & FEATURE_RESEARCH_CENTERS) {
                int count = buildings_of_kind(part, AI_RESEARCH_CENTER);
                PlayerPart *enemy = enemy_part();
                int wanted = enemy ? enemy->get_ai()->count_of_kind(AI_RESEARCH_CENTER) : 0;
                if (!wanted)
                    wanted = 1;
                if (count < wanted)
                    want_building(AI_RESEARCH_CENTER, -1, -1, -1, 0);
            }
            if (features & FEATURE_RESEARCH)
                part->player->get_research_ai()->research_the_best();
        }
        if (its_turn(part, 175) && features & FEATURE_CHOOSES_RECORDS)
            for (int role = 0; role < 16; role++)
                part->player->get_research_ai()->record_for_role(role, 1);
    }
    return 1;
}

// --- its end ------------------------------------------------------------------------------

static __forceinline void delete_elements(CountedObject **elements, int count)
{
    for (; count; count--, elements++)
        ((ArrayElement *)elements)->deleting_destructor(0);
}
static __forceinline void delete_elements(OrderedBuilding *elements, int count)
{
    for (; count; count--, elements++)
        ((ArrayElement *)elements)->deleting_destructor(0);
}
static __forceinline void delete_elements(OrderedProduct *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

template <class A, class Template>
static __forceinline void destruct(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        delete_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

void PartAi::destruct()
{
    set_vftable(this, &vftable);
    part = 0;
    RunningScript *script = ai_script;
    if (script) {
        script->end();
        deallocate(script);
    }
    ai_script = 0;
    ((SortedNumberArray *)&building_kinds_to_attack)->destruct();
    buildings_to_attack.destruct();
    waiting_commands.destruct();
    wanted_units.destruct();
    building_plans.destruct();
    ship_defence_groups.destruct();
    air_defence_groups.destruct();
    defence_groups.destruct();
    ship_attack_groups.destruct();
    air_attack_groups.destruct();
    attack_groups.destruct();
    points_to_avoid.destruct();
    quarter_points.destruct();
    points_to_guard.destruct();
    assembly_points.destruct();
    vehicles_to_take_up.destruct();
    repair_vehicles.destruct();
    ::destruct(&enemies_near, (OrderArrayBase *)0);
    ::destruct(&transporters, (VehicleArrayBase *)0);
    ::destruct(&supply_vehicles, (VehicleArrayBase *)0);
    ::destruct(&mine_layers, (VehicleArrayBase *)0);
    ::destruct(&resource_vehicles, (VehicleArrayBase *)0);
    ::destruct(&builders, (VehicleArrayBase *)0);
    ::destruct(&ordered_units, (OrderedProductArrayInUse *)0);
    ::destruct(&asked_buildings, (OrderedBuildingArrayInUse *)0);
    ::destruct(&ordered_buildings, (OrderedBuildingArrayInUse *)0);
    CountedRoot::destruct();
}

// --- what it lacks -------------------------------------------------------------------------

// Its buildings of a kind, by the AI's numbers for them, inline
static __forceinline int live_of_kind(PlayerPart *part, int kind)
{
    ObjectArray **list = part->buildings_slot();
    int count = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(*list, i))
        if ((building_at(list, i)->ai_number & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

static __forceinline int size_of(ObjectArray *list)
{
    return list ? list->count : 0;
}

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    g_random_state = g_random_state * 214013 + 2531011;
    return (g_random_state >> 16) & 0x7fff;
}

void PartAi::plan_superweapon()
{
    if (!(features & FEATURE_SUPERWEAPON))
        return;
    if (part->player->race == RACE_LC) {
        if (may_build(this, AI_SUPERWEAPON_CONTROL)
            && buildings_of_kind(part, AI_SUPERWEAPON_CONTROL) < 4)
            want_building(AI_SUPERWEAPON_CONTROL, -1, 0xff, -1, 0);
    } else if (may_build(this, AI_SUPERWEAPON_CONTROL)) {
        if (live_of_kind(part, 0x17) < 1)
            want_building(AI_SUPERWEAPON_CONTROL, -1, 0xff, -1, 0);
        else {
            Building *building = numbered(part, 0x170000);
            if (building && building->carried_count() < 4) {
                BuildingPlan *plan = add_plan(0);
                plan->plan_kind = 1;
                plan->building_number = 0x170000;
                plan->wanted_parts = 4;
            }
        }
    }
}

// The same as may_build, the search inline
static __forceinline int may_build_inline(PartAi *ai, int kind)
{
    if (ai->building_name(kind)) {
        int entry = g_parameters.find_entry(ai->building_name(kind));
        if (ai->part->researched_items()->index_of(entry) >= 0)
            return 1;
    }
    return 0;
}

void PartAi::plan_towers()
{
    if (!(features & FEATURE_TOWERS))
        return;
    // Of the six kinds, three count twice
    int count = buildings_of_kind(part, AI_FIRST_TOWER)
        + (buildings_of_kind(part, AI_FIRST_TOWER + 1) + buildings_of_kind(part, AI_FIRST_TOWER + 2)
           + buildings_of_kind(part, AI_FIRST_TOWER + 3)) * 2
        + buildings_of_kind(part, AI_FIRST_TOWER + 4) + buildings_of_kind(part, AI_FIRST_TOWER + 5);
    if (size_of(*part->buildings_slot()) > count * 2) {
        int kind = next_random() % AI_TOWER_COUNT + AI_FIRST_TOWER;
        if (may_build(this, kind)) {
            want_building(kind, -1, -1, -1, 0);
            return;
        }
        for (int i = 0; i < AI_TOWER_COUNT; i++)
            if (may_build_inline(this, i + AI_FIRST_TOWER)) {
                want_building(i + AI_FIRST_TOWER, -1, -1, -1, 0);
                return;
            }
    }
}

extern "C" void __stdcall find_object_at(int x, int y, int layer, CountedObject **out);

// A tile shown while they are
static __forceinline void show_tile(int x, int y)
{
    if (g_taken_tiles_shown)
        g_tiles[y][x] = g_tiles[y][x] & 0xf87fffff | 0x400000;
}

// An enemy kept in its enemies_near, unless it's there
static __forceinline void add_enemy(PartAi *ai, CountedObject *object)
{
    for (int i = 0; i < ai->enemies_near.count; i++)
        if (object == ai->enemies_near.elements[i])
            return;
    add(&ai->enemies_near, object);
}

void PartAi::look_for_enemies_near(Building *building)
{
    int building_x = high_byte(building->position.x);
    int building_y = high_byte(building->position.y);
    for (int dx = -3; dx < 3; dx++)
        for (int dy = -3; dy < 3; dy++) {
            if (!building->stands_on(dx, dy))
                continue;
            for (int by_x = -2; by_x <= 2; by_x++)
                for (int by_y = -2; by_y <= 2; by_y++) {
                    int x = building_x + dx + by_x;
                    int y = building_y + dy + by_y;
                    show_tile(x, y);
                    CountedObject *object = 0;
                    find_object_at(x, y, 0, &object);
                    if (object && IS_A(object, OBJECT_ACTIVE)) {
                        PlayerPart *part = ((MapObject *)object)->player_part();
                        if (this->part->is_enemy(part)) {
                            add_enemy(this, object);
                            if (features_2 & FEATURE_2_TOWERS_NEAR_ENEMIES)
                                for (int i = 0; i < AI_TOWER_COUNT; i++)
                                    if (may_build_inline(this, i + AI_FIRST_TOWER)) {
                                        want_building(i + AI_FIRST_TOWER, i + AI_FIRST_TOWER,
                                                      high_byte(building->position.x),
                                                      high_byte(building->position.y), 0);
                                        break;
                                    }
                        }
                    }
                    if (object)
                        object->give_up();
                }
        }
}

// The part's building of a number, or 0, the walk out of line
static __forceinline Building *numbered_by_call(PlayerPart *part, int number)
{
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i)) {
        Building *building = building_at(&list->array, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

// A position in tiles
static __forceinline void tile_at(Position *point, const Position &position)
{
    point->x = position.x;
    point->y = position.y;
    point->x = high_byte(point->x);
    point->y = high_byte(point->y);
    point->z = 0;
}

void PartAi::find_middle(Position *point)
{
    Building *building;
    if (!(building = numbered_by_call(part, 0x10000))
        && !(building = numbered_by_call(part, 0x80000))
        && !(building = numbered_by_call(part, 0x60000))) {
        ObjectArray **list = part->buildings_slot();
        int first = -1;
        if (List<ByDeleting>::next_live_at(*list, first)) {
            tile_at(point, building_at(list, first)->position);
            return;
        }
        for (int i = 0; i < builders.count; i++)
            if (!(builders.elements[i]->flags & 2)) {
                List<ByDeleting>::remove_at(&builders, i);
                i--;
            }
    if (builders.count == 0) {
        Level *level = part->get_level();
        int number = part->player_number;
        int x, y;
        if (level->header.starting_points[number].start_flags & 1) {
            x = level->header.starting_points[number].x + level->edges.left;
            y = level->header.starting_points[number].y + level->edges.top;
        } else {
            x = (level->edges.left + level->edges.right) / 2;
            y = (level->edges.top + level->edges.bottom) / 2;
        }
        point->x = x;
        point->y = y;
        point->z = 0;
    } else
        tile_at(point, ((MapObject *)builders.elements[0])->position);
    } else
        tile_at(point, building->position);
}

// How many of a role it has ordered and wants, and its builders
static __forceinline int role_count(PartAi *ai, int role)
{
    int have = ai->repair_vehicles.count;
    int ordered = 0;
    int i;
    for (i = 0; i < ai->ordered_units.count; i++)
        if (ai->ordered_units.elements[i].role == role)
            ordered++;
    for (i = 0; i < ai->wanted_units.count; i++)
        if (ai->wanted_units.elements[i].role == role)
            ordered++;
    return ordered + have;
}

// MFC's Add, inline
template <class A, class E>
static __forceinline void add_plain(A *array, const E &entry)
{
    int index = array->count;
    array_set_size(array, index + 1);
    array->elements[index] = entry;
}

// A unit of a role wanted
static __forceinline void want_unit(PartAi *ai, int role)
{
    WantedUnit unit;
    unit.role = role;
    unit.building_number = -1;
    add_plain(&ai->wanted_units, unit);
}

void PartAi::plan_repairers()
{
    if (!(ai_flags & AI_MAY_MAKE_UNITS))
        return;
    if (part->player->get_research_ai()->record_for_role(ROLE_REPAIRER, 0) == -1)
        return;
    int i;
    for (i = 0; i < repair_vehicles.count; i++)
        if (!(repair_vehicles.elements[i]->flags & 2)) {
            List<Inline>::remove_at(&repair_vehicles, i);
            i--;
        }
    int wanted = (size_of(*part->buildings_slot()) + 8) / 8;
    if (!(features & FEATURE_REPAIRERS))
        return;
    if (role_count(this, ROLE_REPAIRER) < wanted)
        want_unit(this, ROLE_REPAIRER);
}

// --- the regions about a building ----------------------------------------------------------

extern "C" RegionSet g_searched_regions; // the regions the present search has seen
extern "C" BYTE g_searched_regions_statics;  // bit 0: that map ended

// Whether there's a way from one region to another
extern "C" WORD __stdcall region_distance(Counted *from, Counted *to);

extern "C" void destruct_searched_regions()
{
    if (!(g_searched_regions_statics & 1)) {
        g_searched_regions_statics |= 1;
        g_searched_regions.destruct();
    }
}

extern "C" void construct_searched_regions()
{
    set_vftable(&g_searched_regions, &RegionSet::vftable);
    g_searched_regions.buckets = 0;
    g_searched_regions.bucket_count = 17;
    g_searched_regions.count = 0;
    g_searched_regions.free_entries = 0;
    g_searched_regions.blocks = 0;
    g_searched_regions.block_entries = 10;
    atexit(destruct_searched_regions);
}

RegionSet *RegionSet::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The region of the first kind of movement a tile is in, or 0
static __forceinline Counted *region_at(int x, int y, int layer)
{
#ifdef PORT
    int number = region_number_at(x, y, layer, 0);
#else
    int number = g_region_numbers[layer][0][y][x];
#endif
    return (number ? g_sector_regions[y / 16 + layer * 16][x / 16].elements[number - 1]
                   : HeldRegion()).region;
}

// Whether a region can be come to from the tiles in a building's row and
// column (0: there's nowhere to go, so yes)
extern "C" int __stdcall is_region_reached_from_building(const Building *building, Counted *target)
{
    if (!target)
        return 1;
    if (!building)
        return 0;
    int x = high_byte(building->position.x);
    int y = high_byte(building->position.y);
    int layer = building->position.z >> 13;
    for (int column = x - 3; column < x + 3; column++) {
        Counted *region = region_at(column, y, layer);
        if (region && !g_searched_regions.lookup(region)) {
            if (region == target || region_distance(region, target))
                return 1;
            g_searched_regions.at(region) = 0;
        }
    }
    for (int row = y - 3; row < y + 3; row++) {
        Counted *region = region_at(x, row, layer);
        if (region == target)
            return 1;
        if (region && !g_searched_regions.lookup(region)) {
            if (region_distance(region, target))
                return 1;
            g_searched_regions.at(region) = 0;
        }
    }
    return 0;
}

// --- the tiles taken ------------------------------------------------------------------------

static __forceinline void set_taken(int tile)
{
    unsigned *word = &g_tiles_taken[tile >> 5];
    *word = *word | 1 << (tile & 31);
}

// A macro: as an inline function VC6 works the sums out once, not twice
#define TAKE_TILE(x, y)                                                                     \
    {                                                                                       \
        show_tile(x, y);                                                                    \
        set_taken((y) * 256 + (x));                                                         \
    }

void PartAi::mark_building_tiles(Building *building, int x, int y, int kind)
{
    int count = 0;
    int dx, dy;
    for (dx = -3; dx < 3; dx++)
        for (dy = -3; dy < 3; dy++)
            if (building->stands_on(dx, dy))
                count++;
    if (count == 1) {
        // one tile: those about it
        for (dx = -3; dx < 3; dx++)
            for (dy = -3; dy < 3; dy++)
                if (building->stands_on(dx, dy))
                    for (int i = -1; i <= 1; i++)
                        for (int j = -1; j <= 1; j++)
                            TAKE_TILE(x + dx + i, y + dy + j)
        return;
    }
    int is_4 = kind == AI_ENERGY_TRANSMITTER;
    int is_6 = kind == AI_MINE;
    int is_8 = kind == AI_MINE_LC;
    int wide = (is_6 || is_8) && part->player->race == RACE_UCS;
    for (dx = -3; dx < 3; dx++)
        for (dy = -3; dy < 3; dy++) {
            if (!building->stands_on(dx, dy))
                continue;
            int i, j;
            if (is_4) {
                for (i = 0; i <= 1; i++)
                    for (j = -1; j <= 0; j++)
                        TAKE_TILE(x + dx + i, y + dy + j)
            } else if (wide) {
                for (i = -4; i <= 4; i++)
                    for (j = -4; j <= 4; j++)
                        TAKE_TILE(x + dx + i, y + dy + j)
            } else if (is_6) {
                for (j = -2; j <= 2; j++)
                    TAKE_TILE(x + dx, y + dy + j)
            } else if (is_8) {
                if (building->building_kind == BUILDING_MINE_LC) {
                    set_taken((y + dy) * 256 + x + dx);
                } else
                    for (j = -2; j <= 2; j++)
                        TAKE_TILE(x + dx, y + dy + j)
            } else
                for (i = -2; i <= 2; i++)
                    for (j = -2; j <= 2; j++)
                        TAKE_TILE(x + dx + i, y + dy + j)
        }
}

// Whether a tile a building would stand on is taken
static __forceinline int is_blocked(Building *building, int x, int y)
{
    for (int dx = -3; dx <= 3; dx++)
        for (int dy = -3; dy <= 3; dy++)
            if (building->stands_on(dx, dy) && is_taken((y + dy) * 256 + x + dx))
                return 1;
    return 0;
}

// The resources in the 7 by 7 tiles about a point a mine can stand at, and
// the point moved, a tile at a time, while that takes in a row with some
// for one with none; 0 if it can't stand there
extern "C" int __stdcall resources_about_point(Building *building, int *x, int *y)
{
    ClearedPosition position;
    position.x = *x;
    position.y = *y;
    position.z = 0;
    if (!building->can_stand_at((Position *)&position, 0, 0))
        return 0;
    int sum = 0;
    int i;
    for (i = *x - 3; i <= *x + 3; i++)
        for (int j = *y - 3; j <= *y + 3; j++)
            sum += g_resources[j][i];
    for (;;) {
        int lost = 0, gained = 0, left = 0, right = 0;
        for (i = -3; i <= 3; i++) {
            lost += g_resources[*y - 3][*x + i];
            gained += g_resources[*y + 4][*x + i];
        }
        position.x = *x;
        position.y = *y + 1;
        if (lost == 0 && gained > 0
            && building->can_stand_at((Position *)&position, 0, 0)
            && !is_blocked(building, *x, *y + 1)) {
            ++*y;
            continue;
        }
        lost = 0;
        gained = 0;
        for (i = -3; i <= 3; i++) {
            gained += g_resources[*y - 4][*x + i];
            lost += g_resources[*y + 3][*x + i];
        }
        position.y = *y - 1;
        if (gained > 0 && lost == 0
            && building->can_stand_at((Position *)&position, 0, 0)
            && !is_blocked(building, *x, *y - 1)) {
            --*y;
            continue;
        }
        for (i = -3; i <= 3; i++) {
            left += g_resources[*y + i][*x - 3];
            right += g_resources[*y + i][*x + 4];
        }
        position.x = *x + 1;
        position.y = *y;
        if (left == 0 && right > 0
            && building->can_stand_at((Position *)&position, 0, 0)
            && !is_blocked(building, *x + 1, *y)) {
            ++*x;
            continue;
        }
        lost = 0;
        gained = 0;
        for (i = -3; i <= 3; i++) {
            gained += g_resources[*y + i][*x - 4];
            lost += g_resources[*y + i][*x + 3];
        }
        position.x = *x - 1;
        if (gained > 0 && lost == 0
            && building->can_stand_at((Position *)&position, 0, 0)
            && !is_blocked(building, *x - 1, *y)) {
            --*x;
            continue;
        }
        break;
    }
    if (is_blocked(building, *x, *y))
        return 0;
    return sum;
}

// --- its builders, transporters and defences ----------------------------------------------------

// The region of a unit's kind of movement it's in, or 0
static __forceinline Counted *region_of(MapObject *unit)
{
    int layer = unit->position.z >> 13;
    int y = high_byte(unit->position.y);
    int x = high_byte(unit->position.x);
    const unsigned &kind = movement_of(unit);
    const BYTE &number = g_region_numbers[layer][kind & 1][y][x];
    return (number ? g_sector_regions[y / 16 + layer * 16][x / 16].elements[number - 1]
                   : HeldRegion()).region;
}

// Two held objects changed about
static __forceinline void swap_held(CountedObject *&a, CountedObject *&b)
{
    HeldElement moved;
    moved.object = a;
    if (moved.object)
        ++moved.object->references;
    assign_held(a, b);
    assign_held(b, moved.object);
}

// How many of a role are ordered and wanted, and how many it has
static __forceinline int role_count(PartAi *ai, int role, const VehicleArray &owned)
{
    int have = owned.count;
    int ordered = 0;
    int i;
    for (i = 0; i < ai->ordered_units.count; i++)
        if (ai->ordered_units.elements[i].role == role)
            ordered++;
    for (i = 0; i < ai->wanted_units.count; i++)
        if (ai->wanted_units.elements[i].role == role)
            ordered++;
    return ordered + have;
}

static __forceinline int ordered_count(PartAi *ai, int role)
{
    int ordered = 0;
    int i;
    for (i = 0; i < ai->ordered_units.count; i++)
        if (ai->ordered_units.elements[i].role == role)
            ordered++;
    for (i = 0; i < ai->wanted_units.count; i++)
        if (ai->wanted_units.elements[i].role == role)
            ordered++;
    return ordered;
}

// A unit of a role wanted, SetSize out of line
static __forceinline void add_called(WantedUnitArray *array, const WantedUnit &unit)
{
    int index = array->count;
    array->resize(index + 1);
    array->elements[index] = unit;
}
static __forceinline void add_unit(PartAi *ai, int role, int kind)
{
    WantedUnit unit;
    unit.role = role;
    unit.building_number = kind;
    add_called(&ai->wanted_units, unit);
}

// MFC's RemoveAt with a count of one, as a function given the array (as a
// member, src/lists.h's, VC6 takes other registers here)
template <class A>
static __forceinline void remove_plain(A *array, int index)
{
    int move = array->count - (index + 1);
    CountedObject **gone = &array->elements[index];
    for (int count = 1; count; count--, gone++)
        ByDestructor::let_go(gone);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

void PartAi::plan_construction_vehicles()
{
    int count = 0;
    for (int i = 0; i < builders.count; i++) {
        if (!(builders.elements[i]->flags & 2) || builders.elements[i]->flags & 0x4000000) {
            remove_plain(&builders, i);
            i--;
        } else if (region_of((MapObject *)builders.elements[i]))
            count++;
        else if (i == 0 && builders.count > 1) {
            // The first is the one find_free_builder tries: another in its place
            swap_held(builders.elements[0], builders.elements[1]);
            i = -1;
        }
    }
    if (features & FEATURE_BUILDERS && ai_flags & AI_MAY_MAKE_UNITS
        && ordered_count(this, ROLE_BUILDER) + count < 2)
        want_unit(this, ROLE_BUILDER);
}

void PartAi::plan_supply()
{
    int units = 0;
    for (int unit = 0; unit < attack_groups.count; unit++)
        units += ((UnitList *)attack_groups.elements[unit])->units.count;
    units += units_in_groups(&ship_defence_groups) + units_in_groups(&defence_groups)
        + units_in_groups(&ship_attack_groups);
    int wanted = (units + 9) / 10;
    int count = buildings_of_kind(part, AI_SUPPLY_CENTER);
    if (count) {
        if (features & FEATURE_SUPPLY_VEHICLES
            && role_count(this, ROLE_SUPPLY_VEHICLE, supply_vehicles) < 2) {
            add_unit(this, ROLE_SUPPLY_VEHICLE, AI_SUPPLY_CENTER);
            ai_flags &= ~AI_HAS_SUPPLY_VEHICLES;
        } else
            ai_flags |= AI_HAS_SUPPLY_VEHICLES;
        int i;
        // (the original's: the one moved down to a removed one's place isn't
        // looked at)
        for (i = 0; i < supply_vehicles.count; i++)
            if (!(supply_vehicles.elements[i]->flags & 2))
                List<ByDestructor>::remove_at(&supply_vehicles, i);
    }
    if (features & FEATURE_SUPPLY_CENTERS && count < (wanted + 4) / 5) {
        want_building(AI_SUPPLY_CENTER, -1, -1, -1, 0);
        ai_flags &= ~AI_HAS_SUPPLY_CENTERS;
        return;
    }
    ai_flags |= AI_HAS_SUPPLY_CENTERS;
}

static __forceinline int at_most(int value, int limit)
{
    return value < limit ? value : limit;
}

// Its enemy's part in the level (PartAi::enemy_part, inline)
static __forceinline PlayerPart *enemy_of(PartAi *ai)
{
    if (ai->chosen_enemy >= 0 && ai->features & FEATURE_AS_MANY_AS_ENEMY) {
        Level *level = ai->part->get_level();
        Player *enemy = g_players[ai->chosen_enemy];
        return enemy->part_in(level_index(level));
    }
    return 0;
}

void PartAi::plan_factories()
{
    if (features & FEATURE_BASES) {
        int count = buildings_of_kind(part, AI_BASE) + buildings_of_kind(part, AI_FACTORY_LC);
        int wanted = 0;
        PlayerPart *enemy = enemy_of(this);
        if (enemy) {
            wanted = at_most(enemy->get_ai()->count_of_kind(AI_FACTORY_LC), 2)
                + enemy->get_ai()->count_of_kind(AI_BASE);
        }
        if (!wanted)
            wanted = 1;
        if (count < wanted) {
            want_building(AI_FACTORY_LC, -1, -1, -1, 0);
            want_building(AI_BASE, -1, -1, -1, 0);
        }
    }
    if (features & FEATURE_FACTORIES) {
        int count = buildings_of_kind(part, AI_FACTORY) + buildings_of_kind(part, AI_FACTORY_LC);
        int wanted = 0;
        PlayerPart *enemy = enemy_of(this);
        if (enemy) {
            wanted = enemy->get_ai()->count_of_kind(AI_FACTORY_LC)
                + enemy->get_ai()->count_of_kind(AI_FACTORY);
        }
        if (wanted <= 1)
            wanted = 2;
        if (count < wanted) {
            want_building(AI_FACTORY_LC, -1, -1, -1, 0);
            want_building(AI_FACTORY, -1, -1, -1, 0);
        }
    }
    if (features & FEATURE_WATER_BASES) {
        int count = buildings_of_kind(part, AI_WATER_BASE);
        int wanted = 0;
        PlayerPart *enemy = enemy_part();
        if (enemy)
            wanted = enemy->get_ai()->count_of_kind(AI_WATER_BASE);
        if (count < wanted)
            want_building(AI_WATER_BASE, -1, -1, -1, 0);
    }
}

// Who shot last at a unit of its
static __forceinline CountedObject *aim_of(CountedObject *unit)
{
    return ((CActive *)unit)->own_get_last_shooter();
}

static __forceinline int is_unit_101(CountedObject *object)
{
    return IS_A(object, OBJECT_ACTIVE);
}

// The best shield the part's player has for a building
static __forceinline int shield_for(PlayerPart *part, Building *building)
{
    return part->player->get_research()->best_shield_for(building->entry_id);
}

void PartAi::defend(int attackers_too)
{
    if (!(features & FEATURE_DEFENDS))
        return;
    if (!attackers_too)
        set_size(&enemies_near, 0, (ByDeleting *)0);
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Building *building = building_at(list, i);
        look_for_enemies_near(building);
        CountedObject *aim = building->own_get_last_shooter();
        if (aim && is_unit_101(aim)) {
            if (features_2 & FEATURE_2_BUILDING_SHIELDS) {
                int shield = shield_for(part, building);
                if (shield != building->shield_entry) {
                    UnitCommand *command = make_command(0x158);
                    command->parameter = shield;
                    hold(command->target_object, (CountedObject *)building);
                    building->player_part()->carry_out_player_command(command);
                    release(command);
                }
            }
            add_enemy(this, aim);
        }
    }
    for (i = 0; i < resource_vehicles.count; i++) {
        CountedObject *aim = aim_of(resource_vehicles.elements[i]);
        if (aim && is_unit_101(aim))
            add_enemy(this, aim);
    }
    for (i = 0; i < builders.count; i++) {
        CountedObject *aim = aim_of(builders.elements[i]);
        if (aim && is_unit_101(aim))
            add_enemy(this, aim);
    }
    if (enemies_near.count > 0) {
        // The first attacked by its groups
        UnitCommand *command = make_command(COMMAND_ATTACK);
        command->parameters[0] = 0;
        command->parameters[1] = 0;
        command->parameters[2] = 0;
        hold(command->target_object, enemies_near.elements[0]);
        if (part->player->control != 2) {
            UnitListArray **groups = part->groups_slot();
            int n = -1;
            while (List<ByDeleting>::next_live_at(*groups, n))
                if ((*groups)->elements[n]->native_flags & 0x40000000)
                    (*groups)->elements[n]->give_command_to_each(command);
        } else if (defence_groups.count) {
            int n;
            for (n = 0; n < defence_groups.count; n++)
                defence_groups.elements[n]->give_command_to_each(command);
            if (attackers_too)
                for (n = 0; n < attack_groups.count; n++)
                    attack_groups.elements[n]->give_command_to_each(command);
        }
        release(command);
    }
    for (i = 0; i < points_to_guard.count; i++)
        if (defence_groups.count > i + 1) {
            UnitCommand *command = make_command(COMMAND_MOVE);
            command->parameters[0] = (BYTE)points_to_guard.elements[i].x;
            command->parameters[1] = (BYTE)points_to_guard.elements[i].y;
            command->parameters[2] = (BYTE)points_to_guard.elements[i].z;
            defence_groups.elements[i + 1]->give_command(command);
            release(command);
        }
}

// --- a level gone -------------------------------------------------------------------------------

static __forceinline int is_in(CountedObject *object, Level *level)
{
    return ((CActive *)object)->player_part()->get_level() == level;
}

// The objects of an array that are in the level let go of
template <class A, class Release>
static __forceinline void forget(A *array, Level *level, Release *)
{
    int i = 0;
    while (i < array->count) {
        if (array->elements[i] && is_in(array->elements[i], level))
            List<Release>::remove_at(array, i);
        else
            i++;
    }
}

static __forceinline void remove_order(ObjectPairArray *array, int index)
{
    int move = array->count - (index + 1);
    ObjectPair *gone = &array->elements[index];
    for (int count = 1; count; count--, gone++)
        gone->~ObjectPair();
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

void PartAi::forget_level(Level *level)
{
    forget(&builders, level, (ByDeleting *)0);
    forget(&resource_vehicles, level, (ByDeleting *)0);
    forget(&mine_layers, level, (ByDeleting *)0);
    forget(&supply_vehicles, level, (ByDestructor *)0);
    forget(&transporters, level, (ByDestructor *)0);
    forget(&enemies_near, level, (ByDestructor *)0);
    forget(&repair_vehicles, level, (ByDestructor *)0);
    forget(&vehicles_to_take_up, level, (Inline *)0);
    int i = 0;
    while (i < waiting_commands.count) {
        if (waiting_commands.elements[i].commanded && is_in(waiting_commands.elements[i].commanded, level)
            || waiting_commands.elements[i].command
                && ((UnitCommand *)waiting_commands.elements[i].command)->target_object
                && ((CActive *)((UnitCommand *)waiting_commands.elements[i].command)->target_object)
                    ->player_part()
                && is_in(((UnitCommand *)waiting_commands.elements[i].command)->target_object, level))
            remove_order(&waiting_commands, i);
        else
            i++;
    }
    i = 0;
    while (i < buildings_to_attack.count) {
        if (buildings_to_attack.elements[i] && ((CActive *)buildings_to_attack.elements[i])->player_part()
            && is_in(buildings_to_attack.elements[i], level))
            List<Inline>::remove_at(&buildings_to_attack, i);
        else
            i++;
    }
}

// --- places looked for ---------------------------------------------------------------------------

// The search begun from a tile
static __forceinline void begin_search(int tile)
{
    g_tiles_to_search.write_at = 0;
    memset(&g_tiles_searched, 0, sizeof g_tiles_searched);
    g_tiles_to_search.read_at = 0x800;
    g_tiles_to_search.tiles[0x800] = tile;
}

static __forceinline void search_on(int x, int y)
{
    int tile = y * 256 + x;
    if (!g_tiles_searched.has(tile)) {
        g_tiles_searched.add(tile);
        g_tiles_to_search.put(y << 16 | x);
    }
}

// The tiles about a tile to try next, in the level's
static __forceinline void search_about(int x, int y, const RECT &tiles)
{
    if (x < tiles.right)
        search_on(x + 1, y);
    if (x > tiles.left)
        search_on(x - 1, y);
    if (y < tiles.bottom)
        search_on(x, y + 1);
    if (y > tiles.top)
        search_on(x, y - 1);
    if (x < tiles.right && y < tiles.bottom)
        search_on(x + 1, y + 1);
    if (x > tiles.left && y < tiles.bottom)
        search_on(x - 1, y + 1);
    if (x < tiles.right && y > tiles.top)
        search_on(x + 1, y - 1);
    if (x > tiles.left && y > tiles.top)
        search_on(x - 1, y - 1);
}

static __forceinline RECT inside(Level *level)
{
    RECT tiles;
    int edge = level->border;
    tiles.left = level->edges.left + edge;
    tiles.right = level->edges.right - edge;
    tiles.top = level->edges.top + edge;
    tiles.bottom = level->edges.bottom - edge;
    return tiles;
}

#ifdef PORT
// Whether the builder that would be sent, the first (find_free_builder), has a way to a tile
// of the surface, by its own kind of movement. The regions it has none to are kept in
// g_searched_regions, which is to be emptied before the first tile
static bool builder_reaches(PartAi *ai, int x, int y)
{
    if (!ai->builders.count || !(ai->builders.elements[0]->flags & 2))
        return false;
    MapObject *builder = (MapObject *)ai->builders.elements[0];
    Counted *from = region_of(builder);
    int number = region_number_at(x, y, 0, movement_of(builder));
    Counted *to = number ? g_sector_regions[y / 16][x / 16].elements[number - 1].region : 0;
    if (!from || !to || g_searched_regions.lookup(to))
        return false;
    if (from == to || region_distance(from, to))
        return true;
    g_searched_regions.at(to) = 0;
    return false;
}
#endif

// Whether a builder may be sent to a tile that find_place wasn't asked about
static __forceinline int may_send_builder(PartAi *ai, int x, int y)
{
#ifdef PORT
    if (is_mended(MEND_BUILDER_WAY)) {
        g_searched_regions.remove_all();
        return builder_reaches(ai, x, y);
    }
#endif
    return 1;
}

int PartAi::find_place(Building *object, int x, int y, int *out_x, int *out_y,
                       int (__stdcall *right)(Building *object, const int *x,
                                              const int *y),
                       int place_for)
{
#ifdef PORT
    const bool asks_builder = place_for == PLACE_FOR_BUILDER && is_mended(MEND_BUILDER_WAY);
    if (asks_builder)
        g_searched_regions.remove_all();
#endif
    g_next_building_direction = 0;
    RECT tiles = inside(part->get_level());
    mark_tiles_near_buildings();
    int from = y << 16 | x;
    for (int pass = 1; pass >= 0; pass--) {
        begin_search(from);
        do {
            int tile = g_tiles_to_search.take();
            x = tile & 0xffff;
            y = tile >> 16;
            if (pass != 0 && !region_at(x, y, 0) && (g_tiles[y][x] & 0x7000) != 0x4000)
                continue;
            if (right(object, &x, &y)) {
                int comes = 0;
                if (part->player->race == RACE_LC)
                    comes = 1;
#ifdef PORT
                if (asks_builder)
                    comes = comes || builder_reaches(this, x, y);
                else
#endif
                for (int i = 0; i < builders.count; i++) {
                    if (!(builders.elements[i]->flags & 2))
                        continue;
                    // The original's slip: both are the tile's own, not the builder's, so any
                    // tile in a region will do
                    Counted *own = region_at(x, y, 0);
                    if (!own)
                        continue;
                    Counted *region = region_at(x, y, 0);
                    if (region && (own == region || region_distance(own, region))) {
                        comes = 1;
                        break;
                    }
                }
                if (!place_for || comes) {
                    *out_x = x;
                    *out_y = y;
                    return 1;
                }
            }
            search_about(x, y, tiles);
        } while (g_tiles_to_search.read_at != g_tiles_to_search.write_at);
    }
    return 0;
}

// Its starting point in the level: -1 without
static __forceinline int start_x(Level *level, int number)
{
    return level->header.starting_points[number].start_flags & 1
        ? level->header.starting_points[number].x + level->edges.left : -1;
}
static __forceinline int start_y(Level *level, int number)
{
    return level->header.starting_points[number].start_flags & 1
        ? level->header.starting_points[number].y + level->edges.top : -1;
}

static __forceinline void mark(PartAi *ai, Building *building, int kind)
{
    ai->mark_building_tiles(building, high_byte(building->position.x), high_byte(building->position.y),
                            kind);
}

// The tiles taken by its buildings, those of others that it leads to and those
// ordered; the starting point too, if asked
void PartAi::mark_taken_tiles(int for_kind)
{
    Level *level = part->get_level();
    MissionHeader::Start *start = &level->header.starting_points[part->player_number];
    int x = start->start_flags & 1 ? start->x : -1;
    if (x >= 0)
        x += level->edges.left;
    int y = start->start_flags & 1 ? start->y : -1;
    if (y >= 0)
        y += level->edges.top;
    if (features_2 & FEATURE_2_FETCHES_HEROES)
        for (int dx = -2; dx < 2; dx++)
            for (int dy = -2; dy < 2; dy++)
                TAKE_TILE(x + dx, y + dy)
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Building *building = building_at(list, i);
        mark(this, building, for_kind);
        int kind = building->building_kind;
        if (kind == BUILDING_POWER_PLANT || kind == BUILDING_SOLAR_POWER_PLANT
            || kind == BUILDING_BALLISTIC_CONTROL || kind == BUILDING_PLASMA_CONTROL)
            for (int n = 0; n < building->carried_count(); n++)
                mark(this, (Building *)building->carried.elements[n], for_kind);
    }
    ObjectArray **others = part->get_copulas();
    i = -1;
    while (List<ByDeleting>::next_live_at(*others, i)) {
        Building *building = building_at(others, i);
        Building *other = (Building *)building->raised_building;
        int building_x = high_byte(building->position.x);
        int building_y = high_byte(building->position.y);
        if (other)
            mark_building_tiles(other, building_x, building_y, for_kind);
        else
            mark_building_tiles(building, building_x, building_y, for_kind);
    }
    OrderedVehicleArray *orders = part->get_ordered_vehicles();
    for (int n = 0; n < orders->count; n++)
        if (orders->elements[n].paying_part == part && orders->elements[n].command) {
            UnitCommand *command = orders->elements[n].command;
            Building *building
                = (Building *)make_map_object(command->entry, part, 1);
            command = orders->elements[n].command;
            mark_building_tiles(building, command->parameters[0], command->parameters[1],
                                for_kind);
            release(building);
        }
}

void PartAi::find_reachable_start(int *x, int *y)
{
    Level *level = part->get_level();
    *x = start_x(level, part->player_number);
    *y = start_y(level, part->player_number);
    RECT tiles = inside(level);
    begin_search(*y << 16 | *x);
    do {
        int tile = g_tiles_to_search.take();
        *x = tile & 0xffff;
        *y = tile >> 16;
        int what = g_tiles[*y][*x];
        int ground = 1 << (what & 0xf);
        if ((ground & (WORD)g_ground_kinds_to_stand || ground & g_water_kinds) && !(what & 0x7000))
            break;
        search_about(*x, *y, tiles);
    } while (g_tiles_to_search.read_at != g_tiles_to_search.write_at);
}

int PartAi::is_at_starting_point(MapObject *unit)
{
    int players = 0;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            players++;
    Level *level = part->get_level();
    int x = start_x(level, part->player_number);
    int y = start_y(level, part->player_number);
#ifdef PORT
    if (is_mended(MEND_HERO_AT_HOME)) {
        if (unit->position.z >> 13)             // in the tunnels below
            return 0;
        x = high_byte(unit->position.x) - x;
        y = high_byte(unit->position.y) - y;
    } else {
#endif
    // The original's slip: the unit's place, in 256ths of a tile, is made 256 times as large
    // instead of as small, so no unit is ever there
    x = unit->position.x * 256 - x;
    y = unit->position.y * 256 - y;
#ifdef PORT
    }
#endif
    if (x < 0)
        x = -x;
    if (y < 0)
        y = -y;
    int far_off = x < y ? x / 2 + y : y / 2 + x;
    return far_off <= (players > 9) * 2 + 1;
}

int PartAi::send_transporters_for_heroes(int player)
{
    Player *owner = g_players[player];
    if (!owner)
        return 0;
    if (owner->part_in(level_index(part->get_level()))) {
        CountedObject *hero = owner->get_script_unit(0);
        if (!hero || is_at_starting_point((MapObject *)hero))
            return 0;
        for (int i = 0; i < transporters.count; i++) {
            UnitCommand *command;
            if (((CActive *)transporters.elements[i])->carries_unit()) {
                int x, y;
                find_reachable_start(&x, &y);
                command = make_command(COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT);
                command->parameters[0] = (BYTE)x;
                command->parameters[1] = (BYTE)y;
            } else {
                command = make_command(COMMAND_TRANSPORTER_GET_UNIT);
                hold(command->target_object, hero);
            }
            ((CActive *)transporters.elements[i])->give_command(command);
            release(command);
        }
    }
    return 1;
}

void PartAi::want_transporters()
{
    int count = 0;
    for (int i = 0; i < transporters.count; i++) {
        if (!(transporters.elements[i]->flags & 2)) {
            List<Inline>::remove_at(&transporters, i);
            i--;
        } else
            count++;
    }
    if (features_2 & FEATURE_2_TRANSPORTERS && ai_flags & AI_MAY_MAKE_UNITS
        && ordered_count(this, ROLE_TRANSPORTER) + count < 4)
        want_unit(this, ROLE_TRANSPORTER);
}

void PartAi::share_out_supply_vehicles()
{
    int count = 0;
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i))
        if (((Building *)list->array->elements[i])->ai_number >> 16 == AI_SUPPLY_CENTER)
            count++;
    if (!(features & FEATURE_SHARES_SUPPLY_VEHICLES) || !count)
        return;
    int number = 0;
    for (int n = 0; n < supply_vehicles.count; n++) {
        Building *building = 0;
        ListSlot *buildings = (ListSlot *)part->buildings_slot();
        int at = -1;
        while (buildings->next(&at))
            if (((Building *)buildings->array->elements[at])->ai_number == number + (AI_SUPPLY_CENTER << 16)) {
                building = (Building *)buildings->array->elements[at];
                break;
            }
        number = (number + 1) % count;
        if (building && ((CActive *)supply_vehicles.elements[n])->get_loading_building() != building) {
            UnitCommand *command = make_command(COMMAND_SET_TRANSPORTER_SUPPLY_CENTER);
            command->parameters[0] = 0;
            command->parameters[1] = 0;
            command->parameters[2] = 0;
            hold(command->target_object, (CountedObject *)building);
            ((CActive *)supply_vehicles.elements[n])->give_command(command);
            release(command);
        }
    }
}

int PartAi::put_in_group_without_repairer(CActive *vehicle, UnitListArray *first,
                                          UnitListArray *second)
{
    int i;
    for (i = 0; i < first->count; i++)
        if (!first->elements[i]->has_repair_vehicle() && first->elements[i]->units.count
            && !(first->elements[i]->native_flags & 0x10)) {
            vehicle->set_leader(first->elements[i], 1);
            return 1;
        }
    for (i = 0; i < second->count; i++)
        if (!second->elements[i]->has_repair_vehicle() && second->elements[i]->units.count) {
            vehicle->set_leader(second->elements[i], 1);
            return 1;
        }
    for (i = 0; i < second->count; i++)
        if (!second->elements[i]->has_repair_vehicle()) {
            vehicle->set_leader(second->elements[i], 1);
            return 1;
        }
    for (i = 0; i < first->count; i++)
        if (!first->elements[i]->has_repair_vehicle()) {
            vehicle->set_leader(first->elements[i], 1);
            return 1;
        }
    return 0;
}

// --- what's to be built --------------------------------------------------------------------------

// One plan let go of and the rest moved down
template <class Release>
static __forceinline void remove_plan(BuildingPlanArray *array, int index, Release *)
{
    int move = array->count - index - 1;
    CountedObject **gone = &array->elements[index].field_c;
    for (int count = 1; count; count--, gone++)
        Release::let_go(gone);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

// Every player's buildings in the level, and what it has ordered, taken
static __forceinline void take_all(PartAi *ai, int kind)
{
    memset(g_tiles_taken, 0, sizeof g_tiles_taken);
    for (int i = 0; i < 16; i++) {
        Player *player = g_players[i];
        if (!player)
            continue;
        PlayerPart *part = player->part_in(ai->part->get_level_index());
        if (part)
            part->get_ai()->mark_taken_tiles(kind);
    }
    ai->mark_taken_tiles(kind);
}

// A kind's place not found: it isn't looked for again for 16 times
static __forceinline void count_failure(int &left)
{
    if (left < 1)
        left = 16;
    else
        left--;
}

typedef int (__stdcall *Right)(Building *object, const int *x, const int *y);

int PartAi::carry_out_plans()
{
    int plans = building_plans.count;
    for (int i = 0; i < plans; i++) {
        BuildingPlan *plan = &building_plans.elements[i];
        if (plan->plan_kind == 1) {
            Building *building = numbered_by_call(part, plan->building_number);
            if (!building) {
                remove_plan(&building_plans, i, (Inline *)0);
                return 1;
            }
            int entry = building->entry_values[0xdc / 4];
            if (entry == -1) {
                remove_plan(&building_plans, i, (Inline *)0);
                return 1;
            }
            Building *made = (Building *)make_map_object(entry, part, 1);
            if (!find_free_builder(made)) {
                release(made);
                return 1;
            }
            if (building->carried_count() >= plan->wanted_parts) {
                remove_plan(&building_plans, i, (Inline *)0);
                release(made);
                return 1;
            }
            int wanted = plan->wanted_parts - building->carried_count();
            int asked = 0;
            for (int n = 0; n < asked_buildings.count; n++)
                if (asked_buildings.elements[n].building_number == plan->building_number && --wanted == 0) {
                    asked = 1;
                    break;
                }
            if (asked) {
                release(made);
                continue;
            }
            BuildingPair pair;
            pair.building = building;
            pair.building_to_join = made;
            int x = high_byte(building->position.x);
            int y = high_byte(building->position.y);
            take_all(this, plan->building_number >> 16);
            int out_x, out_y;
            if (plans_to_skip[plan->building_kind] == 0
                && find_place((Building *)&pair, x, y, &out_x, &out_y, (Right)can_carry_pair_at, PLACE_FOR_PART)) {
                order_building_part(plan->building_number, (WORD)out_x, (WORD)out_y);
                release(made);
                continue;
            }
            count_failure(plans_to_skip[plan->building_kind]);
            remove_plan(&building_plans, i, (Inline *)0);
            release(made);
            return 1;
        } else if (plan->plan_kind == 0) {
            int entry = g_parameters.find_entry(building_name(plan->building_kind));
            if (numbered_by_call(part, plan->building_number)) {
                remove_plan(&building_plans, i, (ByDestructor *)0);
                return 1;
            }
            int ordered = 0;
            for (int n = 0; n < ordered_buildings.count; n++)
                if (ordered_buildings.elements[n].building_number == plan->building_number) {
                    ordered = 1;
                    break;
                }
            if (ordered)
                continue;
            Building *made = (Building *)make_map_object(entry, part, 1);
            if (!find_free_builder(made)) {
                release(made);
                return 1;
            }
            ClearedPosition point;
            if (plan->near_x != -1 && plan->near_y != -1) {
                point.x = plan->near_x;
                point.y = plan->near_y;
                // The ED's power plant stands on its tile either way
                if (plan->building_kind == AI_POWER_PLANT && part->player->race == RACE_ED) {
                    point.x--;
                    point.z = 0;
                    g_next_building_direction = 0;
                    if (can_stand(made, (Position *)&point, 0) && may_send_builder(this, point.x, point.y)) {
                        order_building(point.x, point.y, entry, plan->building_number);
                        release(made);
                        return 1;
                    }
                    point.x = plan->near_x;
                    point.y = plan->near_y + 1;
                    g_next_building_direction = 1;
                    if (can_stand(made, (Position *)&point, 1) && may_send_builder(this, point.x, point.y)) {
                        order_building(point.x, point.y, entry, plan->building_number);
                        release(made);
                        return 1;
                    }
                }
            } else if (plan->building_number >> 16 == AI_REFINERY
                && plan->building_number - (AI_REFINERY << 16) > 0) {
                // A refinery by the mine of its number
                Building *building = numbered_by_call(part, plan->building_number - 0x10000);
                if (building) {
                    point.x = high_byte(building->position.x);
                    point.y = high_byte(building->position.y);
                } else
                    find_middle((Position *)&point);
            } else if (features_2 & FEATURE_2_BUILDS_AT_START) {
                Level *level = part->get_level();
                int number = part->player_number;
                if (level->header.starting_points[number].start_flags & 1) {
                    point.x = level->header.starting_points[number].x + level->edges.left;
                    point.y = level->header.starting_points[number].y + level->edges.top;
                } else {
                    point.x = (level->edges.right + level->edges.left) / 2;
                    point.y = (level->edges.bottom + level->edges.top) / 2;
                }
                point.z = 0;
            } else
                find_middle((Position *)&point);
            if (g_taken_tiles_shown) {
                for (int x = 0; x < 256; x++)
                    for (int y = 0; y < 256; y++)
                        g_tiles[y][x] &= 0xf83fffff;
            }
            take_all(this, plan->building_number >> 16);
            if (plans_to_skip[plan->building_kind] == 0) {
                Right right;
                if (made->building_kind == BUILDING_MINE || made->building_kind == BUILDING_MINE_LC
                    || made->building_kind == BUILDING_MINE_TRANSPORT_LC)
                    right = (Right)resources_about_point;
                else
                    right = (Right)can_building_stand_turned;
                int out_x, out_y;
                if (find_place(made, point.x, point.y, &out_x, &out_y, right, PLACE_FOR_BUILDER)) {
                    order_building(out_x, out_y, entry, plan->building_number);
                    release(made);
                    return 1;
                }
            }
            count_failure(plans_to_skip[plan->building_kind]);
            remove_plan(&building_plans, i, (Inline *)0);
            release(made);
            return 1;
        }
    }
    return 0;
}

// --- what brings money in ------------------------------------------------------------------------

static __forceinline int count_of_kind(PlayerPart *part, int kind)
{
    int count = 0;
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i))
        if (building_at(&list->array, i)->ai_number >> 16 == kind)
            count++;
    return count;
}

// The same of those that say so (Building::resources_left)
static __forceinline int working_of_kind(PlayerPart *part, int kind)
{
    int count = 0;
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i))
        if (building_at(&list->array, i)->ai_number >> 16 == kind
            && building_at(&list->array, i)->resources_left())
            count++;
    return count;
}

// As many as its enemy has mines (the LC) or refineries, two at least and three for
// the third race; one without a unit for the others
static __forceinline int wanted_mines(PartAi *ai)
{
    int wanted;
    PlayerPart *enemy = ai->enemy_part();
    if (!enemy)
        wanted = 2;
    else {
        wanted = enemy->get_ai()->count_of_kind(AI_MINE_LC);
        wanted += enemy->get_ai()->count_of_kind(AI_REFINERY);
        if (wanted < 2)
            wanted = 2;
    }
    if (wanted < 3 && ai->part->player->race == RACE_LC)
        wanted = 3;
    if (ai->part->player->race != RACE_LC && ai->resource_vehicles.count == 0)
        wanted = 1;
    return wanted;
}

// A command about a building, at no place
static __forceinline UnitCommand *command_about(int type, Building *building)
{
    UnitCommand *command = make_command(type);
    command->parameters[0] = 0;
    command->parameters[1] = 0;
    command->parameters[2] = 0;
    hold(command->target_object, (CountedObject *)building);
    return command;
}

// One to a unit
static __forceinline void send_to(CountedObject *unit, int type, Building *building)
{
    UnitCommand *command = command_about(type, building);
    ((CActive *)unit)->give_command(command);
    release(command);
}

// And to one in a list, looked up once the command is made
static __forceinline void send_to(const VehicleArray &units, int index, int type,
                                  Building *building)
{
    UnitCommand *command = command_about(type, building);
    ((CActive *)units.elements[index])->give_command(command);
    release(command);
}

void PartAi::plan_income()
{
    int i;
    switch (part->player->race) {
    case RACE_LC:
        if (features & FEATURE_MINES) {
            if (working_of_kind(part, AI_MINE_LC) < wanted_mines(this)) {
                want_building(AI_MINE_LC, -1, 0xff, -1, 0);
                ai_flags = ai_flags & ~AI_HAS_INCOME | AI_MAY_MAKE_UNITS;
                return;
            }
        }
        ai_flags |= AI_HAS_INCOME | AI_MAY_MAKE_UNITS;
        return;
    case RACE_ED: {
        int mines = working_of_kind(part, AI_MINE);
        int refineries = ::count_of_kind(part, AI_REFINERY);
        if (features & FEATURE_MINES) {
            if (mines < wanted_mines(this)) {
                want_building(AI_MINE, -1, -1, -1, 0xff);
                ai_flags &= ~AI_HAS_INCOME;
            }
            if (mines && refineries)
                ai_flags |= AI_HAS_INCOME;
            int ordered = 0;
            for (i = 0; i < ordered_buildings.count; i++)
                if (ordered_buildings.elements[i].building_number >> 16 == AI_REFINERY)
                    ordered++;
            if (ordered + refineries < mines) {
                want_building(AI_REFINERY, -1, -1, -1, 0xff);
                ai_flags &= ~AI_HAS_INCOME;
            }
        }
        // (the original's: the one moved down to a removed one's place isn't
        // looked at)
        for (i = 0; i < resource_vehicles.count; i++)
            if (!(resource_vehicles.elements[i]->flags & 2))
                List<ByDestructor>::remove_at(&resource_vehicles, i);
        if (features & FEATURE_RESOURCE_VEHICLES) {
            if (ordered_count(this, ROLE_CARRIER) + resource_vehicles.count < refineries * 2) {
                add_unit(this, ROLE_CARRIER, AI_REFINERY);
                ai_flags &= ~AI_MAY_MAKE_UNITS;
            } else if (resource_vehicles.count > 0)
                ai_flags |= AI_MAY_MAKE_UNITS;
        } else
            ai_flags |= AI_MAY_MAKE_UNITS;
        if (!(features & FEATURE_SENDS_RESOURCE_VEHICLES) || mines < 1 || refineries < 1)
            return;
        int mine = 0;
        int refinery = 0;
        for (i = 0; i < resource_vehicles.count; i++) {
            Building *from = numbered_by_call(part, mine + (AI_MINE << 16));
            Building *to = numbered_by_call(part, refinery + (AI_REFINERY << 16));
            mine = (mine + 1) % mines;
            refinery = (refinery + 1) % refineries;
            if (((CActive *)resource_vehicles.elements[i])->get_receiving_building() != to)
                send_to(resource_vehicles, i, COMMAND_SET_CONTAINER_DESTINATION, to);
            if (((CActive *)resource_vehicles.elements[i])->get_source_building() != from)
                send_to(resource_vehicles, i, COMMAND_SET_CONTAINER_SOURCE, from);
        }
        return;
    }
    case RACE_UCS: {
        int refineries = ::count_of_kind(part, AI_REFINERY);
        if (features & FEATURE_MINES && refineries < wanted_mines(this)) {
            want_building(AI_REFINERY, -1, 0xff, -1, 0);
            ai_flags &= ~AI_HAS_INCOME;
        } else
            ai_flags |= AI_HAS_INCOME;
        for (i = 0; i < resource_vehicles.count; i++)
            if (!(resource_vehicles.elements[i]->flags & 2))
                List<ByDeleting>::remove_at(&resource_vehicles, i);
        if (features & FEATURE_RESOURCE_VEHICLES) {
            if (ordered_count(this, ROLE_HARVESTER) + resource_vehicles.count < refineries * 4) {
                add_unit(this, ROLE_HARVESTER, AI_REFINERY);
                ai_flags &= ~AI_MAY_MAKE_UNITS;
            } else if (resource_vehicles.count > 0)
                ai_flags |= AI_MAY_MAKE_UNITS;
        } else
            ai_flags |= AI_MAY_MAKE_UNITS;
        if (!(features & FEATURE_SENDS_RESOURCE_VEHICLES) || refineries < 1)
            return;
        int refinery = 0;
        for (i = 0; i < resource_vehicles.count; i++) {
            Building *to = numbered_by_call(part, refinery + (AI_REFINERY << 16));
            refinery = (refinery + 1) % refineries;
            if (((CActive *)resource_vehicles.elements[i])->get_harvest_building() != to)
                send_to(resource_vehicles, i, COMMAND_SET_CONTAINER_DESTINATION, to);
        }
        return;
    }
    }
}

// --- the groups sent out -------------------------------------------------------------------------

// Something of the enemy's in the level: a building of a kind (any for -1),
// the first of the list, or 0
static __forceinline Building *enemy_building(PartAi *ai, int kind)
{
    Player *enemy = g_players[ai->chosen_enemy];
    Level *level = ai->part->get_level();
    if (!enemy)
        return 0;
    ListSlot *list =
        (ListSlot *)enemy->part_in(level_index(level))->buildings_slot();
    int i = -1;
    while (list->next(&i)) {
        Building *building = building_at(&list->array, i);
        if (building->building_kind == kind || kind < 0)
            return building;
    }
    return 0;
}

// A group's command, and that it's on its way
static __forceinline void send_groups(UnitListArray *groups, UnitCommand *command)
{
    for (int i = 0; i < groups->count; i++)
        if (groups->elements[i]->units.count) {
            groups->elements[i]->give_command(command);
            groups->elements[i]->native_flags |= 0x10;
        }
}

static __forceinline void tell_groups(UnitListArray *groups, int type)
{
    UnitCommand *command = make_command(type);
    for (int i = 0; i < groups->count; i++)
        if (groups->elements[i]->units.count)
            groups->elements[i]->give_command(command);
    release(command);
}

// Whether the first of some groups has its share of units
static __forceinline int is_full(const UnitListArray *groups, int most, int share)
{
    return groups->count && groups->elements[0]->units.count >= most / share;
}

// Of no use on the first pass if there's no way to it
static __forceinline Building *if_reached(Building *target, Counted *region,
                                          int pass)
{
    if (pass && (!region || !is_region_reached_from_building(target, region)))
        return 0;
    return target;
}

static __forceinline void to_tile(UnitCommand *command, const Building *target)
{
    command->parameters[0] = high_byte(target->position.x);
    command->parameters[1] = high_byte(target->position.y);
    command->parameters[2] = (BYTE)(target->position.z >> 13);
}

extern "C" int __stdcall distance_by_regions(int x, int y, int layer, int *to_x, int *to_y, int *to_layer,
                                             unsigned kind);

void PartAi::send_attack()
{
    if (!(features & FEATURE_ATTACKS))
        return;
    choose_enemy();
    fire_superweapons();
    if (chosen_enemy < 0)
        return;
    int share = 1;
    if (features & FEATURE_ALL_OUT_ATTACK)
        share = 2;
    int at_limit = 0;
    if (part->player->has_units_limit()) {
        Player *player = part->player;
        int limit = player->get_units_limit();
        if (player->units_limit_left() < limit / 10)
            at_limit = 1;
    }
    if ((is_full(&attack_groups, attack_group_units, share)
         || is_full(&ship_attack_groups, ship_attack_group_units, share)
         || is_full(&air_attack_groups, air_attack_group_units, share))
            && (!(next_random() & 7) || features & FEATURE_ALL_OUT_ATTACK)
        || at_limit) {
        g_searched_regions.remove_all();
        Counted *region = 0;
        UnitList *group = attack_groups.elements[0];
        if (group->units.count) {
            int layer = group->first_unit_layer();
            int y = group->first_unit_y();
            int x = group->first_unit_x();
            region = region_at(x, y, layer);
        }
        while (buildings_to_attack.count && !(buildings_to_attack.elements[0]->flags & 2))
            List<ByDestructor>::remove_at(&buildings_to_attack, 0);
        // First only what the first group can come to, then anything
        Building *target = 0;
        for (int pass = 1; pass >= 0; pass--) {
            if (target)
                break;
            if (buildings_to_attack.count)
                target = if_reached((Building *)buildings_to_attack.elements[0], region, pass);
            // The original's slip: with kinds to look for, that one isn't kept
            for (int i = 0; i < building_kinds_to_attack.count; i++) {
#ifdef PORT
                if (target && is_mended(MEND_FIRST_TARGET))
                    break;
#endif
                target = if_reached(enemy_building(this, building_kinds_to_attack.elements[i]), region, pass);
                if (target)
                    break;
            }
            if (!target)
                target = enemy_building(this, 1);
            target = if_reached(target, region, pass);
            if (!target)
                target = enemy_building(this, 2);
            target = if_reached(target, region, pass);
            if (!target)
                target = enemy_building(this, -1);
            target = if_reached(target, region, pass);
        }
        if (!target) {
            // One of its units
            Player *enemy = g_players[chosen_enemy];
            Level *level = part->get_level();
            if (enemy) {
                VehicleArray **units = enemy->part_in(level_index(level))->vehicles_slot();
                int i = -1;
                if (List<ByDestructor>::next_live(*units, i))
                    target = (Building *)(*units)->elements[0];
            }
        }
        if (target) {
            UnitCommand *command = make_command(COMMAND_MOVE);
            to_tile(command, target);
            attack_point.x = command->parameters[0];
            attack_point.y = command->parameters[1];
            attack_point.z = command->parameters[2];
            send_groups(&attack_groups, command);
            send_groups(&ship_attack_groups, command);
            send_groups(&air_attack_groups, command);
            if (features & FEATURE_ALL_OUT_ATTACK) {
                UnitCommand *second = make_command(COMMAND_MOVE);
                to_tile(second, target);
                send_groups(&defence_groups, second);
                send_groups(&ship_defence_groups, second);
                send_groups(&air_defence_groups, second);
                release(second);
            }
            release(command);
        }
        features &= ~FEATURE_ALL_OUT_ATTACK;
    }
    if (features_2 & FEATURE_2_FETCHES_HEROES && !send_transporters_for_heroes(chosen_enemy)
        && !send_transporters_for_heroes(part->player_number)) {
        // Its enemy's hero or its own not fetched: an ally's, else anyone's
        int fetched = 0;
        int i;
        for (i = 0; i < 16; i++) {
            Player *player = g_players[i];
            if (!player)
                continue;
            PlayerPart *part = player->part_in(level_index(this->part->get_level()));
            if (part && this->part->player->enemies & part->player->player_bit
                && (fetched = send_transporters_for_heroes(i)) != 0)
                break;
        }
#ifdef PORT
        // The original never comes here with a hero at home. The transporters have just been
        // sent for an enemy's: they'd be sent for the first there is instead, an ally's too
        if (is_mended(MEND_HERO_AT_HOME))
            fetched = 0;
#endif
        if (fetched)
            for (i = 0; i < 16; i++) {
                Player *player = g_players[i];
                if (player && player->part_in(level_index(part->get_level()))
                    && send_transporters_for_heroes(i))
                    break;
            }
    }
    if (attack_groups.count && attack_groups.elements[0]->units.count
        && attack_point.x != (WORD)0x8000) {
        int x = attack_groups.elements[0]->first_unit_x();
        int y = attack_groups.elements[0]->first_unit_y();
        int layer = attack_groups.elements[0]->first_unit_layer();
        int to_x = (short)attack_point.x;
        int to_y = (short)attack_point.y;
        int to_layer = (short)attack_point.z;
        int there = distance_by_regions(x, y, layer, &to_x, &to_y, &to_layer, 0);
        ClearedPosition home;
        find_middle((Position *)&home);
        to_x = home.x;
        to_y = home.y;
        to_layer = home.z;
        int back = distance_by_regions(x, y, layer, &to_x, &to_y, &to_layer, 0);
        if (there < back) {
            int far_off = length_of(magnitude(to_x - x), magnitude(to_y - y),
                                    magnitude(to_layer - layer));
            if (far_off > 5) {
                tell_groups(&attack_groups, 0x4a);
                return;
            }
        }
    }
    tell_groups(&attack_groups, 0x4b);
}

// --- its tick ------------------------------------------------------------------------------------

extern "C" unsigned g_ai_parts_running;  // what of the computer player runs, a bit each

static __forceinline int its_turn(PlayerPart *part, unsigned every, unsigned tick)
{
    return (unsigned)part->get_level()->mission_ticks % every == tick;
}

// The units some groups at home have room for
static __forceinline int room_in(const UnitListArray *groups, int most)
{
    int room = 0;
    for (int i = 0; i < groups->count; i++)
        if (!(groups->elements[i]->native_flags & 0x10))
            room += most - groups->elements[i]->units.count;
    return room;
}

static __forceinline int called_count(PartAi *ai, int role)
{
    int called = 0;
    for (int i = 0; i < ai->wanted_units.count; i++)
        if (ai->wanted_units.elements[i].role == role)
            called++;
    return called;
}

// A unit wanted for a role while fewer are ordered than there's room for,
// one at a time
static __forceinline void want_up_to(PartAi *ai, int role, int wanted)
{
    if (ordered_count(ai, role) < wanted && !called_count(ai, role))
        add_unit(ai, role, -1);
}

static __forceinline int may_make(PartAi *ai, int role, unsigned bit)
{
    return ai->part->player->get_research_ai()->record_for_role(role, 0) != -1
           && g_ai_parts_running & bit && ai->ai_flags & AI_MAY_MAKE_UNITS;
}

static __forceinline void make_groups(PartAi *ai)
{
    ai->features &= ~FEATURE_NEEDS_GROUPS;
    ai->set_group_count(&ai->attack_groups, 3);
    ai->set_group_count(&ai->air_attack_groups, 3);
    ai->set_group_count(&ai->ship_attack_groups, 1);
    ai->set_group_count(&ai->defence_groups, 1);
    ai->set_group_count(&ai->air_defence_groups, 1);
    ai->set_group_count(&ai->ship_defence_groups, 0);
}

// How many of the groups that a role's unit goes with have units and lack it
#define LACKING(count_, role, has)                                                      \
    int count_ = 0;                                                                     \
    int n;                                                                              \
    if (!part->player->get_research_ai()->role_record_flies(role)) {                    \
        for (n = 0; n < attack_groups.count; n++)                                       \
            if (!attack_groups.elements[n]->has() && attack_groups.elements[n]->units.count) \
                count_++;                                                               \
    } else {                                                                            \
        for (n = 0; n < air_attack_groups.count; n++)                                   \
            if (!air_attack_groups.elements[n]->has() && air_attack_groups.elements[n]->units.count) \
                count_++;                                                               \
    }

void PartAi::tick_computer_player()
{
    if (!g_ai_parts_running)
        return;
    int i;
    if (features_2 & FEATURE_2_STARTS && (unsigned)part->get_level()->mission_ticks >= 3) {
        // The units it began with
        features_2 &= ~FEATURE_2_STARTS;
        VehicleArray **units = part->vehicles_slot();
        i = -1;
        while (List<ByDeleting>::next_live_at(*units, i))
            assign_made_unit((CActive *)(*units)->elements[i], 0);
        part->player->get_research_ai()->choose_all_records();
    }
    if (features & FEATURE_NEEDS_GROUPS)
        make_groups(this);
    if (ai_script)
        tick_script(ai_script);
    if (features_2 & FEATURE_2_FETCHES_HEROES)
        for (i = 0; i < transporters.count; i++) {
            if (!((CActive *)transporters.elements[i])->carries_unit())
                continue;
            UnitCommand *current = (UnitCommand *)((ScriptedUnit *)transporters.elements[i])->command_in_hand.object;
            if (current)
                current->references++;
            if (!current || current->type != COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT) {
                int x, y;
                find_reachable_start(&x, &y);
                UnitCommand *command = make_command(COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT);
                command->parameters[0] = (BYTE)x;
                command->parameters[1] = (BYTE)y;
                ((CActive *)transporters.elements[i])->give_command(command);
                release(command);
            }
            if (current)
                release(current);
        }
    give_waiting_commands();
    if (its_turn(part, 200, 25) && g_ai_parts_running & AI_PART_DEFENCE)
        defend(0);
    if (its_turn(part, attack_interval, 50) && g_ai_parts_running & AI_PART_ATTACK)
        send_attack();
    if (its_turn(part, 200, 65) && g_ai_parts_running & AI_PART_IMPROVING
        && ai_flags & AI_MAY_MAKE_UNITS && features & FEATURE_IMPROVES_UNITS) {
        ListSlot *list = (ListSlot *)part->buildings_slot();
        i = -1;
        while (list->next(&i))
            improve_mounts(building_at(&list->array, i));
    }
    if (its_turn(part, 200, 10) && g_ai_parts_running & AI_PART_INCOME)
        plan_income();
    if (its_turn(part, 20, 5) && g_ai_parts_running & AI_PART_ORDERS)
        for (i = 0; i < wanted_units.count; i++)
            if (order_unit(-1, wanted_units.elements[i].building_number, wanted_units.elements[i].role)) {
                int move = wanted_units.count - i - 1;
                if (move)
                    memcpy(&wanted_units.elements[i], &wanted_units.elements[i + 1],
                           move * sizeof *wanted_units.elements);
                wanted_units.count--;
                i--;
            }
    if (its_turn(part, 200, 125) && g_ai_parts_running & AI_PART_SUPPLY) {
        share_out_supply_vehicles();
        if (ai_flags & AI_MAY_MAKE_UNITS)
            plan_supply();
    }
    if (its_turn(part, 200, 150) && g_ai_parts_running & AI_PART_RESEARCH
        && ai_flags & AI_MAY_MAKE_UNITS) {
        if (features & FEATURE_RESEARCH_CENTERS
            && count_of_kind(AI_RESEARCH_CENTER) < wanted_research_centres())
            want_building(AI_RESEARCH_CENTER, -1, -1, -1, 0);
        if (features & FEATURE_RESEARCH)
            part->player->get_research_ai()->research_the_best();
    }
    if (its_turn(part, 200, 175) && g_ai_parts_running & AI_PART_PLANNING) {
        plan_construction_vehicles();
        plan_repairers();
        plan_mine_layers();
        plan_power();
        want_transporters();
        plan_superweapon();
    }
    if (its_turn(part, 200, 185) && g_ai_parts_running & AI_PART_FACTORIES)
        plan_factories();
    if (its_turn(part, 20, 10) && g_ai_parts_running & AI_PART_BUILDING)
        carry_out_plans();
    if (its_turn(part, 200, 198) && g_ai_parts_running & AI_PART_TOWERS
        && ai_flags & AI_MAY_MAKE_UNITS)
        plan_towers();
    // The groups' units
    if (features & FEATURE_VEHICLES && may_make(this, ROLE_ARMED_VEHICLE, AI_PART_VEHICLES)) {
        int room = room_in(&attack_groups, attack_group_units);
        want_up_to(this, ROLE_ARMED_VEHICLE, room + room_in(&defence_groups, attack_group_units));
    }
    if (features & FEATURE_SHIPS && may_make(this, ROLE_ARMED_SHIP, AI_PART_SHIPS)) {
        int room = room_in(&ship_attack_groups, ship_attack_group_units);
        want_up_to(this, ROLE_ARMED_SHIP, room + room_in(&ship_defence_groups, ship_attack_group_units));
    }
    if (features & FEATURE_FLIERS && may_make(this, ROLE_ARMED_FLIER, AI_PART_FLIERS)) {
        int room = room_in(&air_attack_groups, air_attack_group_units);
        want_up_to(this, ROLE_ARMED_FLIER, room + room_in(&air_defence_groups, air_attack_group_units));
    }
    // What goes with them. The original's slip: the first of these never has its turn, as no
    // tick divided by 10 leaves 10; the others have one in 20
    unsigned shadows_every = 10;
#ifdef PORT
    if (is_mended(MEND_SHADOW_UNITS))
        shadows_every = 20;
#endif
    if (its_turn(part, shadows_every, 10) && features & FEATURE_SHADOWS
        && may_make(this, ROLE_SHADOW, AI_PART_SHADOWS)) {
        LACKING(lacking, ROLE_SHADOW, hides_friends)
        want_up_to(this, ROLE_SHADOW, lacking);
    }
    if (its_turn(part, 20, 15) && features & FEATURE_SCREAMERS_AND_RADARS
        && may_make(this, ROLE_SCREAMER, AI_PART_ESCORTS)) {
        LACKING(lacking, ROLE_SCREAMER, jams_enemies)
        want_up_to(this, ROLE_SCREAMER, lacking);
    } else if (its_turn(part, 20, 8) && features & FEATURE_SCREAMERS_AND_RADARS
        && may_make(this, ROLE_RADAR, AI_PART_ESCORTS)) {
        LACKING(lacking, ROLE_SCREAMER, has_radar)
        want_up_to(this, ROLE_RADAR, lacking);
    } else if (its_turn(part, 20, 11) && features_2 & FEATURE_2_CAPTURERS
        && may_make(this, ROLE_CAPTURER, AI_PART_ESCORTS)) {
        LACKING(lacking, ROLE_CAPTURER, has_repair_vehicle)
        if (ordered_count(this, ROLE_CAPTURER) < lacking && !called_count(this, ROLE_CAPTURER))
            want_unit(this, ROLE_CAPTURER);
    }
    if (its_turn(part, 400, 191) && g_ai_parts_running & AI_PART_PLANNING) {
        part->player->get_research_ai()->record_for_role(ROLE_ARMED_VEHICLE, 1);
        part->player->get_research_ai()->record_for_role(ROLE_ARMED_SHIP, 1);
        part->player->get_research_ai()->record_for_role(ROLE_ARMED_FLIER, 1);
    }
}

// --- a unit added --------------------------------------------------------------------------------

static __forceinline void add_held(VehicleArray *array, CountedObject *object)
{
    int index = array->count;
    array->set_size(index + 1, -1, 1);
    hold(array->elements[index], object);
}

// The order a unit comes from, by who makes it: its place, or -1
static __forceinline int order_of(PartAi *ai, CountedObject *maker)
{
    for (int i = 0; i < ai->ordered_units.count; i++)
        if (ai->ordered_units.elements[i].maker == maker)
            return i;
    return -1;
}

static __forceinline void remove_unit_order(PartAi *ai, CountedObject *maker)
{
    int index = order_of(ai, maker);
    if (index == -1)
        return;
    OrderedProduct *order = &ai->ordered_units.elements[index];
    int move = ai->ordered_units.count - index - 1;
    order->~OrderedProduct();
    if (move)
        memcpy(&ai->ordered_units.elements[index], &ai->ordered_units.elements[index + 1],
               move * sizeof *ai->ordered_units.elements);
    ai->ordered_units.count--;
}

// What finds the resources a miner starts at (src/ai.cpp)
extern "C" int __stdcall resources_at_tile(int unused, const int *x, const int *y);

void PartAi::assign_made_unit(CActive *vehicle, CountedObject *maker)
{
    if (features_2 & FEATURE_2_STARTS)
        return;
    if (part->player->control != 2) {
        if (maker)
            add_held(&vehicles_to_take_up, vehicle);
        return;
    }
    if (features & FEATURE_NEEDS_GROUPS)
        make_groups(this);
    int index;
    if (IS_A(vehicle, OBJECT_BUILDER))
        add_held(&builders, vehicle);
    else if (IS_A(vehicle, OBJECT_REPAIR_VEHICLE)) {
        if (vehicle->can_capture_buildings() || vehicle->can_capture_vehicles())
            put_in_group_without_repairer(vehicle, &attack_groups, &defence_groups);
        else
            add_held(&repair_vehicles, vehicle);
    } else if (IS_A(vehicle, OBJECT_MINELAYER))
        add_held(&mine_layers, vehicle);
    else if (IS_A(vehicle, OBJECT_HARVESTER)) {
        add_held(&resource_vehicles, vehicle);
        int x, y;
        if (find_place(0, high_byte(vehicle->position.x),
                       high_byte(vehicle->position.y), &x, &y, (Right)resources_at_tile, PLACE_FOR_ANYBODY)) {
            UnitCommand *command = make_command(COMMAND_SET_HARVEST_POINT);
            command->parameters[0] = (BYTE)x;
            command->parameters[1] = (BYTE)y;
            command->parameters[2] = 0;
            if (command->target_object)
                command->target_object->give_up();
            command->target_object = 0;
            vehicle->give_command(command);
            release(command);
        }
        index = order_of(this, maker);
        if (index == -1)
            return;
        Building *building = numbered_by_call(part, ordered_units.elements[index].building_number);
        if (building)
            send_to(vehicle, 0x1c, building);
    } else if (IS_A(vehicle, OBJECT_SUPPLY_VEHICLE)) {
        add_held(&supply_vehicles, vehicle);
        index = order_of(this, maker);
        if (index == -1)
            return;
        Building *building = numbered_by_call(part, ordered_units.elements[index].building_number);
        if (building)
            send_to(vehicle, 0x2d, building);
    } else if (IS_A(vehicle, OBJECT_CARRIER)) {
        add_held(&resource_vehicles, vehicle);
        index = order_of(this, maker);
        if (index == -1)
            return;
        Building *mine = 0;
        ListSlot *list = (ListSlot *)part->buildings_slot();
        int i = -1;
        while (list->next(&i)) {
            Building *building = building_at(&list->array, i);
            if ((building->building_kind == BUILDING_MINE
                || building->building_kind == BUILDING_MINE_LC
                || building->building_kind == BUILDING_MINE_TRANSPORT_LC)
                && building->resources_left()) {
                mine = building;
                break;
            }
        }
        Building *building = numbered_by_call(part, ordered_units.elements[index].building_number);
        if (building)
            send_to(vehicle, 0x1c, building);
        if (mine)
            send_to(vehicle, 0x1a, mine);
    } else if (IS_A(vehicle, OBJECT_TRANSPORTER))
        add_held(&transporters, vehicle);
    else {
        MapObject *mount = vehicle->child(0);
        if (mount && IS_A(mount, OBJECT_EQUIPMENT)) {
            switch (vehicle->entry_values[0x98 / 4] >> 3 & 7) {
            case 0:
            case 1:
                if (!add_hiding_vehicle_to_group(vehicle, &attack_groups, &defence_groups))
                    add_radar_or_jammer_to_group(vehicle, &attack_groups, &defence_groups);
                break;
            case 2:
                if (!add_hiding_vehicle_to_group(vehicle, &ship_attack_groups, &ship_defence_groups))
                    add_radar_or_jammer_to_group(vehicle, &ship_attack_groups, &ship_defence_groups);
                break;
            case 3:
            case 4:
            case 5:
                if (!add_hiding_vehicle_to_group(vehicle, &air_attack_groups, &air_defence_groups))
                    add_radar_or_jammer_to_group(vehicle, &air_attack_groups, &air_defence_groups);
                break;
            }
        } else if (!(vehicle->entry_values[0x98 / 4] & 0x1000)) {
            switch (vehicle->entry_values[0x98 / 4] >> 3 & 7) {
            case 0:
            case 1:
                put_in_smaller_group(&attack_groups, &defence_groups, vehicle, attack_group_units);
                break;
            case 2:
                put_in_smaller_group(&ship_attack_groups, &ship_defence_groups, vehicle,
                                     ship_attack_group_units);
                break;
            case 3:
            case 4:
            case 5:
                put_in_smaller_group(&air_attack_groups, &air_defence_groups, vehicle,
                                     air_attack_group_units);
                break;
            }
        }
    }
    remove_unit_order(this, maker);
}
