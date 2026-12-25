// The buildings (Building, src/building.h) made and destroyed.
#include <windows.h>
#include "building.h"
#include "lists.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_building = 0;

// An array in it, empty
template <class T>
static __forceinline void construct(T &array)
{
    array.elements = 0;
    array.grow_by = 0;
    array.room = 0;
    array.count = 0;
    set_vftable(&array, &T::vftable);
}

// And a list of its own let go of
template <class T>
static __forceinline void destroy(T *&list)
{
    if (list) {
        delete_array(list);
        list = 0;
    }
}

Building *Building::construct()
{
    CActive::construct();
    int i;
    target_point.clear();
    supplier = 0;
    for (i = 0; i < 2; i++)
        puff_sources[i] = 0;
    building_to_carry = 0;
    ::construct(places_to_carry);
    carrier = 0;
    ::construct(carried);
    supplied = 0;
    other_supplied = 0;
    ::construct(production_queue);
    leaving_vehicle = 0;
    exit_target.clear();
    mined_tile.clear();
    shot_in_silo = 0;
    shot_target.clear();
    raised_building = 0;
    raised_position.clear();
    levelled_area.left = 0;
    levelled_area.top = 0;
    levelled_area.right = 0;
    levelled_area.bottom = 0;
    for (i = 0; i < 2; i++)
        joined_objects[i] = 0;
    for (i = 0; i < 2; i++)
        joined_buildings[i] = 0;
    money_transport = 0;
    linked_building = 0;
    supply_units = 0;
    ::construct(waiting_orders);
    ::construct(orders_without_ammunition);
    ::construct(object_pairs);
    set_vftable(this, &vftable);
    is_to_be_on = 1;
    is_on = 0;
    building_kind = 0;
    kind_before = 0;
    state_ticks = 0;
    is_source = 0;
    source_power = 0;
    source_power_taken = 0;
    source_stock = 0;
    source_stock_taken = 0;
    seeks_source = 0;
    source_search_ticks = 0;
    building_flags = 0;
    ticks_to_destruction = 0x7fff;
    supply_percent = 0;
    production_mode = 0;
    record_being_made = -1;
    needs_units_limit = 0;
    production_money = 0;
    production_index = -1;
    has_shot_target = 0;
    ticks_to_payment = 0;
    payment_failed = 0;
    money_step = 0;
    money_so_far = 0;
    money_in_all = 0;
    has_puff_sources = 0;
    left_to_carry = 0;
    supply_unit_room = -1;
    suppliers_response = 2;
    is_transport_centre_active = 0;
    number = -1;
    ammunition_entry = -1;
    for (i = 0; i < 2; i++) {
        clear(joined_buildings[i], g_null_object_building);
        joins_on[i] = 0;
    }
    is_paired = 0;
    puff_look_ticks = 0x1e;
    levelled_height = 0;
    headquarters_ai = -1;
    ai_number = 0;
    exit_target_to_send = 0;
    money = 0;
    checks_joins = 0;
    ticks_of_record = 0;
    return this;
}

void Building::destruct()
{
    set_vftable(this, &vftable);
    object_pairs.destruct();
    orders_without_ammunition.destruct();
    waiting_orders.destruct();
    ::destroy(supply_units);
    let_go(linked_building);
    let_go(money_transport);
    let_go_all(joined_buildings, 2);
    for (int i = 1; i >= 0; i--)
        if (joined_objects[i])
            delete_object_array((ObjectArray **)&joined_objects[i]);
    let_go(raised_building);
    let_go(shot_in_silo);
    let_go(leaving_vehicle);
    production_queue.destruct();
    ::destroy(other_supplied);
    ::destroy(supplied);
    carried.destruct();
    let_go(carrier);
    set_vftable(&places_to_carry, &PositionArrayBase::vftable);
    if (places_to_carry.elements) {
        deallocate(places_to_carry.elements);
        places_to_carry.elements = 0;
    }
    set_vftable(&places_to_carry, &ArrayRoot::vftable);
    let_go(building_to_carry);
    let_go_all(puff_sources, 2);
    let_go(supplier);
    CActive::destruct();
}

Building *Building::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
