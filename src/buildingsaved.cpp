// A building (Building, src/building.h) read from a saved game and
// written to one: its fields in the order they stand, the four added since
// the first ones at the end.
#include <windows.h>
#include "building.h"
#include "arrays.h"
#include "part.h"
#include "params.h"
#include "serial.h"

// Its arrays, by the arrays' own functions
static __forceinline void read_array(Stream *stream, PositionArray &array)
{
    PositionArray *saved = &array;
    if (!saved->read(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, PositionArray &array)
{
    PositionArray *saved = &array;
    if (!saved->write(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, ObjectArray &array)
{
    ObjectArray *saved = &array;
    if (!saved->read(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, ObjectArray &array)
{
    ObjectArray *saved = &array;
    if (!saved->write(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, NumberArray &array)
{
    NumberArray *saved = &array;
    if (!saved->read(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, NumberArray &array)
{
    NumberArray *saved = &array;
    if (!saved->write(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, ObjectWithOrdersArray &array)
{
    ObjectWithOrdersArray *saved = &array;
    if (!saved->read(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, ObjectWithOrdersArray &array)
{
    ObjectWithOrdersArray *saved = &array;
    if (!saved->write(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void read_array(Stream *stream, HeldPairArray &array)
{
    HeldPairArray *saved = &array;
    if (!saved->read(stream))
        stream->status = STATUS_MISUSE;
}
static __forceinline void write_array(Stream *stream, HeldPairArray &array)
{
    HeldPairArray *saved = &array;
    if (!saved->write(stream))
        stream->status = STATUS_MISUSE;
}

int Building::own_read(Stream *stream)
{
    if (!CActive::own_read(stream))
        return 0;
    read_value(stream, number);
    read_value(stream, building_kind);
    read_value(stream, kind_before);
    read_position(stream, target_point);
    choose_tick_function();
    read_object(stream, supplier);
    read_value(stream, is_to_be_on);
    read_value(stream, is_on);
    read_value(stream, seeks_source);
    read_value(stream, source_search_ticks);
    read_value(stream, building_flags);
    read_value(stream, ticks_to_destruction);
    int i;
    for (i = 0; i < 2; i++)
        read_object(stream, puff_sources[i]);
    read_value(stream, has_puff_sources);
    read_value(stream, puff_players);
    read_value(stream, puff_look_ticks);
    read_object(stream, building_to_carry);
    read_value(stream, left_to_carry);
    read_array(stream, places_to_carry);
    read_value(stream, state);
    read_object(stream, carrier);
    read_array(stream, carried);
    read_value(stream, supply_given);
    read_value(stream, supply_percent);
    read_value(stream, is_source);
    if (!((ListSlot *)&supplied)->read(stream))
        stream->status = STATUS_MISUSE;
    if (!((ListSlot *)&other_supplied)->read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, source_power);
    read_value(stream, source_power_taken);
    read_value(stream, source_stock);
    read_value(stream, source_stock_taken);
    read_value(stream, energy_room);
    read_value(stream, energy_per_tick);
    read_value(stream, energy);
    read_value(stream, state_ticks);
    read_array(stream, production_queue);
    read_value(stream, record_being_made);
    read_value(stream, needs_units_limit);
    read_value(stream, production_money);
    read_value(stream, production_index);
    read_value(stream, production_mode);
    read_object(stream, leaving_vehicle);
    read_position(stream, exit_target);
    read_value(stream, ticks_to_payment);
    read_value(stream, payment_failed);
    read_value(stream, money_step);
    read_value(stream, money_so_far);
    read_value(stream, money_in_all);
    read_value(stream, next_exit_slot);
    read_value(stream, is_reserved);
    read_value(stream, reserved_tick);
    read_position(stream, mined_tile);
    read_value(stream, is_processing_loads);
    read_value(stream, resources_brought);
    read_value(stream, load_ticks_left);
    read_value(stream, vehicle_at_door);
    read_value(stream, money_to_go);
    read_value(stream, field_220);
    read_entry_id(stream, &ammunition_entry);
    read_object(stream, shot_in_silo);
    read_value(stream, has_shot_target);
    read_position(stream, shot_target);
    read_object(stream, raised_building);
    read_position(stream, raised_position);
    read_value(stream, raised_direction);
    read_value(stream, levels_ground);
    if (!((SavedRect *)&levelled_area)->read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, raising_ticks);
    read_value(stream, levelled_height);
    read_value(stream, raising_step);
    for (i = 0; i < 2; i++) {
        BYTE there;
        read_value(stream, there);
        if (there) {
            BuildingArray *array = (BuildingArray *)allocate_cleared(sizeof *array);
            joined_objects[i] = array ? array->construct() : 0;
            joined_objects[i]->FUN_004d2650(stream);
        }
        stream->read_object((CountedObject **)&joined_buildings[i]);
        read_value(stream, joins_on[i]);
    }
    read_value(stream, held_up_joins);
    read_object(stream, money_transport);
    read_value(stream, money_being_sent);
    read_value(stream, money_goal);
    read_object(stream, linked_building);
    read_value(stream, has_passing_vehicle);
    read_value(stream, is_paired);
    read_value(stream, suppliers_response);
    BYTE there;
    read_value(stream, there);
    if (there) {
        UnitArray *array = (UnitArray *)allocate_cleared(sizeof *array);
        supply_units = array ? array->construct() : 0;
        supply_units->FUN_004d2650(stream);
    }
    read_value(stream, supply_unit_room);
    read_array(stream, waiting_orders);
    read_array(stream, orders_without_ammunition);
    read_array(stream, object_pairs);
    read_value(stream, is_transport_centre_active);
    read_value(stream, weather_order[0]);
    read_value(stream, weather_order[1]);
    read_value(stream, weather_order[2]);
    read_value(stream, headquarters_ai);
    read_value(stream, ai_number);
    read_value(stream, exit_target_to_send);
    read_value(stream, money);
    read_value(stream, checks_joins);
    if (save_is_at_least(10, 2))
        read_value(stream, ticks_of_record);
    else
        ticks_of_record = 0;
    return 1;
}

int Building::own_write(Stream *stream)
{
    if (!CActive::own_write(stream))
        return 0;
    write_value(stream, number);
    write_value(stream, building_kind);
    write_value(stream, kind_before);
    write_position(stream, target_point);
    stream->write_object(supplier);
    write_value(stream, is_to_be_on);
    write_value(stream, is_on);
    write_value(stream, seeks_source);
    write_value(stream, source_search_ticks);
    write_value(stream, building_flags);
    write_value(stream, ticks_to_destruction);
    int i;
    for (i = 0; i < 2; i++)
        stream->write_object(puff_sources[i]);
    write_value(stream, has_puff_sources);
    write_value(stream, puff_players);
    write_value(stream, puff_look_ticks);
    stream->write_object(building_to_carry);
    write_value(stream, left_to_carry);
    write_array(stream, places_to_carry);
    write_value(stream, state);
    stream->write_object(carrier);
    write_array(stream, carried);
    write_value(stream, supply_given);
    write_value(stream, supply_percent);
    write_value(stream, is_source);
    if (!((ListSlot *)&supplied)->write(stream))
        stream->status = STATUS_MISUSE;
    if (!((ListSlot *)&other_supplied)->write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, source_power);
    write_value(stream, source_power_taken);
    write_value(stream, source_stock);
    write_value(stream, source_stock_taken);
    write_value(stream, energy_room);
    write_value(stream, energy_per_tick);
    write_value(stream, energy);
    write_value(stream, state_ticks);
    write_array(stream, production_queue);
    write_value(stream, record_being_made);
    write_value(stream, needs_units_limit);
    write_value(stream, production_money);
    write_value(stream, production_index);
    write_value(stream, production_mode);
    stream->write_object(leaving_vehicle);
    write_position(stream, exit_target);
    write_value(stream, ticks_to_payment);
    write_value(stream, payment_failed);
    write_value(stream, money_step);
    write_value(stream, money_so_far);
    write_value(stream, money_in_all);
    write_value(stream, next_exit_slot);
    write_value(stream, is_reserved);
    write_value(stream, reserved_tick);
    write_position(stream, mined_tile);
    write_value(stream, is_processing_loads);
    write_value(stream, resources_brought);
    write_value(stream, load_ticks_left);
    write_value(stream, vehicle_at_door);
    write_value(stream, money_to_go);
    write_value(stream, field_220);
    write_entry_id(stream, ammunition_entry);
    stream->write_object(shot_in_silo);
    write_value(stream, has_shot_target);
    write_position(stream, shot_target);
    stream->write_object(raised_building);
    write_position(stream, raised_position);
    write_value(stream, raised_direction);
    write_value(stream, levels_ground);
    if (!((SavedRect *)&levelled_area)->write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, raising_ticks);
    write_value(stream, levelled_height);
    write_value(stream, raising_step);
    for (i = 0; i < 2; i++) {
        write_value(stream, (BYTE)(joined_objects[i] != 0));
        if (joined_objects[i])
            joined_objects[i]->write(stream);
        stream->write_object(joined_buildings[i]);
        write_value(stream, joins_on[i]);
    }
    write_value(stream, held_up_joins);
    stream->write_object((CountedObject *)money_transport);
    write_value(stream, money_being_sent);
    write_value(stream, money_goal);
    stream->write_object(linked_building);
    write_value(stream, has_passing_vehicle);
    write_value(stream, is_paired);
    write_value(stream, suppliers_response);
    write_value(stream, (BYTE)(supply_units != 0));
    if (supply_units)
        supply_units->write(stream);
    write_value(stream, supply_unit_room);
    write_array(stream, waiting_orders);
    write_array(stream, orders_without_ammunition);
    write_array(stream, object_pairs);
    write_value(stream, is_transport_centre_active);
    write_value(stream, weather_order[0]);
    write_value(stream, weather_order[1]);
    write_value(stream, weather_order[2]);
    write_value(stream, headquarters_ai);
    write_value(stream, ai_number);
    write_value(stream, exit_target_to_send);
    write_value(stream, money);
    write_value(stream, checks_joins);
    write_value(stream, ticks_of_record);
    return 1;
}
