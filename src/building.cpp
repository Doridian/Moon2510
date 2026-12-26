// The buildings (Building, src/building.h): the small functions the
// rest of the game asks them through, their mines' loads and money, their
// production's queue, switching them on and off, the sources they find, and
// adding and removing themselves in their player's part; and the arrays
// they use.
#include <windows.h>
#include "building.h"
#include "buildingstate.h"
#include "lists.h"
#include "mission.h"
#include "transport.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "gamestate.h"
#include "objectkind.h"
#include "buildingpoints.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_building = 0;

// Ticks a second (20)
extern "C" int g_ticks_a_second;
// The resources in a load, and what a load is worth
extern "C" int g_resource_load;
extern "C" int g_money_per_load;
// What a unit costs by its distance (Building::cost_to_reach)
extern "C" DistanceCost g_supply_wait_costs[8];
extern "C" DistanceCost g_first_supply_wait_cost;
// A direction's tangents, by 1/256 (0 to 256: 0 to 0x20)
// By cell, how dark it is (0 to 255: Building::set_sunlight gives more the lower it is)
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];

// --- its points -------------------------------------------------------------

// A direction rounded to an eighth of a turn, as the game has it inline
static __forceinline void round_direction(int *direction)
{
    if ((*direction & 0x1f) < 0xf)
        *direction = (BYTE)*direction & 0xe0;
    else
        *direction = (BYTE)(((BYTE)*direction & 0xe0) + 0x20);
}

int Building::own_is_wall()
{
    return building_kind == BUILDING_WALL;
}

void Building::own_get_position(int number, Position *point)
{
    if (building_kind == BUILDING_WALL) {
        point->copy(position);
        return;
    }
    Position offset(0, 0, 0);
    mesh->point_of_slot(number + POINT_TARGETS, heading, &offset);
    point->copy(position);
    point->add(offset);
}

void Building::own_get_target_point(Position *point)
{
    if (building_kind == BUILDING_WALL) {
        point->x = position.x;
        point->y = position.y;
        point->z = mesh->footprint_heights[0] + position.z;
        return;
    }
    point->copy(target_point);
}

int Building::own_get_top_height()
{
    if (building_kind == BUILDING_WALL)
        return (WORD)mesh->footprint_heights[0] + position.z;
    return (WORD)mesh->footprint_heights[0] + target_point.z;
}

void Building::own_exit_point(int number, Position *point)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(number + POINT_EXITS, heading, &offset);
    point->copy(position);
    point->add(offset);
}

void Building::get_beam_point(Position *point, int slot)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(slot + POINT_MOUNTS, heading, &offset);
    point->copy(position);
    point->add(offset);
}

void Building::get_money_landing_place(Position *point, int *direction)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(POINT_LANDING, heading, &offset);
    point->copy(position);
    point->add(offset);
    *direction = mesh->mesh_slots[POINT_LANDING].direction;
    *direction += heading;
}

void Building::get_money_loading_place(Position *point, int *direction)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(POINT_LOADING, heading, &offset);
    point->copy(position);
    point->add(offset);
    *direction = mesh->mesh_slots[POINT_LOADING].direction;
    *direction += heading;
}

void Building::get_loading_point(Position *point, int *direction, int slot)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(slot + POINT_LOADING, heading, &offset);
    point->copy(position);
    point->add(offset);
    *direction = mesh->mesh_slots[slot + POINT_LOADING].direction;
    *direction += heading;
    round_direction(direction);
}

__forceinline void Building::exit_at(const Position *position, int direction,
                                     Position *point, int *out)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(POINT_LANDING, direction, &offset);
    point->copy(*position);
    point->add(offset);
    *out = (BYTE)(mesh->mesh_slots[POINT_LANDING].direction + direction);
}

void Building::get_landing_place_if_at(const Position *position, int direction,
                                       Position *point, int *out)
{
    exit_at(position, direction, point, out);
}

void Building::transport_waiting_place(Position *point, int *direction)
{
    exit_at(&position, heading, point, direction);
}

int Building::own_get_shadow_kind()
{
    if (building_kind == BUILDING_WALL)
        return 8;
    return values()->field_8;
}

void Building::get_exit_target(Position *position)
{
    position->copy(exit_target);
}

void Building::move_hanging(const Position *position, const BYTE *directions)
{
    place_at(position, directions, 3);
    hit_or_drive_off_fliers(1, 0);
}

// --- who sees it ------------------------------------------------------------

void Building::own_seen_by_more(int players)
{
    FUN_004104b0(players);
    show();
}

void Building::own_add_seen_by(int players)
{
    mark_seen_by(players);
    show();
}

void Building::own_set_seen_by_player(int now)
{
    influences <<= 4;
    if (puff_look_ticks && !now) {
        puff_look_ticks--;
        return;
    }
    puff_look_ticks = 30;
    if ((seen_by_before & g_sight_shown_bit) && !(seen_by & g_sight_shown_bit))
        show_on_tiles(0);
    seen_by_before = seen_by;
    PlayerPart *part = player_part();
    seen_by = part->lent_view | part->friends;
    show();
}

// The side whose entry it is: its group's
static __forceinline int entry_side(unsigned id)
{
    return g_parameters.groups.elements[id >> 16].side;
}

// --- in its player's part ---------------------------------------------------

void Building::add_to_part(int quietly)
{
    PlayerPart *part = player_part();
    if (part->player->race != entry_side(entry_id))
        return;
    if (building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON
        || building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY) {
        Building *carrier = this->carrier;
        player_part()->add_carried_building(carrier, this, !quietly);
    } else if (building_kind != BUILDING_COPULA && building_kind != BUILDING_WALL
        && building_kind != BUILDING_UNDER_COPULA && building_kind != BUILDING_LASER_WALL
        && (building_kind != BUILDING_TUNNEL_ENTRANCE || (position.z & 0xe000) != 0x2000)) {
        if (number == -1)
            number = player_part()->take_building_number(this);
        player_part()->add_building(this);
    } else if (building_kind == BUILDING_LASER_WALL) {
        player_part()->add_laser_wall(this);
    }
}

void Building::remove_from_part(int unused)
{
    PlayerPart *part = player_part();
    if (part->player->race != entry_side(entry_id))
        return;
    if (building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON
        || building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || (building_kind == BUILDING_WALL && (building_flags & BUILDING_IS_TAKEN_DOWN)
        && (values()->kind == BUILDING_SILO || values()->kind == BUILDING_PLASMA_CANNON
        || values()->kind == BUILDING_GENERATOR || values()->kind == BUILDING_SOLAR_BATTERY))) {
        Building *carrier = this->carrier;
        player_part()->remove_carried_building(carrier, this);
    } else if (building_kind != BUILDING_COPULA
        && (building_kind != BUILDING_WALL || ((building_flags & BUILDING_IS_TAKEN_DOWN)
        && values()->kind != BUILDING_LASER_WALL))
        && building_kind != BUILDING_UNDER_COPULA && building_kind != BUILDING_LASER_WALL
        && (building_kind != BUILDING_TUNNEL_ENTRANCE || (position.z & 0xe000) != 0x2000)) {
        if (number != -1) {
            player_part()->give_building_number_back(this, number);
            number = -1;
        }
        player_part()->remove_building(this);
    } else if (building_kind == BUILDING_LASER_WALL
        || (building_kind == BUILDING_WALL && (building_flags & BUILDING_IS_TAKEN_DOWN)
        && values()->kind == BUILDING_LASER_WALL)) {
        player_part()->remove_laser_wall(this);
    }
}

int Building::own_make_from_entry(int id)
{
    if (!FUN_0040c340(id))
        return 0;
    building_kind = values()->kind;
    state = STATE_IDLE;
    choose_tick_function();
    reset_by_kind();
    return 1;
}

void Building::fall_to(int height)
{
    state = STATE_FALLS;
    levelled_height = height;
    state_ticks = 0;
    is_on = 1;
}

// --- the buildings it carries -----------------------------------------------

int Building::has_room_to_carry()
{
    if (carried.count >= values()->carried_capacity)
        return 0;
    if (building_to_carry) {
        if (building_to_carry->building_kind == BUILDING_COPULA) {
            if (building_to_carry->flags & 2)
                return 0;
            clear(building_to_carry, g_null_object_building);
            return 1;
        }
        return 1;
    }
    return left_to_carry + carried.count < values()->carried_capacity;
}

int Building::carries_all_it_can()
{
    return carried.count >= values()->carried_capacity;
}

int Building::carried_count()
{
    return carried.count;
}

Held<Building> Building::next_source(int *index)
{
    return next_source_reaching(index, &position);
}

int Building::power_at_best()
{
    if (electronics == 0x400 && !(flags & 0x40))
        return 0;
    if (building_kind != BUILDING_SOLAR_POWER_PLANT && building_kind != BUILDING_SOLAR_BATTERY)
        return supply_given;
    int amount = values()->supply_given;
    if (carried.count > 0)
        amount += static_cast<Building *>(carried.elements[0])->values()->supply_given
                  * carried.count;
    return amount;
}

void Building::set_energy_percent(int percent)
{
    state = STATE_IDLE;
    energy_per_tick = 10;
    energy = (unsigned)(energy_room * percent) / 100;
    state_ticks = 0;
    set_frame(2, (int)((mesh->frames(2) - 1) * percent) / 100);
}

int Building::power_available()
{
    Building *source = this;
    while (!source->is_source) {
        if (!source->supplier || source->supplier == source)
            return 0;
        source = source->supplier;
    }
    return source->source_stock + source->source_power;
}

int Building::power_taken()
{
    Building *source = this;
    while (!source->is_source) {
        if (!source->supplier || source->supplier == source)
            return 0;
        source = source->supplier;
    }
    return source->source_stock_taken + source->source_power_taken;
}

void Building::look_for_source_now()
{
    if (find_power_source(1)) {
        seeks_source = 0;
        return;
    }
    if (building_kind == BUILDING_ENERGY_TRANSMITTER) {
        source_search_ticks = 30;
        return;
    }
    say_no_power();
    source_search_ticks = 80;
}

MapObject *Building::own_leave_remains(int amount, int kinds)
{
    if (building_kind == BUILDING_WALL)
        return 0;
    return FUN_0040d900(amount, kinds);
}

int Building::own_is_copula()
{
    return building_kind == BUILDING_COPULA;
}

// What loads of resources are worth
static __forceinline int worth(int loads)
{
    return g_money_per_load * loads;
}

// --- the mines and their loads ----------------------------------------------

int Building::find_resource_tile(Position *point)
{
    RECT edges = player_part()->get_level()->edges;
    int x0 = position.tile_x();
    int y0 = position.tile_y();
    int left = x0 - 3;
    if (left < edges.left)
        left = edges.left;
    int top = y0 - 3;
    if (top < edges.top)
        top = edges.top;
    int right = x0 + 3;
    if (right >= edges.right)
        right = edges.right - 1;
    int bottom = y0 + 3;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int x = left; x <= right; x++)
        for (int y = top; y <= bottom; y++)
            if (g_resources[y][x] > 0) {
                point->x = x;
                point->y = y;
                return 1;
            }
    return 0;
}

int Building::resources_around(int x, int y)
{
    int resources = 0;
    if (state == STATE_MINED_OUT)
        return 0;
    RECT edges = player_part()->get_level()->edges;
    int left = x - 3;
    if (left < edges.left)
        left = edges.left;
    int top = y - 3;
    if (top < edges.top)
        top = edges.top;
    int right = x + 3;
    if (right >= edges.right)
        right = edges.right - 1;
    int bottom = y + 3;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int i = left; i <= right; i++)
        for (int j = top; j <= bottom; j++)
            resources += g_resources[j][i];
    return resources;
}

int Building::resources_left()
{
    return resources_around(position.tile_x(), position.tile_y());
}

int Building::resources_left_in_money()
{
    int resources = resources_around(position.tile_x(), position.tile_y());
    int loads;
    if (resources % g_resource_load)
        loads = resources / g_resource_load + 1;
    else
        loads = resources / g_resource_load;
    return g_money_per_load * loads;
}

int Building::has_load_to_take()
{
    if (is_reserved) {
        if (g_world_tick <= reserved_tick + 400)
            return 0;
        is_reserved = 0;
    }
    return state == STATE_IDLE && mounted_object(0);
}

void Building::put_load_in(MapObject *object)
{
    object->heading = mesh->mesh_slots[8].direction;
    mount_object(object, 0);
    receive_loads(1);
}

int Building::has_room_for_load()
{
    if (is_reserved) {
        if (g_world_tick > reserved_tick + 400)
            is_reserved = 0;
        else
            return 0;
    }
    return state == STATE_IDLE;
}

void Building::reserve()
{
    is_reserved = 1;
    reserved_tick = g_world_tick;
}

void Building::give_up_reservation()
{
    is_reserved = 0;
}

int Building::is_door_free(int place)
{
    return !vehicle_at_door;
}

void Building::take_door(BYTE place)
{
    vehicle_at_door = place;
    if (values()->field_f4 & 0x20)
        state = STATE_DOOR_MOVES;
}

void Building::give_door_back(int place)
{
    vehicle_at_door = 0;
}

int Building::is_door_ready(int place)
{
    if (!is_on)
        return 0;
    if ((building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
        || building_kind == BUILDING_MINE_TRANSPORT_LC) && !player_part()->can_send_money)
        return 0;
    if (!(values()->field_f4 & 0x20))
        return 1;
    if (place == 1)
        return animation_frames[1] >= (int)(mesh->frames(1) - 1);
    return animation_frames[1] <= 0;
}

int Building::get_is_on()
{
    return is_on;
}

int Building::is_ready_for_transport()
{
    if (values()->field_144 == 2)
        return animation_frames[1] == mesh->frames(1) - 1;
    return is_on;
}

void Building::send_money_if_enough()
{
    if (money + money_to_go >= values()->money_per_transport && player_part()->can_send_money)
        player_part()->send_money_from(this);
}

void Building::begin_next_load()
{
    if (g_resources[mined_tile.y][mined_tile.x] <= 0 && !find_resource_tile(&mined_tile)) {
        state = STATE_MINED_OUT;
        say_message_at(0x16, &position, 0);
        switch_off();
        set_changed();
        return;
    }
    state = STATE_WORKING;
    state_ticks = values()->loading_ticks;
}

void Building::enable_sending_money(int enabled)
{
    if (building_kind != BUILDING_RESOURCE_TRANSPORT_BASE
        && building_kind != BUILDING_MINE_TRANSPORT_LC)
        return;
    if (!enabled) {
        if (building_kind == BUILDING_MINE_TRANSPORT_LC)
            state = STATE_MINED_OUT;
        if (is_to_be_on) {
            switch_off();
            set_changed();
        }
    } else {
        if (building_kind == BUILDING_MINE_TRANSPORT_LC && state == STATE_MINED_OUT
            && find_resource_tile(&mined_tile))
            state = STATE_WORKING;
        if (!is_to_be_on) {
            switch_on();
            set_changed();
        }
    }
}

int Building::take_money_to_go()
{
    if (money_to_go >= values()->money_per_transport) {
        money_to_go -= values()->money_per_transport;
        money_being_sent = 0;
        return values()->money_per_transport;
    }
    int amount = money_to_go;
    money_to_go = 0;
    money_being_sent = 0;
    return amount;
}

void Building::receive_money(int amount)
{
    int all = money_to_go += amount;
    PlayerPart *part = player_part();
    part->statistics.money_by_reason[0] += all;
    send_money();
}

int Building::money_still_needed()
{
    int amount = money_goal - player_part()->player->money_sent_to_orbit;
    if (amount < 0)
        amount = 0;
    return amount;
}

// --- its production ---------------------------------------------------------

int Building::get_makes_units()
{
    return building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE;
}

ProductionRecord *Building::record_in_production(int id)
{
    ProductionRecord *record = 0;
    if (building_kind == BUILDING_BASE || building_kind == BUILDING_FACTORY_LC) {
        record = player_part()->player->research->find_unarmed_record(id);
        if (!record) {
            if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC)
                record = player_part()->player->research->find_armed_record(id);
        }
    } else if (building_kind == BUILDING_FACTORY)
        record = player_part()->player->research->find_armed_record(id);
    else
        record = player_part()->player->research->find_ship_record(id);
    return record;
}

int Building::is_repeating_production()
{
    return production_mode == 1;
}

void Building::give_back_units_limit()
{
    if (state == STATE_WORKING && record_being_made != -1 && needs_units_limit
        && production_money > 0) {
        player_part()->give_back_units_limit(production_money);
        production_money = 0;
    }
}

CountedObject *Building::get_leaving_vehicle()
{
    if ((state == STATE_DOOR_OPENS || state == STATE_DOOR_IS_OPEN
        || state == STATE_VEHICLE_LEAVES) && leaving_vehicle
        && IS_A(leaving_vehicle, OBJECT_VEHICLE))
        return leaving_vehicle;
    return 0;
}

int Building::count_still_queued(int id)
{
    if (production_index == -1)
        return 0;
    int count = 0;
    for (int i = production_queue.count - 1; i >= production_index; i--)
        if (production_queue.elements[i] == id)
            count++;
    return count;
}

int Building::count_queued(int id)
{
    int count = 0;
    for (int i = 0; i < production_queue.count; i++)
        if (production_queue.elements[i] == id)
            count++;
    return count;
}

int Building::get_record_being_made()
{
    return record_being_made;
}

int Building::build_ticks_in_all()
{
    if (record_being_made == -1)
        return -1;
    return record_in_production(record_being_made)->build_ticks;
}

int Building::build_ticks_left()
{
    return record_being_made != -1 ? state_ticks : -1;
}

int Building::is_held_by_units_limit()
{
    if (player_part()->player->has_units_limit() && needs_units_limit && !production_money
        && money_in_all > player_part()->player->units_limit_left())
        return 1;
    return 0;
}

// --- what it shoots ---------------------------------------------------------

int Building::FUN_0042ff30(int bits)
{
    if (bits & 0x10)
        return values()->field_b8;
    return values()->field_c0;
}

void Building::load_silo(int entry)
{
    state_ticks = 90;
    ammunition_entry = entry;
    state = STATE_SILO_LOADS;
}

// --- the rest ---------------------------------------------------------------

void Building::link_to(Building *building)
{
    hold(linked_building, building);
}

Building *Building::get_linked_building()
{
    return linked_building;
}

void Building::own_vehicle_has_entered(CActive *vehicle)
{
    if (mesh->frames(1) > 1) {
        state = STATE_DOOR_CLOSES;
        set_frame(1, mesh->frames(1) - 1);
    } else {
        state = STATE_VEHICLE_IS_IN;
    }
}

int Building::is_transport_here_or_coming()
{
    Player *player = player_part()->player;
    return player->is_transport_at(this);
}

int Building::seconds_to_transport()
{
    Player *player = player_part()->player;
    return player->ticks_until_transport(this) / g_ticks_a_second;
}

void Building::set_transport_centre_active(int active)
{
    is_transport_centre_active = active;
}

int Building::get_is_transport_centre_active()
{
    return is_transport_centre_active;
}

__forceinline int Building::has_parts()
{
    if (building_kind != BUILDING_COPULA && building_kind != BUILDING_WALL) {
        for (int i = 0; i < 4; i++)
            if (values()->mount_masks[i] && !(values()->mount_masks[i] & 0x40000000))
                return 1;
        if (find_better_shield() || is_shield_on)
            return 1;
    }
    return 0;
}

int Building::FUN_00434a40()
{
    return has_parts();
}

void Building::item_researched(int item)
{
    if (building_kind == BUILDING_SUPPLY_CENTER)
        recheck_units_without_ammunition();
    if (has_parts() || has_better_weapon())
        set_changed();
}

int Building::is_weather_ready()
{
    return state == STATE_WEATHER_READY;
}

int Building::get_state()
{
    return state;
}

int Building::weather_charge_percent()
{
    return state_ticks * 100 / 18000;
}

int Building::get_headquarters_ai()
{
    return headquarters_ai;
}

int Building::own_tell_ammunition_low(CountedObject *weapon)
{
    player_part()->send_to_supply_building(this, 0);
    return 1;
}

int HeldPairArray::index_of(CountedObject *object, CountedObject *other)
{
    if (other) {
        for (int i = 0; i < count; i++)
            if (elements[i].unit == object && elements[i].supply_vehicle == other)
                return i;
    } else {
        for (int i = 0; i < count; i++)
            if (elements[i].unit == object)
                return i;
    }
    return -1;
}

int Building::has_waiting_unit(CountedObject *object)
{
    if (waiting_orders.find(object) != -1 || orders_without_ammunition.find(object) != -1
        || object_pairs.index_of(object, 0) != -1)
        return 1;
    return 0;
}

int __stdcall is_less(const int *element, int value)
{
    return *element < value;
}

SortedNumberArray *SortedNumberArray::construct_ascending()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    is_before = is_less;
    set_vftable(this, &vftable);
    return this;
}

Position *Position::assign_called(const Position *other)
{
    x = other->x;
    y = other->y;
    z = other->z;
    return this;
}

void Position::add_called(const Position *other)
{
    x += other->x;
    y += other->y;
    z += other->z;
}

// --- the arrays ------------------------------------------------------------

BuildingArray *BuildingArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

UnitArray *UnitArray::construct()
{
    return empty();
}

ObjectWithOrders *ObjectWithOrders::construct_called()
{
    object = 0;
    weapons_supplied.elements = 0;
    weapons_supplied.grow_by = 0;
    weapons_supplied.room = 0;
    weapons_supplied.count = 0;
    weapons_supplied.is_before = is_less;
    set_vftable(&weapons_supplied, &SortedNumberArray::vftable);
    goes_first = 0;
    urgency = 0;
    since_tick = 0;
    return this;
}

// --- distances --------------------------------------------------------------

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// The game's distance: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// --- more of its points -----------------------------------------------------

// A point of its mesh's slots: the middle of its tile
__forceinline void Building::tile_at(int slot, Position *point, int *direction)
{
    Position offset(0, 0, 0);
    mesh->point_of_slot(slot, heading, &offset);
    point->copy(position);
    point->add(offset);
    point->x = (point->x & 0xff00) + 0x80;
    point->y = (point->y & 0xff00) + 0x80;
    *direction = (BYTE)(mesh->mesh_slots[slot].direction + heading);
    round_direction(direction);
}

void Building::own_place_and_facing(Position *point, int *direction)
{
    tile_at(POINT_INSIDE_DOOR, point, direction);
}

void Building::own_place_outside_door(Position *point, int *direction)
{
    tile_at(POINT_BEFORE_DOOR, point, direction);
}

void Building::get_landing_tile(Position *point, int *direction)
{
    tile_at(POINT_LANDING, point, direction);
}

__forceinline int Building::nearest(int first, const Position *from,
                                    Position *point)
{
    Position offset(0, 0, 0);
    int found = 0;
    int shortest = 0x7fffffff;
    for (int i = 0; i < 4; i++) {
        mesh->point_of_slot(first + i, heading, &offset);
        Position at(position.x + offset.x, position.y + offset.y,
                    position.z + offset.z);
        int length = distance(magnitude(from->x - at.x),
                              magnitude(from->y - at.y));
        if (length < shortest) {
            shortest = length;
            found = i;
            point->copy(at);
        }
    }
    return found;
}

int Building::own_nearest_target_point(const Position *from, Position *point)
{
    return nearest(POINT_TARGETS, from, point);
}

int Building::own_nearest_exit_point(const Position *from, Position *point)
{
    return nearest(POINT_EXITS, from, point);
}

// --- the entries of others --------------------------------------------------

int Building::own_longest_weapon_range()
{
    if (building_kind != BUILDING_SILO && building_kind != BUILDING_PLASMA_CANNON)
        return CActive::longest_weapon_range();
    ParameterValue *shot = ::entry_values(ammunition_entry);
    return rank_value(5) + values()->range_bonus + shot[0x74 / 4].word;
}

int Building::own_harm_in_20_ticks()
{
    if (building_kind != BUILDING_SILO && building_kind != BUILDING_PLASMA_CANNON)
        return CActive::harm_in_20_ticks();
    unsigned base = ::entry_values(ammunition_entry)[0x84 / 4].word;
    return rank_value(2) * base / 100 + base;
}

int Building::aim_at_tile(int x, int y, int layer)
{
    int length = distance(magnitude(x - position.tile_x()), magnitude(y - position.tile_y()));
    ParameterValue *shot = ::entry_values(ammunition_entry);
    if (length <= rank_value(5) + values()->range_bonus + (int)shot[0x74 / 4].word) {
        has_shot_target = 1;
        shot_target.x = (x << 8) + 0x80;
        shot_target.y = (y << 8) + 0x80;
        shot_target.z = g_ground_height[y][x];
        return 1;
    }
    return 0;
}

void Building::refund_ammunition(int id, int count)
{
    player_part()->refund(::entry_values(id)[0x10 / 4].word * count, 0xc);
}

// --- its walls --------------------------------------------------------------

void Building::make_far_side_panels()
{
    SideBits sides = values()->sides;
    if (sides.sides == 0xf) {
        make_side_panels(position.tile_x(), position.tile_y(), position.layer(), heading);
        return;
    }
    int side = sides.sides & 1 ? 2 : sides.sides & 2 ? 3 : !(sides.sides & 4);
    make_half_side_panels(1, ((heading >> 6) + side) % 4);
}

void Building::make_near_side_panels()
{
    SideBits sides = values()->sides;
    if (sides.sides == 0xf)
        return;
    int side = sides.sides & 1 ? 0 : sides.sides & 2 ? 1 : sides.sides & 4 ? 2 : 3;
    make_half_side_panels(0, ((heading >> 6) + side) % 4);
}

// --- its lists of buildings -----------------------------------------------

void Building::forget_building_to_carry(int x, int y)
{
    left_to_carry--;
    int count = places_to_carry.count;
    for (int i = 0; i < count; i++) {
        if (x == places_to_carry.elements[i].x && y == places_to_carry.elements[i].y) {
            int move = places_to_carry.count - (i + 1);
            Position *gone = &places_to_carry.elements[i];
            for (int n = 1; n--; gone++)
                ;
            if (move)
                memcpy(&places_to_carry.elements[i], &places_to_carry.elements[i + 1],
                       move * sizeof(Position));
            places_to_carry.count--;
            set_changed();
            return;
        }
    }
}

void Building::stop_carrying(Building *building)
{
    for (int i = 0; i < carried.count; i++) {
        if (carried.elements[i] == building) {
            building->switch_power(0);
            List<Inline>::remove_at(&carried, i);
            if (building->building_kind == BUILDING_GENERATOR
                || building->building_kind == BUILDING_SOLAR_BATTERY) {
                supply_given -= building->supply_given;
                Building *source = is_source ? this : supplier;
                if (source && (source->building_kind == BUILDING_POWER_PLANT
                    || source->building_kind == BUILDING_SOLAR_POWER_PLANT)) {
                    source->source_power -= building->supply_given;
                    source->balance_supply();
                }
            }
            set_changed();
            return;
        }
    }
}

// --- on and off -------------------------------------------------------------

void Building::read_part_from_old_file()
{
    if (is_on)
        switch_power(0);
    add_to_part(0);
    if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (find_resource_tile(&mined_tile)) {
            state = STATE_WORKING;
            state_ticks = values()->loading_ticks;
        } else {
            state = STATE_MINED_OUT;
            switch_off();
            set_changed();
            return;
        }
    }
    if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY) {
        if (building_kind != BUILDING_OF_ANOTHER_RACE) {
            if (find_power_source(1))
                seeks_source = 0;
        } else if (values()->power_needed == 0) {
            switch_power(1);
            seeks_source = 0;
        } else {
            switch_power(0);
            seeks_source = 0;
        }
    }
}

void Building::switch_off()
{
    is_to_be_on = 0;
    if (building_kind == BUILDING_COPULA) {
        switch_power(0);
        return;
    }
    if (is_source) {
        share_supply(1, 1);
    } else {
        if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
            || building_kind == BUILDING_ENERGY_TRANSMITTER
            || building_kind == BUILDING_ENERGY_BATTERY) {
            if (supplier)
                supplier->share_supply(0, 1);
        } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY) {
            if (carrier)
                carrier->stop_carrying(this);
        } else if (supplier) {
            supplier->remove_supplied_building(this);
        }
        hold(supplier, (Building *)0);
    }
    if (building_kind != BUILDING_WALL && building_kind != BUILDING_UNDER_COPULA)
        switch_power(0);
}

void Building::switch_on()
{
    is_to_be_on = 1;
    if (building_kind == BUILDING_COPULA) {
        if (!(flags & 8))
            switch_power(1);
    } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY) {
        if (carrier) {
            PlayerPart *part = carrier->player_part();
            if (player_part() == part && !(flags & 8)
                && carrier->carried.count < carrier->values()->carried_capacity)
                carrier->start_carrying(this);
        }
    } else if (building_kind == BUILDING_OF_ANOTHER_RACE) {
        if (!(flags & 8)) {
            BuildingValues *own = values();
            if (own->kind != BUILDING_COPULA && own->kind != BUILDING_POWER_PLANT
                && own->kind != BUILDING_SOLAR_POWER_PLANT
                && own->kind != BUILDING_ENERGY_TRANSMITTER
                && own->kind != BUILDING_ENERGY_BATTERY && own->kind != BUILDING_GENERATOR
                && own->kind != BUILDING_SOLAR_BATTERY && !own->power_needed) {
                switch_power(1);
                seeks_source = 0;
            }
        }
    } else if (!(flags & 8) && building_kind != BUILDING_WALL
        && building_kind != BUILDING_UNDER_COPULA && find_power_source(1)) {
        seeks_source = 0;
    }
}

void Building::leave_supply()
{
    if (!is_source) {
        if (supplier && building_kind != BUILDING_GENERATOR
            && building_kind != BUILDING_SOLAR_BATTERY)
            supplier->remove_supplied_building(this);
        if ((building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
            || building_kind == BUILDING_ENERGY_TRANSMITTER
            || building_kind == BUILDING_ENERGY_BATTERY) && supplier)
            supplier->share_supply(0, 1);
        hold(supplier, (Building *)0);
        seeks_source = 0;
        switch_power(0);
    } else {
        share_supply(1, 1);
        is_source = 0;
        switch_power(0);
    }
}

void Building::start_headquarters_ai(int number)
{
    if (player_part()->has_ai_bits(number) && number != headquarters_ai)
        return;
    if (headquarters_ai != -1) {
        player_part()->set_ai_bit(headquarters_ai, 0);
        headquarters_ai = -1;
    }
    if (player_part()->set_ai_bit(number, 1)) {
        headquarters_ai = number;
        if (is_on && is_to_be_on && !(flags & 8))
            player_part()->set_ai_feature(number, 1);
    }
}

// --- its sources ------------------------------------------------------------

int Building::has_power_for(int amount)
{
    if (!amount)
        return 1;
    if (source_stock + source_power >= source_power_taken + source_stock_taken + amount)
        return 1;
    if (source_stock_taken >= amount)
        return 1;
    int i = -1;
    while (List<ByDestructor>::next_live(supplied, i)) {
        Held<Building> building((Building *)supplied->elements[i]);
        if (building.object->building_kind == BUILDING_ENERGY_BATTERY
            && building.object->is_to_be_on && building.object->has_stock())
            return 1;
    }
    return 0;
}

Held<Building> Building::next_source_reaching(int *index, const Position *position)
{
    if (owner_part) {
        ObjectArray **sources = player_part()->get_sources();
        int kind = values()->kind;
        int source = kind == BUILDING_POWER_PLANT || kind == BUILDING_SOLAR_POWER_PLANT
            || kind == BUILDING_ENERGY_TRANSMITTER;
        while (List<ByDestructor>::next_live(*sources, *index)) {
            Held<Building> building((Building *)(*sources)->elements[*index]);
            if ((source && building.object->reaches_power_building_at(position))
                || (!source && building.object->reaches_consumer_at(position)))
                return building;
        }
    }
    return Held<Building>(g_null_object_building, 0);
}

int Building::reaches_power_building_at(const Position *position)
{
    int x = magnitude(position->x - this->position.x);
    int y = magnitude(position->y - this->position.y);
    if ((unsigned)(distance(x, y) >> 8) <= values()->source_reach)
        return 1;
    if (is_source) {
        int i = -1;
        while (List<ByDestructor>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object != this && (building.object->building_kind == BUILDING_POWER_PLANT
                || building.object->building_kind == BUILDING_SOLAR_POWER_PLANT
                || building.object->building_kind == BUILDING_ENERGY_TRANSMITTER)
                && building.object->reaches_power_building_at(position))
                return 1;
        }
    }
    return 0;
}

int Building::reaches_consumer_at(const Position *position)
{
    int x = magnitude(position->x - this->position.x);
    int y = magnitude(position->y - this->position.y);
    if ((unsigned)(distance(x, y) >> 8) <= values()->supply_reach)
        return 1;
    if (is_source) {
        int i = -1;
        while (List<ByDestructor>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object != this && (building_kind == BUILDING_POWER_PLANT
                || building_kind == BUILDING_SOLAR_POWER_PLANT
                || building_kind == BUILDING_ENERGY_TRANSMITTER)
                && building.object->reaches_consumer_at(position))
                return 1;
        }
    }
    return 0;
}

// --- the solar batteries turned to the sun -----------------------------------

void Building::turn_solar_panels(int angle, int from_source)
{
    if (is_source && !from_source) {
        int i = -1;
        while (List<Inline>::next_live_at(supplied, i))
            ((Building *)supplied->elements[i])->turn_solar_panels(angle, 1);
    }
    if (building_kind == BUILDING_SOLAR_POWER_PLANT) {
        int count = carried.count;
        for (int i = 0; i < count; i++)
            ((Building *)carried.elements[i])->turn_solar_panels(angle, 1);
    } else if (building_kind == BUILDING_SOLAR_BATTERY) {
        turn_own_panel(angle);
    }
}

void Building::turn_own_panel(int angle)
{
    if (angle > 0x46 && angle <= 0xd2) {
        if (state == STATE_PANEL_FOLDED || state == STATE_PANEL_FOLDS) {
            state = STATE_PANEL_TURNS;
            next_exit_slot = angle - heading;
        } else if (state != STATE_PANEL_TURNS && child(0)) {
            BYTE turn = angle - heading;
            if (turn != child(0)->heading && cover > 0)
                cover >>= 1;
            child(0)->set_heading(turn);
        }
    } else if (state != STATE_PANEL_FOLDED && state != STATE_PANEL_FOLDS) {
        state = STATE_PANEL_FOLDS;
    }
}

// --- its loads --------------------------------------------------------------

Held<MapObject> Building::take_load_out()
{
    Held<MapObject> object(mounted_object(0));
    if (object.object) {
        unmount_object(0);
        begin_next_load();
        object.object->heading = 0;
    }
    return object;
}

Held<MapObject> Building::take_money_and_load(int *amount)
{
    if (money_to_go >= values()->money_per_transport) {
        money_to_go -= values()->money_per_transport;
        *amount = values()->money_per_transport;
    } else {
        *amount = money_to_go;
        money_to_go = 0;
    }
    money_being_sent = 0;
    Held<MapObject> object(mounted_object(0));
    if (object.object) {
        unmount_object(0);
        object.object->heading = 0;
    }
    state = STATE_LOAD_GOES_DOWN;
    return object;
}

void Building::receive_loads(int loads)
{
    if (values()->field_f4 & 0x11) {
        state_ticks = mesh->frames(1);
        set_frame(1, 0);
        state = STATE_LOAD_MOVES;
    } else if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC) {
        resources_brought += loads;
        if (!is_processing_loads) {
            is_processing_loads = 1;
            load_ticks_left = values()->load_sale_ticks;
            money_step = g_money_per_load / (unsigned)values()->load_sale_ticks;
            money_so_far = 0;
        }
        state = STATE_IDLE;
    } else {
        if (!money_to_go)
            set_changed();
        money_to_go += g_money_per_load * loads;
        int amount = g_money_per_load * loads;
        player_part()->statistics.money_by_reason[0] += amount;
        state = STATE_IDLE;
        if (money_to_go + money >= values()->money_per_transport && player_part()->can_send_money)
            player_part()->send_money_from(this);
    }
}

__forceinline void Building::count_sent(int amount)
{
    PlayerPart *part = player_part();
    part->statistics.money_by_reason[14] += amount;
    part->statistics.money_by_reason[4] += amount;
}

int Building::take_money_to_send()
{
    int sent = 0;
    if (money > 0) {
        if (money >= values()->money_per_transport) {
            money -= values()->money_per_transport;
            count_sent(values()->money_per_transport);
            sent = values()->money_per_transport;
        } else {
            sent = money;
            count_sent(money);
            money = 0;
        }
    }
    if (sent < values()->money_per_transport) {
        if (money_to_go >= values()->money_per_transport - sent) {
            money_to_go -= values()->money_per_transport - sent;
            count_sent(values()->money_per_transport - sent);
            sent = values()->money_per_transport;
        } else {
            sent += money_to_go;
            count_sent(money_to_go);
            money_to_go = 0;
        }
    }
    set_changed();
    return sent;
}

// --- its units --------------------------------------------------------------

void Building::count_supply_units(int *all, int *idle)
{
    *all = 0;
    *idle = 0;
    int i = -1;
    while (List<Inline>::next_live(supply_units, i)) {
        ++*all;
        if (!supply_units->elements[i]->has_units_to_supply())
            ++*idle;
    }
}

void Building::add_supply_unit(CActive *object)
{
    if (!supply_units) {
        UnitArray *made = (UnitArray *)allocate_cleared(sizeof(UnitArray));
        supply_units = made ? made->empty() : 0;
    }
    UnitArray *units = supply_units;
    int index = units->count;
    units->set_size(index + 1, -1, 1);
    hold(units->elements[index], object);
    supply_unit_room = object->entry_values[0xc4 / 4];
}

// --- the rest ---------------------------------------------------------------

unsigned __stdcall entry_for_layer(unsigned entry, int layer)
{
    if (!layer)
        return entry & 0xffff0000;
    return (entry & 0xffff0000) + 1;
}

// The middle of a tile
void Building::middle_of_tile(int x, int y, int direction, Position *point)
{
    point->x = (x << 8) + 0x80;
    point->y = (y << 8) + 0x80;
    point->z = 0;
}

NumberArray *NumberArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

int Building::tick_weather_control()
{
    int frame;
    switch (state) {
    case STATE_WEATHER_CHARGES:
        state_ticks++;
        if (state_ticks >= 18000) {
            state_ticks = 18000;
            state = STATE_WEATHER_READY;
            set_changed();
        } else if (state_ticks >= 9000) {
            set_changed();
        }
        break;
    case STATE_WEATHER_STARTS:
        frame = animation_frames[2];
        if (frame < mesh->frames(2) - 1) {
            set_frame(2, frame + 1);
        } else {
            set_frame(2, 0);
            make_weather(weather_order[0], weather_order[1], weather_order[2]);
            state_ticks = 0;
            state = STATE_WEATHER_CHARGES;
        }
        break;
    }
    return 0;
}

void Building::own_end_disabling()
{
    BYTE kept = sounds_made;
    CActive::end_disabling();
    sounds_made = kept;
    if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
        || building_kind == BUILDING_ENERGY_TRANSMITTER
        || building_kind == BUILDING_ENERGY_BATTERY) {
        if (is_to_be_on && find_power_source(1))
            seeks_source = 0;
    } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) {
        if (is_to_be_on && carrier) {
            PlayerPart *part = carrier->player_part();
            if (player_part() == part
                && carrier->carried.count < carrier->values()->carried_capacity)
                carrier->start_carrying(this);
        }
        if ((building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON)
            && is_to_be_on && find_power_source(1))
            seeks_source = 0;
    } else if (building_kind == BUILDING_COPULA) {
        if (is_to_be_on)
            switch_power(1);
    } else if (is_to_be_on && find_power_source(1)) {
        seeks_source = 0;
    }
}

void Building::own_forget_leaving_vehicle(CActive *vehicle)
{
    clear(leaving_vehicle, g_null_object_building);
    mark_exit_tiles();
    if (building_kind == BUILDING_BASE || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_FACTORY || building_kind == BUILDING_WATER_BASE) {
        int count = mesh->animation_lengths >> 16 & 0xff;
        if (count && count > 1) {
            state = STATE_DOOR_CLOSES;
            set_frame(1, mesh->frames(1) - 1);
            make_sounds_once(4);
        } else {
            state = STATE_NEXT_RECORD;
        }
    } else {
        if ((state == STATE_DOOR_OPENS || state == STATE_VEHICLE_ENTERS
            || state == STATE_DOOR_CLOSES || state == STATE_VEHICLE_IS_IN)
            && linked_building && has_passing_vehicle) {
            linked_building->state = STATE_IDLE;
            has_passing_vehicle = 0;
        }
        int count = mesh->animation_lengths >> 16 & 0xff;
        if (count && count > 1 && state != STATE_DOOR_CLOSES
            && (building_kind != BUILDING_RECYCLE_CENTER || state != STATE_VEHICLE_IS_IN)) {
            state = STATE_DOOR_CLOSES;
            set_frame(1, mesh->frames(1) - 1);
        } else {
            state = STATE_IDLE;
        }
    }
}

// --- the buildings joined to another ----------------------------------------

void Building::link_and_mark_tile(Building *building)
{
    Position point(0, 0, 0);
    int direction;
    Building *old = linked_building;
    if (building == old)
        return;
    hold(linked_building, building);
    place_and_facing(&point, &direction);
    int x = point.tile_x();
    int y = point.tile_y();
    int layer = point.layer();
    if (!is_on)
        return;
    if (old) {
        if (building) {
            if (old->is_on) {
                if (building->is_on)
                    return;
                g_tiles[y][x] &= ~0x40000;
            } else {
                if (!building->is_on)
                    return;
                g_tiles[y][x] |= 0x40000;
            }
        } else {
            if (!old->is_on)
                return;
            g_tiles[y][x] &= ~0x40000;
        }
    } else {
        if (!building)
            return;
        if (!building->is_on)
            return;
        g_tiles[y][x] |= 0x40000;
    }
    RECT tiles = {x, y, x + 1, y + 1};
    player_part()->get_level()->ground_changed(&tiles, layer);
}

// --- the turrets it carries, in turn ----------------------------------------

void Building::shoot_at_tile(int x, int y, int layer)
{
    if (building_kind == BUILDING_BALLISTIC_CONTROL || building_kind == BUILDING_PLASMA_CONTROL) {
        if (!carried.count)
            return;
        Building *turret = (Building *)carried.elements[0];
        if (turret->aim_at_tile(x, y, layer)) {
            Held<CountedObject> first(carried.elements[0]);
            List<Inline>::remove_at(&carried, 0);
            add(&carried, first.object);
        }
    } else if (carrier && aim_at_tile(x, y, layer)) {
        carrier->move_carried_to_end(this);
    }
}

void Building::move_carried_to_end(Building *building)
{
    int count = carried.count;
    for (int i = 0; i < count; i++) {
        if (building == carried.elements[i]) {
            if (i != count - 1) {
                Held<CountedObject> moved(carried.elements[i]);
                List<Inline>::remove_at(&carried, i);
                add(&carried, moved.object);
            }
            return;
        }
    }
}

// --- more of its units ------------------------------------------------------

void Building::remove_supply_unit(CActive *object)
{
    int i = -1;
    while (List<Inline>::next_live(supply_units, i)) {
        if (supply_units->elements[i] == object) {
            List<Inline>::remove(supply_units, i);
            return;
        }
    }
}

CActive *Building::nearest_idle_supply_unit()
{
    CActive *found = 0;
    int shortest = 0x7fffffff;
    int i = -1;
    while (List<ByDestructor>::next_live_at(supply_units, i)) {
        if (supply_units->elements[i]->has_units_to_supply())
            continue;
        CActive *unit = supply_units->elements[i];
        Position at(unit->position.x, unit->position.y, unit->position.z);
        int y = magnitude(position.y - at.y);
        int x = magnitude(position.x - at.x);
        int length = distance(x, y);
        if (length < shortest) {
            shortest = length;
            found = unit;
        }
    }
    return found;
}

int Building::cost_to_reach(const WaitingUnit *unit)
{
    const Position *position = &unit->object->position;
    Position at(position->x, position->y, position->z);
    int y = magnitude(this->position.y - at.y);
    int x = magnitude(this->position.x - at.x);
    int length = distance(x, y);
    if (unit->goes_first) {
        if (length < 0xa00)
            return g_first_supply_wait_cost.base_cost;
        return g_first_supply_wait_cost.cost_by_distance * (length - 0xa00) / 0xf600
            + g_first_supply_wait_cost.cost_when_far
               + g_first_supply_wait_cost.base_cost;
    }
    if (length < 0xa00)
        return g_supply_wait_costs[suppliers_response * 3 + unit->urgency].base_cost;
    int i = suppliers_response * 3 + unit->urgency;
    return g_supply_wait_costs[i].cost_by_distance * (length - 0xa00) / 0xf600
        + g_supply_wait_costs[i].cost_when_far
           + g_supply_wait_costs[i].base_cost;
}

void Building::remove_supplied_pair(CountedObject *other, CountedObject *object)
{
    int index = object_pairs.index_of(object, other);
    if (index != -1)
        object_pairs.remove_at(index);
}

__forceinline void ObjectWithOrders::construct()
{
    object = 0;
    weapons_supplied.NumberArray::construct();
    weapons_supplied.is_before = is_less;
    set_vftable(&weapons_supplied, &SortedNumberArray::vftable);
    goes_first = 0;
    urgency = 0;
    since_tick = 0;
}

__forceinline void ObjectWithOrders::construct(CountedObject *object)
{
    weapons_supplied.elements = 0;
    weapons_supplied.grow_by = 0;
    weapons_supplied.room = 0;
    weapons_supplied.count = 0;
    weapons_supplied.is_before = is_less;
    set_vftable(&weapons_supplied, &SortedNumberArray::vftable);
    goes_first = 0;
    urgency = 0;
    since_tick = 0;
    this->object = object;
    if (this->object)
        ++this->object->references;
}

__forceinline void ObjectWithOrders::destroy()
{
    set_vftable(&weapons_supplied, &NumberArrayBase::vftable);
    if (weapons_supplied.elements) {
        deallocate(weapons_supplied.elements);
        weapons_supplied.elements = 0;
    }
    set_vftable(&weapons_supplied, &ArrayRoot::vftable);
    if (object)
        object->give_up();
}

__forceinline void ObjectWithOrders::let_go()
{
    set_vftable(&weapons_supplied, &NumberArrayBase::vftable);
    if (weapons_supplied.elements) {
        destruct_words_called(weapons_supplied.elements, weapons_supplied.count);
        deallocate(weapons_supplied.elements);
        weapons_supplied.elements = 0;
    }
    ((NumberArrayBase *)&weapons_supplied)->destruct_root();
    if (object)
        object->give_up();
}

void Building::add_waiting_unit(CountedObject *object, unsigned tick, int goes_first)
{
    if (waiting_orders.find(object) != -1 || orders_without_ammunition.find(object) != -1
        || object_pairs.index_of(object, 0) != -1)
        return;
    Room<ObjectWithOrders> waiting;
    waiting->construct();
    hold(waiting->object, (CountedObject *)object);
    waiting->goes_first = goes_first;
    waiting->urgency = 0;
    if (tick == -1)
        waiting->since_tick = g_world_tick;
    else
        waiting->since_tick = tick;
    if (has_ammunition_for(object))
        waiting_orders.insert_by_urgency(waiting.operator->());
    else
        orders_without_ammunition.insert_by_urgency(waiting.operator->());
    waiting->destroy();
}

// --- its production records changed -----------------------------------------

void Building::production_record_changed(int id, int other, BYTE change)
{
    if (building_kind != BUILDING_FACTORY && building_kind != BUILDING_FACTORY_LC
        && building_kind != BUILDING_BASE && building_kind != BUILDING_WATER_BASE)
        return;
    if (change) {
        if (change == 2 && building_kind != BUILDING_FACTORY_LC) {
            production_record_changed(id, other, 0);
        } else if (change == 2 || change == 1) {
            if (state == STATE_WORKING && id == record_being_made) {
                ProductionRecord *record = record_in_production(record_being_made);
                money_in_all = record->cost;
                if (money_so_far > money_in_all) {
                    int back = money_so_far - money_in_all;
                    player_part()->refund(back, 6);
                    money_so_far = money_in_all;
                }
                if (needs_units_limit && production_money > 0) {
                    player_part()->give_back_units_limit(production_money);
                    production_money = 0;
                }
                if (ticks_of_record) {
                    state_ticks += record->build_ticks - ticks_of_record;
                    if (state_ticks > record->build_ticks)
                        state_ticks = record->build_ticks;
                    else if (state_ticks < 0)
                        state_ticks = 0;
                    ticks_of_record = record->build_ticks;
                }
                if ((needs_units_limit != 0) != (record->kind_flags >> 4 & 1))
                    needs_units_limit = record->kind_flags & 0x10;
            }
        }
    } else {
        if (state == STATE_WORKING && id == record_being_made) {
            player_part()->refund(money_so_far, 6);
            if (needs_units_limit && production_money > 0) {
                player_part()->give_back_units_limit(production_money);
                production_money = 0;
            }
            state = STATE_NEXT_RECORD;
            if (production_mode == 1)
                production_index++;
            else
                production_queue.remove_at(production_index);
        }
        int i = 0;
        while (i < production_queue.count) {
            if (production_queue.elements[i] == id) {
                production_queue.remove_at(i);
                if (i < production_index)
                    production_index--;
            } else {
                i++;
            }
        }
    }
}

// --- the sources and what they supply ---------------------------------------

int Building::find_power_source(int unless_on)
{
    if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY) {
        if (!owner_part)
            return 0;
        if (!unless_on || !is_on) {
            if (building_kind != BUILDING_POWER_PLANT
                && building_kind != BUILDING_SOLAR_POWER_PLANT
                && building_kind != BUILDING_ENERGY_TRANSMITTER
                && building_kind != BUILDING_ENERGY_BATTERY && !values()->power_needed) {
                switch_power(1);
                return 1;
            }
            int index = -1;
            Held<Building> source(g_null_object_building, 0);
        next:
            {
                Held<Building> found(next_source_reaching(&index, &position));
                source = found;
            }
            if (source.object) {
                if (building_kind != BUILDING_ENERGY_BATTERY
                    && !source.object->has_power_for(values()->power_needed))
                    goto next;
                source.object->add_supplied_building(this);
                if (building_kind == BUILDING_POWER_PLANT
                    || building_kind == BUILDING_SOLAR_POWER_PLANT
                    || building_kind == BUILDING_ENERGY_TRANSMITTER) {
                    for (;;) {
                        Held<Building> other(next_source_reaching(&index, &position));
                        if (!other.object)
                            goto done;
                        other.object->hand_supply_over_to(source.object);
                        ObjectArray **sources = owner_part->get_sources();
                        List<ByDeleting>::remove_at(*sources, index);
                        if ((*sources)->count == 0)
                            delete_object_array(sources);
                        index--;
                    }
                }
            } else {
                if (building_kind != BUILDING_POWER_PLANT
                    && building_kind != BUILDING_SOLAR_POWER_PLANT) {
                    seeks_source = 1;
                    if (building_kind == BUILDING_ENERGY_TRANSMITTER)
                        source_search_ticks = 30;
                    else
                        source_search_ticks = 80;
                    switch_power(0);
                    return 0;
                }
                switch_power(1);
                is_source = 1;
                source_power = supply_given;
                source_power_taken = 0;
                source_stock_taken = 0;
                source_stock = 0;
                hold(supplier, (Building *)0);
                owner_part->add_power_source(this);
            }
        done:;
        }
    }
    return 1;
}

void Building::add_supplied_building(Building *building)
{
    hold(building->supplier, this);
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_SOLAR_POWER_PLANT
        || building->building_kind == BUILDING_ENERGY_TRANSMITTER
        || building->building_kind == BUILDING_ENERGY_BATTERY) {
        if (!supplied)
            supplied = new_array(supplied);
        add(supplied, building);
        building->switch_power(1);
        if (building->building_kind == BUILDING_POWER_PLANT
            || building->building_kind == BUILDING_SOLAR_POWER_PLANT)
            source_power += building->supply_given;
    } else {
        if (!other_supplied)
            other_supplied = new_array(other_supplied);
        add(other_supplied, building);
        building->switch_power(1);
        source_power_taken += building->values()->power_needed;
    }
    balance_supply();
}

void Building::hand_supply_over_to(Building *source)
{
    int i = -1;
    is_source = 0;
    hold(supplier, (Building *)0);
    source->add_supplied_building(this);
    while (List<ByDestructor>::next_live(supplied, i)) {
        hold(((Building *)supplied->elements[i])->supplier, (Building *)0);
        source->add_supplied_building((Building *)supplied->elements[i]);
    }
    empty(supplied);
    i = -1;
    while (List<ByDestructor>::next_live(other_supplied, i)) {
        hold(((Building *)other_supplied->elements[i])->supplier, (Building *)0);
        source->add_supplied_building((Building *)other_supplied->elements[i]);
    }
    if (other_supplied) {
        set_size(other_supplied, 0, (ByDestructor *)0);
        if (other_supplied)
            delete_array(other_supplied);
        other_supplied = 0;
    }
}

void Building::start_carrying(Building *building)
{
    if (building_to_carry
        && (building_to_carry == building
            || (building_to_carry->building_kind == BUILDING_COPULA
                && building_to_carry->position.tile_x() == building->position.tile_x()
                && building_to_carry->position.tile_y() == building->position.tile_y())))
        clear(building_to_carry, g_null_object_building);
    for (int i = 0; i < carried.count; i++)
        if (carried.elements[i] == building)
            return;
    insert_at(&carried, 0, building);
    if (building->building_kind == BUILDING_GENERATOR
        || building->building_kind == BUILDING_SOLAR_BATTERY) {
        building->switch_power(1);
        supply_given += building->supply_given;
        Building *source = is_source ? this : supplier;
        if (source && (source->building_kind == BUILDING_POWER_PLANT
            || source->building_kind == BUILDING_SOLAR_POWER_PLANT)) {
            source->source_power += building->supply_given;
            source->balance_supply();
        }
    }
    set_changed();
}

void Building::remove_supplied_building(Building *building)
{
    if (building->building_kind == BUILDING_POWER_PLANT
        || building->building_kind == BUILDING_SOLAR_POWER_PLANT
        || building->building_kind == BUILDING_ENERGY_TRANSMITTER
        || building->building_kind == BUILDING_ENERGY_BATTERY) {
        int i = -1;
        while (List<Inline>::next_live_at(supplied, i)) {
            if (supplied->elements[i] == building) {
                List<ByDestructor>::remove(supplied, i);
                if (building->is_on && building->building_kind == BUILDING_ENERGY_BATTERY) {
                    if (building->state == STATE_BATTERY_CHARGES)
                        source_stock_taken -= building->energy_per_tick;
                    else if (building->state == STATE_BATTERY_DISCHARGES)
                        source_stock -= building->energy_per_tick;
                }
                break;
            }
        }
    } else {
        int i = -1;
        while (List<Inline>::next_live_at(other_supplied, i)) {
            if (other_supplied->elements[i] == building) {
                List<ByDeleting>::remove(other_supplied, i);
                if (building->is_on)
                    source_power_taken -= building->values()->power_needed;
                break;
            }
        }
    }
    balance_supply();
}

// Another source asked for: not when it's stopped or gone
__forceinline int Building::find_source()
{
    return !(flags & 8) && is_to_be_on && !(building_flags & BUILDING_IS_TAKEN_DOWN)
        && find_power_source(0);
}

// Off, until it looks for a source again
__forceinline void Building::lose_source()
{
    switch_power(0);
    seeks_source = 1;
    if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT)
        source_search_ticks = 0;
    else
        source_search_ticks = 1;
    hold(supplier, (Building *)0);
}

void Building::share_supply(int is_going, int off_list)
{
    if (!owner_part)
        return;
    ObjectArray *sources = 0;
    ObjectArray *users = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(supplied, i)) {
        CountedObject *building = supplied->elements[i];
        if (!sources)
            sources = new_array(sources);
        add(sources, building);
    }
    i = -1;
    while (List<ByDeleting>::next_live(other_supplied, i)) {
        CountedObject *building = other_supplied->elements[i];
        if (!users)
            users = new_array(users);
        add(users, building);
    }
    empty(supplied);
    empty(other_supplied);
    if (off_list)
        owner_part->remove_power_source(this);
    is_source = 0;
    if (!is_going && !find_source()) {
        switch_power(0);
        seeks_source = 1;
        source_search_ticks = 1;
    }
    i = -1;
    while (List<ByDeleting>::next_live(sources, i)) {
        Held<Building> building((Building *)sources->elements[i]);
        if (building.object->building_kind == BUILDING_POWER_PLANT
            || building.object->building_kind == BUILDING_SOLAR_POWER_PLANT) {
            hold(building.object->supplier, (Building *)0);
            if (!building.object->find_source())
                building.object->lose_source();
            List<ByDeleting>::remove(sources, i);
            i--;
        }
    }
    i = -1;
    while (List<ByDeleting>::next_live(sources, i)) {
        Held<Building> building((Building *)sources->elements[i]);
        hold(building.object->supplier, (Building *)0);
        if (!building.object->find_source())
            building.object->lose_source();
    }
    empty(sources);
    int lost = 0;
    i = -1;
    while (List<ByDeleting>::next_live(users, i)) {
        Held<Building> building((Building *)users->elements[i]);
        hold(building.object->supplier, (Building *)0);
        if (!building.object->find_source()) {
            building.object->switch_power(0);
            building.object->seeks_source = 1;
            building.object->source_search_ticks = lost % 10 + 2;
            hold(building.object->supplier, (Building *)0);
            lost++;
        }
    }
    empty(users);
}

void Building::set_sunlight(int percent, int inner)
{
    if (building_kind == BUILDING_SOLAR_POWER_PLANT || building_kind == BUILDING_SOLAR_BATTERY) {
        supply_percent = percent;
        supply_given = (unsigned)(((0xff - g_cell_darkness[position.y >> 10][position.x >> 10])
                                   * 60 / 0xff + 40) * values()->supply_given * percent) / 10000;
    }
    if (building_kind == BUILDING_SOLAR_POWER_PLANT) {
        int count = carried.count;
        int i;
        for (i = 0; i < count; i++) {
            ((Building *)carried.elements[i])->set_sunlight(percent, 1);
            supply_given += ((Building *)carried.elements[i])->supply_given;
        }
        if (is_source && !inner) {
            int before = source_power;
            source_power = supply_given;
            i = -1;
            while (List<ByDestructor>::next_live(supplied, i)) {
                Held<Building> building((Building *)supplied->elements[i]);
                building.object->set_sunlight(percent, 1);
                if (building.object->building_kind == BUILDING_POWER_PLANT
                    || building.object->building_kind == BUILDING_SOLAR_POWER_PLANT)
                    source_power += building.object->supply_given;
            }
            if (source_power != before)
                balance_supply();
        }
    }
}

void Building::balance_supply()
{
    int i;
    int count;
    if (source_power >= source_power_taken) {
    over:
        count = 0;
        i = -1;
        while (List<ByDeleting>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                && building.object->is_to_be_on && !(building.object->flags & 8)
                && building.object->energy < building.object->energy_room)
                count++;
        }
        source_stock = 0;
        source_stock_taken = 0;
        if (count > 0) {
            int more = source_power - source_power_taken;
            source_stock_taken = more;
            int share = more / count;
            int rest = more - share * count;
            i = -1;
            while (List<ByDeleting>::next_live(supplied, i)) {
                Held<Building> building((Building *)supplied->elements[i]);
                if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                    && building.object->is_to_be_on && !(building.object->flags & 8)) {
                    if (building.object->energy < building.object->energy_room) {
                        building.object->switch_power(1);
                        building.object->state = STATE_BATTERY_CHARGES;
                        building.object->energy_per_tick = share + rest;
                        rest = 0;
                    } else {
                        building.object->switch_power(1);
                        building.object->state = STATE_IDLE;
                        building.object->energy_per_tick = 0;
                    }
                }
            }
        }
    } else {
        count = 0;
        i = -1;
        while (List<ByDeleting>::next_live(supplied, i)) {
            Held<Building> building((Building *)supplied->elements[i]);
            if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                && building.object->is_to_be_on && !(building.object->flags & 8)
                && building.object->energy > 0
                && (building.object->has_charge()
                || building.object->state == STATE_BATTERY_DISCHARGES))
                count++;
        }
        source_stock = 0;
        source_stock_taken = 0;
        if (count <= 0) {
            int off = 0;
            i = -1;
            while (List<Inline>::next_live(other_supplied, i)) {
                if (source_power - source_power_taken >= 0)
                    break;
                Held<Building> building((Building *)other_supplied->elements[i]);
                if (building.object->is_on) {
                    List<ByDeleting>::remove(other_supplied, i);
                    i--;
                    source_power_taken -= building.object->values()->power_needed;
                    hold(building.object->supplier, (Building *)0);
                    building.object->switch_power(0);
                    building.object->seeks_source = 1;
                    building.object->source_search_ticks = off++ % 20 + 40;
                }
            }
            if (source_power >= source_power_taken)
                goto over;
        } else {
            int lacking = source_power_taken - source_power;
            source_stock = lacking;
            int share = lacking / count;
            int rest = lacking - share * count;
            i = -1;
            while (List<ByDeleting>::next_live(supplied, i)) {
                Held<Building> building((Building *)supplied->elements[i]);
                if (building.object->building_kind == BUILDING_ENERGY_BATTERY
                    && building.object->is_to_be_on && !(building.object->flags & 8)) {
                    if (building.object->energy > 0
                        && (building.object->has_charge()
                            || building.object->state == STATE_BATTERY_DISCHARGES)) {
                        building.object->switch_power(1);
                        building.object->state = STATE_BATTERY_DISCHARGES;
                        building.object->energy_per_tick = share + rest;
                        rest = 0;
                    } else {
                        building.object->switch_power(1);
                        building.object->state = STATE_IDLE;
                        building.object->energy_per_tick = 0;
                    }
                }
            }
        }
    }
}

// --- its states -------------------------------------------------------------

void Building::own_destroy(int amount, int kinds)
{
    if (building_kind == BUILDING_WALL && position.z > levelled_height + 0x1e) {
        state = STATE_FALLS;
        state_ticks = 0;
        is_on = 1;
        flags &= ~2;
        return;
    }
    int id = values()->collapse_entry;
    if (id != -1) {
        ParameterValue *blast = ::entry_values(id);
        if ((blast[0].word & 0x10004) == 0x10004 && blast[0x38 / 4].word != 0) {
            if (!(building_flags & BUILDING_COLLAPSES)) {
                flags &= ~2;
                leave_track();
                building_flags |= BUILDING_COLLAPSES;
                if (building_flags & BUILDING_IS_SOLD) {
                    building_flags &= ~BUILDING_IS_SOLD;
                    set_changed();
                }
                ticks_to_destruction = blast[0x3c / 4].word + blast[0x40 / 4].word;
                raising_ticks = blast[0x40 / 4].word;
                raising_step = kinds << 16 | (WORD)amount;
                if (building_kind == BUILDING_WALL) {
                    WORD x = position.x;
                    WORD y = position.y;
                    target_point.x = x;
                    target_point.y = y;
                    target_point.z = g_ground_height[y >> 8][x >> 8] + mesh->footprint_heights[0];
                }
            }
            return;
        }
    }
    CActive::destroy(amount, kinds);
}

// How full it is, as its third animation's frame
__forceinline void Building::show_stock()
{
    if (state_ticks-- > 0)
        return;
    state_ticks = 0x28;
    int frame = (unsigned)(energy * mesh->frames(2)) / (unsigned)energy_room;
    if (frame >= mesh->frames(2))
        frame = mesh->frames(2) - 1;
    set_frame(2, frame);
}

int Building::tick_battery()
{
    switch (state) {
    case STATE_BATTERY_CHARGES:
        if ((unsigned)energy < (unsigned)energy_room) {
            energy += energy_per_tick;
            show_stock();
        } else {
            energy = energy_room;
            if (supplier) {
                state = STATE_IDLE;
                supplier->balance_supply();
            }
        }
        break;
    case STATE_BATTERY_DISCHARGES:
        if (energy > 0) {
            energy -= energy_per_tick;
            if (energy <= 0) {
                energy = 0;
                if (supplier) {
                    state = STATE_IDLE;
                    supplier->balance_supply();
                }
            }
            show_stock();
        }
        break;
    }
    return 0;
}

int Building::tick_wall()
{
    if (state == STATE_FALLS || state == STATE_NEARLY_DOWN) {
        int down = state_ticks * 7;
        if (position.z - down <= levelled_height) {
            if (state != STATE_NEARLY_DOWN) {
                make_side_panels(position.tile_x(), position.tile_y(), 0, heading);
                state = STATE_NEARLY_DOWN;
            }
            Position point(position.x, position.y, levelled_height);
            place_at(&point, &heading, 3);
            hit_or_drive_off_fliers(0, down);
            is_on = 0;
            tell_and_destroy(0, 0);
        } else {
            state_ticks++;
            Position point(position.x, position.y, position.z - down);
            place_at(&point, &heading, 3);
            hit_or_drive_off_fliers(0, state_ticks * 7);
            if (position.z - levelled_height <= 0x1e && state != STATE_NEARLY_DOWN) {
                make_side_panels(position.tile_x(), position.tile_y(), 0, heading);
                state = STATE_NEARLY_DOWN;
            }
        }
    }
    return 0;
}

int Building::tick_laser_wall()
{
    int i;
    if (checks_joins) {
        checks_joins = 0;
        for (i = 0; i < 2; i++)
            if (joined_buildings[i] && joins_on[i] && is_join_blocked(joined_buildings[i]))
                toggle_join(joined_buildings[i]);
    }
    if (state == STATE_JOIN_WAITS) {
        for (i = 0; i < 2; i++) {
            if (held_up_joins & (1 << i)) {
                if (joined_buildings[i] && joins_on[i]) {
                    if (!hit_what_stands_in_join(i)) {
                        held_up_joins &= ~(1 << i);
                        if (!held_up_joins)
                            state = STATE_IDLE;
                    }
                } else
                    state = STATE_IDLE;
            }
        }
    }
    return 0;
}

// --- the two laser walls it's joined to --------------------------------------

// Another no longer joined to it, or with none given both of them
__forceinline void Building::unjoin(Building *other)
{
    int i;
    if (!other) {
        for (i = 0; i < 2; i++)
            clear(joined_buildings[i], g_null_object_building);
        return;
    }
    for (i = 0; i < 2; i++) {
        if (joined_buildings[i] == other) {
            clear(joined_buildings[i], g_null_object_building);
            return;
        }
    }
}

// The first of the two places that's free, or 2
__forceinline int Building::free_place()
{
    int i;
    for (i = 0; i < 2; i++)
        if (!joined_buildings[i])
            break;
    return i;
}

__forceinline int Building::is_joined(Building *other)
{
    for (int i = 0; i < 2; i++)
        if (joined_buildings[i] == other)
            return 1;
    return 0;
}

__forceinline int Building::distance_to(Building *other)
{
    Position at(other->position.x, other->position.y, other->position.z);
    int y = magnitude(position.y - at.y);
    int x = magnitude(position.x - at.x);
    return distance(x, y);
}

void Building::join_to(Building *other, int close)
{
    if (!(flags & 2) || !other || !(other->flags & 2))
        return;
    Position at(other->position.x, other->position.y, other->position.z);
    if (!close) {
        int y = magnitude(position.y - at.y);
        int x = magnitude(position.x - at.x);
        if (distance(x, y) > 0x500)
            return;
    }
    if (is_join_blocked(other))
        return;
    int place = other->free_place();
    if (place == 2)
        return;
    hold(other->joined_buildings[place], this);
    place = free_place();
    if (place != 2) {
        hold(joined_buildings[place], other);
        if (is_on && other->is_on)
            switch_join(other, 1, 0);
    } else
        other->unjoin(this);
}

void Building::toggle_join(Building *other)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (joined_buildings[i] == other) {
            if (joins_on[i])
                switch_join(joined_buildings[i], 0, 0);
            joined_buildings[i]->unjoin(this);
            unjoin(joined_buildings[i]);
            return;
        }
    }
    for (i = 0; i < 2; i++) {
        if (!joined_buildings[i]) {
            for (int j = 0; j < 2; j++) {
                if (!other->joined_buildings[j]) {
                    if (distance_to(other) <= 0x500 && !join_crosses_door_tile(other))
                        join_to(other, 1);
                    return;
                }
            }
            return;
        }
    }
}

void Building::join_walls_at(int x, int y, int other_x, int other_y)
{
    if (x != -1) {
        Held<Building> found(0, 0);
        first_object_on(x, y, 0, (CountedObject **)&found.object);
        if (found.object) {
            if (IS_A(found.object, OBJECT_BUILDING)
                && found.object->building_kind == BUILDING_LASER_WALL
                && shares_with(found.object)) {
                if (!is_joined(found.object))
                    toggle_join(found.object);
            }
        }
    }
    if (other_x != -1) {
        Held<Building> found(0, 0);
        first_object_on(other_x, other_y, 0, (CountedObject **)&found.object);
        if (found.object) {
            if (IS_A(found.object, OBJECT_BUILDING)
                && found.object->building_kind == BUILDING_LASER_WALL && shares_with(found.object))
                toggle_join(found.object);
        }
    }
}

// --- the building beside a tile that can carry one ---------------------------

extern "C" Building *__stdcall find_carrier_beside(Building *building, int x, int y,
                                                   int layer)
{
    Held<Building> found(0, 0);
    int i = 0;
    for (;;) {
        PlayerPart *party;
        Building *carrier;
        int at_x;
        int at_y;
        switch (i) {
        case 0:
            at_x = x;
            at_y = y - 1;
            break;
        case 1:
            at_x = x;
            at_y = y + 1;
            break;
        case 2:
            at_x = x - 1;
            at_y = y;
            break;
        case 3:
            at_x = x + 1;
            at_y = y;
            break;
        default:
            at_x = x;
            at_y = y;
            break;
        }
        first_object_on(at_x, at_y, layer, (CountedObject **)&found.object);
        if (!found.object)
            goto next;
        if (!IS_A(found.object, OBJECT_BUILDING))
            goto next;
        party = building->player_part();
        if (found.object->player_part() != party)
            goto next;
        if (found.object->entry_id == building->entry_id)
            carrier = found.object->carrier;
        else if (found.object->values()->carried_building_entry == building->entry_id)
            carrier = found.object;
        else
            goto next;
        if (carrier && carrier->carried.count < carrier->values()->carried_capacity)
            return carrier;
    next:
        if (++i >= 4)
            return 0;
    }
}

BYTE Building::check_place_beside_carrier(const Position *position)
{
    Building *carrier = find_carrier_beside(this, position->x, position->y,
                                            position->z);
    if (carrier)
        return carrier->can_carry_at(this, position->x, position->y,
                                     position->z, 0, 0);
    return 0;
}

// --- the weather it makes ---------------------------------------------------

void Building::make_weather(int x, int y, int kind)
{
    switch (kind) {
    case 0:
        player_part()->get_level()->add_rain(x, y, 30, 300, 2000, 300, 10);
        break;
    case 1:
        player_part()->get_level()->add_snow(x, y, 30, 300, 2000, 300, 10);
        break;
    case 2:
        player_part()->get_level()->add_rain_storm(x, y, 30, 300, 1200, 300, 10, 2, 5);
        break;
    case 3:
        player_part()->get_level()->add_meteor_rain(x, y, 30, 300, 1200, 300, 2, 5, -1, -1);
        break;
    case 4: {
        x -= position.tile_x();
        y -= position.tile_y();
        int direction = direction_of(x, y);
        player_part()->get_level()->add_wind(300, 1200, 300, 10, direction);
        break;
    }
    case 5:
        player_part()->get_level()->fade_longest_at(x, y);
        break;
    }
}

// --- the tile before its door cleared ---------------------------------------

void Building::find_exit_target(const Position *position)
{
    Position point(0, 0, 0);
    int length;
    int direction;
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        Position offset(0, 0, 0);
        mesh->point_of_slot(POINT_LANDING, heading, &offset);
        point.copy(this->position);
        if (offset.x != 0x8000)
            point.add(offset);
        length = 4;
        direction = heading;
    } else {
        if (makes_units())
            length = 4;
        else
            length = 3;
        if (building_kind == BUILDING_TRANSPORT_CENTER) {
            int turned = heading;
            Position offset;
            mesh->point_of_slot(POINT_LANDING, turned, &offset);
            point.assign(&this->position);
            point.add_called(&offset);
            direction = heading;
        } else
            place_outside_door(&point, &direction);
        if (building_kind == BUILDING_TUNNEL_ENTRANCE && (this->position.z & 0xe000) == 0x2000) {
            int x = point.tile_x();
            int y = point.tile_y();
            const RECT *edges = &player_part()->get_level()->edges;
            find_exit(x, y, this->position.layer(), direction, edges, position);
            return;
        }
    }
    int x = point.tile_x();
    int y = point.tile_y();
    const RECT *edges = &player_part()->get_level()->edges;
    find_free_tile_ahead(x, y, this->position.layer(), direction, length,
        building_kind == BUILDING_WATER_BASE, edges, position);
}

// --- the vehicle it lets out ------------------------------------------------

// A command to move to its exit_target, for the vehicle
__forceinline UnitCommand *Building::send_away(CActive *vehicle)
{
    UnitCommand *command = make_command(COMMAND_MOVE);
    command->parameters[0] = (BYTE)exit_target.x;
    command->parameters[1] = (BYTE)exit_target.y;
    command->parameters[2] = (BYTE)exit_target.z;
    vehicle->give_command(command);
    return command;
}

void Building::own_vehicle_has_left(CActive *vehicle)
{
    mark_exit_tiles();
    if (makes_units()) {
        UnitCommand *command = send_away(vehicle);
        leaving_vehicle->has_left_building(this, 1);
        release(command);
    } else if (building_kind == BUILDING_TUNNEL_ENTRANCE || building_kind == BUILDING_TELEPORT) {
        if (exit_target_to_send) {
            exit_target_to_send = 0;
            BYTE holds = g_tiles[exit_target.y][exit_target.x]
                             >> (exit_target.z + 4) * 3 & 7;
            if (holds == 4)
                find_exit_target(&exit_target);
            release(send_away(vehicle));
        }
        leaving_vehicle->has_left_building(this, 0);
    }
    clear(leaving_vehicle, g_null_object_building);
    if (mesh->frames(1) > 1) {
        state = STATE_DOOR_CLOSES;
        set_frame(1, mesh->frames(1) - 1);
        if (building_kind != BUILDING_TELEPORT && building_kind != BUILDING_TUNNEL_ENTRANCE)
            make_sounds_once(4);
    } else if (building_kind != BUILDING_BASE && building_kind != BUILDING_FACTORY_LC
        && building_kind != BUILDING_FACTORY && building_kind != BUILDING_WATER_BASE) {
        has_passing_vehicle = 0;
        state = STATE_IDLE;
    } else
        state = STATE_NEXT_RECORD;
}

// --- the transport for its money --------------------------------------------

void Building::send_money()
{
    if (money_to_go < values()->money_per_transport)
        return;
    money_being_sent = values()->money_per_transport;
    if (values()->field_144 == 1) {
        if (money_transport)
            return;
        MoneyTransport *transport = (MoneyTransport *)
            make_map_object(values()->money_transport_entry, player_part(), 1);
        if (money_transport)
            money_transport->give_up();
        money_transport = transport;
        transport->set_seen_by(players_seeing());
        money_transport->begin_at(this);
        set_frame(1, 0);
        state = STATE_SHOOTS;
    } else if (values()->field_144 == 2) {
        if (!mounted_object(0)) {
            CActive *load = (CActive *)make_map_object(values()->load_entry, 0, 1);
            load->heading = mesh->mesh_slots[8].direction;
            mount_object(load, 0);
            set_frame(1, 0);
            state = STATE_LOAD_COMES_UP;
            release(load);
        }
        player_part()->send_orbit_transport_for(this);
    } else
        player_part()->send_orbit_transport_for(this);
}

// --- a unit's place among those waiting -------------------------------------

void Building::put_back_to_waiting(CountedObject *other, CActive *object, int asked_tick)
{
    int i = object_pairs.index_of(object, other);
    if (i != -1)
        object_pairs.let_go_at(i);
    if (!(object->flags & 2) || !(object->flags & 4))
        return;
    if (object->player_part() != player_part())
        return;
    Room<ObjectWithOrders> waiting;
    waiting->construct(object);
    waiting->since_tick = asked_tick;
    waiting->urgency = 0;
    waiting_orders.insert_by_urgency(waiting.operator->());
    waiting->destroy();
}

void Building::drop_gone_waiting_units()
{
    int count = waiting_orders.count;
    int i = 0;
    while (i < count) {
        CActive *object = (CActive *)waiting_orders.elements[i].object;
        if ((object->flags & 2) && (object->flags & 4)) {
            PlayerPart *part = player_part();
            if (object->player_part() == part) {
                i++;
                continue;
            }
        }
        waiting_orders.remove_at(i);
        count--;
    }
}

// --- switched on and off ----------------------------------------------------

// Bit 18 of the tile at its door set or cleared, and the tile shown
__forceinline void Building::mark_door(int on)
{
    Position point(0, 0, 0);
    int direction;
    place_and_facing(&point, &direction);
    int x = point.tile_x();
    int y = point.tile_y();
    int layer = point.layer();
    if (on)
        g_tiles[y][x] |= 0x40000;
    else
        g_tiles[y][x] &= ~0x40000;
    RECT tiles = {x, y, x + 1, y + 1};
    player_part()->get_level()->ground_changed(&tiles, layer);
}

void Building::switch_power(int on)
{
    if (on) {
        if (!is_on) {
            begin_sounds(0x10);
            if (building_kind == BUILDING_COPULA && state == STATE_RAISES)
                begin_sounds(0x20);
            if (light_mode == 1)
                set_lights(0xff);
            {
                for (int i = 0; i < 2; i++)
                    if (puff_sources[i])
                        puff_sources[i]->begin_again();
            }
            if (building_kind == BUILDING_LASER_WALL) {
                for (int i = 0; i < 2; i++)
                    if (joined_buildings[i] && joined_buildings[i]->is_on)
                        switch_join(joined_buildings[i], 1, 0);
            }
            if (building_kind == BUILDING_TELEPORT) {
                if (linked_building && linked_building->is_on)
                    mark_door(1);
                ObjectArray **list = player_part()->buildings_slot();
                int i = -1;
                while (List<ByDestructor>::next_live(*list, i)) {
                    Building *building = (Building *)(*list)->elements[i];
                    if (building != this && building->building_kind == BUILDING_TELEPORT
                        && building->linked_building == this && building->is_on) {
                        Position point(0, 0, 0);
                        int direction;
                        building->place_and_facing(&point, &direction);
                        int x = point.tile_x();
                        int y = point.tile_y();
                        int layer = point.layer();
                        g_tiles[y][x] |= 0x40000;
                        OutOfLineRect tiles;
                        building->player_part()->get_level()->ground_changed(
                            tiles.construct(x, y, x + 1, y + 1), layer);
                    }
                }
            }
            if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
                Position point(0, 0, 0);
                int direction;
                place_and_facing(&point, &direction);
                int x = point.tile_x();
                int y = point.tile_y();
                int layer = point.layer();
                BYTE apart = ~(g_tiles[y][x] >> 18) & 1;
                if (apart && linked_building && linked_building->is_on) {
                    g_tiles[y][x] |= 0x40000;
                    RECT tiles = {x, y, x + 1, y + 1};
                    player_part()->get_level()->ground_changed(&tiles, layer);
                }
            }
            if (building_kind == BUILDING_RESEARCH_CENTER)
                player_part()->lab_added(this);
            if (building_kind == BUILDING_HEADQUARTERS && (BYTE)headquarters_ai != 0xff)
                player_part()->set_ai_feature(headquarters_ai, 1);
            if (building_kind == BUILDING_POWER_PLANT
                || building_kind == BUILDING_SOLAR_POWER_PLANT
                || building_kind == BUILDING_ENERGY_BATTERY
                || building_kind == BUILDING_ENERGY_TRANSMITTER)
                player_part()->show_reach_change(this, 1);
        }
    } else if (is_on) {
        end_sounds(0x10);
        if (building_kind == BUILDING_COPULA && state == STATE_RAISES)
            end_sounds(0x20);
        {
            for (int i = 0; i < 2; i++)
                if (puff_sources[i])
                    puff_sources[i]->go_on();
        }
        if (building_kind == BUILDING_LASER_WALL) {
            for (int i = 0; i < 2; i++)
                if (joined_buildings[i] && joined_buildings[i]->is_on)
                    switch_join(joined_buildings[i], 0, 0);
        }
        if (building_kind == BUILDING_TELEPORT) {
            if (linked_building && linked_building->is_on)
                mark_door(0);
            ObjectArray **list = player_part()->buildings_slot();
            int i = -1;
            while (List<Inline>::next_live(*list, i)) {
                Building *building = (Building *)(*list)->elements[i];
                if (building != this && building->building_kind == BUILDING_TELEPORT
                    && building->linked_building == this && building->is_on)
                    building->mark_door(0);
            }
        }
        if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
            Position point(0, 0, 0);
            int direction;
            place_and_facing(&point, &direction);
            int x = point.tile_x();
            int y = point.tile_y();
            int layer = point.layer();
            if (g_tiles[y][x] & 0x40000) {
                g_tiles[y][x] &= ~0x40000;
                RECT tiles = {x, y, x + 1, y + 1};
                player_part()->get_level()->ground_changed(&tiles, layer);
            }
        }
        if (building_kind == BUILDING_RESEARCH_CENTER)
            player_part()->lab_removed(this);
        if (building_kind == BUILDING_HEADQUARTERS && (BYTE)headquarters_ai != 0xff)
            player_part()->set_ai_feature(headquarters_ai, 0);
        if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
            || building_kind == BUILDING_ENERGY_BATTERY
            || building_kind == BUILDING_ENERGY_TRANSMITTER)
            player_part()->show_reach_change(this, 0);
    }
    is_on = on;
}

extern "C" int is_one_level_file();
// By tile, bit 15 where a wall stands (own_put_from_save)
extern "C" WORD g_heights_taken[256][256];
extern "C" int g_game_state;
extern "C" void *__stdcall allocate_puff_source(unsigned size);

// --- its footprint on the map -----------------------------------------------

void Building::set_tile_bits(int on, int x, int y, int direction)
{
    unsigned cells = footprint_at(direction);
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    cells &= 0xffff;
    int what = on ? 4 : 0;
    int cell = 0x8000;
    for (int down = 0; down < 4; down++) {
        for (int along = 0; along < 4; along++) {
            if (cells & cell) {
                POINT tile;
                tile.y = down - up + y;
                tile.x = along - left + x;
                DWORD *flags = &g_tiles[tile.y][tile.x];
                *flags = *flags & ~0x7000 | what << 12;
            }
            cell >>= 1;
        }
    }
}

void Building::own_show_on_tiles(int shown)
{
    if (building_kind == BUILDING_WALL)
        return;
    int x = position.tile_x();
    int y = position.tile_y();
    int layer = position.layer();
    unsigned print = footprint_at(heading);
    unsigned left = print >> 30;
    unsigned up = print >> 28 & 3;
    unsigned cells = print & 0xffff;
    unsigned cell = 0x8000;
    get_player_number();
    for (int down = 0; down < 4; down++) {
        for (int along = 0; along < 4; along++) {
            if (cells & cell)
                show_on_tile(0x40, along - (int)left + x, down - (int)up + y, layer, shown);
            cell >>= 1;
        }
    }
}

// The players that see the cells around its own, with players_seeing's
WORD Building::players_who_see(Position position)
{
    WORD players = players_seeing();
    int x = position.x >> 10;
    int y = position.y >> 10;
    RECT edges = player_part()->get_level()->edges;
    int left = x - 1 < edges.left >> 2 ? edges.left >> 2 : x - 1;
    int right = x + 1 < edges.right >> 2 ? x + 1 : (edges.right - 1) >> 2;
    int top = y - 1 < edges.top >> 2 ? edges.top >> 2 : y - 1;
    int bottom = y + 1 >= edges.bottom >> 2 ? (edges.bottom - 1) >> 2 : y + 1;
    for (int row = top; row <= bottom; row++) {
        WORD *cell = &g_player_stakes[row * GRID_WIDTH + left];
        for (int column = left; column <= right; column++)
            players |= *cell++;
    }
    return players;
}

void Building::own_put_from_save()
{
    CActive::own_put_from_save();
    if (is_one_level_file())
        read_part_from_old_file();
    int i;
    if (building_kind == BUILDING_WALL) {
        int x = position.tile_x();
        int y = position.tile_y();
        set_tile_bits(1, x, y, heading);
        if (flags & 4) {
            int cell = 0x8000;
            unsigned cells = footprint_at(heading);
            int up = cells >> 28 & 3;
            int left = cells >> 30;
            cells &= 0xffff;
            for (int down = 0; down < 4; down++)
                for (int along = 0; along < 4; along++) {
                    if (cell & cells) {
                        g_heights_taken[down - up + y][along - left + x] |= 0x8000;
                    }
                    cell >>= 1;
                }
        }
    } else if ((flags & 4) && building_kind != BUILDING_UNDER_COPULA)
        set_footprint_tiles(4, -1, -1, -1, -1);
    if (building_kind == BUILDING_LASER_WALL && (flags & 4)) {
        for (i = 0; i < 2; i++)
            if (joined_buildings[i] && joins_on[i])
                switch_join(joined_buildings[i], 1, 1);
    }
    if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
        Position point(0, 0, 0);
        int direction;
        place_and_facing(&point, &direction);
        DWORD *tile = &g_tiles[point.tile_y()][point.tile_x()];
        if (!(*tile & 0x40000) && is_on && linked_building && linked_building->is_on)
            *tile |= 0x40000;
    }
    if (building_kind == BUILDING_TELEPORT && is_on && linked_building && linked_building->is_on) {
        Position point(0, 0, 0);
        int direction;
        place_and_facing(&point, &direction);
        g_tiles[point.tile_y()][point.tile_x()] |= 0x40000;
    }
}

// --- removed, and given to another player -----------------------------------

// A wall destroyed as any building is, counted for a part that did
// it, and gone
__forceinline void Building::destroy_wall(PlayerPart *part)
{
    if (IS_A(this, OBJECT_VEHICLE)) {
        int player = player_part()->player_number;
        part->statistics.vehicles_destroyed_by_player[player]++;
    } else if (IS_A(this, OBJECT_BUILDING)) {
        int kind = values()->kind;
        if (kind != BUILDING_LASER_WALL && (building_kind != BUILDING_TUNNEL_ENTRANCE
            || (position.z & 0xe000) != 0x2000) && kind != BUILDING_GENERATOR
            && kind != BUILDING_SOLAR_BATTERY && kind != BUILDING_SILO
            && kind != BUILDING_PLASMA_CANNON) {
            int player = player_part()->player_number;
            part->statistics.buildings_destroyed_by_player[player]++;
        }
    }
    if (flags & 2)
        leave_map(0);
}

__forceinline void Building::drop_source()
{
    Building *source = supplier;
    supplier = 0;
    if (source)
        source->give_up();
}

void Building::own_disable()
{
    BYTE bits = sounds_made;
    CActive::disable();
    sounds_made = bits;
    if (building_kind == BUILDING_POWER_PLANT || building_kind == BUILDING_SOLAR_POWER_PLANT
        || building_kind == BUILDING_ENERGY_TRANSMITTER
        || building_kind == BUILDING_ENERGY_BATTERY) {
        if (is_source) {
            share_supply(1, 1);
            switch_power(0);
            return;
        }
        if (supplier)
            supplier->share_supply(0, 1);
        drop_source();
    } else if (building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) {
        if (carrier)
            carrier->stop_carrying(this);
        if (building_kind != BUILDING_SILO && building_kind != BUILDING_PLASMA_CANNON)
            return;
        if (supplier)
            supplier->remove_supplied_building(this);
        drop_source();
    } else if (building_kind == BUILDING_WALL) {
        ++references;
        take_hit(&position, 0, 0x7fff, 3);
        destroy_wall(player_part());
        give_up();
        return;
    } else if (building_kind != BUILDING_COPULA) {
        if (supplier)
            supplier->remove_supplied_building(this);
        drop_source();
    }
    switch_power(0);
}

// The game's random number below n
static __forceinline int random(int count)
{
    g_random_state = g_random_state * 214013 + 2531011;
    return ((g_random_state >> 16) & 0x7fff) % count;
}

// To be destroyed in so many ticks (own_destroy does it)
__forceinline void Building::doom(int ticks)
{
    building_flags |= BUILDING_IS_DOOMED;
    ticks_to_destruction = ticks;
}

void Building::doom_carried()
{
    int count = carried.count;
    int i;
    for (i = 0; i < count; i++)
        ((Building *)carried.elements[i])->doom(random(0xf0));
    ObjectArray **list = player_part()->get_carried_buildings();
    int k = -1;
    while (List<ByDeleting>::next_live(*list, k)) {
        Building *building = (Building *)(*list)->elements[k];
        if (building->carrier == this)
            building->doom(random(0xf0));
    }
    list = player_part()->get_copulas();
    k = -1;
    while (List<ByDestructor>::next_live(*list, k)) {
        Building *made = (Building *)((Building *)(*list)->elements[k])->raised_building;
        if (made && IS_A(made, OBJECT_BUILDING)
            && made->carrier == this) {
            if (made->flags & 4)
                made->doom(random(0xf0));
            else
                ((Building *)(*list)->elements[k])->doom(random(0xf0));
        }
    }
}

// --- a supply centre: the units that wait for ammunition ----------------------

int Building::tick_supply_center()
{
    if (state_ticks-- > 0)
        return 0;
    state_ticks = 0x28;
    drop_gone_waiting_units();
    if (waiting_orders.count <= 0)
        return 0;
    CActive *unit = nearest_idle_supply_unit();
    int i;
    if (unit) {
        if (can_supply_any(unit)) {
            unsigned now = g_world_tick;
            if (cost_to_reach((WaitingUnit *)waiting_orders.elements) + waiting_orders.elements[0].since_tick < now
                || is_load_worth_sending()) {
                UnitCommand *command = make_command(COMMAND_MOVE_TO_SUPPLY_CENTER_FOR_LOADING);
                unit->give_command(command);
                state_ticks = 100;
                release(command);
            }
        } else
            state_ticks = 0x50;
        return 0;
    }
    state_ticks = 0x50;
    i = -1;
    ListSlot *units = (ListSlot *)&supply_units;
    if (units->array && !units->next(&i))
        delete_object_array(&units->array);
    if (units->array)
        return 0;
    ObjectArray **list = player_part()->buildings_slot();
    int k = -1;
    for (;;) {
        if (!List<ByDestructor>::next_live(*list, k))
            return 0;
        Building *building = (Building *)(*list)->elements[k];
        if (building->building_kind != BUILDING_SUPPLY_CENTER)
            continue;
        units = (ListSlot *)&building->supply_units;
        i = -1;
        if (units->array && !units->next(&i))
            delete_object_array(&units->array);
        if (units->array)
            break;
    }
    int count = waiting_orders.count;
    for (int n = 0; n < count; n++) {
        ObjectWithOrders *waiting = &waiting_orders.elements[n];
        if (waiting->object && (waiting->object->flags & 2))
            ((Building *)(*list)->elements[k])->add_waiting_unit(waiting->object,
                                                                 waiting->since_tick,
                                                                 waiting->goes_first);
    }
    waiting_orders.remove_all();
    return 0;
}

// --- put on the map ---------------------------------------------------------

void Building::start_working()
{
    PlayerPart *part = player_part();
    int own = part->player->race == entry_side(entry_id);
    int can_run = 1;
    has_puff_sources = 0;
    if (values()->puff_source_entry != -1) {
        Position offset(0, 0, 0);
        for (int i = 0; i < 2; i++) {
            mesh->point_of_slot(i + POINT_PUFFS, heading, &offset);
            if ((short)offset.x != -0x8000 && !puff_sources[i] && g_game_state != GAME_EDITOR) {
                has_puff_sources = 1;
                Position point(position.x + offset.x,
                               position.y + offset.y,
                               position.z + offset.z);
                PuffSource *made = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
                made = made ? made->construct() : 0;
                if (puff_sources[i])
                    puff_sources[i]->give_up();
                puff_sources[i] = made;
                made->make_from_entry(values()->puff_source_entry);
                puff_players = players_seeing();
                puff_sources[i]->set_seen_by(puff_players);
                puff_sources[i]->use_second_state();
                puff_sources[i]->go_on();
                puff_sources[i]->place_at(&point, &heading, 1);
            }
        }
    }
    if ((position.z & 0xe000) == 0x2000 && building_kind == BUILDING_TUNNEL_ENTRANCE)
        set_light_mode(1);
    if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (find_resource_tile(&mined_tile)) {
            state = STATE_WORKING;
            state_ticks = values()->loading_ticks;
        } else {
            state = STATE_MINED_OUT;
            switch_off();
            set_changed();
            can_run = 0;
        }
    }
    if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY && can_run) {
        if (own) {
            if (!find_power_source(1))
                goto on;
        } else {
            if (building_kind == BUILDING_POWER_PLANT
                || building_kind == BUILDING_SOLAR_POWER_PLANT
                || building_kind == BUILDING_ENERGY_TRANSMITTER
                || building_kind == BUILDING_ENERGY_BATTERY || values()->power_needed != 0)
                switch_power(0);
            else
                switch_power(1);
        }
        seeks_source = 0;
    }
on:
    if ((building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) && carrier) {
        Building *carrier = this->carrier;
        part = player_part();
        if (part == carrier->player_part()
            && this->carrier->carried.count < this->carrier->values()->carried_capacity)
            this->carrier->start_carrying(this);
    }
    if (building_kind == BUILDING_SILO && state == STATE_SILO_EMPTY)
        player_part()->send_to_supply_building(this, 0);
    if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE
        || building_kind == BUILDING_SUPPLY_CENTER || building_kind == BUILDING_TUNNEL_ENTRANCE
        || building_kind == BUILDING_TELEPORT || building_kind == BUILDING_TRANSPORT_CENTER)
        find_exit_target(&exit_target);
    add_to_part(0);
    if (building_kind == BUILDING_TRANSPORT_CENTER && player_part()->player->transport)
        player_part()->player->transport->set_changed();
    if (!own) {
        kind_before = building_kind;
        building_kind = BUILDING_OF_ANOTHER_RACE;
        choose_tick_function();
        set_changed();
    }
}

void Building::own_change_player(PlayerPart *part, int b)
{
    int i;
    if (building_kind == BUILDING_WALL) {
        ++references;
        take_hit(&position, 0, 0x7fff, 3);
        destroy_wall(part);
        give_up();
        return;
    }
    leave_supply();
    if ((building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
        || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON) && carrier)
        carrier->stop_carrying(this);
    int count = carried.count;
    for (i = 0; i < count; i++)
        ((Building *)carried.elements[i])->CActive::own_change_player(part, b);
    if (makes_units()) {
        if (state == STATE_WORKING && record_being_made != -1 && needs_units_limit
            && production_money > 0) {
            player_part()->give_back_units_limit(production_money);
            production_money = 0;
        }
        state = STATE_IDLE;
        production_queue.set_size_called(0, -1, 1);
        set_frame(1, 0);
    }
    if (building_kind == BUILDING_LASER_WALL) {
        for (i = 0; i < 2; i++) {
            if (joined_buildings[i]) {
                if (joins_on[i])
                    switch_join(joined_buildings[i], 0, 0);
                joined_buildings[i]->unjoin(this);
                unjoin(joined_buildings[i]);
            }
        }
    }
    if (building_kind == BUILDING_HEADQUARTERS && headquarters_ai != -1) {
        player_part()->set_ai_bit(headquarters_ai, 0);
        headquarters_ai = -1;
    }
    remove_from_part(1);
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        int k = -1;
        while (List<ByDeleting>::next_live(supply_units, k))
            ((SupplyVehicle *)supply_units->elements[k])->loading_building_gone(this);
        empty(supply_units);
        player_part()->supply_units_again(this, &waiting_orders);
        player_part()->supply_units_again(this, &orders_without_ammunition);
        waiting_orders.set_size(0, -1, 1);
        orders_without_ammunition.set_size(0, -1, 1);
    }
    if (building_kind == BUILDING_COPULA)
        player_part()->remove_copula(this);
    CActive::own_change_player(part, b);
    ai_number = 0;
    int side = player_part()->player->race;
    int own = entry_side(entry_id);
    if (values()->kind == BUILDING_COPULA && raised_building
        && IS_A(raised_building, OBJECT_BUILDING)) {
        MapObject *held = raised_building;
        if (!(held->flags & 4))
            held->set_player_part(player_part());
    }
    if (side == own || values()->kind == BUILDING_COPULA || building_kind == BUILDING_WALL) {
        if (building_kind == BUILDING_OF_ANOTHER_RACE) {
            choose_tick_function();
            building_kind = kind_before;
            choose_tick_function();
            set_changed();
        }
        if ((building_kind == BUILDING_GENERATOR || building_kind == BUILDING_SOLAR_BATTERY
            || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON)
            && carrier) {
            PlayerPart *carrier = this->carrier->player_part();
            if (player_part() == carrier && is_to_be_on && !(flags & 8)
                && this->carrier->carried.count < this->carrier->values()->carried_capacity)
                this->carrier->start_carrying(this);
        }
        if (building_kind != BUILDING_GENERATOR && building_kind != BUILDING_SOLAR_BATTERY) {
            if (building_kind == BUILDING_COPULA) {
                switch_power(1);
                seeks_source = 0;
            } else if (is_to_be_on && building_kind != BUILDING_UNDER_COPULA
                && building_kind != BUILDING_WALL && find_power_source(1))
                seeks_source = 0;
        }
        count = carried.count;
        for (i = 0; i < count; i++) {
            Building *building = (Building *)carried.elements[i];
            if (building->building_kind != BUILDING_GENERATOR
                && building->building_kind != BUILDING_SOLAR_BATTERY && building->is_to_be_on
                && building->find_power_source(1))
                ((Building *)carried.elements[i])->seeks_source = 0;
        }
    } else {
        if (building_kind != BUILDING_OF_ANOTHER_RACE) {
            kind_before = building_kind;
            building_kind = BUILDING_OF_ANOTHER_RACE;
            choose_tick_function();
            set_changed();
        }
        if (values()->kind == BUILDING_COPULA || values()->kind == BUILDING_POWER_PLANT
            || values()->kind == BUILDING_SOLAR_POWER_PLANT
            || values()->kind == BUILDING_ENERGY_TRANSMITTER
            || values()->kind == BUILDING_ENERGY_BATTERY || values()->kind == BUILDING_GENERATOR
            || values()->kind == BUILDING_SOLAR_BATTERY || values()->power_needed != 0)
            switch_power(0);
        else
            switch_power(1);
        seeks_source = 0;
    }
    add_to_part(1);
}


// --- ammunition for its weapons, and the units' ------------------------------

// Whether an object is a weapon that isn't full
static __forceinline int lacks(MapObject *object)
{
    return IS_A(object, OBJECT_WEAPON)
        && (((Weapon *)object)->weapon_flags & 1)
        && object->entry_values[0x88 / 4] - ((Weapon *)object)->ammunition;
}

// The best its player has of the ammunition the weapon takes, or -1
__forceinline int Building::ammunition(int id)
{
    PlayerResearch *research = player_part()->player->research;
    return research->best_entry_of_group(id);
}

// Whether the building has any for an object: always, but for one of kind
// 0x14 its player knows no ammunition for
int Building::has_ammunition_for(CountedObject *object)
{
    if (IS_A(object, OBJECT_BUILDING)
        && ((Building *)object)->building_kind == BUILDING_SILO)
        return ammunition(((Building *)object)->ammunition_entry) != -1;
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = ((Building *)object)->child(i);
        if (!weapon)
            continue;
        if (lacks(weapon) && ammunition(((Weapon *)weapon)->ammunition_entry) != -1)
            return 1;
        weapon = weapon->child(0);
        if (weapon && lacks(weapon) && ammunition(((Weapon *)weapon)->ammunition_entry) != -1)
            return 1;
    }
    return 1;
}

// own_fill_weapon's for one that isn't full
__forceinline void Building::fill(Weapon *weapon)
{
    int id = ammunition(((Weapon *)weapon)->ammunition_entry);
    if (id == -1)
        return;
    int count = weapon->entry_values[0x88 / 4] - weapon->ammunition;
    ParameterValue *values = ::entry_values(id);
    int cost = values[0x10 / 4].word * count;
    if (values[0x10 / 4].word > 0 && player_part()->money < cost) {
        unsigned money = player_part()->money;
        count = money / values[0x10 / 4].word;
        cost = values[0x10 / 4].word * count;
        if (!count) {
            CActive::fill_weapon(weapon);
            return;
        }
    }
    if (count > 0) {
        player_part()->pay(cost, 12);
        weapon->load_ammunition(id, count);
    }
}

// A weapon filled up, or as far as the player's money goes; where it buys
// none the base's CActive::fill_weapon is told
void Building::own_fill_weapon(Weapon *weapon)
{
    if (building_kind != BUILDING_SUPPLY_CENTER) {
        CActive::fill_weapon(weapon);
        return;
    }
    fill(weapon);
}

// What a weapon lacks of its ammunition, paid for and put in it: all of it, or
// as much as the money buys
__forceinline void Building::refill(Weapon *weapon)
{
    if (!lacks(weapon))
        return;
    int id = ammunition(weapon->ammunition_entry);
    if (id == -1)
        return;
    int count = weapon->entry_values[0x88 / 4] - weapon->ammunition;
    ParameterValue *values = ::entry_values(id);
    int cost = values[0x10 / 4].word * count;
    if (player_part()->money >= cost) {
        player_part()->pay(cost, 12);
        weapon->load_ammunition(id, count);
    } else if (values[0x10 / 4].word > 0) {
        unsigned money = player_part()->money;
        count = money / values[0x10 / 4].word;
        if (count > 0) {
            cost = values[0x10 / 4].word * count;
            if (player_part()->money >= cost) {
                player_part()->pay(cost, 12);
                weapon->load_ammunition(id, count);
            }
        }
    }
}

// The same for each it has
void Building::own_ask_for_supply()
{
    if (building_kind == BUILDING_SUPPLY_CENTER) {
        for (int i = 0; i < 4; i++) {
            MapObject *weapon = child(i);
            if (!weapon)
                continue;
            if (lacks(weapon))
                fill((Weapon *)weapon);
            weapon = weapon->child(0);
            if (weapon && lacks(weapon))
                fill((Weapon *)weapon);
        }
    } else if (can_be_supplied())
        player_part()->send_to_supply_building(this, 1);
}

// And a unit's, by a building that supplies it (Vehicle::own_carry_out_action)
void Building::refill_unit(CActive *unit)
{
    if (IS_A(unit, OBJECT_MINELAYER)) {
        MineLayer *flyer = (MineLayer *)unit;
        int count = flyer->entry_values[0xd0 / 4] - flyer->ammunition;
        if (count) {
            int id = flyer->entry_values[0xcc / 4];
            ParameterValue *values = ::entry_values(id);
            int cost = values[0x10 / 4].word * count;
            if (player_part()->money >= cost) {
                player_part()->pay(cost, 12);
                flyer->add_ammunition(id, count);
            } else if (values[0x10 / 4].word > 0) {
                unsigned money = player_part()->money;
                count = money / values[0x10 / 4].word;
                if (count > 0) {
                    cost = values[0x10 / 4].word * count;
                    if (player_part()->money >= cost) {
                        player_part()->pay(cost, 12);
                        flyer->add_ammunition(id, count);
                    }
                }
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = unit->child(i);
        if (weapon) {
            refill((Weapon *)weapon);
            weapon = weapon->child(0);
            if (weapon)
                refill((Weapon *)weapon);
        }
    }
}
