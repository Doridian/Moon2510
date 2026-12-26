// What the buildings (Building, src/building.h) do in a tick, by their
// kind: mines, those that make units, those that let vehicles through under
// ground, those that shoot rockets, and one being put up. Its kind's function is
// in Building::tick_function, which choose_tick_function sets.
#include <windows.h>
#include "building.h"
#include "buildingstate.h"
#include "lists.h"
#include "params.h"
#include "effects.h"
#include "objects.h"
#include "production.h"
#include "levels.h"
#include "editor.h"
#include "shot.h"
#include "transport.h"
#include "mapfind.h"
#include "state.h"
#include "buildingkind.h"
#include "objectkind.h"
#include "buildingpoints.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_building = 0;

extern "C" void *__stdcall allocate_shot(unsigned size);
extern "C" CountedObject *__stdcall make_from_record(const ProductionRecord *record,
                                                     PlayerPart *part);

// --- by its kind -------------------------------------------------------------

void Building::choose_tick_function()
{
    if (building_kind == BUILDING_DEFENCE)
        tick_function = &Building::tick_idle;
    else if (building_kind == BUILDING_POWER_PLANT)
        tick_function = &Building::tick_idle;
    else if (building_kind == BUILDING_SOLAR_POWER_PLANT)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_ENERGY_TRANSMITTER)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_ENERGY_BATTERY)
        tick_function = &Building::tick_battery;
    else if (building_kind == BUILDING_BASE || building_kind == BUILDING_FACTORY_LC)
        tick_function = &Building::tick_factory;
    else if (building_kind == BUILDING_FACTORY)
        tick_function = &Building::tick_factory;
    else if (building_kind == BUILDING_WATER_BASE)
        tick_function = &Building::tick_factory;
    else if (building_kind == BUILDING_SUPPLY_CENTER)
        tick_function = &Building::tick_supply_center;
    else if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        tick_function = &Building::tick_mine;
        if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC)
            tick_function = &Building::tick_mine_lc;
        else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building_kind == BUILDING_MINE_TRANSPORT_LC)
            tick_function = &Building::tick_mine_transport_lc;
    } else if (building_kind == BUILDING_REFINERY)
        tick_function = &Building::tick_refinery;
    else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE)
        tick_function = &Building::tick_resource_transport_base;
    else if (building_kind == BUILDING_RESEARCH_CENTER)
        tick_function = &Building::tick_idle;
    else if (building_kind == BUILDING_HEADQUARTERS)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_BALLISTIC_CONTROL)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_PLASMA_CONTROL)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_TELEPORT)
        tick_function = &Building::tick_passage;
    else if (building_kind == BUILDING_SDI_DEFENCE)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_SHADOW_TOWER)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_RADAR)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_SILO)
        tick_function = &Building::tick_silo;
    else if (building_kind == BUILDING_PLASMA_CANNON)
        tick_function = &Building::tick_plasma_cannon;
    else if (building_kind == BUILDING_GENERATOR)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_SOLAR_BATTERY)
        tick_function = &Building::tick_solar_battery;
    else if (building_kind == BUILDING_WEATHER_CONTROL)
        tick_function = &Building::tick_weather_control;
    else if (building_kind == BUILDING_TUNNEL_ENTRANCE)
        tick_function = &Building::tick_passage;
    else if (building_kind == BUILDING_COPULA)
        tick_function = &Building::tick_copula;
    else if (building_kind == BUILDING_LASER_WALL)
        tick_function = &Building::tick_laser_wall;
    else if (building_kind == BUILDING_SPACE_STATION)
        tick_function = &Building::tick_space_station;
    else if (building_kind == BUILDING_TRANSPORT_CENTER)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_RECYCLE_CENTER)
        tick_function = &Building::tick_recycle_center;
    else if (building_kind == BUILDING_OF_ANOTHER_RACE)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_UNDER_COPULA)
        tick_function = &Building::tick_nothing;
    else if (building_kind == BUILDING_WALL)
        tick_function = &Building::tick_wall;
    else
        tick_function = &Building::tick_idle;
}

void Building::reset_by_kind()
{
    state = STATE_IDLE;
    if (building_kind == BUILDING_DEFENCE) {
    } else if (building_kind == BUILDING_POWER_PLANT) {
        supply_given = values()->supply_given;
    } else if (building_kind == BUILDING_SOLAR_POWER_PLANT) {
        supply_percent = PlayerPart::light_of_day(g_world_tick >> 6 & 0xff);
        supply_given = (unsigned)(supply_percent * values()->supply_given) / 100;
    } else if (building_kind == BUILDING_ENERGY_TRANSMITTER) {
    } else if (building_kind == BUILDING_ENERGY_BATTERY) {
        state = STATE_IDLE;
        energy_room = values()->battery_room << 14;
        energy = (unsigned)(energy_room * 25) / 100;
        energy_per_tick = 10;
        state_ticks = 0;
        set_frame(2, (mesh->frames(2) - 1) * 25 / 100);
    } else if (building_kind == BUILDING_BASE) {
    } else if (building_kind == BUILDING_FACTORY_LC) {
    } else if (building_kind == BUILDING_FACTORY) {
    } else if (building_kind == BUILDING_WATER_BASE) {
    } else if (building_kind == BUILDING_SUPPLY_CENTER) {
        state_ticks = 0x28;
    } else if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC) {
        if (building_kind == BUILDING_REFINERY || building_kind == BUILDING_MINE_LC) {
            is_processing_loads = 0;
            resources_brought = 0;
            load_ticks_left = 0;
            vehicle_at_door = 0;
        } else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE
            || building_kind == BUILDING_MINE_TRANSPORT_LC) {
            money_to_go = 0;
            money = 0;
            vehicle_at_door = 0;
        }
        next_exit_slot = 1;
        is_reserved = 0;
        state = STATE_IDLE;
    } else if (building_kind == BUILDING_REFINERY) {
        is_processing_loads = 0;
        resources_brought = 0;
        load_ticks_left = 0;
        next_exit_slot = 0;
        is_reserved = 0;
        vehicle_at_door = 0;
        state = STATE_IDLE;
    } else if (building_kind == BUILDING_RESOURCE_TRANSPORT_BASE) {
        next_exit_slot = 0;
        is_reserved = 0;
        money_to_go = 0;
        money = 0;
        vehicle_at_door = 0;
        state = STATE_IDLE;
    } else if (building_kind == BUILDING_RESEARCH_CENTER) {
    } else if (building_kind == BUILDING_HEADQUARTERS) {
        headquarters_ai = -1;
    } else if (building_kind == BUILDING_BALLISTIC_CONTROL) {
    } else if (building_kind == BUILDING_PLASMA_CONTROL) {
    } else if (building_kind == BUILDING_TELEPORT) {
        has_passing_vehicle = 0;
        state = STATE_IDLE;
    } else if (building_kind == BUILDING_SDI_DEFENCE) {
        state = STATE_READY_TO_SHOOT;
    } else if (building_kind == BUILDING_SHADOW_TOWER) {
    } else if (building_kind == BUILDING_RADAR) {
    } else if (building_kind == BUILDING_SILO) {
        ammunition_entry = values()->ammunition_entry;
        state = STATE_SILO_EMPTY;
    } else if (building_kind == BUILDING_PLASMA_CANNON) {
        ammunition_entry = values()->ammunition_entry;
        state = STATE_CANNON_CHARGES;
        state_ticks = values()->recharge_ticks;
    } else if (building_kind == BUILDING_GENERATOR) {
        supply_given = values()->supply_given;
    } else if (building_kind == BUILDING_SOLAR_BATTERY) {
        supply_percent = PlayerPart::light_of_day(g_world_tick >> 6 & 0xff);
        supply_given = (unsigned)(supply_percent * values()->supply_given) / 100;
        state = STATE_PANEL_FOLDED;
    } else if (building_kind == BUILDING_WEATHER_CONTROL) {
        state = STATE_WEATHER_CHARGES;
        state_ticks = 0;
    } else if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
        has_passing_vehicle = 0;
        state = STATE_IDLE;
    } else if (building_kind == BUILDING_COPULA) {
    } else if (building_kind == BUILDING_LASER_WALL) {
        held_up_joins = 0;
        state = STATE_IDLE;
    } else if (building_kind == BUILDING_SPACE_STATION) {
        money_to_go = 0;
        money = 0;
        money_being_sent = 0;
        money_goal = ((int *)g_parameters.values(values()->money_transport_entry))[0x24];
    } else if (building_kind == BUILDING_TRANSPORT_CENTER) {
    } else if (building_kind == BUILDING_RECYCLE_CENTER) {
        state_ticks = 0;
        state = STATE_IDLE;
    }
}

// The weapons its entry names, or what its player's research has made of
// them, put in their places
__forceinline void Building::mount(Held<CActive> &weapon, int entry, int place)
{
    if (entry == -1)
        return;
    PlayerResearch *research = player_part()->player->research;
    int better = research->best_part(entry);
    if (better != -1)
        entry = better;
    MapObject *made = make_map_object(entry, 0, 0);
    let_go(weapon.object);
    weapon.object = (CActive *)made;
    put_child(made, place, 0);
    made->set_up(-1);
}

void Building::own_set_up(int number)
{
    Held<CActive> weapon(0, 0);
    CActive::own_set_up(number);
    mount(weapon, ((int *)values())[0x23], 0);
    mount(weapon, ((int *)values())[0x25], 1);
    mount(weapon, ((int *)values())[0x27], 2);
    mount(weapon, ((int *)values())[0x29], 3);
    if (has_weapon_firing_as_10())
        set_weapons_seek_targets(player_part()->player->control == 2);
}

// --- the way in or out of one under ground -----------------------------------

void Building::own_leave_ways()
{
    if (building_kind == BUILDING_COPULA && (state == STATE_PUTS_DOWN_RAISED
        || state == STATE_COPULA_CLOSES))
        return;
    CActive::leave_ways();
    if (values()->kind == BUILDING_TELEPORT || values()->kind == BUILDING_TUNNEL_ENTRANCE
        || values()->kind == BUILDING_RECYCLE_CENTER) {
        Position from(0, 0, 0);
        Position to(0, 0, 0);
        int direction;
        int other;
        place_and_facing(&from, &direction);
        place_outside_door(&to, &other);
        int side;
        if (direction > 0xe0 || direction <= 0x20)
            side = 0;
        else if (direction <= 0x60)
            side = 1;
        else if (direction <= 0xa0)
            side = 2;
        else
            side = 3;
        int count = 0;
        int x = from.tile_x();
        int y = from.tile_y();
        do {
            count++;
            int column = side == 1 || side == 6 ? x + 1 : x;
            if (side == 7)
                column--;
            int row = side == 7 || side == 2 || side == 6 ? y + 1 : y;
            g_tiles[row][column] |= 1 << ((side / 4 + (from.z >> 13) * 2 + 2) * 2 + side % 2);
            switch (side) {
            case 0:
                y--;
                break;
            case 1:
                x++;
                break;
            case 2:
                y++;
                break;
            case 3:
                x--;
                break;
            default:
                count = 4;
                break;
            }
        } while ((x != to.tile_x() || y != to.tile_y()) && count < 4);
    } else if (building_kind == BUILDING_LASER_WALL) {
        open_joined_lines();
    }
}

// --- mines, and what is made of what they mine -------------------------------

// A load taken off its tile and out of the level's
static __forceinline void take_load(const Position *tile)
{
    unsigned x = tile->x;
    unsigned y = tile->y;
    unsigned amount = g_resource_load;
    if (g_resources[y][x] < g_resource_load)
        amount = g_resources[y][x];
    g_resources[y][x] -= amount;
    tell_map(4, x, y, 0);
    g_current_level->header.resources_left -= amount;
    tell_map(4, x, y, 0);
}

// The next of a load's money
__forceinline void Building::start_money()
{
    load_ticks_left = values()->load_sale_ticks;
    money_so_far = 0;
    money_step = (unsigned)g_money_per_load / (unsigned)values()->load_sale_ticks;
}

// The money for its loads, a part in each tick; whether the last is paid
__forceinline int Building::sell()
{
    if (is_processing_loads) {
        if (load_ticks_left-- > 0) {
            player_part()->receive_money(money_step, 1);
            money_so_far += money_step;
        } else {
            if (money_so_far < g_money_per_load) {
                player_part()->receive_money(g_money_per_load - money_so_far, 1);
                money_so_far = g_money_per_load;
            }
            if (--resources_brought == 0) {
                is_processing_loads = 0;
                return 1;
            }
            start_money();
        }
    }
    return 0;
}

__forceinline void Building::add_load()
{
    resources_brought++;
    if (!is_processing_loads) {
        is_processing_loads = 1;
        start_money();
    }
}

// A load's money kept, and sent once there's enough
__forceinline void Building::keep()
{
    if (!money_to_go)
        set_changed();
    money_to_go += g_money_per_load;
    int amount = g_money_per_load;
    player_part()->statistics.money_by_reason[0] += amount;
}

__forceinline void Building::send_kept()
{
    if (money_to_go + money >= values()->money_per_transport && player_part()->can_send_money)
        player_part()->send_money_from(this);
}

int Building::tick_mine()
{
    switch (state) {
    case STATE_WORKING:
        if (--state_ticks <= 0) {
            if (g_resources[mined_tile.y][mined_tile.x] == 0) {
                if (find_resource_tile(&mined_tile)) {
                    state = STATE_WORKING;
                    state_ticks = values()->loading_ticks;
                } else {
                    state = STATE_MINED_OUT;
                    say_message_at(0x16, &position, 0);
                    switch_off();
                    set_changed();
                }
            } else {
                ::take_load(&mined_tile);
                if (!(values()->field_f4 & 0x11)) {
                    state = STATE_IDLE;
                    return 0;
                }
                state_ticks = mesh->frames(1);
                set_frame(1, 0);
                state = STATE_LOAD_MOVES;
                MapObject *load = make_map_object(values()->load_entry, 0, 1);
                load->heading = mesh->slot(9).direction;
                mount_object(load, 0);
                load->give_up();
            }
        }
        break;
    case STATE_LOAD_MOVES: {
        int frame = animation_frames[1] + 1;
        if (frame >= state_ticks)
            state = STATE_IDLE;
        else
            set_frame(1, frame);
        break;
    }
    }
    return 0;
}

// One of the LC's mines takes a load and begins the next, or is mined out if there's
// nothing left near it
static __forceinline void mine_load(Building *mine)
{
    take_load(&mine->mined_tile);
    if (g_resources[mine->mined_tile.y][mine->mined_tile.x] == 0
        && !mine->find_resource_tile(&mine->mined_tile)) {
        mine->state = STATE_MINED_OUT;
        mine->say_message_at(0x16, &mine->position, 0);
    } else {
        mine->state_ticks = mine->values()->loading_ticks;
    }
}

int Building::tick_mine_lc()
{
    if (sell() && state == STATE_MINED_OUT) {
        switch_off();
        set_changed();
    }
    if (state == STATE_WORKING && --state_ticks <= 0) {
        if (g_resources[mined_tile.y][mined_tile.x] == 0) {
            if (find_resource_tile(&mined_tile)) {
                state_ticks = values()->loading_ticks;
            } else {
                state = STATE_MINED_OUT;
                say_message_at(0x16, &position, 0);
                switch_off();
                set_changed();
            }
        } else {
            mine_load(this);
            add_load();
        }
    }
    return 0;
}

// The door goes up, or down, a frame; it's idle at the end
__forceinline void Building::move_door()
{
    int frame = animation_frames[1];
    if (vehicle_at_door == 1) {
        if (frame >= mesh->frames(1) - 1) {
            state = STATE_IDLE;
            return;
        }
        frame++;
    } else {
        if (frame == 0) {
            state = STATE_IDLE;
            return;
        }
        frame--;
    }
    set_frame(1, frame);
}

int Building::tick_refinery()
{
    sell();
    switch (state) {
    case STATE_LOAD_MOVES: {
        int frame = animation_frames[1] + 1;
        if (frame < state_ticks) {
            set_frame(1, frame);
        } else {
            add_load();
            state = STATE_IDLE;
            unmount_object(0);
        }
        break;
    }
    case STATE_DOOR_MOVES:
        move_door();
        break;
    }
    return 0;
}

int Building::tick_resource_transport_base()
{
    switch (state) {
    case STATE_LOAD_MOVES: {
        int frame = animation_frames[1] + 1;
        if (!player_part()->can_send_money)
            return 0;
        if (frame < state_ticks) {
            set_frame(1, frame);
        } else {
            keep();
            state = STATE_IDLE;
            unmount_object(0);
            send_kept();
        }
        break;
    }
    case STATE_DOOR_MOVES:
        move_door();
        break;
    }
    return 0;
}

int Building::tick_mine_transport_lc()
{
    if (state == STATE_WORKING && --state_ticks <= 0) {
        if (g_resources[mined_tile.y][mined_tile.x] == 0) {
            if (find_resource_tile(&mined_tile)) {
                state_ticks = values()->loading_ticks;
            } else {
                state = STATE_MINED_OUT;
                say_message_at(0x16, &position, 0);
            }
        } else {
            mine_load(this);
            keep();
            send_kept();
        }
    }
    return 0;
}

// --- units made --------------------------------------------------------------

// What something costs, to go in pieces every 20 ticks of its time
__forceinline void Building::set_money(int money)
{
    ticks_to_payment = 0;
    money_in_all = money;
    money_so_far = 0;
    if (state_ticks > 20)
        money_step = money / (state_ticks / 20) + 1;
    else
        money_step = money;
}

// A piece of it paid: whether its player had it all
__forceinline int Building::pay(int amount, int reason)
{
    if (player_part()->money < amount) {
        int money = player_part()->money;
        player_part()->pay(money, reason);
        payment_failed = 1;
        money_so_far += money;
        say_short_of_money();
        return 0;
    }
    payment_failed = 0;
    player_part()->pay(amount, reason);
    money_so_far += amount;
    return 1;
}

// The next record begun
__forceinline void Building::make_next(int index)
{
    state = STATE_WORKING;
    int id = production_queue.elements[index];
    record_being_made = id;
    ProductionRecord *record = record_in_production(id);
    if (!record) {
        state = STATE_IDLE;
        return;
    }
    needs_units_limit = record->kind_flags & 0x10;
    production_money = 0;
    state_ticks = record->build_ticks;
    ticks_of_record = record->build_ticks;
    set_money(record->cost);
    say_message(9, 1);
}

int Building::make_units()
{
    switch (state) {
    case STATE_WORKING:
        if (player_part()->player->is_production_paused)
            break;
        if (needs_units_limit && !production_money) {
            production_money = player_part()->take_units_limit(money_in_all);
            if (!production_money)
                return 1;
        }
        if (ticks_to_payment-- <= 0) {
            ticks_to_payment = 20;
            if (money_so_far < money_in_all) {
                int amount = money_step;
                if (money_so_far + amount > money_in_all)
                    amount = money_in_all - money_so_far;
                if (!pay(amount, 6))
                    return 1;
                if (state_ticks < ticks_to_payment - 1 && !pay(money_in_all - money_so_far, 6))
                    return 1;
            } else {
                payment_failed = 0;
            }
        } else if (payment_failed) {
            return 1;
        }
        if (--state_ticks <= 0) {
            if (money_so_far < money_in_all) {
                state_ticks = 0;
                return 1;
            }
            Position from(0, 0, 0);
            Position to(0, 0, 0);
            BYTE directions[3] = { 0, 0, 0 };
            ProductionRecord *record = record_in_production(record_being_made);
            if (!record) {
                state = STATE_IDLE;
                return 1;
            }
            production_money = 0;
            CountedObject *made = make_from_record(record, player_part());
            let_go(leaving_vehicle);
            leaving_vehicle = (CActive *)made;
            leaving_vehicle->set_seen_by(players_seeing());
            int direction;
            int other;
            place_and_facing(&from, &direction);
            place_outside_door(&to, &other);
            directions[0] = direction;
            leaving_vehicle->put_at_door(&from, directions, 1);
            if (production_mode == 1)
                production_index++;
            else
                production_queue.remove_at(production_index);
            if (mesh->frames(1) > 1) {
                state = STATE_DOOR_OPENS;
                state_ticks = mesh->frames(1);
                set_frame(1, 0);
                make_sounds_once(2);
            } else {
                state = STATE_DOOR_IS_OPEN;
            }
        }
        break;
    case STATE_DOOR_OPENS: {
        int frame = animation_frames[1] + 1;
        if (frame >= state_ticks)
            state = STATE_DOOR_IS_OPEN;
        else
            set_frame(1, frame);
        break;
    }
    case STATE_DOOR_IS_OPEN: {
        Position to(0, 0, 0);
        int other;
        place_outside_door(&to, &other);
        state = STATE_VEHICLE_LEAVES;
        leaving_vehicle->send_on_from_building(this, &to);
        say_message_at(10, &position, 0);
        break;
    }
    case STATE_DOOR_CLOSES: {
        int frame = animation_frames[1] - 1;
        if (frame <= 0)
            state = STATE_NEXT_RECORD;
        else
            set_frame(1, frame);
        break;
    }
    case STATE_NEXT_RECORD:
        if (production_index < production_queue.count) {
            make_next(production_index);
        } else if (production_mode == 1 && production_queue.count > 0) {
            production_index = 0;
            make_next(0);
        } else {
            state = STATE_IDLE;
            production_index = -1;
            record_being_made = -1;
            needs_units_limit = 0;
            production_money = 0;
            if (production_queue.count > 0)
                production_queue.count = 0;
        }
        break;
    }
    return 1;
}

int Building::tick_factory()
{
    return make_units();
}

// --- effects as it shoots or lets something out ------------------------------

static __forceinline GroundMark *new_effect()
{
    GroundMark *made = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
    return made ? made->construct() : 0;
}

static __forceinline GroundMark *make_effect(int entry)
{
    GroundMark *made = new_effect();
    made->make_from_entry(entry);
    return made;
}

// A point of its mesh's slots, on the map
__forceinline void Building::point_at(int slot, Position *position)
{
    Position point(0, 0, 0);
    mesh->point_of_slot(slot, heading, &point);
    position->x = this->position.x + point.x;
    position->y = this->position.y + point.y;
    position->z = this->position.z + point.z;
}

// A shot of its kind, to go to its point
__forceinline Shot *Building::make_rocket()
{
    Shot *made = (Shot *)allocate_shot(sizeof(Shot));
    return made ? made->construct() : 0;
}

__forceinline void Building::aim(Shot *shot)
{
    int harm = shot->values()->damage_by_rank;
    int distance = rank_value(5) + values()->range_bonus;
    shot->set_shooter(rank_value(2) * harm / 100, distance, this, -1, 0);
}

int Building::tick_silo()
{
    switch (state) {
    case STATE_READY_TO_SHOOT:
        if (has_shot_target) {
            set_frame(1, 0);
            state = STATE_SHOOTS;
            Shot *made = make_rocket();
            let_go(shot_in_silo);
            shot_in_silo = made;
            made->make_from_entry(ammunition_entry);
            WORD seen = players_who_see(shot_target);
            shot()->set_seen_by(seen);
            aim(shot());
            Position position(0, 0, 0);
            BYTE directions[3] = { 0, 0x40, 0 };
            point_at(POINT_MOUNTS, &position);
            shot()->place_at(&position, directions, 1);
            shot()->aim_at_position(&shot_target);
            shot()->hold_in_silo();
        }
        break;
    case STATE_SHOOTS: {
        unsigned frame = animation_frames[1] + 1;
        set_frame(1, frame);
        if ((int)frame >= mesh->frames(1) / 2) {
            shot()->release_from_silo();
            clear(shot_in_silo, g_null_object_building);
            make_sounds_once(1);
            if (values()->effect_entry != -1) {
                GroundMark *effect = new_effect();
                effect->make_from_entry(values()->effect_entry);
                effect->set_seen_by(players_seeing());
                Position position(0, 0, 0);
                BYTE directions[3] = { 0, 0x40, 0 };
                point_at(POINT_MOUNTS, &position);
                effect->place_at(&position, directions, 1);
                effect->mark_cell();
                effect->give_up();
            }
            has_shot_target = 0;
            state = STATE_STAYS_OPEN;
            state_ticks = 0x28;
        }
        break;
    }
    case STATE_STAYS_OPEN:
        if (--state_ticks <= 0)
            state = STATE_SHUTS;
        break;
    case STATE_SHUTS:
        if (animation_frames[1] >= mesh->frames(1) - 1) {
            animation_frames[1] = 0;
            state = STATE_SILO_EMPTY;
            player_part()->send_to_supply_building(this, 0);
        } else {
            set_frame(1, animation_frames[1] + 1);
        }
        break;
    case STATE_SILO_LOADS:
        if (--state_ticks <= 0)
            state = STATE_READY_TO_SHOOT;
        break;
    }
    return 1;
}

int Building::tick_plasma_cannon()
{
    switch (state) {
    case STATE_READY_TO_SHOOT:
        if (has_shot_target) {
            animation_frames[2] = 0;
            state = STATE_SHOOTS;
        }
        break;
    case STATE_CANNON_CHARGES:
        if (--state_ticks <= 0)
            state = STATE_READY_TO_SHOOT;
        break;
    case STATE_SHOOTS: {
        Shot *made = make_rocket();
        made->make_from_entry(ammunition_entry);
        WORD seen = players_who_see(shot_target);
        made->set_seen_by(seen);
        aim(made);
        Position position(0, 0, 0);
        BYTE directions[3] = { 0, 0x40, 0 };
        point_at(POINT_MOUNTS, &position);
        made->place_at(&position, directions, 1);
        made->aim_at_position(&shot_target);
        make_sounds_once(1);
        if (values()->effect_entry != -1) {
            GroundMark *effect = new_effect();
            effect->make_from_entry(values()->effect_entry);
            effect->set_seen_by(players_seeing());
            effect->place_at(&position, directions, 1);
            effect->mark_cell();
            effect->give_up();
        }
        has_shot_target = 0;
        state = STATE_SHUTS;
        animation_frames[2] = 0;
        made->give_up();
        break;
    }
    case STATE_SHUTS:
        if (animation_frames[2] >= mesh->frames(2) - 1) {
            animation_frames[2] = 0;
            state = STATE_CANNON_CHARGES;
            state_ticks = values()->recharge_ticks;
        } else {
            set_frame(2, animation_frames[2] + 1);
        }
        break;
    }
    return 1;
}

// An animation's frame of another, unless it's past the last
static __forceinline void show_frame(MapObject *object, int animation, int frame)
{
    if (frame < object->mesh->frames(animation))
        object->animation_frames[animation] = frame;
}

int Building::tick_solar_battery()
{
    switch (state) {
    case STATE_PANEL_TURNS: {
        if (!child(0))
            break;
        Mount *panel = (Mount *)child(0);
        BYTE from[3] = { 0, 0, 0 };
        BYTE to[3] = { 0, 0, 0 };
        from[0] = panel->heading;
        from[1] = panel->tilt;
        from[2] = panel->roll;
        to[0] = next_exit_slot;
        if (panel->turn_towards((Angles *)from, (Angles *)to))
            state = STATE_PANEL_UNFOLDS;
        return 0;
    }
    case STATE_PANEL_UNFOLDS: {
        if (!child(0))
            break;
        MapObject *panel = child(0);
        if (panel->animation_frames[2] < panel->mesh->frames(2) - 1)
            show_frame(panel, 2, panel->animation_frames[2] + 1);
        else
            state = STATE_PANEL_IN_SUN;
        return 0;
    }
    case STATE_PANEL_FOLDS: {
        if (!child(0))
            break;
        MapObject *panel = child(0);
        if (panel->animation_frames[2] <= 0)
            break;
        show_frame(panel, 2, panel->animation_frames[2] - 1);
        return 0;
    }
    default:
        return 0;
    }
    state = STATE_PANEL_FOLDED;
    return 0;
}

// --- vehicles let through ----------------------------------------------------

int Building::tick_passage()
{
    return let_vehicles_through();
}

// An effect at its door as a vehicle goes through, unless it has a door that
// moves. An entry's that isn't there: the one it's a variant of
__forceinline void Building::flash_door(int index)
{
    int entry = (values()->effect_entry & 0xffff0000) + index;
    if (!g_parameters.values(entry))
        entry = values()->effect_entry;
    GroundMark *effect = make_effect(entry);
    effect->set_seen_by(leaving_vehicle->players_seeing() | players_seeing());
    Position position(0, 0, 0);
    BYTE directions[3] = { 0, 0, 0 };
    int direction;
    place_and_facing(&position, &direction);
    directions[0] = direction;
    effect->place_at(&position, directions, 1);
    effect->mark_cell();
    effect->give_up();
}

int Building::let_vehicles_through()
{
    switch (state) {
    case STATE_DOOR_OPENS: {
        if (building_kind == BUILDING_TUNNEL_ENTRANCE) {
            if (position.layer() == 0) {
                if (mesh->frames(2) > 1 && animation_frames[2] > 0) {
                    set_frame(2, animation_frames[2] - 1);
                    return 0;
                }
            } else if (linked_building && linked_building->mesh->frames(2) > 1
                       && linked_building->animation_frames[2] < linked_building->mesh->frames(2) - 1) {
                linked_building->set_frame(2, linked_building->animation_frames[2] + 1);
                return 0;
            }
        }
        int frame = animation_frames[1];
        if (frame == 0)
            make_sounds_once(2);
        if (frame < mesh->frames(1) - 1)
            set_frame(1, frame + 1);
        else if (leaving_vehicle)
            state = STATE_DOOR_IS_OPEN;
        break;
    }
    case STATE_DOOR_IS_OPEN:
        if (leaving_vehicle) {
            Position to(0, 0, 0);
            int other;
            place_outside_door(&to, &other);
            state = STATE_VEHICLE_LEAVES;
            leaving_vehicle->send_on_from_building(this, &to);
        } else {
            state = STATE_IDLE;
        }
        break;
    case STATE_DOOR_CLOSES: {
        int frame = animation_frames[1];
        if (frame == mesh->frames(1) - 1)
            make_sounds_once(4);
        if (frame == 0)
            state = leaving_vehicle ? STATE_VEHICLE_IS_IN : STATE_IDLE;
        else
            set_frame(1, frame - 1);
        break;
    }
    case STATE_VEHICLE_ARRIVES: {
        if (!leaving_vehicle) {
            state = STATE_IDLE;
            break;
        }
        Position from(0, 0, 0);
        BYTE directions[3] = { 0, 0, 0 };
        int direction;
        place_and_facing(&from, &direction);
        directions[0] = direction;
        leaving_vehicle->put_at_door(&from, directions, 0);
        leaving_vehicle->set_seen_by(leaving_vehicle->players_seeing() | players_seeing());
        leaving_vehicle->look_around_called();
        if (mesh->frames(1) > 1) {
            animation_frames[1] = 0;
            state = STATE_DOOR_OPENS;
        } else {
            if (values()->effect_entry != -1)
                flash_door(1);
            state = STATE_DOOR_IS_OPEN;
        }
        break;
    }
    case STATE_VEHICLE_IS_IN:
        if (linked_building && linked_building->flags & 2) {
            if (!leaving_vehicle) {
                state = STATE_IDLE;
                break;
            }
            if (!linked_building->is_on)
                break;
            if (mesh->frames(1) <= 1 && values()->effect_entry != -1)
                flash_door(0);
            leaving_vehicle->leave_map(1);
            int sent = exit_target_to_send;
            Building *other = linked_building;
            hold(other->leaving_vehicle, leaving_vehicle);
            other->exit_target_to_send = sent;
            other->state = STATE_VEHICLE_ARRIVES;
            clear(leaving_vehicle, g_null_object_building);
            exit_target_to_send = 0;
            has_passing_vehicle = 0;
            state = STATE_IDLE;
            mark_exit_tiles();
        } else {
            has_passing_vehicle = 0;
            clear(linked_building, g_null_object_building);
            state = STATE_DOOR_IS_OPEN;
        }
        break;
    }
    return 0;
}

// --- one being put up or taken down ------------------------------------------

// What it's worth now, by its hit points
static __forceinline unsigned by_hit_points(CActive *const &held, unsigned money)
{
    if (held->max_hp() > 0) {
        CActive *unit = held;
        money = unit->GetHP() * money / unit->max_hp();
    }
    return money / 100;
}

static __forceinline unsigned worth_now(CActive *const &held, const DWORD *cost)
{
    unsigned money = held->get_recycle_percent() * *cost;
    return by_hit_points(held, money);
}

// A vehicle's, whose cost is added up from its parts after the share is asked
static __forceinline unsigned worth_now(CActive *const &held)
{
    CActive *vehicle = held;
    unsigned share = vehicle->get_recycle_percent();
    return by_hit_points(held, share * unit_cost(vehicle));
}

__forceinline void Building::take_off_map()
{
    if (raised_building && raised_building->flags & 4) {
        raised_building->be_destroyed();
        raised_building->leave_map(0);
    }
}

__forceinline void Building::turn_work()
{
    if (++animation_frames[3] >= mesh->frames(3))
        animation_frames[3] = 0;
}

void Building::own_set_planned(CountedObject *object, const Position *position,
                               int direction, int levels_ground, int second)
{
    Building *building = (Building *)object;
    hold(raised_building, (MapObject *)object);
    state_ticks = raising_ticks = building->values()->build_ticks;
    raised_position.copy(*position);
    raised_direction = direction;
    this->levels_ground = levels_ground;
    if (values()->sides.bits_0) {
        state = STATE_COPULA_OPENS;
        animation_frames[2] = 0;
        if (values()->sides.bits_0 & 2)
            set_frame(1, 0);
        make_sounds_once(2);
    } else {
        begin_sounds(0x20);
        state = STATE_RAISES;
    }
    set_money(building->values()->cost);
    if (!second && IS_A(building, OBJECT_BUILDING)
        && building->building_kind == BUILDING_TUNNEL_ENTRANCE) {
        // the other end of a way under ground, on the other layer
        is_paired = 1;
        building->is_paired = 1;
        Position place(position->x, position->y, position->z == 0);
        int entry = building->entry_id & 0xffff0000;
        if (place.z)
            entry++;
        Building *other = (Building *)make_map_object(entry, player_part(), 1);
        let_go(building->linked_building);
        building->linked_building = other;
        hold(other->linked_building, building);
        other = (Building *)make_map_object(building->linked_building->values()->base_entry,
                                            player_part(), 1);
        let_go(linked_building);
        linked_building = other;
        hold(other->linked_building, this);
        linked_building->set_planned(building->linked_building, &place, direction,
                                     levels_ground, 1);
    }
}

// The ground under it a step nearer its height
static __forceinline int ground(int layer, int x, int y)
{
    return layer == 0 ? g_ground_height[y][x] : 0x800;
}

static __forceinline void set_ground(int layer, int x, int y, int height)
{
    g_ground_height[y][x] = height;
    tell_map(2, x, y, 0);
    if (!(g_tiles[y][x] >> (layer * 3 + 12) & 7)
        && (layer || (g_tiles[y][x] & 15) != 5))
        g_heights_reached[layer][y][x] = height;
}

static __forceinline int ground_kind(DWORD cell, int layer)
{
    return layer == 0 ? cell & 15 : cell >> (layer + 18) & 1 ? 0 : 15;
}

__forceinline void Building::level_ground()
{
    player_part()->get_level();
    int layer = position.layer();
    for (int y = levelled_area.top; y <= levelled_area.bottom; y++)
        for (int x = levelled_area.left; x <= levelled_area.right; x++) {
            if (raised_building && IS_A(raised_building, OBJECT_BUILDING)
                && ((Building *)raised_building)->building_kind == BUILDING_WATER_BASE
                && g_water_kinds & 1 << ground_kind(g_tiles[y][x], layer))
                continue;
            int now = ground(layer, x, y);
            int height = levelled_height;
            if (now != height) {
                if (size_of(now - height) >= (int)raising_step)
                    height = height < now ? now - (int)raising_step : now + (int)raising_step;
                set_ground(layer, x, y, height);
            }
        }
}

int Building::raise_further()
{
    if (state_ticks <= 0)
        return 1;
    if (ticks_to_payment-- <= 0) {
        int reason;
        Building *building = (Building *)raised_building;
        if (!IS_A(building, OBJECT_BUILDING))
            reason = 7;
        else if (building->building_kind == BUILDING_GENERATOR
            || building->building_kind == BUILDING_SOLAR_BATTERY
            || building->building_kind == BUILDING_SILO
            || building->building_kind == BUILDING_PLASMA_CANNON)
            reason = 9;
        else
            reason = building->building_kind == BUILDING_LASER_WALL ? 7 : 5;
        ticks_to_payment = 20;
        if (money_so_far < money_in_all) {
            int amount = money_step;
            if (money_so_far + amount > money_in_all)
                amount = money_in_all - money_so_far;
            if (!pay(amount, reason))
                return 0;
            if (state_ticks < ticks_to_payment - 1 && !pay(money_in_all - money_so_far, reason))
                return 0;
        } else {
            payment_failed = 0;
        }
    } else if (payment_failed) {
        return 0;
    }
    if (levels_ground)
        level_ground();
    state_ticks--;
    if (values()->sides.bits_0 & 2) {
        int frame = 0;
        if (raising_ticks > 0)
            frame = (mesh->frames(2) - 1) * (raising_ticks - state_ticks) / raising_ticks;
        set_frame(2, frame);
    }
    if (state_ticks > 0)
        return 0;
    if (money_so_far < money_in_all) {
        state_ticks = 0;
        return 0;
    }
    if (values()->sides.bits_0) {
        state = STATE_PUTS_DOWN_RAISED;
        set_footprint_tiles(0, -1, -1, -1, -1);
        if (IS_A(raised_building, OBJECT_BUILDING)) {
            Building *building = (Building *)raised_building;
            building->building_kind = BUILDING_UNDER_COPULA;
            building->choose_tick_function();
            building->set_changed();
            ((Building *)raised_building)->levelled_height = position.z;
        }
        ((Building *)raised_building)->set_seen_by(players_seeing());
        if (values()->sides.bits_0 & 2 && hit_points < max_hit_points && max_hit_points)
            ((Building *)raised_building)
                ->set_hp(raised_building->max_hp() * hit_points / max_hit_points);
        raised_building->put_at_tile(raised_position.x, raised_position.y, position.layer(), raised_direction,
                                     1);
        if (values()->sides.bits_0 & 2)
            ((Building *)raised_building)->cover = cover;
        state = STATE_COPULA_CLOSES;
        set_frame(2, values()->door_open_frame);
        set_frame(3, 0);
        end_sounds(0x20);
        make_sounds_once(4);
        return 1;
    }
    references++;
    {
        Held<Building> built((Building *)raised_building);
        leave_map(0);
        built.object->set_seen_by(players_seeing());
        if (IS_A(built.object, OBJECT_BUILDING))
            built.object->levelled_height = position.z;
        built.object->put_at_tile(raised_position.x, raised_position.y, position.layer(),
                                  raised_direction, 1);
        clear(raised_building, g_null_object_building);
    }
    give_up();
    return 1;
}

int Building::tick_copula()
{
    switch (state) {
    case STATE_COPULA_OPENS:
        if (values()->sides.bits_0 & 1) {
            int frame = animation_frames[2] + 1;
            if (frame == 6)
                make_far_side_panels();
            if (frame == values()->door_open_frame - 5)
                make_near_side_panels();
            if (frame >= values()->door_open_frame) {
                if (raising_ticks == -1) {
                    state_ticks = 0x28;
                    state = STATE_TAKES_DOWN;
                } else {
                    state = STATE_RAISES;
                }
                begin_sounds(0x20);
            }
            set_frame(2, frame);
        } else {
            int frame = animation_frames[1] + 1;
            if (frame == 1 && raising_ticks != -1)
                mark_footprint(position.tile_x(), position.tile_y(), 0, heading);
            if (frame < mesh->frames(1)) {
                set_frame(1, frame);
            } else {
                if (raising_ticks == -1) {
                    take_off_map();
                    state_ticks = 0x28;
                    state = STATE_TAKES_DOWN;
                } else {
                    state = STATE_RAISES;
                }
                begin_sounds(0x20);
                set_frame(3, 0);
            }
        }
        break;
    case STATE_RAISES:
        if (values()->sides.bits_0 & 2)
            turn_work();
        raise_further();
        break;
    case STATE_TAKES_DOWN:
        if (values()->sides.bits_0 & 2) {
            turn_work();
            if (animation_frames[2] > 0) {
                set_frame(2, animation_frames[2] - 1);
                break;
            }
            take_off_map();
            set_frame(3, 0);
        } else {
            if (state_ticks-- > 0)
                break;
            take_off_map();
            set_frame(2, values()->door_open_frame);
            set_frame(3, 0);
        }
        end_sounds(0x20);
        make_sounds_once(4);
        state = STATE_COPULA_CLOSES;
        break;
    case STATE_COPULA_CLOSES:
        if (values()->sides.bits_0 & 1) {
            int frame = animation_frames[2] + 1;
            if (frame < mesh->frames(2)) {
                set_frame(2, frame);
                break;
            }
        } else {
            int frame = animation_frames[1] - 1;
            if (frame >= 0) {
                set_frame(1, frame);
                break;
            }
        }
        if (raising_ticks != -1) {
            references++;
            Held<Building> built((Building *)raised_building);
            leave_map(0);
            if (built.object && built.object->flags & 2
                && IS_A(built.object, OBJECT_BUILDING)) {
                built.object->building_kind = built.object->values()->kind;
                built.object->choose_tick_function();
                built.object->set_changed();
                if (built.object->flags & 2)
                    built.object->start_working();
            }
            give_up();
        } else {
            if (raised_building) {
                unsigned money = worth_now((CActive *&)raised_building,
                                           &((CActive *)raised_building)->entry_values[4]);
                player_part()->find_money(money);
            }
            clear(raised_building, g_null_object_building);
            leave_map(0);
        }
        break;
    }
    return 0;
}

int Building::tick_space_station()
{
    switch (state) {
    case STATE_SHOOTS: {
        int frame = animation_frames[1] + 1;
        if (frame >= mesh->frames(1)) {
            money_transport->fly_off();
            clear(money_transport, g_null_object_building);
            make_sounds_once(1);
            if (values()->effect_entry != -1) {
                GroundMark *effect = new_effect();
                effect->make_from_entry(values()->effect_entry);
                effect->set_seen_by(players_seeing());
                Position point(0, 0, 0);
                Position position(0, 0, 0);
                BYTE directions[3] = { 0, 0x40, 0 };
                mesh->point_of_slot(POINT_LOADING, heading, &point);
                point.z = 0;
                position.x = this->position.x + point.x;
                position.y = this->position.y + point.y;
                position.z = this->position.z + point.z;
                effect->place_at(&position, directions, 1);
                effect->mark_cell();
                effect->give_up();
            }
            state = STATE_STAYS_OPEN;
            state_ticks = 0x32;
        } else {
            set_frame(1, frame);
        }
        break;
    }
    case STATE_STAYS_OPEN:
        if (--state_ticks <= 0)
            state = STATE_SHUTS;
        break;
    case STATE_SHUTS: {
        int frame = animation_frames[1] - 1;
        if (frame < 0)
            state = STATE_IDLE;
        else
            set_frame(1, frame);
        break;
    }
    case STATE_LOAD_COMES_UP: {
        int frame = animation_frames[1] + 1;
        if (frame >= mesh->frames(1))
            state = STATE_IDLE;
        else
            set_frame(1, frame);
        break;
    }
    case STATE_LOAD_GOES_DOWN: {
        int frame = animation_frames[1] - 1;
        if (frame < 0)
            state = STATE_IDLE;
        else
            set_frame(1, frame);
        break;
    }
    }
    return 0;
}

// --- vehicles recycled -------------------------------------------------------

// Whether an object is a vehicle that flies, has come down and is to be
// recycled
static __forceinline int is_to_recycle(CountedObject *object)
{
    if (!object || !IS_A(object, OBJECT_VEHICLE))
        return 0;
    Vehicle *vehicle = (Vehicle *)object;
    return vehicle->is_wall() && vehicle->is_down()
        && ((vehicle->entry_values[38] & 7) != 2 || vehicle->rotor_speed / 6 == 0)
        && vehicle->flags & 0x2000000;
}

int Building::tick_recycle_center()
{
    switch (state) {
    case STATE_IDLE: {
        Position to(0, 0, 0);
        Held<Vehicle> vehicle(0, 0);
        int other;
        place_outside_door(&to, &other);
        standing_vehicle_on(to.tile_x(), to.tile_y(), to.layer(), (CountedObject **)&vehicle.object);
        if (is_to_recycle(vehicle.object)) {
            flags |= 0x2000000;
            state_ticks = mesh->frames(1);
            set_frame(1, 0);
            state = STATE_DOOR_OPENS;
        }
        break;
    }
    case STATE_WORKING:
        if (ticks_to_payment-- <= 0) {
            ticks_to_payment = 20;
            if (money_so_far < money_in_all) {
                int amount = money_step;
                if (money_so_far + amount > money_in_all)
                    amount = money_in_all - money_so_far;
                player_part()->find_money(amount);
                money_so_far += amount;
                if (state_ticks < ticks_to_payment - 1) {
                    amount = money_in_all - money_so_far;
                    player_part()->find_money(amount);
                    money_so_far += amount;
                }
            }
        }
        if (--state_ticks <= 0 && money_so_far >= money_in_all) {
            state = STATE_IDLE;
            state_ticks = 0;
        }
        break;
    case STATE_DOOR_OPENS: {
        int frame = animation_frames[1];
        if (frame == 0)
            make_sounds_once(2);
        if (frame < mesh->frames(1) - 1) {
            set_frame(1, frame + 1);
        } else if (flags & 0x2000000) {
            flags &= ~0x2000000;
            Position to(0, 0, 0);
            Held<Vehicle> vehicle(0, 0);
            int other;
            place_outside_door(&to, &other);
            standing_vehicle_on(to.tile_x(), to.tile_y(), to.layer(),
                                (CountedObject **)&vehicle.object);
            if (is_to_recycle(vehicle.object)) {
                hold(leaving_vehicle, (CActive *)vehicle.object);
                vehicle.object->leave_map(0);
                vehicle.object->start_rotor_at_once();
                vehicle.object->heading -= mesh->slot(9).direction + heading;
                mount_object(leaving_vehicle, vehicle.object->entry_values[20] == 2);
            }
            state_ticks = mesh->frames(1);
            state = STATE_DOOR_CLOSES;
        }
        break;
    }
    case STATE_DOOR_CLOSES: {
        int frame = animation_frames[1];
        if (frame == mesh->frames(1) - 1)
            make_sounds_once(4);
        if (frame == 0) {
            state = leaving_vehicle ? STATE_VEHICLE_IS_IN : STATE_IDLE;
            break;
        }
        if (mounted_object(0))
            ((Vehicle *)mounted_object(0))->tick_rotor();
        else if (mounted_object(1))
            ((Vehicle *)mounted_object(1))->tick_rotor();
        set_frame(1, frame - 1);
        break;
    }
    case STATE_VEHICLE_IS_IN:
        if (!leaving_vehicle) {
            state_ticks = mesh->frames(1);
            state = STATE_DOOR_CLOSES;
#ifdef PORT                                 // the original goes on with no vehicle, and crashes
            break;
#endif
        }
        if (mesh->frames(1) <= 1 && values()->effect_entry != -1)
            flash_door(0);
        state_ticks = values()->loading_ticks;
        player_part();
        set_money(worth_now(leaving_vehicle));
        if (leaving_vehicle->flags & 4)
            leaving_vehicle->leave_map(0);
        else if (mounted_object(0))
            unmount_object(0);
        else if (mounted_object(1))
            unmount_object(1);
        clear(leaving_vehicle, g_null_object_building);
        mark_exit_tiles();
        state = STATE_WORKING;
        break;
    }
    return 0;
}
