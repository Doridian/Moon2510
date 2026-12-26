// The unit scripts' natives that call one slot of the script's unit, their
// hidden first argument (docs/HOOK.md, "The script natives"): nothing if the
// unit is 0, else the slot with the arguments, its value returned. Their
// slots' types in src/unit.h come from the natives' bindings.
#include <windows.h>
#include "unit.h"
#include "building.h"
#include "player.h"
#include "game.h"
#include "scripterror.h"
#include "names.h"
#include "port.h"
#include "objectkind.h"

extern "C" void __stdcall native_put_building_down(MapObject *unit)
{
    if (unit)
        unit->put_building_down();
}

extern "C" void __stdcall native_start_ground_work(MapObject *unit)
{
    if (unit)
        unit->start_ground_work();
}

extern "C" int __stdcall native_is_doing_work(MapObject *unit)
{
    if (unit)
        return unit->is_doing_work();
    return 0;
}

extern "C" void __stdcall native_set_building_to_put(MapObject *unit, int x, int y, int layer,
                                                     int facing, int entry)
{
    if (unit)
        unit->set_building_to_put(x, y, layer, facing, entry);
}

extern "C" void __stdcall native_set_ground_work(MapObject *unit, int work)
{
    if (unit)
        unit->set_ground_work(work);
}

extern "C" int __stdcall native_work(MapObject *unit)
{
    if (unit)
        return unit->get_work();
    return 0;
}

extern "C" int __stdcall native_can_work_here(MapObject *unit)
{
    if (unit)
        return unit->can_work_here();
    return 0;
}

extern "C" int __stdcall native_can_work_from(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->can_work_from(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_work_tile_x(MapObject *unit)
{
    if (unit)
        return unit->work_tile_x();
    return 0;
}

extern "C" int __stdcall native_work_tile_y(MapObject *unit)
{
    if (unit)
        return unit->work_tile_y();
    return 0;
}

extern "C" int __stdcall native_work_tile_layer(MapObject *unit)
{
    if (unit)
        return unit->work_tile_layer();
    return 0;
}

extern "C" int __stdcall native_add_work_point(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->add_work_point(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_can_work_at_point(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->can_work_at_point(x, y, layer);
    return 0;
}

extern "C" void __stdcall native_clear_work_points(MapObject *unit)
{
    if (unit)
        unit->clear_work_points();
}

extern "C" int __stdcall native_work_point_x(MapObject *unit)
{
    if (unit)
        return unit->work_point_x();
    return 0;
}

extern "C" int __stdcall native_work_point_y(MapObject *unit)
{
    if (unit)
        return unit->work_point_y();
    return 0;
}

extern "C" int __stdcall native_work_point_layer(MapObject *unit)
{
    if (unit)
        return unit->work_point_layer();
    return 0;
}

extern "C" int __stdcall native_has_work_points(MapObject *unit)
{
    if (unit)
        return unit->has_work_points();
    return 0;
}

extern "C" int __stdcall native_next_work_point(MapObject *unit)
{
    if (unit)
        return unit->next_work_point();
    return 0;
}

extern "C" void __stdcall native_take_load(MapObject *unit)
{
    if (unit)
        unit->take_load();
}

extern "C" void __stdcall native_deliver_load(MapObject *unit)
{
    if (unit)
        unit->deliver_load();
}

extern "C" void __stdcall native_take_load_at_tile(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->take_load_at_tile(x, y, layer);
}

extern "C" int __stdcall native_is_taking_load(MapObject *unit)
{
    if (unit)
        return unit->is_taking_load();
    return 0;
}

extern "C" int __stdcall native_is_delivering_load(MapObject *unit)
{
    if (unit)
        return unit->is_delivering_load();
    return 0;
}

extern "C" int __stdcall native_carries_load(MapObject *unit)
{
    if (unit)
        return unit->carries_load();
    return 0;
}

extern "C" int __stdcall native_set_source_building(MapObject *unit, CountedObject *building)
{
    if (unit)
        return unit->set_source_building(building);
    return 0;
}

extern "C" CountedObject *__stdcall native_source_building(MapObject *unit)
{
    if (unit)
        return unit->get_source_building();
    return 0;
}

extern "C" int __stdcall native_source_place_x(MapObject *unit)
{
    if (unit)
        return unit->source_place_x();
    return 0;
}

extern "C" int __stdcall native_source_place_y(MapObject *unit)
{
    if (unit)
        return unit->source_place_y();
    return 0;
}

extern "C" int __stdcall native_source_place_layer(MapObject *unit)
{
    if (unit)
        return unit->source_place_layer();
    return 0;
}

extern "C" int __stdcall native_set_receiving_building(MapObject *unit, CountedObject *building)
{
    if (unit)
        return unit->set_receiving_building(building);
    return 0;
}

extern "C" CountedObject *__stdcall native_receiving_building(MapObject *unit)
{
    if (unit)
        return unit->get_receiving_building();
    return 0;
}

extern "C" int __stdcall native_receiving_place_x(MapObject *unit)
{
    if (unit)
        return unit->receiving_place_x();
    return 0;
}

extern "C" int __stdcall native_receiving_place_y(MapObject *unit)
{
    if (unit)
        return unit->receiving_place_y();
    return 0;
}

extern "C" int __stdcall native_receiving_place_layer(MapObject *unit)
{
    if (unit)
        return unit->receiving_place_layer();
    return 0;
}

extern "C" int __stdcall native_load_place_x(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->load_place_x(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_load_place_y(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->load_place_y(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_load_place_layer(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->load_place_layer(x, y, layer);
    return 0;
}

extern "C" CountedObject *__stdcall native_nearest_mine(MapObject *unit)
{
    if (unit)
        return unit->nearest_mine();
    return 0;
}

extern "C" CountedObject *__stdcall native_nearest_refinery(MapObject *unit)
{
    if (unit)
        return unit->nearest_refinery();
    return 0;
}

extern "C" CountedObject *__stdcall native_nearest_transport_base(MapObject *unit)
{
    if (unit)
        return unit->nearest_transport_base();
    return 0;
}

extern "C" CountedObject *__stdcall native_find_nearest_load(MapObject *unit)
{
    if (unit)
        return unit->find_nearest_load();
    return 0;
}

extern "C" void __stdcall native_start_loading(MapObject *unit)
{
    if (unit)
        unit->start_loading();
}

extern "C" void __stdcall native_start_unloading(MapObject *unit)
{
    if (unit)
        unit->start_unloading();
}

extern "C" int __stdcall native_is_loading(MapObject *unit)
{
    if (unit)
        return unit->is_loading();
    return 0;
}

extern "C" int __stdcall native_is_unloading(MapObject *unit)
{
    if (unit)
        return unit->is_unloading();
    return 0;
}

extern "C" int __stdcall native_set_harvest_building(MapObject *unit, CountedObject *building)
{
    if (unit)
        return unit->set_harvest_building(building);
    return 0;
}

extern "C" CountedObject *__stdcall native_harvest_building(MapObject *unit)
{
    if (unit)
        return unit->get_harvest_building();
    return 0;
}

extern "C" void __stdcall native_set_harvest_tile(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->set_harvest_tile(x, y, layer);
}

extern "C" void __stdcall native_clear_harvest_tile(MapObject *unit)
{
    if (unit)
        unit->clear_harvest_tile();
}

extern "C" int __stdcall native_harvest_place_x(MapObject *unit)
{
    if (unit)
        return unit->harvest_place_x();
    return 0;
}

extern "C" int __stdcall native_harvest_place_y(MapObject *unit)
{
    if (unit)
        return unit->harvest_place_y();
    return 0;
}

extern "C" int __stdcall native_harvest_place_layer(MapObject *unit)
{
    if (unit)
        return unit->harvest_place_layer();
    return 0;
}

extern "C" int __stdcall native_is_harvester_full(MapObject *unit)
{
    if (unit)
        return unit->is_harvester_full();
    return 0;
}

extern "C" int __stdcall native_has_harvest(MapObject *unit)
{
    if (unit)
        return unit->has_harvest();
    return 0;
}

extern "C" int __stdcall native_find_harvest_tile(MapObject *unit)
{
    if (unit)
        return unit->find_harvest_tile();
    return 0;
}

extern "C" int __stdcall native_found_harvest_x(MapObject *unit)
{
    if (unit)
        return unit->found_harvest_x();
    return 0;
}

extern "C" int __stdcall native_found_harvest_y(MapObject *unit)
{
    if (unit)
        return unit->found_harvest_y();
    return 0;
}

extern "C" int __stdcall native_found_harvest_layer(MapObject *unit)
{
    if (unit)
        return unit->found_harvest_layer();
    return 0;
}

extern "C" CountedObject *__stdcall native_nearest_unloading_refinery(MapObject *unit)
{
    if (unit)
        return unit->nearest_unloading_refinery();
    return 0;
}

extern "C" CountedObject *__stdcall native_nearest_unloading_base(MapObject *unit)
{
    if (unit)
        return unit->nearest_unloading_base();
    return 0;
}

extern "C" void __stdcall MoveToPoint(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->MoveToPoint(x, y, layer);
}

extern "C" void __stdcall native_move_to_exact_point(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->move_to_exact_point(x, y, layer);
}

extern "C" void __stdcall native_land_at_point(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->land_at_point(x, y, layer);
}

extern "C" void __stdcall native_land_at_exact_point(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->land_at_exact_point(x, y, layer);
}

extern "C" void __stdcall native_fly_to_point(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->fly_to_point(x, y, layer);
}

extern "C" void __stdcall native_fly_to_exact_point(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->fly_to_exact_point(x, y, layer);
}

extern "C" void __stdcall native_move_one_step_towards(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->move_one_step_towards(x, y, layer);
}

extern "C" void __stdcall native_move_steps_towards(MapObject *unit, int x, int y, int layer,
                                                    int steps)
{
    if (unit)
        unit->move_steps_towards(x, y, layer, steps);
}

extern "C" void __stdcall MoveToObject(MapObject *unit, CountedObject *object)
{
    if (unit && object)
        unit->MoveToObject(object);
}

extern "C" void __stdcall StopMoving_77(MapObject *unit)
{
    if (unit)
        unit->StopMoving();
}

extern "C" void __stdcall Land(MapObject *unit)
{
    if (unit)
        unit->Land();
}

extern "C" void __stdcall native_turn_to_angle(MapObject *unit, int angle)
{
    if (unit)
        unit->turn_to_angle(angle);
}

extern "C" void __stdcall native_enter_supply_building(MapObject *unit)
{
    if (unit)
        unit->enter_supply_building();
}

extern "C" int __stdcall IsMoving_73(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->IsMoving();
}

extern "C" int __stdcall native_is_entering_building(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->is_entering_building();
}

extern "C" int __stdcall GetHP_69(MapObject *unit)
{
    if (unit)
        return unit->GetHP();
    return 0;
}

extern "C" int __stdcall GetMaxHP_68(MapObject *unit)
{
    if (unit)
        return unit->max_hp();
    return 0;
}

extern "C" int __stdcall native_next_tile_x(MapObject *unit)
{
    if (unit)
        return unit->next_tile_x();
    return 0;
}

extern "C" int __stdcall native_next_tile_y(MapObject *unit)
{
    if (unit)
        return unit->next_tile_y();
    return 0;
}

extern "C" int __stdcall native_next_tile_layer(MapObject *unit)
{
    if (unit)
        return unit->next_tile_layer();
    return 0;
}

extern "C" int __stdcall native_next_tile_angle(MapObject *unit)
{
    if (unit)
        return unit->next_tile_angle();
    return 0;
}

extern "C" void __stdcall native_change_light_mode(MapObject *unit, int mode)
{
    if (unit)
        unit->change_light_mode(mode);
}

extern "C" int __stdcall native_can_stand_on_tile(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->can_stand_on_tile(x, y, layer);
    return 0;
}

extern "C" void __stdcall native_ask_for_supply(MapObject *unit)
{
    if (unit)
        unit->ask_for_supply();
}

extern "C" int __stdcall native_weapon_count(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->weapon_count();
}

extern "C" int __stdcall native_firing_kind_of_weapon(MapObject *unit, int weapon)
{
    if (!unit)
        return 0;
    return unit->firing_kind_of_weapon(weapon);
}

extern "C" int __stdcall native_range_of_weapon(MapObject *unit, int weapon)
{
    if (unit)
        return unit->range_of_weapon(weapon);
    return 0;
}

// A weapon's range with what the unit's rank adds, four times: in quarters of a
// tile, as the scripts have distances. What sets it from native_range_of_weapon
// isn't known
extern "C" int __stdcall FUN_004b7290(MapObject *unit, int weapon)
{
    if (unit)
        return unit->range_with_rank_of_weapon(weapon);
    return 0;
}

extern "C" void __stdcall native_fire_weapon_at_object(MapObject *unit, int weapon,
                                                       CountedObject *object, int c)
{
    if (unit)
        unit->fire_weapon_at_object(weapon, object, c);
}

extern "C" void __stdcall native_fire_weapon_at_tile(MapObject *unit, int weapon, int x, int y,
                                                     int layer, int e)
{
    if (unit)
        unit->fire_weapon_at_tile(weapon, x, y, layer, e);
}

extern "C" int __stdcall native_check_shot_at_object(MapObject *unit, int weapon,
                                                     CountedObject *object)
{
    if (unit)
        return unit->check_shot_at_object(weapon, object);
    return 0;
}

extern "C" int __stdcall native_check_shot_at_tile(MapObject *unit, int weapon, int x, int y,
                                                   int layer)
{
    if (unit)
        return unit->check_shot_at_tile(weapon, x, y, layer);
    return 0;
}

extern "C" void __stdcall native_set_weapon_seeks_targets(MapObject *unit, int weapon, int on)
{
    if (unit)
        unit->set_weapon_seeks_targets(weapon, on);
}

extern "C" void __stdcall native_clear_weapon_target(MapObject *unit, int weapon)
{
    if (unit)
        unit->clear_weapon_target(weapon);
}

extern "C" int __stdcall native_weapon_waits_for_ammunition(MapObject *unit, int weapon)
{
    if (unit)
        return unit->weapon_waits_for_ammunition(weapon);
    return 0;
}

// A bit of a weapon's flags (2), from a bit of its entry's values; what it's for
// isn't known
extern "C" int __stdcall FUN_004b7800(MapObject *unit, int weapon)
{
    if (unit)
        return unit->FUN_00478fe0_s138(weapon);
    return 0;
}

extern "C" int __stdcall native_raises_ranks(MapObject *unit)
{
    if (unit)
        return unit->raises_ranks();
    return 0;
}

extern "C" int __stdcall native_has_radar(MapObject *unit)
{
    if (unit)
        return unit->has_radar();
    return 0;
}

extern "C" int __stdcall native_jams_enemies(MapObject *unit)
{
    if (unit)
        return unit->jams_enemies();
    return 0;
}

extern "C" int __stdcall native_hides_friends(MapObject *unit)
{
    if (unit)
        return unit->hides_friends();
    return 0;
}

extern "C" CountedObject *__stdcall native_last_shooter(MapObject *unit)
{
    if (unit)
        return unit->get_last_shooter();
    return 0;
}

extern "C" void __stdcall native_forget_last_shooter(MapObject *unit)
{
    if (unit)
        unit->forget_last_shooter();
}

extern "C" void __stdcall native_set_followed(MapObject *unit, CountedObject *object)
{
    if (unit)
        unit->set_followed(object);
}

extern "C" void __stdcall native_say_by_number(MapObject *unit, int number)
{
    if (unit)
        unit->say_by_number(number);
}

extern "C" int __stdcall native_direction_to_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->direction_to_object(object);
    return 0;
}

extern "C" int __stdcall native_direction_to_tile(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->direction_to_tile(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_weapon_direction_to_object(MapObject *unit, int weapon,
                                                           CountedObject *object)
{
    if (unit)
        return unit->weapon_direction_to_object(weapon, object);
    return 0;
}

extern "C" int __stdcall native_weapon_direction_to_tile(MapObject *unit, int weapon, int x, int y,
                                                         int layer)
{
    if (unit)
        return unit->weapon_direction_to_tile(weapon, x, y, layer);
    return 0;
}

extern "C" int __stdcall native_weapon_turns_all_round(MapObject *unit, int weapon)
{
    if (unit)
        return unit->weapon_turns_all_round(weapon);
    return 0;
}

extern "C" int __stdcall native_lacks_ammunition(MapObject *unit)
{
    if (unit)
        return unit->lacks_ammunition();
    return 0;
}

extern "C" int __stdcall GetAmmo_132(MapObject *unit)
{
    if (unit)
        return unit->GetAmmo();
    return 0;
}

extern "C" void __stdcall native_after_finding_units(MapObject *unit)
{
    if (unit)
        unit->after_finding_units();
}

extern "C" int __stdcall native_found_unit_count(MapObject *unit)
{
    if (unit)
        return unit->found_unit_count();
    return 0;
}

extern "C" int __stdcall native_start_found_units(MapObject *unit)
{
    if (unit)
        return unit->start_found_units();
    return 0;
}

extern "C" CountedObject *__stdcall native_next_found_unit(MapObject *unit)
{
    if (unit)
        return unit->next_found_unit();
    return 0;
}

extern "C" void __stdcall native_clear_found_units(MapObject *unit)
{
    if (unit)
        unit->clear_found_units();
}

extern "C" void __stdcall native_set_makes_room(MapObject *unit, int on)
{
    if (unit)
        unit->set_makes_room(on);
}

extern "C" int __stdcall native_makes_room(MapObject *unit)
{
    if (unit)
        return unit->makes_room();
    return 0;
}

extern "C" int __stdcall native_find_supply_place(MapObject *unit)
{
    if (unit)
        return unit->find_supply_place();
    return 0;
}

extern "C" int __stdcall native_supply_place_x(MapObject *unit)
{
    if (unit)
        return unit->supply_place_x();
    return 0;
}

extern "C" int __stdcall native_supply_place_y(MapObject *unit)
{
    if (unit)
        return unit->supply_place_y();
    return 0;
}

extern "C" int __stdcall native_supply_place_layer(MapObject *unit)
{
    if (unit)
        return unit->supply_place_layer();
    return 0;
}

extern "C" int __stdcall native_supply_exit_x(MapObject *unit)
{
    if (unit)
        return unit->supply_exit_x();
    return 0;
}

extern "C" int __stdcall native_supply_exit_y(MapObject *unit)
{
    if (unit)
        return unit->supply_exit_y();
    return 0;
}

extern "C" int __stdcall native_supply_exit_layer(MapObject *unit)
{
    if (unit)
        return unit->supply_exit_layer();
    return 0;
}

extern "C" int __stdcall native_is_in_supply_building(MapObject *unit)
{
    if (unit)
        return unit->is_in_supply_building();
    return 0;
}

extern "C" int __stdcall native_is_supply_building_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->is_supply_building_at(x, y, layer);
    return 0;
}

extern "C" void __stdcall native_command_done(MapObject *unit, int a)
{
    if (unit)
        unit->command_done(a);
}

extern "C" int __stdcall native_is_object_enemy(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->is_object_enemy(object);
    return 0;
}

extern "C" int __stdcall native_is_object_neutral(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->is_object_neutral(object);
    return 0;
}

extern "C" int __stdcall native_is_object_friend(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->is_object_friend(object);
    return 0;
}

extern "C" int __stdcall native_is_object_seen(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->is_object_seen(object);
    return 0;
}

extern "C" int __stdcall native_level_left(MapObject *unit)
{
    if (unit)
        return unit->level_left();
    return 0;
}

extern "C" int __stdcall native_level_top(MapObject *unit)
{
    if (unit)
        return unit->level_top();
    return 0;
}

extern "C" int __stdcall native_level_right(MapObject *unit)
{
    if (unit)
        return unit->level_right();
    return 0;
}

extern "C" int __stdcall native_level_bottom(MapObject *unit)
{
    if (unit)
        return unit->level_bottom();
    return 0;
}

extern "C" void __stdcall native_repair_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        unit->repair_object(object);
}

extern "C" void __stdcall native_capture_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        unit->capture_object(object);
}

extern "C" void __stdcall native_paint_object(MapObject *unit, CountedObject *object, int player)
{
    if (unit)
        unit->paint_object(object, player);
}

extern "C" void __stdcall native_improve_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        unit->improve_object(object);
}

extern "C" int __stdcall native_is_repairing(MapObject *unit)
{
    if (unit)
        return unit->is_repairing();
    return 0;
}

extern "C" int __stdcall native_is_capturing(MapObject *unit)
{
    if (unit)
        return unit->is_capturing();
    return 0;
}

extern "C" int __stdcall native_is_painting(MapObject *unit)
{
    if (unit)
        return unit->is_painting();
    return 0;
}

extern "C" int __stdcall native_is_improving(MapObject *unit)
{
    if (unit)
        return unit->is_improving();
    return 0;
}

extern "C" int __stdcall native_can_repair_units(MapObject *unit)
{
    if (unit)
        return unit->can_repair_units();
    return 0;
}

extern "C" int __stdcall native_can_repair_buildings(MapObject *unit)
{
    if (unit)
        return unit->can_repair_buildings();
    return 0;
}

extern "C" int __stdcall native_can_capture_disabled_vehicles(MapObject *unit)
{
    if (unit)
        return unit->can_capture_disabled_vehicles();
    return 0;
}

extern "C" int __stdcall native_can_capture_disabled_buildings(MapObject *unit)
{
    if (unit)
        return unit->can_capture_disabled_buildings();
    return 0;
}

extern "C" int __stdcall native_can_repair_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->can_repair_object(object);
    return 0;
}

extern "C" int __stdcall native_can_capture_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->can_capture_object(object);
    return 0;
}

extern "C" int __stdcall native_can_paint_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->can_paint_object(object);
    return 0;
}

extern "C" int __stdcall native_can_improve_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->can_improve_object(object);
    return 0;
}

extern "C" int __stdcall native_reaches_object(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->reaches_object(object);
    return 0;
}

extern "C" int __stdcall native_reaches_object_from(MapObject *unit, CountedObject *object, int x,
                                                    int y, int layer)
{
    if (unit)
        return unit->reaches_object_from(object, x, y, layer);
    return 0;
}

extern "C" int __stdcall native_repair_place_x(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->repair_place_x(object);
    return 0;
}

extern "C" int __stdcall native_repair_place_y(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->repair_place_y(object);
    return 0;
}

extern "C" int __stdcall native_repair_place_layer(MapObject *unit, CountedObject *object)
{
    if (unit)
        return unit->repair_place_layer(object);
    return 0;
}

extern "C" int __stdcall native_set_paint_number(MapObject *unit, int player)
{
    if (unit)
        return unit->set_paint_number(player);
    return 0;
}

extern "C" void __stdcall native_set_improves_weapons(MapObject *unit, int off)
{
    if (unit)
        unit->set_improves_weapons(off);
}

extern "C" void __stdcall native_set_improves_chassis(MapObject *unit, int off)
{
    if (unit)
        unit->set_improves_chassis(off);
}

extern "C" void __stdcall native_set_improves_shield(MapObject *unit, int off)
{
    if (unit)
        unit->set_improves_shield(off);
}

extern "C" void __stdcall native_start_laying(MapObject *unit)
{
    if (unit)
        unit->start_laying();
}

extern "C" int __stdcall native_is_laying(MapObject *unit)
{
    if (unit)
        return unit->is_laying();
    return 0;
}

extern "C" int __stdcall native_has_mines(MapObject *unit)
{
    if (unit)
        return unit->has_mines();
    return 0;
}

extern "C" int __stdcall native_mines_left(MapObject *unit)
{
    if (unit)
        return unit->mines_left();
    return 0;
}

extern "C" int __stdcall native_can_lay_mine_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->can_lay_mine_at(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_add_tile_to_lay(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->add_tile_to_lay(x, y, layer);
    return 0;
}

extern "C" void __stdcall native_clear_tiles_to_lay(MapObject *unit)
{
    if (unit)
        unit->clear_tiles_to_lay();
}

extern "C" int __stdcall native_has_tiles_to_lay(MapObject *unit)
{
    if (unit)
        return unit->has_tiles_to_lay();
    return 0;
}

extern "C" int __stdcall native_next_laying_x(MapObject *unit)
{
    if (unit)
        return unit->next_laying_x();
    return 0;
}

extern "C" int __stdcall native_next_laying_y(MapObject *unit)
{
    if (unit)
        return unit->next_laying_y();
    return 0;
}

extern "C" int __stdcall native_next_laying_layer(MapObject *unit)
{
    if (unit)
        return unit->next_laying_layer();
    return 0;
}

extern "C" int __stdcall native_find_next_laying_tile(MapObject *unit)
{
    if (unit)
        return unit->find_next_laying_tile();
    return 0;
}

extern "C" int __stdcall native_is_laying_area(MapObject *unit)
{
    if (unit)
        return unit->is_laying_area();
    return 0;
}

extern "C" int __stdcall native_is_laying_in_rows(MapObject *unit)
{
    if (unit)
        return unit->is_laying_in_rows();
    return 0;
}

extern "C" int __stdcall native_is_laying_every_other(MapObject *unit)
{
    if (unit)
        return unit->is_laying_every_other();
    return 0;
}

extern "C" int __stdcall native_is_laying_by_chance(MapObject *unit)
{
    if (unit)
        return unit->is_laying_by_chance();
    return 0;
}

extern "C" int __stdcall native_is_laying_tiles(MapObject *unit)
{
    if (unit)
        return unit->is_laying_tiles();
    return 0;
}

extern "C" void __stdcall Wait(MapObject *unit, int ticks)
{
    if (unit)
        unit->Wait(ticks);
}

extern "C" int __stdcall IsWaiting(MapObject *unit)
{
    if (unit)
        return unit->IsWaiting();
    return 0;
}

extern "C" int __stdcall native_has_no_asked_action(MapObject *unit)
{
    if (unit)
        return unit->has_no_asked_action();
    return 0;
}

extern "C" int __stdcall native_player_number(MapObject *unit)
{
    if (unit)
        return unit->get_player_number();
    return 0;
}

extern "C" int __stdcall native_player_colour(MapObject *unit)
{
    if (unit)
        return unit->get_player_colour();
    return 0;
}

extern "C" int __stdcall native_is_tile_unexplored(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->is_tile_unexplored(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_has_resources_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->has_resources_at(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_resources_seen_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->resources_seen_at(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_has_load_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->has_load_at(x, y, layer);
    return 0;
}

extern "C" int __stdcall DistanceTo(MapObject *unit, int x, int y)
{
    if (unit)
        return unit->DistanceTo(x, y);
    return 0;
}

extern "C" void __stdcall native_mark_changed(MapObject *unit)
{
    if (unit)
        unit->mark_changed();
}

extern "C" void __stdcall native_load_supplies(MapObject *unit)
{
    if (unit)
        unit->load_supplies();
}

extern "C" void __stdcall native_bring_supplies(MapObject *unit)
{
    if (unit)
        unit->bring_supplies();
}

extern "C" int __stdcall native_is_loading_supplies(MapObject *unit)
{
    if (unit)
        return unit->is_loading_supplies();
    return 0;
}

extern "C" int __stdcall native_is_bringing_supplies(MapObject *unit)
{
    if (unit)
        return unit->is_bringing_supplies();
    return 0;
}

extern "C" int __stdcall native_has_units_to_supply(MapObject *unit)
{
    if (unit)
        return unit->has_units_to_supply();
    return 0;
}

extern "C" int __stdcall native_set_loading_building(MapObject *unit, CountedObject *building)
{
    if (unit)
        return unit->set_loading_building(building);
    return 0;
}

extern "C" CountedObject *__stdcall native_loading_building(MapObject *unit)
{
    if (unit)
        return unit->get_loading_building();
    return 0;
}

extern "C" int __stdcall native_loading_place_x(MapObject *unit)
{
    if (unit)
        return unit->loading_place_x();
    return 0;
}

extern "C" int __stdcall native_loading_place_y(MapObject *unit)
{
    if (unit)
        return unit->loading_place_y();
    return 0;
}

extern "C" int __stdcall native_loading_place_layer(MapObject *unit)
{
    if (unit)
        return unit->loading_place_layer();
    return 0;
}

extern "C" int __stdcall native_waiting_place_x(MapObject *unit)
{
    if (unit)
        return unit->waiting_place_x();
    return 0;
}

extern "C" int __stdcall native_waiting_place_y(MapObject *unit)
{
    if (unit)
        return unit->waiting_place_y();
    return 0;
}

extern "C" int __stdcall native_waiting_place_layer(MapObject *unit)
{
    if (unit)
        return unit->waiting_place_layer();
    return 0;
}

extern "C" CountedObject *__stdcall native_unit_to_supply(MapObject *unit)
{
    if (unit)
        return unit->get_unit_to_supply();
    return 0;
}

extern "C" int __stdcall native_can_reach_unit_to_supply(MapObject *unit)
{
    if (unit)
        return unit->can_reach_unit_to_supply();
    return 0;
}

extern "C" int __stdcall native_is_unit_to_supply_gone(MapObject *unit)
{
    if (unit)
        return unit->is_unit_to_supply_gone();
    return 0;
}

extern "C" int __stdcall native_end_unit_to_supply(MapObject *unit)
{
    if (unit)
        return unit->end_unit_to_supply();
    return 0;
}

extern "C" int __stdcall native_unit_to_supply_x(MapObject *unit)
{
    if (unit)
        return unit->unit_to_supply_x();
    return 0;
}

extern "C" int __stdcall native_unit_to_supply_y(MapObject *unit)
{
    if (unit)
        return unit->unit_to_supply_y();
    return 0;
}

extern "C" int __stdcall native_unit_to_supply_layer(MapObject *unit)
{
    if (unit)
        return unit->unit_to_supply_layer();
    return 0;
}

extern "C" int __stdcall native_is_at_unit_to_supply(MapObject *unit)
{
    if (unit)
        return unit->is_at_unit_to_supply();
    return 0;
}

extern "C" void __stdcall native_hold_unit_to_supply(MapObject *unit)
{
    if (unit)
        unit->hold_unit_to_supply();
}

extern "C" CountedObject *__stdcall native_find_supply_building(MapObject *unit)
{
    if (unit)
        return unit->find_supply_building();
    return 0;
}

// The others that read the unit's own fields

extern "C" int __stdcall native_does_exist(MapObject *unit)
{
    if (unit)
        return unit->flags & 2;
    return 0;
}

extern "C" int __stdcall native_is_disabled(MapObject *unit)
{
    if (unit && IS_A(unit, OBJECT_ACTIVE))
        return unit->flags & 8;
    return 0;
}

extern "C" int __stdcall GetPositionX_67(MapObject *unit)
{
    if (!unit)
        return 0;
    return high_byte(unit->position.x);
}

extern "C" int __stdcall GetPositionY_66(MapObject *unit)
{
    if (!unit)
        return 0;
    return high_byte(unit->position.y);
}

extern "C" int __stdcall GetPositionZ_65(MapObject *unit)
{
    if (!unit)
        return 0;
    return unit->position.z >> 13;
}

extern "C" const char g_is_in_world_name[];  // IsInWorld
extern "C" const char g_change_player_name[];  // ChangePlayer

// Whether the unit is in the level of this index
extern "C" int __stdcall IsInWorld(MapObject *unit, int level)
{
    if (unit) {
        if (IS_A(unit, OBJECT_ACTIVE) && unit->player_part())
            return level_index(unit->player_part()->get_level()) == level;
    } else {
        ReportScriptError_V(g_is_in_world_name, 0);
    }
    return 0;
}

extern "C" void __stdcall ChangePlayer(CActive *unit, PlayerPart *player)
{
    if (unit && player) {
        if ((unit->class_bits() & 0x40101) != 0x40101)
            unit->ChangePlayer(player, 1);
        return;
    }
    ReportScriptError_X(g_change_player_name, unit, SHOWN_ADDRESS(player));
}

// What find_target finds of these kinds, as far as the unit sees
extern "C" CountedObject *__stdcall native_find_target(MapObject *unit, int kinds)
{
    if (unit)
        return unit->find_target(kinds, unit->sight_range());
    return 0;
}

// A unit's position words: from place_and_facing when MapObject::is_teleport or
// MapObject::is_tunnel_entrance says so, else its own (MapObject::copy_position). The
// three natives (registered without the script's object) each return one part.
#define POSITION_NATIVE(name, part)                                         \
    extern "C" int __stdcall name(CActive *unit)                            \
    {                                                                       \
        if (unit) {                                                         \
            if (IS_A(unit, OBJECT_BUILDING)                   \
                && (unit->is_teleport() || unit->is_tunnel_entrance()    \
                    || unit->is_recycle_centre())) {                        \
                Position position;                                          \
                int b;                                                      \
                unit->place_and_facing(&position, &b);                      \
                return part;                                                \
            } else {                                                        \
                Position position;                                          \
                unit->copy_position(&position);                             \
                return part;                                                \
            }                                                               \
        }                                                                   \
        return 0;                                                           \
    }

POSITION_NATIVE(GetPositionX_4, position.x >> 8)
POSITION_NATIVE(GetPositionY_3, position.y >> 8)
POSITION_NATIVE(GetPositionZ_2, position.z >> 13)

// The unit's player's number, or -1
extern "C" int __stdcall GetUnitPlayerNumber(CActive *unit)
{
    if (unit && IS_A(unit, OBJECT_ACTIVE))
        return unit->player_part()->get_player_number();
    return -1;
}

// Whether the unit has a leader
extern "C" int __stdcall native_has_leader(CActive *unit)
{
    if (unit && IS_A(unit, OBJECT_ACTIVE) && unit->get_leader())
        return 1;
    return 0;
}

extern "C" int __stdcall size_of_length(const int &value);          // its size
extern "C" int __stdcall about_distance(const int &a, const int &b);  // the larger and half the smaller

// The distance between two points, as about_distance counts it (registered
// without the script's object)
extern "C" int __stdcall Distance(int x1, int y1, int x2, int y2)
{
    return about_distance(size_of_length(x1 - x2), size_of_length(y1 - y2));
}

// The natives on UnitList and its list

extern "C" int __stdcall native_unit_list_movement(UnitList *unit)
{
    if (unit)
        return unit->native_flags & 7;
    return 0;
}

extern "C" void __stdcall native_turn_places(UnitList *unit, int bits)
{
    unit->turn_places(bits & 0xe0);
}

// Bits 28 to 30 set or cleared
extern "C" void __stdcall native_set_unit_list_flags(UnitList *unit, unsigned bits, int set)
{
    if (unit) {
        if (set)
            unit->native_flags |= bits & 0x70000000;
        else
            unit->native_flags &= ~(bits & 0x70000000);
    }
}

// Whether the object is in the list
extern "C" int __stdcall IsInList(UnitList *unit, CountedObject *object)
{
    if (unit)
        for (int i = 0; i < unit->units.count; i++)
            if (unit->units.elements[i].listed_unit == object)
                return 1;
    return 0;
}

extern "C" void __stdcall native_list_make_first(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        unit->make_first(index);
}

extern "C" int __stdcall native_place_offset_y(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        return unit->units.elements[index].place_offset.y;
    return 0;
}

extern "C" int __stdcall native_place_offset_x(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        return unit->units.elements[index].place_offset.x;
    return 0;
}

extern "C" void __stdcall native_set_place_offset(UnitList *unit, int index, int x, int y)
{
    if (unit && index >= 0 && index < unit->units.count) {
        unit->units.elements[index].place_offset.x = x;
        unit->units.elements[index].place_offset.y = y;
    }
}

extern "C" MapObject *__stdcall GetListUnit(UnitList *unit, int index)
{
    if (unit && index >= 0 && index < unit->units.count)
        return unit->units.elements[index].listed_unit;
    return 0;
}

extern "C" int __stdcall GetListSize(UnitList *unit)
{
    if (unit)
        return unit->units.count;
    return 0;
}

// Slot 142 of a unit in the list
extern "C" int __stdcall native_list_weapon_direction_to_tile(UnitList *unit, int index, int weapon,
                                                              int x, int y, int layer)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->weapon_direction_to_tile(weapon, x, y, layer);
    return 0;
}

// Slot 141 of a unit in the list
extern "C" int __stdcall native_list_weapon_direction_to_object(UnitList *unit, int index,
                                                                int weapon, CountedObject *object)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->weapon_direction_to_object(weapon, object);
    return 0;
}

// The first unit's position words (src/unit.h); without one, the list's
// own first_x, first_y and first_layer, read even without the object
extern "C" int __stdcall GetPositionZ_345(UnitList *unit)
{
    if (unit && unit->units.count)
        return unit->units.elements[0].listed_unit->position.z >> 13;
    return unit->first_layer;
}

extern "C" int __stdcall GetPositionY_346(UnitList *unit)
{
    if (unit && unit->units.count)
        return high_byte(unit->units.elements[0].listed_unit->position.y);
    return unit->first_y;
}

extern "C" int __stdcall GetPositionX_347(UnitList *unit)
{
    if (unit && unit->units.count)
        return high_byte(unit->units.elements[0].listed_unit->position.x);
    return unit->first_x;
}

// Does nothing
extern "C" void __stdcall FUN_00479fe0(UnitList *, int, int)
{
}

extern "C" void __stdcall StopMoving_349(UnitList *unit)
{
    if (unit && unit->units.count)
        unit->StopMoving();
}

extern "C" int __stdcall IsMoving_350(UnitList *unit)
{
    if (unit && unit->units.count)
        return unit->IsMoving();
    return 0;
}

extern "C" void __stdcall native_send_to_places(UnitList *unit, int x, int y, int layer)
{
    if (unit && IS_A(unit, OBJECT_UNIT_LIST))
        unit->send_to_places(x, y, layer);
}

// find_units_around_it with these, as far as the unit sees
extern "C" void __stdcall native_find_units_around_it(MapObject *unit, int kinds, int players, int layers)
{
    if (unit)
        unit->find_units_around_it(kinds, players, layers, unit->sight_range());
}

extern "C" int __stdcall native_add_work_line(MapObject *unit, int x, int y, int layer, int to_x,
                                              int to_y, int to_layer)
{
    if (unit)
        return unit->add_work_line(x, y, layer, to_x, to_y, to_layer);
    return 0;
}

// The nearest enemy, as far as the unit sees
extern "C" CActive *__stdcall native_find_nearest_enemy(MapObject *unit)
{
    if (unit)
        return unit->find_nearest_enemy(unit->sight_range());
    return 0;
}

extern "C" CActive *__stdcall native_find_unit_in_sight(MapObject *unit, int kinds, int players, int measure,
                                                        int layers)
{
    if (unit)
        return unit->find_unit_in_sight(kinds, players, measure, layers, unit->sight_range());
    return 0;
}

extern "C" int __stdcall native_is_flying_vehicle(CActive *unit)
{
    if (unit && IS_A(unit, OBJECT_VEHICLE) && unit->flies_called())
        return 1;
    return 0;
}

extern "C" const char g_select_unit_name[]; // SelectUnit

// The object to the game object's GameInterface::select_too or
// GameInterface::select_alone, none always to the last (registered without the
// script's object)
extern "C" void __stdcall native_select_unit(CountedObject *object, int set)
{
    if ((!object || IS_A(object, OBJECT_ACTIVE)) && g_interface) {
        if (object && set)
            g_interface->select_too(object);
        else
            g_interface->select_alone(object);
    } else
        ReportScriptError_I(g_select_unit_name, object, set);
}

// Slot 127 of a unit in the list, or of each with -1
extern "C" void __stdcall native_list_set_weapon_seeks_targets(UnitList *unit, int index,
                                                               int weapon, int on)
{
    if (unit && (index < unit->units.count && index >= 0 || index == -1)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->set_weapon_seeks_targets(weapon, on);
        } else
            unit->units.elements[index].listed_unit->set_weapon_seeks_targets(weapon, on);
    }
}

// find_unit_in_sight of a unit in the list, as far as the first one sees
extern "C" CActive *__stdcall native_find_unit_in_sight_of(UnitList *unit, int index, int kinds, int players,
                                                           int measure, int layers)
{
    if (unit && index < unit->units.count && index >= 0) {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        return target->find_unit_in_sight(kinds, players, measure, layers, first->sight_range());
    }
    return 0;
}

extern "C" void __stdcall native_list_say_message(UnitList *unit)
{
    if (unit) {
        unit->say_message(14, 0);
        unit->flags &= ~2;
    }
}

extern "C" int __stdcall native_list_distance_to(UnitList *unit, int x, int y)
{
    if (unit && unit->units.count)
        return unit->DistanceTo(x, y);
    return 0;
}

#define SLOT_NATIVE(name, slot)                                                         \
    extern "C" int __stdcall name(MapObject *unit, int a, int b, int c, int d, int e,        \
                                  int f)                                                \
    {                                                                                   \
        if (unit)                                                                       \
            return unit->slot(a, b, c, d, e, f);                                        \
        return 0;                                                                       \
    }

// Slots 162 to 165
SLOT_NATIVE(native_lay_in_rows, lay_in_rows)
SLOT_NATIVE(native_lay_every_other, lay_every_other)
SLOT_NATIVE(native_lay_by_chance, lay_by_chance)
SLOT_NATIVE(native_lay_along_line, lay_along_line)

// An index into a unit's list, or -1 for all of it: valid?
static inline int index_or_all(UnitList *unit, int index)
{
    return index < unit->units.count && index >= 0 || index == -1;
}

// Slot 116 of one unit in the list, or of all of them (-1), the list's
// own mode set first then
extern "C" void __stdcall native_change_light_mode_of(UnitList *unit, int index, int mode)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            unit->set_light_mode((BYTE)mode);
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->change_light_mode(mode);
        } else
            unit->units.elements[index].listed_unit->change_light_mode(mode);
    }
}

// Slot 118 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall native_list_ask_for_supply(UnitList *unit, int index)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->ask_for_supply();
        } else
            unit->units.elements[index].listed_unit->ask_for_supply();
    }
}

// Slot 125 of one unit in the list; 0 if there's none at the index
extern "C" int __stdcall native_list_check_shot_at_object(UnitList *unit, int index, int weapon,
                                                          CountedObject *object)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->check_shot_at_object(weapon, object);
    return 0;
}

// Slot 126 of one unit in the list; 0 if there's none at the index
extern "C" int __stdcall native_list_check_shot_at_tile(UnitList *unit, int index, int weapon,
                                                        int x, int y, int layer)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->check_shot_at_tile(weapon, x, y, layer);
    return 0;
}

// A unit of the kind 0xc00101 that's the holder's own put in its list
extern "C" void __stdcall native_let_go_of_unit(UnitList *unit, CountedObject *object)
{
    if (unit && object && IS_A(object, OBJECT_VEHICLE)
        && static_cast<CActive *>(object)->get_leader() == unit)
        unit->let_go_of_unit(object, 0, 0, 0);
}

// Whether any unit in the list waits (IsWaiting) (a unit of the kind
// 0x20101 only)
extern "C" int __stdcall native_is_any_unit_waiting(UnitList *unit)
{
    if (unit && IS_A(unit, OBJECT_UNIT_LIST)) {
        for (int i = 0; i < unit->units.count; i++)
            if (unit->units.elements[i].listed_unit->IsWaiting())
                return 1;
        return 0;
    }
    return 0;
}

// Slot 123 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall native_fire_weapon_at_object_of(UnitList *unit, int index, int weapon,
                                                          CountedObject *object,
                                                          int c)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->fire_weapon_at_object(weapon, object, c);
        } else
            unit->units.elements[index].listed_unit->fire_weapon_at_object(weapon, object, c);
    }
}

// Slot 124 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall native_list_fire_weapon_at_tile(UnitList *unit, int index, int weapon,
                                                          int x, int y, int layer, int e)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->fire_weapon_at_tile(weapon, x, y, layer, e);
        } else
            unit->units.elements[index].listed_unit->fire_weapon_at_tile(weapon, x, y, layer, e);
    }
}

// Slot 136 of one unit in the list, or of all of them for -1; but the index
// is tested against the list first, so -1 never gets that far
extern "C" void __stdcall native_list_forget_last_shooter(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->forget_last_shooter();
        } else
            unit->units.elements[index].listed_unit->forget_last_shooter();
    }
}

// Slot 135 of a unit in the list: for -1 (never, as native_list_forget_last_shooter), the first
// that has one, asked again; for an index it's asked, and 0 returned
extern "C" CountedObject *__stdcall native_list_last_shooter(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                if (unit->units.elements[i].listed_unit->get_last_shooter())
                    return unit->units.elements[i].listed_unit->get_last_shooter();
        } else
            unit->units.elements[index].listed_unit->get_last_shooter();
    }
    return 0;
}

// A unit of the kind 0xc00101 and of the same player handed to the game
// with the unit with a list (GameInterface::unit_list_changed), if the unit takes it (set_leader),
// the list is selected, and the game shows that player
extern "C" void __stdcall native_take_unit(UnitList *unit, CountedObject *object)
{
    if (unit && object && IS_A(object, OBJECT_VEHICLE)) {
        CActive *other = static_cast<CActive *>(object);
        if (other->player_part() == unit->player_part()
            && other->set_leader(unit, 1)
            && unit->is_selected()
            && unit->player_part()->get_game_interface())
            unit->player_part()->get_game_interface()->unit_list_changed(unit, object);
    }
}

extern "C" void __stdcall native_set_places_kept(UnitList *unit, int on)
{
    unit->set_places_kept(on);
}

// The way the unit faces
extern "C" int __stdcall GetHeading(MapObject *unit)
{
    if (unit)
        return *unit->get_heading();
    return 0;
}

// Whether the object is of a kind, by its bits (slot 0)
#define KIND_NATIVE(name, bits)                                             \
    extern "C" int __stdcall name(CountedObject *object)                    \
    {                                                                       \
        if (object && (object->class_bits() & bits) == bits)                \
            return 1;                                                       \
        return 0;                                                           \
    }

KIND_NATIVE(native_is_scenery, OBJECT_SCENERY)
KIND_NATIVE(native_is_supply_vehicle, OBJECT_SUPPLY_VEHICLE)
KIND_NATIVE(native_is_minelayer, OBJECT_MINELAYER)
KIND_NATIVE(native_is_repair_vehicle, OBJECT_REPAIR_VEHICLE)
KIND_NATIVE(native_is_harvester, 0x4c00101)
KIND_NATIVE(native_is_carrier, OBJECT_CARRIER)
KIND_NATIVE(native_is_builder, OBJECT_BUILDER)
KIND_NATIVE(IsBuilding, OBJECT_BUILDING)

// A unit (0xc00101) for which CActive::flies_called says no
extern "C" int __stdcall native_is_ground_vehicle(CountedObject *object)
{
    if (object && IS_A(object, OBJECT_VEHICLE)
        && !static_cast<CActive *>(object)->flies_called())
        return 1;
    return 0;
}

// A building's kind (BuildingKind), or 0
extern "C" int __stdcall GetBuildingKind(CountedObject *object)
{
    if (object && IS_A(object, OBJECT_BUILDING))
        return static_cast<Building *>(object)->get_building_kind();
    return 0;
}

// The Get natives: a slot's word. Each Max one calls the same slot as its
// plain one.
#define GET_WORD_NATIVE(name, slot, text)                                   \
    extern "C" const char text[];                                           \
    extern "C" int __stdcall name(MapObject *unit)                          \
    {                                                                       \
        if (unit)                                                           \
            return unit->slot();                                            \
        ReportScriptError_V(text, 0);                                       \
        return 0;                                                           \
    }

GET_WORD_NATIVE(GetHP, GetHP, g_get_hp_name)
GET_WORD_NATIVE(GetMaxHP, GetHP, g_get_max_hp_name)
GET_WORD_NATIVE(GetAmmo, GetAmmo, g_get_ammo_name)
GET_WORD_NATIVE(GetMaxAmmo, GetAmmo, g_get_max_ammo_name)
GET_WORD_NATIVE(GetShield, GetShield, g_get_shield_name)
GET_WORD_NATIVE(GetMaxShield, GetShield, g_get_max_shield_name)
GET_WORD_NATIVE(GetElectronics, GetElectronics, g_get_electronics_name)
GET_WORD_NATIVE(GetMaxElectronics, GetElectronics, g_get_max_electronics_name)
GET_WORD_NATIVE(GetTemperature, GetTemperature, g_get_temperature_name)
GET_WORD_NATIVE(GetMaxTemperature, GetTemperature, g_get_max_temperature_name)

// The Regenerate natives: a unit's or building's (0x101) method
#define REGENERATE_NATIVE(name, method, text)                               \
    extern "C" const char text[];                                           \
    extern "C" void __stdcall name(CountedObject *object)                   \
    {                                                                       \
        if (object && IS_A(object, OBJECT_ACTIVE)) {            \
            static_cast<CActive *>(object)->method();                       \
            return;                                                         \
        }                                                                   \
        ReportScriptError_V(text, object);                                  \
    }

REGENERATE_NATIVE(RegenerateHP, restore_hp, g_regenerate_hp_name)
REGENERATE_NATIVE(RegenerateAmmo, restore_ammo, g_regenerate_ammo_name)
REGENERATE_NATIVE(RegenerateShield, restore_shield, g_regenerate_shield_name)
REGENERATE_NATIVE(RegenerateElectronics, recover_electronics, g_regenerate_electronics_name)
REGENERATE_NATIVE(RegenerateTemperature, cool_down, g_regenerate_temperature_name)

// Slots 69 to 73 of a unit in the list
extern "C" void __stdcall native_after_finding_units_of(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->after_finding_units();
}

extern "C" int __stdcall native_list_found_unit_count(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->found_unit_count();
    return 0;
}

extern "C" int __stdcall native_list_start_found_units(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->start_found_units();
    return 0;
}

extern "C" int __stdcall native_list_next_found_unit(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->next_found_unit();
    return 0;
}

extern "C" void __stdcall native_list_clear_found_units(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
        unit->units.elements[index].listed_unit->clear_found_units();
}

// Slot 81 of the first unit in the list, or 0
extern "C" int __stdcall native_list_player_number(UnitList *unit)
{
    if (unit && unit->units.count)
        return unit->units.elements[0].listed_unit->get_player_number();
    return 0;
}

// The nearest enemy of these kinds, as far as the unit sees
extern "C" CActive *__stdcall native_find_nearest_enemy_of_kinds(MapObject *unit, int kinds)
{
    if (unit)
        return unit->find_nearest_enemy_of_kinds(kinds, unit->sight_range());
    return 0;
}

// Slots 120 to 122 of a unit in the list; 0 if there's none at the index
#define LIST_SLOT_NATIVE(name, slot)                                        \
    extern "C" int __stdcall name(UnitList *unit, int index, int a)         \
    {                                                                       \
        if (unit && index < unit->units.count && index >= 0)                        \
            return unit->units.elements[index].listed_unit->slot(a);                \
        return 0;                                                           \
    }

LIST_SLOT_NATIVE(native_firing_kind_of_weapon_of, firing_kind_of_weapon)
LIST_SLOT_NATIVE(native_range_of_weapon_of, range_of_weapon)
LIST_SLOT_NATIVE(FUN_004c6660, range_with_rank_of_weapon)

// The word PlayerPart::get_player_bit gives for the object's player's part
extern "C" int __stdcall native_player_bit_of(CountedObject *object)
{
    if (object && IS_A(object, OBJECT_ACTIVE))
        return static_cast<MapObject *>(object)->player_part()->get_player_bit();
    return 0;
}

extern "C" const char g_repaint_name[];  // Repaint

// A unit or building painted in a player's colours (its number)
extern "C" void __stdcall Repaint(CountedObject *object, PlayerPart *player)
{
    if (object && player && IS_A(object, OBJECT_ACTIVE)) {
        static_cast<CActive *>(object)->paint_as(player->player_number);
        return;
    }
    ReportScriptError_X(g_repaint_name, object, SHOWN_ADDRESS(player));
}

// Natives the game leaves empty: 0 for anything (also slots of the units')
extern "C" int __stdcall FUN_00479f90(int a, int b)
{
    return 0;
}

extern "C" int __stdcall FUN_00479fd0(int a, int b, int c)
{
    return 0;
}

// Slot 123 of each unit in the list, with the object between two -1s
extern "C" void __stdcall native_all_fire_at_object(UnitList *unit, CountedObject *object)
{
    if (unit)
        for (int i = 0; i < unit->units.count; i++)
            unit->units.elements[i].listed_unit->fire_weapon_at_object(-1, object, -1);
}

// The same three (find_nearest_enemy, find_nearest_enemy_of_kinds, find_units_around_it)
// of a unit in the list, as far as the list's first unit sees; 0 (or nothing) if there's none at the index
extern "C" CActive *__stdcall native_find_nearest_enemy_of(UnitList *unit, int index)
{
    if (unit && index < unit->units.count && index >= 0)
    {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        return target->find_nearest_enemy(first->sight_range());
    }
    return 0;
}

extern "C" CActive *__stdcall native_find_nearest_enemy_of_kinds_of(UnitList *unit, int index, int kinds)
{
    if (unit && index < unit->units.count && index >= 0)
    {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        return target->find_nearest_enemy_of_kinds(kinds, first->sight_range());
    }
    return 0;
}

extern "C" void __stdcall native_find_units_around_unit(UnitList *unit, int index, int kinds, int players,
                                                        int layers)
{
    if (unit && index < unit->units.count && index >= 0)
    {
        UnitListEntry *list = unit->units.elements;
        MapObject *first = list[0].listed_unit;
        MapObject *target = list[index].listed_unit;
        target->find_units_around_it(kinds, players, layers, first->sight_range());
    }
}

// A unit that CActive::flies_called says no to, a building, or a 0x201
extern "C" int __stdcall native_is_ground_object(CountedObject *object)
{
    if (object
        && (IS_A(object, OBJECT_VEHICLE)
                && !static_cast<CActive *>(object)->flies_called()
            || IS_A(object, OBJECT_BUILDING)
            || IS_A(object, OBJECT_SCENERY)))
        return 1;
    return 0;
}

// Slot 128 of one unit in the list, or of all of them (-1)
extern "C" void __stdcall native_list_clear_weapon_target(UnitList *unit, int index, int weapon)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            for (int i = 0; i < unit->units.count; i++)
                unit->units.elements[i].listed_unit->clear_weapon_target(weapon);
        } else
            unit->units.elements[index].listed_unit->clear_weapon_target(weapon);
    }
}

// Slot 119 of one unit in the list, or its sum over all of them (-1)
extern "C" int __stdcall native_list_weapon_count(UnitList *unit, int index)
{
    if (unit && index_or_all(unit, index)) {
        if (index == -1) {
            int sum = 0;
            for (int i = 0; i < unit->units.count; i++)
                sum += unit->units.elements[i].listed_unit->weapon_count();
            return sum;
        }
        return unit->units.elements[index].listed_unit->weapon_count();
    }
    return 0;
}

// Two units of the list swapped, by their indices
extern "C" void __stdcall SwapListUnits(UnitList *unit, int one, int other)
{
    if (unit && one >= 0 && one < unit->units.count && other >= 0 && other < unit->units.count) {
        UnitListEntry *first = &unit->units.elements[one];
        UnitListEntry *second = &unit->units.elements[other];
        UnitListEntry kept(*first);
        *first = *second;
        *second = kept;
    }
}

// --- the later ones ---------------------------------------------------------

extern "C" int __stdcall native_is_on_ground(MapObject *unit)
{
    if (unit)
        return unit->is_on_ground();
    return 0;
}

extern "C" int __stdcall native_can_be_transported(MapObject *unit)
{
    if (unit)
        return unit->can_be_transported();
    return 0;
}

// The same of another bit (0x100)
extern "C" int __stdcall native_can_weapon_hit_ground(MapObject *unit, int weapon)
{
    if (unit)
        return unit->can_weapon_hit_ground(weapon);
    return 0;
}

// find_units_around: as find_units_around_it with a position, the middle of a tile. The last is in
// quarters, rounded up.
extern "C" void __stdcall native_find_units_around(MapObject *unit, int kinds, int players,
                                                   int layers, int x, int y, int layer,
                                                   int quarters)
{
    if (unit) {
        Position position((WORD)(x * 256 + 128), (WORD)(y * 256 + 128),
                          (WORD)(layer << 13));
        unit->find_units_around(kinds, players, layers, &position,
            (quarters >> 2) + (quarters != (quarters & ~3)));
    }
}

// The tile found by the last call of the two below, which found_object_x and the two after it give
extern "C" int g_found_object_x;        // x
extern "C" int g_found_object_y;        // y
extern "C" int g_found_object_layer;    // the layer

// The tile of the object find_nearest_artefact finds within some quarters of a tile: 1. With
// none, the unit's own tile, and 0.
extern "C" int __stdcall native_find_nearest_artefact(MapObject *unit, int kinds, int quarters)
{
    if (unit) {
        MapObject *found = unit->find_nearest_artefact(kinds, quarters >> 2);
        if (found) {
            g_found_object_x = high_byte(found->position.x);
            g_found_object_y = high_byte(found->position.y);
            g_found_object_layer = found->position.z >> 13;
            return 1;
        }
        g_found_object_x = high_byte(unit->position.x);
        g_found_object_y = high_byte(unit->position.y);
        g_found_object_layer = unit->position.z >> 13;
    }
    return 0;
}

// The same, as far as it sees (sight_range)
extern "C" int __stdcall native_find_artefact_in_sight(MapObject *unit, int kinds)
{
    if (unit)
        return native_find_nearest_artefact(unit, kinds, unit->sight_range() * 4);
    return 0;
}

extern "C" int __stdcall native_found_object_x(MapObject *unit)
{
    if (unit)
        return unit->found_object_x();
    return 0;
}

extern "C" int __stdcall native_found_object_y(MapObject *unit)
{
    if (unit)
        return unit->found_object_y();
    return 0;
}

extern "C" int __stdcall native_found_object_layer(MapObject *unit)
{
    if (unit)
        return unit->found_object_layer();
    return 0;
}

// A slot of a unit in the list

extern "C" int __stdcall native_list_weapon_waits_for_ammunition(UnitList *unit, int index,
                                                                 int weapon)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->weapon_waits_for_ammunition(weapon);
    return 0;
}

// The two unknown bits of a weapon's flags, for one unit of a list
extern "C" int __stdcall FUN_004c69c0(UnitList *unit, int index, int weapon)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->FUN_00478fe0_s138(weapon);
    return 0;
}

extern "C" int __stdcall FUN_004c6a00(UnitList *unit, int index, int weapon)
{
    if (unit && index < unit->units.count && index >= 0)
        return unit->units.elements[index].listed_unit->can_weapon_hit_ground(weapon);
    return 0;
}

extern "C" int __stdcall native_can_paint(MapObject *unit)
{
    if (unit)
        return unit->can_paint();
    return 0;
}

extern "C" int __stdcall native_can_improve(MapObject *unit)
{
    if (unit)
        return unit->can_improve();
    return 0;
}

// Whether its kind has the bits 0x40c00101
extern "C" int __stdcall native_is_transporter(MapObject *unit)
{
    if (unit && IS_A(unit, OBJECT_TRANSPORTER))
        return 1;
    return 0;
}

int MapObject::flags_among(unsigned bits)
{
    return flags & bits;
}

// Whether a transporter carries it
extern "C" int __stdcall native_is_carried(MapObject *unit)
{
    if (unit)
        return unit->flags_among(0x4000000);
    return 0;
}

extern "C" void __stdcall native_set_script_name(MapObject *unit, const char *key)
{
    if (unit)
        unit->set_script_name(key);
}

extern "C" const WCHAR *__stdcall native_script_name(MapObject *unit)
{
    if (unit)
        return unit->get_script_name();
    return 0;
}

// Slots 304 to 320, the building transporters'

extern "C" void __stdcall native_take_unit_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->take_unit_at(x, y, layer);
}

extern "C" void __stdcall native_put_unit_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->put_unit_at(x, y, layer);
}

extern "C" void __stdcall native_drop_unit_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->drop_unit_at(x, y, layer);
}

extern "C" int __stdcall native_is_taking_unit(MapObject *unit)
{
    if (unit)
        return unit->is_taking_unit();
    return 0;
}

extern "C" int __stdcall native_is_putting_unit(MapObject *unit)
{
    if (unit)
        return unit->is_putting_unit();
    return 0;
}

extern "C" int __stdcall native_is_dropping_unit(MapObject *unit)
{
    if (unit)
        return unit->is_dropping_unit();
    return 0;
}

extern "C" int __stdcall native_carries_unit(MapObject *unit)
{
    if (unit)
        return unit->carries_unit();
    return 0;
}

extern "C" int __stdcall native_can_put_unit_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->can_put_unit_at(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_can_take_unit_at(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        return unit->can_take_unit_at(x, y, layer);
    return 0;
}

extern "C" int __stdcall native_find_tile_to_put(MapObject *unit, int x, int y, int layer,
                                                 int distance)
{
    if (unit)
        return unit->find_tile_to_put(x, y, layer, distance);
    return 0;
}

extern "C" int __stdcall native_found_put_tile_x(MapObject *unit)
{
    if (unit)
        return unit->found_put_tile_x();
    return 0;
}

extern "C" int __stdcall native_found_put_tile_y(MapObject *unit)
{
    if (unit)
        return unit->found_put_tile_y();
    return 0;
}

extern "C" int __stdcall native_found_put_tile_layer(MapObject *unit)
{
    if (unit)
        return unit->found_put_tile_layer();
    return 0;
}

extern "C" void __stdcall native_set_taking_tile(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->set_taking_tile(x, y, layer);
}

extern "C" void __stdcall native_clear_taking_tile(MapObject *unit)
{
    if (unit)
        unit->clear_taking_tile();
}

extern "C" void __stdcall native_set_putting_tile(MapObject *unit, int x, int y, int layer)
{
    if (unit)
        unit->set_putting_tile(x, y, layer);
}

extern "C" void __stdcall native_clear_putting_tile(MapObject *unit)
{
    if (unit)
        unit->clear_putting_tile();
}

extern "C" const char g_set_object_recycle_percent_name[]; // SetObjectRecyclePercent
extern "C" const char g_get_object_recycle_percent_name[]; // GetObjectRecyclePercent

extern "C" void __stdcall SetObjectRecyclePercent(CountedObject *object, int percent)
{
    if (object && IS_A(object, OBJECT_ACTIVE)) {
        static_cast<CActive *>(object)->set_recycle_percent(percent);
        return;
    }
    ReportScriptError_I(g_set_object_recycle_percent_name, object, percent);
}

extern "C" int __stdcall GetObjectRecyclePercent(CountedObject *object)
{
    if (object && IS_A(object, OBJECT_ACTIVE))
        return static_cast<CActive *>(object)->get_recycle_percent();
    ReportScriptError_V(g_get_object_recycle_percent_name, object);
    return 0;
}

// The script in the index under a name given to a vehicle
extern "C" void __stdcall native_set_script_by_name(CountedObject *unit, const char *name)
{
    if (unit && IS_A(unit, OBJECT_VEHICLE)) {
        const GUID &id = file_id(name, true);
        GUID copy = id;
        if (memcmp(&copy, &g_no_guid, sizeof copy))
            static_cast<ScriptedUnit *>(unit)->change_script(id);
    }
}
