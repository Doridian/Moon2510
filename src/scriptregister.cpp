// The script language's types made, with everything a script can call
#include "scriptnatives.h"
#include "scripttypes.h"

void LSClass_00770c10::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// --- table --------------------------------------------------------------------
// Everything below is one long expression for each type: the type, then what
// it has, each a call that gives the type back. The compiler makes the last
// argument first, so a native's number, which is how many were made before
// it, counts up from the end of the first type's list to its start, and on
// from the end of the next one's. The numbers are what the scripts have
// (docs/SCRIPTS.md), so the order can't change.
typedef ScriptType *Type;

enum {
    WITH_OWNER = 0,                     // called with what the script belongs to first
    ALONE = 1                           // with the script's arguments alone
};

template <class T>
static __forceinline T *allocate(T *)
{
    return (T *)allocate_cleared(sizeof(T));
}

#define NEW_TYPE(constructor) \
    ((type = allocate((ScriptType *)0)) != 0 ? type->constructor : 0)
#define NEW(slot, constructor) ((slot = allocate(slot)) != 0 ? slot->constructor : 0)

// A native: its function, how it's called, no name, what it gives, its
// arguments up to the 0; the same with its field_30 set; an event, and a
// state function: no name, what it gives and its arguments
#define NATIVE(arguments) ->add_native(NEW(native, construct_native arguments))
#define MARKED(arguments) ->add_native(NEW(native, construct_native arguments)->LS_007051d0())
#define EVENT(arguments) ->add_event(NEW(function, construct_event arguments))
#define STATE(arguments) ->add_state(NEW(function, construct_state_function arguments))

// Other compilers make the first argument first (C++17 says so): the numbers
// of a list's natives turned round, once it's made
#ifdef PORT
static void number_backwards(Type type)
{
    FunctionList *list = type->natives;
    int count = list ? list->functions.count : 0;
    for (int i = 0, j = count - 1; i < j; i++, j--) {
        ScriptFunctionType *first = list->functions.elements[i], *last = list->functions.elements[j];
        int one = first->native_index, other = last->native_index;
        const void *function = g_natives.elements[one];
        g_natives.elements[one] = g_natives.elements[other];
        g_natives.elements[other] = function;
        moon_natives_exchanged(one, other);
        first->native_index = other;
        last->native_index = one;
    }
}
#define NUMBERED(type) number_backwards(type)
#else
#define NUMBERED(type)
#endif

// A type made kept for good, the one there let go of; a local
// made, and let go of
static __forceinline void keep(HeldObject<ScriptType> &slot, Type type)
{
    if (slot)
        slot->release_reference();
    slot.object = type;
}

static __forceinline void make(Type &slot, Type type)
{
    slot = type;
}

static __forceinline void let_go(Type &type)
{
    ((HeldObject<ScriptType> &)type).destruct();
}

// One more in the scripts' types
static __forceinline void add(Type type)
{
    int index = g_script_types.count;
    if (index >= g_script_types.count)
        g_script_types.set_size(index + 1, -1, 1);
    Type &slot = g_script_types.elements[index].object;
    Type old = slot;
    slot = type;
    if (type)
        type->add_reference();
    if (old)
        old->release_reference();
}

// The types a value of any script has
#define integer g_integer_type.object
#define string g_string_type.object
#define integers g_integer_array_type.object

extern "C" void ScriptNatives_RegisterAll()
{
    Type type;
    NativeFunction *native;
    ScriptFunctionType *function;

    keep(g_integer_type, NEW_TYPE(construct_unnamed(1)));
    keep(g_string_type, NEW_TYPE(construct_unnamed(2)));
    Type nothing;
    make(nothing, NEW_TYPE(construct_unnamed(3)));
    keep(g_integer_array_type, NEW_TYPE(construct_array(5, integer)));
    Type any;
    make(any, NEW_TYPE(construct_unnamed(0)));  // what has the functions that are on nothing

    // The types of objects, by what most of their natives take (kind_N: the
    // Nth kind of script, docs/SCRIPTS.md)
    Type unit;
    make(unit, NEW_TYPE(construct_named("", 0)));
    Type units;
    make(units, NEW_TYPE(construct_named("", 0)));
    Type campaign;
    make(campaign, NEW_TYPE(construct_named("", 0)));
    Type mission;
    make(mission, NEW_TYPE(construct_named("", 0)));
    Type player;
    make(player, NEW_TYPE(construct_named("", 0)));
    Type game;
    make(game, NEW_TYPE(construct_named("", 0)));
    Type object;
    make(object, NEW_TYPE(construct_named("", 0)));
    Type commanded;
    make(commanded, NEW_TYPE(construct_named("", 0)));
    Type building;
    make(building, NEW_TYPE(construct_named("", 0)));
    Type kind_3;
    make(kind_3, NEW_TYPE(construct_named("", 0)));
    Type kind_4;
    make(kind_4, NEW_TYPE(construct_named("", 0)));
    Type kind_7;
    make(kind_7, NEW_TYPE(construct_named("", 0)));
    Type kind_10;
    make(kind_10, NEW_TYPE(construct_named("", 0)));
    Type scripted;
    make(scripted, NEW_TYPE(construct_named("", 0)));
    Type kind_5;
    make(kind_5, NEW_TYPE(construct_named("", 0)));
    Type kind_6;
    make(kind_6, NEW_TYPE(construct_named("", 0)));
    Type kind_8;
    make(kind_8, NEW_TYPE(construct_named("", 0)));
    Type kind_9;
    make(kind_9, NEW_TYPE(construct_named("", 0)));
    Type kind_16;
    make(kind_16, NEW_TYPE(construct_named("", 0)));

    // any: natives 0 to 13
    any
        NATIVE((FUN_00547ac0, ALONE, "", integer, string, 0))
        NATIVE((PrintString, ALONE, "", integer, string, 0))
        NATIVE((FUN_00547ac0, ALONE, "", integer, integer, 0))
        NATIVE((PrintNumber, ALONE, "", integer, integer, 0))
        NATIVE((FUN_004a7da0, ALONE, "", integer, 0))
        NATIVE((ScriptHelper_SerializeInt, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_00630160, ALONE, "", integer, integers, integer, 0))
        NATIVE((FUN_00667c90, ALONE, "", nothing, integer, integers, integer, 0))
        NATIVE((Random, ALONE, "", integer, integer, 0))
        NATIVE((GetPositionX_4, ALONE, "", integer, unit, 0))
        NATIVE((GetPositionY_3, ALONE, "", integer, unit, 0))
        NATIVE((GetPositionZ_2, ALONE, "", integer, unit, 0))
        NATIVE((GetHighestPlayerNumber, ALONE, "", integer, 0))
        NATIVE((Distance, ALONE, "", integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0));
    NUMBERED(any);

    integers
        ->set_base(any);

    // object: natives 14 to 17
    object
        ->set_base(any)
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, object, 0))
        NATIVE((native_mark_changed, WITH_OWNER, "", nothing, 0));
    NUMBERED(object);

    // unit: natives 18 to 128
    unit
        ->set_base(object)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, unit, 0))
        STATE(("", integer, 0))
        STATE(("", integer, integer, 0))
        STATE(("", integer, integer, 0))
        STATE(("", integer, integer, unit, 0))
        STATE(("", integer, integer, integer, 0))
        STATE(("", integer, integer, 0))
        STATE(("", integer, 0))
        STATE(("", integer, 0))
        STATE(("", integer, 0))
        MARKED((native_player_bit_of, WITH_OWNER, "", integer, 0))
        MARKED((GetUnitPlayerNumber, WITH_OWNER, "", integer, 0))
        MARKED((IsBuilding, WITH_OWNER, "", integer, 0))
        MARKED((native_is_ground_object, WITH_OWNER, "", integer, 0))
        MARKED((native_is_ground_vehicle, WITH_OWNER, "", integer, 0))
        MARKED((native_is_flying_vehicle, WITH_OWNER, "", integer, 0))
        MARKED((native_is_builder, WITH_OWNER, "", integer, 0))
        MARKED((native_is_carrier, WITH_OWNER, "", integer, 0))
        MARKED((native_is_harvester, WITH_OWNER, "", integer, 0))
        MARKED((native_is_repair_vehicle, WITH_OWNER, "", integer, 0))
        MARKED((native_is_minelayer, WITH_OWNER, "", integer, 0))
        MARKED((native_is_supply_vehicle, WITH_OWNER, "", integer, 0))
        MARKED((native_is_transporter, WITH_OWNER, "", integer, 0))
        MARKED((native_is_scenery, WITH_OWNER, "", integer, 0))
        NATIVE((Wait, WITH_OWNER, "", nothing, integer, 0))
        MARKED((IsWaiting, WITH_OWNER, "", integer, 0))
        NATIVE((native_command_done, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_has_no_asked_action, WITH_OWNER, "", integer, 0))
        MARKED((native_player_number, WITH_OWNER, "", integer, 0))
        MARKED((native_player_colour, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_tile_unexplored, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_has_resources_at, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_resources_seen_at, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_has_load_at, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_is_object_enemy, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_is_object_neutral, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_is_object_friend, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_is_object_seen, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_level_left, WITH_OWNER, "", integer, 0))
        NATIVE((native_level_top, WITH_OWNER, "", integer, 0))
        NATIVE((native_level_right, WITH_OWNER, "", integer, 0))
        NATIVE((native_level_bottom, WITH_OWNER, "", integer, 0))
        MARKED((DistanceTo, WITH_OWNER, "", integer, integer, integer, 0))
        MARKED((GetHeading, WITH_OWNER, "", integer, 0))
        MARKED((native_is_carried, WITH_OWNER, "", integer, 0))
        NATIVE((IsPlayer, ALONE, "", integer, integer, 0))
        MARKED((GetBuildingKind, WITH_OWNER, "", integer, 0))
        MARKED((native_set_script_name, WITH_OWNER, "", nothing, string, 0))
        MARKED((native_script_name, WITH_OWNER, "", string, 0))
        NATIVE((MoveToPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_move_to_exact_point, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_land_at_point, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_land_at_exact_point, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_fly_to_point, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_fly_to_exact_point, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_move_one_step_towards, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_move_steps_towards, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        NATIVE((MoveToObject, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((StopMoving_63, WITH_OWNER, "", nothing, 0))
        NATIVE((Land, WITH_OWNER, "", nothing, 0))
        NATIVE((native_turn_to_angle, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_enter_supply_building, WITH_OWNER, "", nothing, 0))
        MARKED((IsMoving_59, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_entering_building, WITH_OWNER, "", integer, 0))
        MARKED((native_does_exist, WITH_OWNER, "", integer, 0))
        MARKED((native_is_disabled, WITH_OWNER, "", integer, 0))
        MARKED((GetHP_55, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxHP_54, WITH_OWNER, "", integer, 0))
        MARKED((GetPositionX_53, WITH_OWNER, "", integer, 0))
        MARKED((GetPositionY_52, WITH_OWNER, "", integer, 0))
        MARKED((GetPositionZ_51, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_tile_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_tile_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_tile_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_tile_angle, WITH_OWNER, "", integer, 0))
        NATIVE((native_change_light_mode, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_can_stand_on_tile, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_is_on_ground, WITH_OWNER, "", integer, 0))
        MARKED((native_can_be_transported, WITH_OWNER, "", integer, 0))
        NATIVE((native_ask_for_supply, WITH_OWNER, "", nothing, 0))
        MARKED((native_last_shooter, WITH_OWNER, "", unit, 0))
        MARKED((native_forget_last_shooter, WITH_OWNER, "", nothing, 0))
        NATIVE((native_set_followed, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((native_direction_to_object, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_direction_to_tile, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_find_unit_in_sight, WITH_OWNER, "", unit, integer, integer, integer, integer, 0))
        NATIVE((native_find_units_around_it, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_find_units_around, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                integer,
            integer, integer, 0))
        NATIVE((native_after_finding_units, WITH_OWNER, "", nothing, 0))
        NATIVE((native_found_unit_count, WITH_OWNER, "", integer, 0))
        NATIVE((native_start_found_units, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_found_unit, WITH_OWNER, "", unit, 0))
        NATIVE((native_clear_found_units, WITH_OWNER, "", nothing, 0))
        NATIVE((native_find_nearest_enemy, WITH_OWNER, "", unit, 0))
        NATIVE((native_find_nearest_enemy_of_kinds, WITH_OWNER, "", unit, integer, 0))
        NATIVE((native_find_target, WITH_OWNER, "", unit, integer, 0))
        NATIVE((native_find_artefact_in_sight, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_find_nearest_artefact, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((native_found_object_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_found_object_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_found_object_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_set_makes_room, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_makes_room, WITH_OWNER, "", integer, 0))
        NATIVE((native_find_supply_place, WITH_OWNER, "", integer, 0))
        NATIVE((native_supply_place_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_supply_place_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_supply_place_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_supply_exit_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_supply_exit_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_supply_exit_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_raises_ranks, WITH_OWNER, "", integer, 0))
        NATIVE((native_has_radar, WITH_OWNER, "", integer, 0))
        NATIVE((native_jams_enemies, WITH_OWNER, "", integer, 0))
        NATIVE((native_hides_friends, WITH_OWNER, "", integer, 0))
        NATIVE((native_say_by_number, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_has_leader, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_in_supply_building, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_supply_building_at, WITH_OWNER, "", integer, integer, integer, integer, 0));
    NUMBERED(unit);

    // kind_10: natives 129 to 131
    kind_10
        ->set_base(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_10, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_10, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_10, 0));
    NUMBERED(kind_10);

    // scripted: natives 132 to 152
    scripted
        ->set_base(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, scripted, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, scripted, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, scripted, 0))
        NATIVE((native_weapon_count, WITH_OWNER, "", integer, 0))
        NATIVE((native_firing_kind_of_weapon, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_range_of_weapon, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004b6450, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_fire_weapon_at_object, WITH_OWNER, "", nothing, integer, unit, integer, 0))
        NATIVE((native_fire_weapon_at_tile, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                integer,
            0))
        NATIVE((native_check_shot_at_object, WITH_OWNER, "", integer, integer, unit, 0))
        NATIVE((native_check_shot_at_tile, WITH_OWNER, "", integer, integer, integer, integer, integer, 0))
        NATIVE((native_set_weapon_seeks_targets, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((native_clear_weapon_target, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_weapon_waits_for_ammunition, WITH_OWNER, "", integer, integer, 0))
        MARKED((FUN_004b69c0, WITH_OWNER, "", integer, integer, 0))
        MARKED((native_can_weapon_hit_ground, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_weapon_direction_to_object, WITH_OWNER, "", integer, integer, unit, 0))
        NATIVE((native_weapon_direction_to_tile, WITH_OWNER, "", integer, integer, integer, integer, integer,
                0))
        NATIVE((native_weapon_turns_all_round, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_lacks_ammunition, WITH_OWNER, "", integer, 0))
        NATIVE((GetAmmo_111, WITH_OWNER, "", integer, 0));
    NUMBERED(scripted);

    // kind_9: natives 153 to 155
    kind_9
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_9, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_9, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_9, 0));
    NUMBERED(kind_9);

    // kind_3: natives 156 to 179
    kind_3
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_3, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_3, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_3, 0))
        NATIVE((native_start_laying, WITH_OWNER, "", nothing, 0))
        NATIVE((native_is_laying, WITH_OWNER, "", integer, 0))
        NATIVE((native_has_mines, WITH_OWNER, "", integer, 0))
        NATIVE((native_mines_left, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_lay_mine_at, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_lay_in_rows, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((native_lay_every_other, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((native_lay_by_chance, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((native_lay_along_line, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((native_add_tile_to_lay, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_clear_tiles_to_lay, WITH_OWNER, "", nothing, 0))
        NATIVE((native_has_tiles_to_lay, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_laying_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_laying_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_laying_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_find_next_laying_tile, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_laying_area, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_laying_in_rows, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_laying_every_other, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_laying_by_chance, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_laying_tiles, WITH_OWNER, "", integer, 0));
    NUMBERED(kind_3);

    // kind_4: natives 180 to 201
    kind_4
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_4, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_4, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_4, 0))
        NATIVE((native_start_loading, WITH_OWNER, "", nothing, 0))
        NATIVE((native_start_unloading, WITH_OWNER, "", nothing, 0))
        NATIVE((native_is_loading, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_unloading, WITH_OWNER, "", integer, 0))
        NATIVE((native_set_harvest_building, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_harvest_building, WITH_OWNER, "", unit, 0))
        NATIVE((native_set_harvest_tile, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_clear_harvest_tile, WITH_OWNER, "", nothing, 0))
        NATIVE((native_harvest_place_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_harvest_place_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_harvest_place_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_harvester_full, WITH_OWNER, "", integer, 0))
        NATIVE((native_has_harvest, WITH_OWNER, "", integer, 0))
        NATIVE((native_find_harvest_tile, WITH_OWNER, "", integer, 0))
        NATIVE((native_found_harvest_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_found_harvest_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_found_harvest_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_nearest_unloading_refinery, WITH_OWNER, "", unit, 0))
        NATIVE((native_nearest_unloading_base, WITH_OWNER, "", unit, 0));
    NUMBERED(kind_4);

    // kind_5: natives 202 to 227
    kind_5
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_5, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_5, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_5, 0))
        NATIVE((native_take_load, WITH_OWNER, "", nothing, 0))
        NATIVE((native_deliver_load, WITH_OWNER, "", nothing, 0))
        NATIVE((native_take_load_at_tile, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_is_taking_load, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_delivering_load, WITH_OWNER, "", integer, 0))
        NATIVE((native_carries_load, WITH_OWNER, "", integer, 0))
        NATIVE((native_set_source_building, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_source_building, WITH_OWNER, "", unit, 0))
        NATIVE((native_source_place_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_source_place_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_source_place_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_set_receiving_building, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_receiving_building, WITH_OWNER, "", unit, 0))
        NATIVE((native_receiving_place_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_receiving_place_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_receiving_place_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_load_place_x, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_load_place_y, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_load_place_layer, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_nearest_mine, WITH_OWNER, "", unit, 0))
        NATIVE((native_nearest_refinery, WITH_OWNER, "", unit, 0))
        NATIVE((native_nearest_transport_base, WITH_OWNER, "", unit, 0))
        NATIVE((native_find_nearest_load, WITH_OWNER, "", unit, 0));
    NUMBERED(kind_5);

    // kind_6: natives 228 to 259
    kind_6
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_6, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_6, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_6, 0))
        NATIVE((native_repair_object, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((native_capture_object, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((native_paint_object, WITH_OWNER, "", nothing, unit, integer, 0))
        NATIVE((native_improve_object, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((native_is_repairing, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_capturing, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_painting, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_improving, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_repair_units, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_repair_buildings, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_capture_disabled_vehicles, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_capture_disabled_buildings, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_capture_vehicles, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_capture_buildings, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_paint, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_improve, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_repair_object, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_can_capture_object, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_can_paint_object, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_can_improve_object, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_reaches_object, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_reaches_object_from, WITH_OWNER, "", integer, unit, integer, integer, integer, 0))
        NATIVE((native_repair_place_x, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_repair_place_y, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_repair_place_layer, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_set_paint_number, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_set_improves_weapons, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_set_improves_chassis, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_set_improves_shield, WITH_OWNER, "", nothing, integer, 0));
    NUMBERED(kind_6);

    // kind_7: natives 260 to 285
    kind_7
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_7, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_7, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_7, 0))
        NATIVE((native_load_supplies, WITH_OWNER, "", nothing, 0))
        NATIVE((native_bring_supplies, WITH_OWNER, "", nothing, 0))
        NATIVE((native_is_loading_supplies, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_bringing_supplies, WITH_OWNER, "", integer, 0))
        NATIVE((native_has_units_to_supply, WITH_OWNER, "", integer, 0))
        NATIVE((native_set_loading_building, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_loading_building, WITH_OWNER, "", unit, 0))
        NATIVE((native_loading_place_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_loading_place_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_loading_place_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_waiting_place_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_waiting_place_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_waiting_place_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_unit_to_supply, WITH_OWNER, "", unit, 0))
        NATIVE((native_can_reach_unit_to_supply, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_unit_to_supply_gone, WITH_OWNER, "", integer, 0))
        NATIVE((native_end_unit_to_supply, WITH_OWNER, "", integer, 0))
        NATIVE((native_unit_to_supply_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_unit_to_supply_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_unit_to_supply_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_at_unit_to_supply, WITH_OWNER, "", integer, 0))
        NATIVE((native_hold_unit_to_supply, WITH_OWNER, "", nothing, 0))
        NATIVE((native_find_supply_building, WITH_OWNER, "", unit, 0));
    NUMBERED(kind_7);

    // kind_8: natives 286 to 308
    kind_8
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_8, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_8, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_8, 0))
        NATIVE((native_put_building_down, WITH_OWNER, "", nothing, 0))
        NATIVE((native_start_ground_work, WITH_OWNER, "", nothing, 0))
        NATIVE((native_is_doing_work, WITH_OWNER, "", integer, 0))
        NATIVE((native_set_building_to_put, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                integer,
            0))
        NATIVE((native_set_ground_work, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_work, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_work_here, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_work_from, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_work_tile_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_work_tile_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_work_tile_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_add_work_line, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((native_add_work_point, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_can_work_at_point, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_clear_work_points, WITH_OWNER, "", nothing, 0))
        NATIVE((native_work_point_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_work_point_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_work_point_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_has_work_points, WITH_OWNER, "", integer, 0))
        NATIVE((native_next_work_point, WITH_OWNER, "", integer, 0));
    NUMBERED(kind_8);

    // kind_16: natives 309 to 328
    kind_16
        ->set_base(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_16, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_16, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_16, 0))
        NATIVE((native_take_unit_at, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_put_unit_at, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_drop_unit_at, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_is_taking_unit, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_putting_unit, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_dropping_unit, WITH_OWNER, "", integer, 0))
        NATIVE((native_carries_unit, WITH_OWNER, "", integer, 0))
        NATIVE((native_can_put_unit_at, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_can_take_unit_at, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((native_find_tile_to_put, WITH_OWNER, "", integer, integer, integer, integer, integer, 0))
        NATIVE((native_found_put_tile_x, WITH_OWNER, "", integer, 0))
        NATIVE((native_found_put_tile_y, WITH_OWNER, "", integer, 0))
        NATIVE((native_found_put_tile_layer, WITH_OWNER, "", integer, 0))
        NATIVE((native_set_taking_tile, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_clear_taking_tile, WITH_OWNER, "", nothing, 0))
        NATIVE((native_set_putting_tile, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_clear_putting_tile, WITH_OWNER, "", nothing, 0));
    NUMBERED(kind_16);

    // units: natives 329 to 398
    units
        ->set_base(object)
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, units, 0))
        NATIVE((native_all_fire_at_object, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((native_list_set_weapon_seeks_targets, WITH_OWNER, "", nothing, integer, integer, unit, 0))
        NATIVE((native_command_done, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_list_player_number, WITH_OWNER, "", integer, 0))
        MARKED((native_player_colour, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_object_enemy, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_is_object_neutral, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_is_object_friend, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_is_object_seen, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_level_left, WITH_OWNER, "", integer, 0))
        NATIVE((native_level_top, WITH_OWNER, "", integer, 0))
        NATIVE((native_level_right, WITH_OWNER, "", integer, 0))
        NATIVE((native_level_bottom, WITH_OWNER, "", integer, 0))
        MARKED((native_list_distance_to, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((native_raises_ranks, WITH_OWNER, "", integer, 0))
        NATIVE((native_has_radar, WITH_OWNER, "", integer, 0))
        NATIVE((native_jams_enemies, WITH_OWNER, "", integer, 0))
        NATIVE((native_hides_friends, WITH_OWNER, "", integer, 0))
        NATIVE((native_find_unit_in_sight_of, WITH_OWNER, "", unit, integer, integer, integer, integer,
                integer, 0))
        NATIVE((native_find_units_around_unit, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                0))
        NATIVE((native_after_finding_units_of, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_list_found_unit_count, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_list_start_found_units, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_list_next_found_unit, WITH_OWNER, "", unit, integer, 0))
        NATIVE((native_list_clear_found_units, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_find_nearest_enemy_of, WITH_OWNER, "", unit, integer, 0))
        NATIVE((native_find_nearest_enemy_of_kinds_of, WITH_OWNER, "", unit, integer, integer, 0))
        NATIVE((native_set_places_kept, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_list_say_message, WITH_OWNER, "", nothing, 0))
        NATIVE((native_list_weapon_count, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_firing_kind_of_weapon_of, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((native_range_of_weapon_of, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((FUN_004c5e10, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((native_fire_weapon_at_object_of, WITH_OWNER, "", nothing, integer, integer, unit, integer, 0))
        NATIVE((native_list_fire_weapon_at_tile, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                integer,
            integer, 0))
        NATIVE((native_list_check_shot_at_object, WITH_OWNER, "", integer, integer, integer, unit, 0))
        NATIVE((native_list_check_shot_at_tile, WITH_OWNER, "", integer, integer, integer, integer, integer,
                integer,
            0))
        NATIVE((native_list_set_weapon_seeks_targets, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_list_clear_weapon_target, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((native_list_ask_for_supply, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_change_light_mode_of, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((native_list_weapon_waits_for_ammunition, WITH_OWNER, "", integer, integer, 0))
        NATIVE((LS_004c69c0, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((LS_004c6a00, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((native_take_unit, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((native_let_go_of_unit, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((native_send_to_places, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((IsMoving_306, WITH_OWNER, "", integer, 0))
        NATIVE((StopMoving_305, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_004c62b0, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((GetPositionX_303, WITH_OWNER, "", integer, 0))
        NATIVE((GetPositionY_302, WITH_OWNER, "", integer, 0))
        NATIVE((GetPositionZ_301, WITH_OWNER, "", integer, 0))
        NATIVE((native_is_any_unit_waiting, WITH_OWNER, "", integer, 0))
        NATIVE((native_list_last_shooter, WITH_OWNER, "", unit, integer, 0))
        NATIVE((native_list_forget_last_shooter, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((native_list_weapon_direction_to_object, WITH_OWNER, "", integer, integer, integer, unit, 0))
        NATIVE((native_list_weapon_direction_to_tile, WITH_OWNER, "", integer, integer, integer, integer,
                integer, integer,
            0))
        NATIVE((GetListSize, WITH_OWNER, "", integer, 0))
        NATIVE((GetListUnit, WITH_OWNER, "", building, integer, 0))
        NATIVE((native_set_place_offset, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((native_place_offset_x, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_place_offset_y, WITH_OWNER, "", integer, integer, 0))
        NATIVE((native_list_make_first, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((IsInList, WITH_OWNER, "", integer, unit, 0))
        NATIVE((native_set_unit_list_flags, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((native_turn_places, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((SwapListUnits, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((native_unit_list_movement, WITH_OWNER, "", integer, 0));
    NUMBERED(units);

    // game: natives 399 to 420
    game
        ->set_base(any)
        NATIVE((native_keep_camera, ALONE, "", nothing, 0))
        NATIVE((native_restore_camera, ALONE, "", nothing, 0))
        NATIVE((native_keep_camera_of_view, ALONE, "", nothing, integer, 0))
        NATIVE((native_restore_camera_of_view, ALONE, "", nothing, integer, 0))
        NATIVE((native_put_camera, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, 0))
        NATIVE((native_put_camera_of_view, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((native_send_camera, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((native_send_camera_of_view, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, integer, integer, 0))
        NATIVE((native_enable_map_clicks, ALONE, "", nothing, integer, 0))
        NATIVE((native_enable_view_mouse, ALONE, "", nothing, integer, 0))
        NATIVE((native_show_film, ALONE, "", nothing, string, 0))
        NATIVE((native_show_message, ALONE, "", nothing, string, 0))
        NATIVE((native_set_levels_taking_part, ALONE, "", nothing, integer, 0))
        NATIVE((open_level_bits, ALONE, "", integer, 0))
        NATIVE((native_end_game_with_film, ALONE, "", nothing, string, 0))
        NATIVE((native_set_time_of_day, ALONE, "", nothing, integer, 0))
        NATIVE((native_computer_level, ALONE, "", integer, 0))
        MARKED((native_call_event_in_all_scripts, ALONE, "", nothing, integer, integer, integer, integer,
                integer, 0))
        NATIVE((native_play_track, ALONE, "", nothing, string, 0))
        NATIVE((native_play_sound, ALONE, "", nothing, string, 0))
        NATIVE((native_play_sound_at_volume, ALONE, "", nothing, string, integer, 0))
        NATIVE((native_forbid_commands, ALONE, "", nothing, integer, integer, 0));
    NUMBERED(game);

    // campaign: natives 421 to 457
    campaign
        ->set_base(game)
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, campaign, 0))
        EVENT(("", integer, 0))
        STATE(("", nothing, integer, 0))
        STATE(("", nothing, integer, integer, 0))
        STATE(("", nothing, integer, integer, 0))
        STATE(("", nothing, integer, integer, integer, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        NATIVE((native_world_tick, ALONE, "", integer, 0))
        NATIVE((native_add_mission_with_four_next, ALONE, "", nothing, integer, string, string, string,
                integer, integer,
            integer, integer, integer, integer, integer, integer, integer, integer, 0))
        NATIVE((native_add_mission_with_three_next, ALONE, "", nothing, integer, string, string, string,
                integer, integer,
            integer, integer, integer, integer, integer, integer, integer, 0))
        NATIVE((native_add_mission_with_two_next, ALONE, "", nothing, integer, string, string, string,
                integer, integer,
            integer, integer, integer, integer, integer, integer, 0))
        NATIVE((native_add_mission_with_next, ALONE, "", nothing, integer, string, string, string, integer,
                integer,
            integer, integer, integer, integer, integer, 0))
        NATIVE((native_add_mission, ALONE, "", nothing, integer, string, string, string, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((native_offer_mission, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_open_mission, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_offer_missions_matching, ALONE, "", nothing, integer, integer, integer, 0))
        NATIVE((native_offer_missions_with_any, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_open_missions_matching, ALONE, "", nothing, integer, integer, integer, 0))
        NATIVE((native_open_missions_with_any, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_is_mission_offered, ALONE, "", integer, integer, 0))
        NATIVE((native_is_mission_open, ALONE, "", integer, integer, 0))
        NATIVE((native_has_offered_mission_with_any, ALONE, "", integer, integer, 0))
        NATIVE((native_has_open_mission_with_any, ALONE, "", integer, integer, 0))
        NATIVE((native_has_offered_mission_matching, ALONE, "", integer, integer, integer, 0))
        NATIVE((native_has_open_mission_matching, ALONE, "", integer, integer, integer, 0))
        NATIVE((native_next_mission, ALONE, "", integer, integer, integer, 0))
        NATIVE((native_present_mission, ALONE, "", integer, 0))
        NATIVE((native_load_mission, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_load_mission_for_player, ALONE, "", nothing, integer, integer, integer, 0))
        NATIVE((native_keep_progress_for_levels, ALONE, "", nothing, integer, 0))
        NATIVE((native_hide_progress_after_level, ALONE, "", nothing, 0))
        NATIVE((native_keep_briefing_picture, ALONE, "", nothing, 0))
        NATIVE((native_show_player, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_set_campaign_timer, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_set_can_choose_mission, ALONE, "", nothing, integer, 0))
        NATIVE((native_make_player, ALONE, "", nothing, integer, integer, integer, string, 0))
        NATIVE((native_colour_of_player, ALONE, "", integer, integer, 0))
        NATIVE((native_set_colour_of_player, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_money_sent_to_orbit, ALONE, "", integer, 0))
        NATIVE((native_campaign_meshes, ALONE, "", integer, 0))
        NATIVE((native_set_campaign_meshes, ALONE, "", nothing, integer, 0))
        NATIVE((native_set_mission_outcome, ALONE, "", nothing, integer, integer, 0))
        NATIVE((native_get_mission_outcome, ALONE, "", integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0));
    NUMBERED(campaign);

    // player: natives 458 to 561
    player
        ->set_base(any)
        EVENT(("", integer, 0))
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, player, 0))
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, player, 0))
        NATIVE((ScriptHelper_SerializePlayer, WITH_OWNER, "", nothing, player, 0))
        MARKED((AddMoney, WITH_OWNER, "", nothing, integer, 0))
        MARKED((SetMoney, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetMoney, WITH_OWNER, "", integer, 0))
        MARKED((SetEnemy, WITH_OWNER, "", nothing, player, 0))
        MARKED((SetNeutral, WITH_OWNER, "", nothing, player, 0))
        MARKED((SetAlly, WITH_OWNER, "", nothing, player, 0))
        MARKED((SetScriptData, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((GetScriptData, WITH_OWNER, "", integer, integer, 0))
        MARKED((GetScriptUnit_468, WITH_OWNER, "", nothing, integer, commanded, 0))
        MARKED((native_set_script_unit, WITH_OWNER, "", nothing, integer, commanded, integer, 0))
        MARKED((GetScriptUnit_467, WITH_OWNER, "", commanded, integer, 0))
        MARKED((GiveAllUnitsTo_466, WITH_OWNER, "", nothing, player, 0))
        MARKED((GiveAllUnitsTo_465, WITH_OWNER, "", nothing, player, integer, integer, integer, 0))
        MARKED((GiveAllBuildingsTo_464, WITH_OWNER, "", nothing, player, 0))
        MARKED((GiveAllBuildingsTo_463, WITH_OWNER, "", nothing, player, integer, integer, integer,
            0))
        MARKED((GiveTo, WITH_OWNER, "", nothing, player, commanded, 0))
        MARKED((GetNumberOfUnits_461, WITH_OWNER, "", integer, 0))
        MARKED((GetNumberOfUnits_460, WITH_OWNER, "", integer, integer, 0))
        MARKED((GetNumberOfUnits_459, WITH_OWNER, "", integer, integer, integer, integer, 0))
        MARKED((GetNumberOfBuildings_458, WITH_OWNER, "", integer, 0))
        MARKED((GetNumberOfBuildings_457, WITH_OWNER, "", integer, integer, 0))
        MARKED((GetNumberOfBuildings_456, WITH_OWNER, "", integer, integer, integer, integer, 0))
        MARKED((AIEnable, WITH_OWNER, "", nothing, integer, 0))
        MARKED((AIEnableFeatures, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((AIEnableFeatures2, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((GetStartingPointX, WITH_OWNER, "", integer, 0))
        MARKED((GetStartingPointY, WITH_OWNER, "", integer, 0))
        MARKED((IsPointLocated_450, WITH_OWNER, "", integer, integer, integer, integer, 0))
        MARKED((IsPointLocated_449, WITH_OWNER, "", integer, integer, integer, 0))
        MARKED((Defeat, WITH_OWNER, "", nothing, 0))
        MARKED((Victory, WITH_OWNER, "", nothing, 0))
        MARKED((native_put_player_camera, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                integer,
            integer, 0))
        MARKED((native_send_player_camera, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                integer,
            integer, integer, integer, 0))
        MARKED((SetName, WITH_OWNER, "", nothing, string, 0))
        MARKED((GetName, WITH_OWNER, "", string, 0))
        MARKED((GetMoneyCollectedByNow, WITH_OWNER, "", integer, 0))
        MARKED((GetMoneySentToBase, WITH_OWNER, "", integer, 0))
        MARKED((GetMoneySentToOrbit_440, WITH_OWNER, "", integer, 0))
        MARKED((EnableSendingToBase, WITH_OWNER, "", nothing, integer, 0))
        MARKED((EnableMilitaryUnitsLimit, WITH_OWNER, "", nothing, integer, 0))
        MARKED((SetMilitaryUnitsLimit, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetMilitaryUnitsLimit, WITH_OWNER, "", integer, 0))
        MARKED((SetPointToAssemble, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((SetPointToGuard, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((SetPointToAvoid, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((SetPointToQuarter, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((GetIFF, WITH_OWNER, "", integer, 0))
        MARKED((GetNumber, WITH_OWNER, "", integer, 0))
        MARKED((GetSideColor, WITH_OWNER, "", integer, 0))
        MARKED((SetSideColor, WITH_OWNER, "", nothing, integer, 0))
        MARKED((EnableResearch, WITH_OWNER, "", nothing, string, integer, 0))
        MARKED((AddResearch, WITH_OWNER, "", nothing, string, 0))
        MARKED((EnableBuilding, WITH_OWNER, "", nothing, string, integer, 0))
        MARKED((EnableCommand, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((IsCommandEnabled, WITH_OWNER, "", integer, integer, 0))
        MARKED((IsCommandDisabled, WITH_OWNER, "", integer, integer, 0))
        MARKED((SetBuildingTypeRecyclePercent, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((GetBuildingTypeRecyclePercent, WITH_OWNER, "", integer, integer, 0))
        MARKED((SetDefaultUnitsRecyclePercent, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetDefaultUnitsRecyclePercent, WITH_OWNER, "", integer, 0))
        MARKED((AddUnitToSpecialTab, WITH_OWNER, "", nothing, commanded, integer, integer, 0))
        MARKED((native_put_at_tile, WITH_OWNER, "", commanded, integer, integer, integer, string, string,
            string, string, string, string, 0))
        MARKED((GetRace, WITH_OWNER, "", integer, 0))
        MARKED((CreateDefaultUnit, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((RussianAttack_423, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((Attack_422, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((Attack_421, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((RussianAttack_420, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((ChooseEnemy, WITH_OWNER, "", nothing, player, 0))
        MARKED((native_set_attack_group_units, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_air_attack_group_units, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_ship_attack_group_units, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_attack_group_count, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_ship_attack_group_count, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_air_attack_group_count, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_defence_group_count, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_ship_defence_group_count, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_set_air_defence_group_count, WITH_OWNER, "", nothing, integer, 0))
        MARKED((SetAIScript, WITH_OWNER, "", nothing, string, 0))
        MARKED((native_set_in_statistics, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_take_over_research, WITH_OWNER, "", nothing, player, 0))
        MARKED((native_add_building_to_attack, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((native_clear_buildings_to_attack, WITH_OWNER, "", nothing, 0))
        MARKED((native_add_building_kind_to_attack, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_clear_building_kinds_to_attack, WITH_OWNER, "", nothing, 0))
        MARKED((native_set_build_interval, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_build_interval, WITH_OWNER, "", integer, 0))
        MARKED((native_set_can_give_money, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_can_give_money, WITH_OWNER, "", integer, 0))
        MARKED((native_has_ai_feature_0, WITH_OWNER, "", integer, 0))
        MARKED((IsEnemy, WITH_OWNER, "", integer, player, 0))
        MARKED((IsAlly, WITH_OWNER, "", integer, player, 0))
        MARKED((IsNeutral, WITH_OWNER, "", integer, player, 0))
        MARKED((GetMoneySentToOrbit_1003, WITH_OWNER, "", integer, 0))
        MARKED((native_chosen_enemy_part, WITH_OWNER, "", player, 0))
        MARKED((native_make_unit, WITH_OWNER, "", commanded, integer, integer, integer, string, string,
            string, string, string, string, 0))
        MARKED((native_make_unit_with_shield, WITH_OWNER, "", commanded, integer, integer, integer, string,
                string,
            string, string, string, string, integer, 0))
        MARKED((native_set_can_give_units, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_can_give_units, WITH_OWNER, "", integer, 0))
        MARKED((native_set_starting_place_distance, WITH_OWNER, "", nothing, integer, 0))
        MARKED((native_starting_place_distance, WITH_OWNER, "", integer, 0));
    NUMBERED(player);

    // mission: natives 562 to 1116
    mission
        ->set_base(game)
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, mission, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", integer, 0))
        STATE(("", integer, 0))
        STATE(("", integer, integer, player, 0))
        STATE(("", integer, unit, 0))
        STATE(("", integer, unit, 0))
        STATE(("", integer, 0))
        NATIVE((GetWorldNum, WITH_OWNER, "", integer, 0))
        NATIVE((native_tell_campaign, ALONE, "", nothing, integer, integer, 0))
        NATIVE((SetTimer, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((EndMission, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((GetMissionTime, WITH_OWNER, "", integer, 0))
        NATIVE((GetPlayer, WITH_OWNER, "", player, integer, 0))
        NATIVE((EnableGoal, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((SetGoalState, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((GetGoalState, WITH_OWNER, "", integer, integer, 0))
        NATIVE((Rain, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((Snow, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((Storm, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((MeteorRain, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((Wind, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((Lighting, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((Meteor, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((KillArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((DamageArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((ShowArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((native_show_area_of_kinds, WITH_OWNER, "", nothing, integer, integer, integer, integer,
                integer,
            integer, 0))
        NATIVE((HideArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((GetUnit_879, WITH_OWNER, "", commanded, integer, integer, 0))
        NATIVE((GetUnit_878, WITH_OWNER, "", commanded, integer, integer, integer, 0))
        NATIVE((GetLeft, WITH_OWNER, "", integer, 0))
        NATIVE((GetRight, WITH_OWNER, "", integer, 0))
        NATIVE((GetTop, WITH_OWNER, "", integer, 0))
        NATIVE((GetBottom, WITH_OWNER, "", integer, 0))
        NATIVE((EnableEndMissionButton_873, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((EnableEndMissionButton_872, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((EnableMissionGoalsButton, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((IsGoalEnabled, WITH_OWNER, "", integer, integer, 0))
        NATIVE((CallCamera, WITH_OWNER, "", nothing, 0))
        NATIVE((native_set_resource_load, ALONE, "", nothing, integer, 0))
        NATIVE((PointExist, WITH_OWNER, "", integer, integer, 0))
        NATIVE((GetPointX, WITH_OWNER, "", integer, integer, 0))
        NATIVE((GetPointY, WITH_OWNER, "", integer, integer, 0))
        NATIVE((GetPointZ, WITH_OWNER, "", integer, integer, 0))
        NATIVE((ResourcesLeftInMoney, WITH_OWNER, "", integer, 0))
        NATIVE((CreateArtefact, WITH_OWNER, "", nothing, string, integer, integer, integer, integer,
            integer, 0))
        NATIVE((CreateArtefact2, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((native_select_unit, ALONE, "", nothing, commanded, integer, 0))
        NATIVE((native_set_price_divisor, ALONE, "", nothing, integer, 0))
        NATIVE((native_set_research_divisor, ALONE, "", nothing, integer, 0))
        NATIVE((RegisterGoal_862, WITH_OWNER, "", nothing, integer, string, 0))
        NATIVE((AddBriefing_733, WITH_OWNER, "", nothing, string, 0))
        NATIVE((SetConsoleText, WITH_OWNER, "", nothing, string, 0))
        NATIVE((SetConsoleTextCol, WITH_OWNER, "", nothing, integer, string, 0))
        NATIVE((EnableUnitSounds, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((EnableBuildingSounds, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((GetTerrainType, WITH_OWNER, "", integer, 0))
        NATIVE((RegisterGoal_859, WITH_OWNER, "", nothing, integer, string, integer, 0))
        NATIVE((RegisterGoal_858, WITH_OWNER, "", nothing, integer, string, string, 0))
        NATIVE((RegisterGoal_857, WITH_OWNER, "", nothing, integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_856, WITH_OWNER, "", nothing, integer, string, integer, string, 0))
        NATIVE((RegisterGoal_855, WITH_OWNER, "", nothing, integer, string, string, integer, 0))
        NATIVE((RegisterGoal_854, WITH_OWNER, "", nothing, integer, string, string, string, 0))
        NATIVE((RegisterGoal_853, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, 0))
        NATIVE((RegisterGoal_852, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, 0))
        NATIVE((RegisterGoal_851, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, 0))
        NATIVE((RegisterGoal_850, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            0))
        NATIVE((RegisterGoal_849, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, 0))
        NATIVE((RegisterGoal_848, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            0))
        NATIVE((RegisterGoal_847, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            0))
        NATIVE((RegisterGoal_846, WITH_OWNER, "", nothing, integer, string, string, string, string,
            0))
        NATIVE((RegisterGoal_845, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, 0))
        NATIVE((RegisterGoal_844, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, 0))
        NATIVE((RegisterGoal_843, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, 0))
        NATIVE((RegisterGoal_842, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, 0))
        NATIVE((RegisterGoal_841, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_840, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, 0))
        NATIVE((RegisterGoal_839, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, 0))
        NATIVE((RegisterGoal_838, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, 0))
        NATIVE((RegisterGoal_837, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, 0))
        NATIVE((RegisterGoal_836, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, 0))
        NATIVE((RegisterGoal_835, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, 0))
        NATIVE((RegisterGoal_834, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, 0))
        NATIVE((RegisterGoal_833, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, 0))
        NATIVE((RegisterGoal_832, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, 0))
        NATIVE((RegisterGoal_831, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, 0))
        NATIVE((RegisterGoal_830, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, 0))
        NATIVE((RegisterGoal_829, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_828, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_827, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_826, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, 0))
        NATIVE((RegisterGoal_825, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_824, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, 0))
        NATIVE((RegisterGoal_823, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, 0))
        NATIVE((RegisterGoal_822, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, 0))
        NATIVE((RegisterGoal_821, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_820, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_819, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_818, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_817, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_816, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, string, 0))
        NATIVE((RegisterGoal_815, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, integer, 0))
        NATIVE((RegisterGoal_814, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, string, 0))
        NATIVE((RegisterGoal_813, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_812, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_811, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_810, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, 0))
        NATIVE((RegisterGoal_809, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_808, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, string, 0))
        NATIVE((RegisterGoal_807, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, integer, 0))
        NATIVE((RegisterGoal_806, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, string, 0))
        NATIVE((RegisterGoal_805, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, integer, 0))
        NATIVE((RegisterGoal_804, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, string, 0))
        NATIVE((RegisterGoal_803, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, integer, 0))
        NATIVE((RegisterGoal_802, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, string, 0))
        NATIVE((RegisterGoal_801, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_800, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, string, 0))
        NATIVE((RegisterGoal_799, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, integer, 0))
        NATIVE((RegisterGoal_798, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, string, 0))
        NATIVE((RegisterGoal_797, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((RegisterGoal_796, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, string, 0))
        NATIVE((RegisterGoal_795, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, integer, 0))
        NATIVE((RegisterGoal_794, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, string, 0))
        NATIVE((RegisterGoal_793, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_792, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, string, 0))
        NATIVE((RegisterGoal_791, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, integer, 0))
        NATIVE((RegisterGoal_790, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, string, 0))
        NATIVE((RegisterGoal_789, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, integer, 0))
        NATIVE((RegisterGoal_788, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, string, 0))
        NATIVE((RegisterGoal_787, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, integer, 0))
        NATIVE((RegisterGoal_786, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, string, 0))
        NATIVE((RegisterGoal_785, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, integer, 0))
        NATIVE((RegisterGoal_784, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, string, 0))
        NATIVE((RegisterGoal_783, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, integer, 0))
        NATIVE((RegisterGoal_782, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, string, 0))
        NATIVE((RegisterGoal_781, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, integer, 0))
        NATIVE((RegisterGoal_780, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, string, 0))
        NATIVE((RegisterGoal_779, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, integer, 0))
        NATIVE((RegisterGoal_778, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, string, 0))
        NATIVE((RegisterGoal_777, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_776, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, string, 0))
        NATIVE((RegisterGoal_775, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, integer, 0))
        NATIVE((RegisterGoal_774, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, string, 0))
        NATIVE((RegisterGoal_773, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_772, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_771, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_770, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_769, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_768, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, integer, string, 0))
        NATIVE((RegisterGoal_767, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, string, integer, 0))
        NATIVE((RegisterGoal_766, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, string, string, 0))
        NATIVE((RegisterGoal_765, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, integer, 0))
        NATIVE((RegisterGoal_764, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, string, 0))
        NATIVE((RegisterGoal_763, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, integer, 0))
        NATIVE((RegisterGoal_762, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, string, 0))
        NATIVE((RegisterGoal_761, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_760, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, string, 0))
        NATIVE((RegisterGoal_759, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, integer, 0))
        NATIVE((RegisterGoal_758, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, string, 0))
        NATIVE((RegisterGoal_757, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_756, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_755, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_754, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_753, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_752, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, integer, string, 0))
        NATIVE((RegisterGoal_751, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, string, integer, 0))
        NATIVE((RegisterGoal_750, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, string, string, 0))
        NATIVE((RegisterGoal_749, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_748, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_747, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_746, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, string, string, 0))
        NATIVE((RegisterGoal_745, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_744, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, integer, string, 0))
        NATIVE((RegisterGoal_743, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, string, integer, 0))
        NATIVE((RegisterGoal_742, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, string, string, 0))
        NATIVE((RegisterGoal_741, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_740, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_739, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_738, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_737, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_736, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, integer, string, 0))
        NATIVE((RegisterGoal_735, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, string, integer, 0))
        NATIVE((RegisterGoal_734, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, string, string, 0))
        NATIVE((AddBriefing_732, WITH_OWNER, "", nothing, string, integer, 0))
        NATIVE((AddBriefing_731, WITH_OWNER, "", nothing, string, string, 0))
        NATIVE((AddBriefing_730, WITH_OWNER, "", nothing, string, integer, integer, 0))
        NATIVE((AddBriefing_729, WITH_OWNER, "", nothing, string, integer, string, 0))
        NATIVE((AddBriefing_728, WITH_OWNER, "", nothing, string, string, integer, 0))
        NATIVE((AddBriefing_727, WITH_OWNER, "", nothing, string, string, string, 0))
        NATIVE((AddBriefing_726, WITH_OWNER, "", nothing, string, integer, integer, integer, 0))
        NATIVE((AddBriefing_725, WITH_OWNER, "", nothing, string, integer, integer, string, 0))
        NATIVE((AddBriefing_724, WITH_OWNER, "", nothing, string, integer, string, integer, 0))
        NATIVE((AddBriefing_723, WITH_OWNER, "", nothing, string, integer, string, string, 0))
        NATIVE((AddBriefing_722, WITH_OWNER, "", nothing, string, string, integer, integer, 0))
        NATIVE((AddBriefing_721, WITH_OWNER, "", nothing, string, string, integer, string, 0))
        NATIVE((AddBriefing_720, WITH_OWNER, "", nothing, string, string, string, integer, 0))
        NATIVE((AddBriefing_719, WITH_OWNER, "", nothing, string, string, string, string, 0))
        NATIVE((AddBriefing_718, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_717, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            0))
        NATIVE((AddBriefing_716, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            0))
        NATIVE((AddBriefing_715, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            0))
        NATIVE((AddBriefing_714, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            0))
        NATIVE((AddBriefing_713, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            0))
        NATIVE((AddBriefing_712, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            0))
        NATIVE((AddBriefing_711, WITH_OWNER, "", nothing, string, integer, string, string, string,
            0))
        NATIVE((AddBriefing_710, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            0))
        NATIVE((AddBriefing_709, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            0))
        NATIVE((AddBriefing_708, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            0))
        NATIVE((AddBriefing_707, WITH_OWNER, "", nothing, string, string, integer, string, string,
            0))
        NATIVE((AddBriefing_706, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            0))
        NATIVE((AddBriefing_705, WITH_OWNER, "", nothing, string, string, string, integer, string,
            0))
        NATIVE((AddBriefing_704, WITH_OWNER, "", nothing, string, string, string, string, integer,
            0))
        NATIVE((AddBriefing_703, WITH_OWNER, "", nothing, string, string, string, string, string,
            0))
        NATIVE((AddBriefing_702, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_701, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_700, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            integer, 0))
        NATIVE((AddBriefing_699, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            string, 0))
        NATIVE((AddBriefing_698, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            integer, 0))
        NATIVE((AddBriefing_697, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            string, 0))
        NATIVE((AddBriefing_696, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            integer, 0))
        NATIVE((AddBriefing_695, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            string, 0))
        NATIVE((AddBriefing_694, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_693, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            string, 0))
        NATIVE((AddBriefing_692, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            integer, 0))
        NATIVE((AddBriefing_691, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            string, 0))
        NATIVE((AddBriefing_690, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            integer, 0))
        NATIVE((AddBriefing_689, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            string, 0))
        NATIVE((AddBriefing_688, WITH_OWNER, "", nothing, string, integer, string, string, string,
            integer, 0))
        NATIVE((AddBriefing_687, WITH_OWNER, "", nothing, string, integer, string, string, string,
            string, 0))
        NATIVE((AddBriefing_686, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_685, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            string, 0))
        NATIVE((AddBriefing_684, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            integer, 0))
        NATIVE((AddBriefing_683, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            string, 0))
        NATIVE((AddBriefing_682, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            integer, 0))
        NATIVE((AddBriefing_681, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            string, 0))
        NATIVE((AddBriefing_680, WITH_OWNER, "", nothing, string, string, integer, string, string,
            integer, 0))
        NATIVE((AddBriefing_679, WITH_OWNER, "", nothing, string, string, integer, string, string,
            string, 0))
        NATIVE((AddBriefing_678, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_677, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            string, 0))
        NATIVE((AddBriefing_676, WITH_OWNER, "", nothing, string, string, string, integer, string,
            integer, 0))
        NATIVE((AddBriefing_675, WITH_OWNER, "", nothing, string, string, string, integer, string,
            string, 0))
        NATIVE((AddBriefing_674, WITH_OWNER, "", nothing, string, string, string, string, integer,
            integer, 0))
        NATIVE((AddBriefing_673, WITH_OWNER, "", nothing, string, string, string, string, integer,
            string, 0))
        NATIVE((AddBriefing_672, WITH_OWNER, "", nothing, string, string, string, string, string,
            integer, 0))
        NATIVE((AddBriefing_671, WITH_OWNER, "", nothing, string, string, string, string, string,
            string, 0))
        NATIVE((AddBriefing_670, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((AddBriefing_669, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, string, 0))
        NATIVE((AddBriefing_668, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, integer, 0))
        NATIVE((AddBriefing_667, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, string, 0))
        NATIVE((AddBriefing_666, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_665, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_664, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_663, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_662, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_661, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_660, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_659, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_658, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_657, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_656, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_655, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            string, string, 0))
        NATIVE((AddBriefing_654, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_653, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_652, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            string, integer, 0))
        NATIVE((AddBriefing_651, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            string, string, 0))
        NATIVE((AddBriefing_650, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_649, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_648, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_647, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_646, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_645, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_644, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_643, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_642, WITH_OWNER, "", nothing, string, integer, string, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_641, WITH_OWNER, "", nothing, string, integer, string, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_640, WITH_OWNER, "", nothing, string, integer, string, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_639, WITH_OWNER, "", nothing, string, integer, string, string, string,
            string, string, 0))
        NATIVE((AddBriefing_638, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_637, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_636, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            string, integer, 0))
        NATIVE((AddBriefing_635, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            string, string, 0))
        NATIVE((AddBriefing_634, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_633, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_632, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_631, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_630, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_629, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_628, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_627, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_626, WITH_OWNER, "", nothing, string, string, integer, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_625, WITH_OWNER, "", nothing, string, string, integer, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_624, WITH_OWNER, "", nothing, string, string, integer, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_623, WITH_OWNER, "", nothing, string, string, integer, string, string,
            string, string, 0))
        NATIVE((AddBriefing_622, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_621, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_620, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            string, integer, 0))
        NATIVE((AddBriefing_619, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            string, string, 0))
        NATIVE((AddBriefing_618, WITH_OWNER, "", nothing, string, string, string, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_617, WITH_OWNER, "", nothing, string, string, string, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_616, WITH_OWNER, "", nothing, string, string, string, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_615, WITH_OWNER, "", nothing, string, string, string, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_614, WITH_OWNER, "", nothing, string, string, string, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_613, WITH_OWNER, "", nothing, string, string, string, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_612, WITH_OWNER, "", nothing, string, string, string, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_611, WITH_OWNER, "", nothing, string, string, string, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_610, WITH_OWNER, "", nothing, string, string, string, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_609, WITH_OWNER, "", nothing, string, string, string, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_608, WITH_OWNER, "", nothing, string, string, string, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_607, WITH_OWNER, "", nothing, string, string, string, string, string,
            string, string, 0))
        NATIVE((SetConsoleText2_606, WITH_OWNER, "", nothing, string, integer, 0))
        NATIVE((SetConsoleText2_605, WITH_OWNER, "", nothing, string, string, 0))
        NATIVE((SetConsoleText2_604, WITH_OWNER, "", nothing, string, integer, integer, 0))
        NATIVE((SetConsoleText2_603, WITH_OWNER, "", nothing, string, integer, string, 0))
        NATIVE((SetConsoleText2_602, WITH_OWNER, "", nothing, string, string, integer, 0))
        NATIVE((SetConsoleText2_601, WITH_OWNER, "", nothing, string, string, string, 0))
        NATIVE((SetConsoleText2_600, WITH_OWNER, "", nothing, string, integer, integer, integer, 0))
        NATIVE((SetConsoleText2_599, WITH_OWNER, "", nothing, string, integer, integer, string, 0))
        NATIVE((SetConsoleText2_598, WITH_OWNER, "", nothing, string, integer, string, integer, 0))
        NATIVE((SetConsoleText2_597, WITH_OWNER, "", nothing, string, integer, string, string, 0))
        NATIVE((SetConsoleText2_596, WITH_OWNER, "", nothing, string, string, integer, integer, 0))
        NATIVE((SetConsoleText2_595, WITH_OWNER, "", nothing, string, string, integer, string, 0))
        NATIVE((SetConsoleText2_594, WITH_OWNER, "", nothing, string, string, string, integer, 0))
        NATIVE((SetConsoleText2_593, WITH_OWNER, "", nothing, string, string, string, string, 0))
        NATIVE((SetConsoleText2_592, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, 0))
        NATIVE((SetConsoleText2_591, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, 0))
        NATIVE((SetConsoleText2_590, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, 0))
        NATIVE((SetConsoleText2_589, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, 0))
        NATIVE((SetConsoleText2_588, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, 0))
        NATIVE((SetConsoleText2_587, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, 0))
        NATIVE((SetConsoleText2_586, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, 0))
        NATIVE((SetConsoleText2_585, WITH_OWNER, "", nothing, string, integer, string, string,
            string, 0))
        NATIVE((SetConsoleText2_584, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, 0))
        NATIVE((SetConsoleText2_583, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, 0))
        NATIVE((SetConsoleText2_582, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, 0))
        NATIVE((SetConsoleText2_581, WITH_OWNER, "", nothing, string, string, integer, string,
            string, 0))
        NATIVE((SetConsoleText2_580, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, 0))
        NATIVE((SetConsoleText2_579, WITH_OWNER, "", nothing, string, string, string, integer,
            string, 0))
        NATIVE((SetConsoleText2_578, WITH_OWNER, "", nothing, string, string, string, string,
            integer, 0))
        NATIVE((SetConsoleText2_577, WITH_OWNER, "", nothing, string, string, string, string,
            string, 0))
        NATIVE((SetConsoleText2_576, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_575, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_574, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_573, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_572, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_571, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_570, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_569, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, string, 0))
        NATIVE((SetConsoleText2_568, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_567, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_566, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_565, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_564, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_563, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_562, WITH_OWNER, "", nothing, string, integer, string, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_561, WITH_OWNER, "", nothing, string, integer, string, string,
            string, string, 0))
        NATIVE((SetConsoleText2_560, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_559, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_558, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_557, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_556, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_555, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_554, WITH_OWNER, "", nothing, string, string, integer, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_553, WITH_OWNER, "", nothing, string, string, integer, string,
            string, string, 0))
        NATIVE((SetConsoleText2_552, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_551, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_550, WITH_OWNER, "", nothing, string, string, string, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_549, WITH_OWNER, "", nothing, string, string, string, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_548, WITH_OWNER, "", nothing, string, string, string, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_547, WITH_OWNER, "", nothing, string, string, string, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_546, WITH_OWNER, "", nothing, string, string, string, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_545, WITH_OWNER, "", nothing, string, string, string, string,
            string, string, 0))
        NATIVE((SetConsoleText2_544, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_543, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_542, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_541, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_540, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_539, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_538, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_537, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_536, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_535, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_534, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_533, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_532, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_531, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_530, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_529, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, string, string, 0))
        NATIVE((SetConsoleText2_528, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_527, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_526, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_525, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_524, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_523, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_522, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_521, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_520, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_519, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_518, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_517, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_516, WITH_OWNER, "", nothing, string, integer, string, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_515, WITH_OWNER, "", nothing, string, integer, string, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_514, WITH_OWNER, "", nothing, string, integer, string, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_513, WITH_OWNER, "", nothing, string, integer, string, string,
            string, string, string, 0))
        NATIVE((SetConsoleText2_512, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_511, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_510, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_509, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_508, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_507, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_506, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_505, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_504, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_503, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_502, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_501, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_500, WITH_OWNER, "", nothing, string, string, integer, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_499, WITH_OWNER, "", nothing, string, string, integer, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_498, WITH_OWNER, "", nothing, string, string, integer, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_497, WITH_OWNER, "", nothing, string, string, integer, string,
            string, string, string, 0))
        NATIVE((SetConsoleText2_496, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_495, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_494, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_493, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_492, WITH_OWNER, "", nothing, string, string, string, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_491, WITH_OWNER, "", nothing, string, string, string, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_490, WITH_OWNER, "", nothing, string, string, string, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_489, WITH_OWNER, "", nothing, string, string, string, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_488, WITH_OWNER, "", nothing, string, string, string, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_487, WITH_OWNER, "", nothing, string, string, string, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_486, WITH_OWNER, "", nothing, string, string, string, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_485, WITH_OWNER, "", nothing, string, string, string, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_484, WITH_OWNER, "", nothing, string, string, string, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_483, WITH_OWNER, "", nothing, string, string, string, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_482, WITH_OWNER, "", nothing, string, string, string, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_481, WITH_OWNER, "", nothing, string, string, string, string,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1134, WITH_OWNER, "", nothing, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1133, WITH_OWNER, "", nothing, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1132, WITH_OWNER, "", nothing, integer, string, integer, integer,
            0))
        NATIVE((SetConsoleTextCol2_1131, WITH_OWNER, "", nothing, integer, string, integer, string,
            0))
        NATIVE((SetConsoleTextCol2_1130, WITH_OWNER, "", nothing, integer, string, string, integer,
            0))
        NATIVE((SetConsoleTextCol2_1129, WITH_OWNER, "", nothing, integer, string, string, string,
            0))
        NATIVE((SetConsoleTextCol2_1128, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1127, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, 0))
        NATIVE((SetConsoleTextCol2_1126, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1125, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, 0))
        NATIVE((SetConsoleTextCol2_1124, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1123, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, 0))
        NATIVE((SetConsoleTextCol2_1122, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1121, WITH_OWNER, "", nothing, integer, string, string, string,
            string, 0))
        NATIVE((SetConsoleTextCol2_1120, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1119, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1118, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1117, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1116, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1115, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1114, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1113, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1112, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1111, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1110, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1109, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1108, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1107, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1106, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1105, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1104, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1103, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1102, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1101, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1100, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1099, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1098, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1097, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1096, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1095, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1094, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1093, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1092, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1091, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1090, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1089, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1088, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1087, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1086, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1085, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1084, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1083, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1082, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1081, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1080, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1079, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1078, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1077, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1076, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1075, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1074, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1073, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1072, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1071, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1070, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1069, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1068, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1067, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1066, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1065, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1064, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1063, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1062, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1061, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1060, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1059, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1058, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1057, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1056, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1055, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1054, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1053, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1052, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1051, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1050, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1049, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1048, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1047, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1046, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1045, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1044, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1043, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1042, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1041, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1040, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1039, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1038, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1037, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1036, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1035, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1034, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1033, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1032, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1031, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1030, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1029, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1028, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1027, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1026, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1025, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1024, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1023, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1022, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1021, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1020, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1019, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1018, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1017, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1016, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1015, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1014, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1013, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1012, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1011, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1010, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1009, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, string, string, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0));
    NUMBERED(mission);

    // commanded: natives 1117 to 1244
    commanded
        ->set_base(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, commanded, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, commanded, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((GetHP, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxHP, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateHP, WITH_OWNER, "", nothing, 0))
        MARKED((GetAmmo, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxAmmo, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateAmmo, WITH_OWNER, "", nothing, 0))
        MARKED((GetShield, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxShield, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateShield, WITH_OWNER, "", nothing, 0))
        MARKED((GetElectronics, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxElectronics, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateElectronics, WITH_OWNER, "", nothing, 0))
        MARKED((GetTemperature, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxTemperature, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateTemperature, WITH_OWNER, "", nothing, 0))
        MARKED((IsInWorld, WITH_OWNER, "", integer, integer, 0))
        MARKED((ChangePlayer, WITH_OWNER, "", nothing, player, 0))
        MARKED((Repaint, WITH_OWNER, "", nothing, player, 0))
        MARKED((BeginRecord, WITH_OWNER, "", nothing, 0))
        MARKED((EndRecord, WITH_OWNER, "", nothing, 0))
        MARKED((BeginQuickRecord, WITH_OWNER, "", nothing, 0))
        MARKED((EndQuickRecord, WITH_OWNER, "", nothing, 0))
        MARKED((RepeatRecordExecution, WITH_OWNER, "", nothing, 0))
        MARKED((ExecuteRecord, WITH_OWNER, "", nothing, 0))
        MARKED((SetObjectRecyclePercent, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetObjectRecyclePercent, WITH_OWNER, "", integer, 0))
        MARKED((native_set_script_by_name, WITH_OWNER, "", nothing, string, 0))
        MARKED((CommandStop, WITH_OWNER, "", nothing, 0))
        MARKED((CommandLand, WITH_OWNER, "", nothing, 0))
        MARKED((CommandMove, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandAttack, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandAttackOnPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandEscort, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandHoldPosition, WITH_OWNER, "", nothing, 0))
        MARKED((CommandPatrol, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandSetHarvestPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandRepair, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandConvert, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandRepaint, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUpgrade, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandSetContainerSource, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandGetSingleContainer, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandSetContainerDestination, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandEnter, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandSendSupplyRequest, WITH_OWNER, "", nothing, 0))
        MARKED((CommandFlyForSupply, WITH_OWNER, "", nothing, 0))
        MARKED((CommandSetTransporterSupplyCenter, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandMoveToSupplyCenterForLoading, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterGetUnit, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandTransporterPutUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterPutUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterDropUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterDropUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoGetUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoPutUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandUserNoParam0, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam1, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam2, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam3, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam4, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam5, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam6, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam7, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam8, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam9, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserObject0, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject1, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject2, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject3, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject4, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject5, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject6, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject7, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject8, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject9, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserPoint0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint1, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint2, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint3, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint4, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint5, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint6, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint7, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint8, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint9, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((BuildingTurnOnOff, WITH_OWNER, "", nothing, integer, 0))
        MARKED((BuildingSuperAttack, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingAutodestruction, WITH_OWNER, "", nothing, 0))
        MARKED((SoldBuilding, WITH_OWNER, "", nothing, 0))
        MARKED((BuildingCreateRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateSnow, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateRainStorm, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateMeteorRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateWind, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingRemoveCloud, WITH_OWNER, "", nothing, integer, integer, integer, 0));
    NUMBERED(commanded);

    // building: natives 1245 to 1345
    building
        ->set_base(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, building, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, building, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, building, 0))
        MARKED((CommandStop, WITH_OWNER, "", nothing, 0))
        MARKED((CommandLand, WITH_OWNER, "", nothing, 0))
        MARKED((CommandMove, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandAttack, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandAttackOnPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandEscort, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandHoldPosition, WITH_OWNER, "", nothing, 0))
        MARKED((CommandPatrol, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandSetHarvestPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandRepair, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandConvert, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandRepaint, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUpgrade, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandSetContainerSource, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandGetSingleContainer, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandSetContainerDestination, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandEnter, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandSendSupplyRequest, WITH_OWNER, "", nothing, 0))
        MARKED((CommandFlyForSupply, WITH_OWNER, "", nothing, 0))
        MARKED((CommandSetTransporterSupplyCenter, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandMoveToSupplyCenterForLoading, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterGetUnit, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandTransporterPutUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterPutUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterDropUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterDropUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoGetUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoPutUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandUserNoParam0, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam1, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam2, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam3, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam4, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam5, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam6, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam7, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam8, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam9, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserObject0, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject1, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject2, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject3, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject4, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject5, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject6, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject7, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject8, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject9, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserPoint0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint1, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint2, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint3, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint4, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint5, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint6, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint7, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint8, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint9, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((BuildingTurnOnOff, WITH_OWNER, "", nothing, integer, 0))
        MARKED((BuildingSuperAttack, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingAutodestruction, WITH_OWNER, "", nothing, 0))
        MARKED((SoldBuilding, WITH_OWNER, "", nothing, 0))
        MARKED((BuildingCreateRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateSnow, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateRainStorm, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateMeteorRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateWind, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingRemoveCloud, WITH_OWNER, "", nothing, integer, integer, integer, 0));
    NUMBERED(building);

    commanded->set_type_index(0);
    unit->set_type_index(1);
    scripted->set_type_index(2);
    kind_3->set_type_index(3);
    kind_4->set_type_index(4);
    kind_5->set_type_index(5);
    kind_6->set_type_index(6);
    kind_7->set_type_index(7);
    kind_8->set_type_index(8);
    kind_9->set_type_index(9);
    kind_10->set_type_index(10);
    units->set_type_index(11);
    campaign->set_type_index(12);
    player->set_type_index(13);
    mission->set_type_index(14);
    building->set_type_index(15);
    kind_16->set_type_index(16);

    add(unit);
    add(commanded);
    add(units);
    add(campaign);
    add(mission);
    add(player);
    add(kind_3);
    add(kind_4);
    add(kind_7);
    add(kind_10);
    add(scripted);
    add(kind_5);
    add(kind_6);
    add(kind_8);
    add(kind_9);
    add(building);
    add(kind_16);

    let_go(kind_16);
    let_go(kind_9);
    let_go(kind_8);
    let_go(kind_6);
    let_go(kind_5);
    let_go(scripted);
    let_go(kind_10);
    let_go(kind_7);
    let_go(kind_4);
    let_go(kind_3);
    let_go(building);
    let_go(commanded);
    let_go(object);
    let_go(game);
    let_go(player);
    let_go(mission);
    let_go(campaign);
    let_go(units);
    let_go(unit);
    let_go(any);
    let_go(nothing);
}
