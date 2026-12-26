// What a building (Building, src/building.h) does with a command it's
// given: the scripts', the panel's, another player's.
#include <windows.h>
#include "building.h"
#include "buildingstate.h"
#include "command.h"
#include "level.h"
#include "player.h"
#include "weapon.h"
#include "state.h"
#include "mesh.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "objectkind.h"

// The slot's own, for what no class of units knows: 0
extern "C" int __stdcall FUN_00478fe0(UnitCommand *command);

static __forceinline int has_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// Its player's level
static __forceinline Level *level_of(Building *building)
{
    return building->player_part()->get_level();
}

// The weather it makes sent to a tile: which of them, 0 to 5
static __forceinline void send_weather(Building *building, BYTE x, BYTE y, int which)
{
    building->weather_order[0] = x;
    building->weather_order[1] = y;
    building->weather_order[2] = which;
    building->state_ticks = 0;
    building->state = STATE_WEATHER_STARTS;
    if (building->mesh->frames(2) > 0)
        building->animation_frames[2] = 0;
    building->set_changed();
}

// Its lights: the next way, or the one given
static __forceinline void set_lights(Building *building, UnitCommand *command)
{
    if (command->parameters[0] == 0xff)
        building->set_light_mode((building->light_mode + 1) % 3);
    else
        building->set_light_mode(command->parameters[0]);
    if ((!building->is_to_be_on || !building->is_on) && building->lights_on)
        building->set_lights(0);
    building->set_changed();
}

// What only some kinds have: rockets and plasma, at a point
static __forceinline void super_attack(Building *building, UnitCommand *command)
{
    if (building->building_kind == BUILDING_BALLISTIC_CONTROL
        || building->building_kind == BUILDING_PLASMA_CONTROL
        || building->building_kind == BUILDING_SILO
        || building->building_kind == BUILDING_PLASMA_CANNON)
        building->shoot_at_tile(command->parameters[0], command->parameters[1],
            command->parameters[2]);
}

// Where what it makes goes, or what's let out
static __forceinline void set_assembly_point(Building *building, UnitCommand *command)
{
    if (building->building_kind == BUILDING_FACTORY
        || building->building_kind == BUILDING_FACTORY_LC
        || building->building_kind == BUILDING_BASE
        || building->building_kind == BUILDING_WATER_BASE
        || building->building_kind == BUILDING_SUPPLY_CENTER
        || building->building_kind == BUILDING_TRANSPORT_CENTER
        || building->building_kind == BUILDING_TUNNEL_ENTRANCE
        || building->building_kind == BUILDING_TELEPORT) {
        BYTE y = command->parameters[1];
        BYTE layer = command->parameters[2];
        building->exit_target.x = command->parameters[0];
        building->exit_target.y = y;
        building->exit_target.z = layer;
    }
}

static __forceinline void set_suppliers_response(Building *building, UnitCommand *command)
{
    if (building->building_kind == BUILDING_SUPPLY_CENTER) {
        if (command->parameters[0] == 0xff)
            building->suppliers_response = (building->suppliers_response + 1) % 3;
        else
            building->suppliers_response = 0;
    }
    building->set_changed();
}

static __forceinline void switch_transport_centre(Building *building)
{
    if (building->building_kind == BUILDING_TRANSPORT_CENTER
        && building->player_part()->choose_transport_centre(building, building->is_transport_centre_active
                                                            == 0))
        building->is_transport_centre_active = building->is_transport_centre_active == 0;
    building->set_changed();
}

// 0 off, 1 on, 0xff the other of the two
static __forceinline void turn_on_or_off(Building *building, UnitCommand *command)
{
    if (command->parameters[0] == 0xff) {
        if (building->is_to_be_on)
            building->switch_off();
        else
            building->switch_on();
    } else if (command->parameters[0] == 0) {
        if (building->is_to_be_on)
            building->switch_off();
    } else if (command->parameters[0] == 1) {
        if (!building->is_to_be_on)
            building->switch_on();
    }
    building->set_changed();
}

static __forceinline void set_repeat_production(Building *building, UnitCommand *command)
{
    if (building->building_kind == BUILDING_FACTORY
        || building->building_kind == BUILDING_FACTORY_LC
        || building->building_kind == BUILDING_BASE
        || building->building_kind == BUILDING_WATER_BASE) {
        if (command->parameters[0] == 0xff)
            building->production_mode = building->production_mode == 0;
        else
            building->production_mode = 0;
    }
    building->set_changed();
}

static __forceinline void remove_cloud(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_WEATHER_CONTROL)
        return;
    if (!level_of(building)->can_rain() && !level_of(building)->can_snow())
        return;
    if (!level_of(building)->is_bad_weather())
        return;
    if (building->state != STATE_WEATHER_READY)
        return;
    BYTE y = command->parameters[1];
    BYTE x = command->parameters[0];
    if (!level_of(building)->is_tile_in_effect(x, y))
        return;
    send_weather(building, x, y, 5);
}

static __forceinline void call_transporter(Building *building)
{
    if (building->building_kind != BUILDING_TRANSPORT_CENTER)
        return;
    if (building->is_transport_centre_active
        && building->player_part()->player->can_call_transport_to(building))
        building->player_part()->player->call_transport_to(building);
    building->set_changed();
}

static __forceinline void call_resource_transporter(Building *building)
{
    if (building->building_kind != BUILDING_RESOURCE_TRANSPORT_BASE
        && building->building_kind != BUILDING_MINE_TRANSPORT_LC)
        return;
    if (building->money + building->money_to_go > 0 && building->player_part()->can_send_money)
        building->player_part()->send_money_from(building);
    building->set_changed();
}

static __forceinline void stop_headquarters_ai(Building *building)
{
    if (building->building_kind != BUILDING_HEADQUARTERS)
        return;
    if (building->headquarters_ai != -1) {
        building->player_part()->set_ai_bit((BYTE)building->headquarters_ai, 0);
        building->headquarters_ai = -1;
    }
    building->set_changed();
}

// Each of its weapons, and what stands on them, at an object
static __forceinline void attack(Building *building, UnitCommand *command)
{
    for (int i = 0; i < 4; i++) {
        MapObject *part = building->child(i);
        if (!part)
            continue;
        if (has_kind(part, OBJECT_WEAPON))
            ((Weapon *)part)->fire_at_object(command->target_object, -1, -1);
        MapObject *upper = part->child(0);
        if (upper && has_kind(upper, OBJECT_WEAPON))
            ((Weapon *)upper)->fire_at_object(command->target_object, -1, -1);
    }
}

// The same at a point
static __forceinline void attack_point(Building *building, UnitCommand *command)
{
    for (int i = 0; i < 4; i++) {
        MapObject *part = building->child(i);
        if (!part)
            continue;
        if (has_kind(part, OBJECT_WEAPON))
            ((Weapon *)part)->fire_at_tile(command->parameters[0], command->parameters[1],
                                           command->parameters[2], 1, -1);
        MapObject *upper = part->child(0);
        if (upper && has_kind(upper, OBJECT_WEAPON))
            ((Weapon *)upper)->fire_at_tile(command->parameters[0], command->parameters[1],
                                            command->parameters[2], 1, -1);
    }
}

// Where what enters it comes out: another teleport
static __forceinline void set_teleport_destination(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_TELEPORT)
        return;
    if (!command->target_object || command->target_object == building)
        return;
    if (!has_kind(command->target_object, 0x10101))
        return;
    Building *other = (Building *)command->target_object;
    if (other->building_kind != BUILDING_TELEPORT)
        return;
    if (!((Building *)command->target_object)->player_part())
        return;
    if (!building->shares_with((Building *)command->target_object))
        return;
    building->link_and_mark_tile((Building *)command->target_object);
}

// Money put by to be sent to the base, and sent if it's a load
static __forceinline void put_money_by(Building *building)
{
    if (building->building_kind != BUILDING_RESOURCE_TRANSPORT_BASE
        && building->building_kind != BUILDING_MINE_TRANSPORT_LC)
        return;
    if (!building->player_part()->can_send_money)
        return;
    int amount;
    if (building->player_part()->money < 2000) {
        amount = building->player_part()->money;
        if (amount < 1)
            return;
    } else
        amount = 2000;
    building->player_part()->take_money(amount);
    if (!building->money)
        building->set_changed();
    building->money += amount;
    if (building->money_to_go + building->money < building->values()->money_per_transport)
        return;
    if (!building->player_part()->can_send_money)
        return;
    building->player_part()->send_money_from(building);
}

// The player's money paid into the space station, 5,000 at most at a time
static __forceinline void pay_space_station(Building *building)
{
    if (building->building_kind != BUILDING_SPACE_STATION)
        return;
    int amount;
    if (building->player_part()->money < 5000) {
        amount = building->player_part()->money;
        if (amount < 1)
            return;
    } else
        amount = 5000;
    building->player_part()->pay(amount, 14);
    building->money_to_go += amount;
    building->send_money();
}

// And taken out again
static __forceinline void take_from_space_station(Building *building)
{
    if (building->building_kind != BUILDING_SPACE_STATION)
        return;
    int amount = building->money_to_go - building->money_being_sent;
    if (amount < 1)
        return;
    if (amount > 5000)
        amount = 5000;
    building->player_part()->refund(amount, 14);
    building->money_to_go -= amount;
}

// Blowing itself up in 5 seconds, begun or stopped
static __forceinline void blow_up_or_stop(Building *building)
{
    if (building->building_flags & BUILDING_COLLAPSES)
        return;
    if (building->building_flags & BUILDING_DESTROYS_ITSELF) {
        building->ticks_to_destruction = 0x7fff;
        building->building_flags &= ~BUILDING_DESTROYS_ITSELF;
    } else {
        building->building_flags |= BUILDING_DESTROYS_ITSELF;
        building->ticks_to_destruction = (WORD)g_ticks_a_second * 5;
        building->building_flags &= ~BUILDING_IS_SOLD;
    }
    building->set_changed();
}

// Being sold in 5 seconds, begun or stopped
static __forceinline void sell_or_stop(Building *building)
{
    if (building->building_flags & BUILDING_COLLAPSES)
        return;
    if (building->building_flags & BUILDING_IS_SOLD) {
        building->ticks_to_destruction = 0x7fff;
        building->building_flags &= ~BUILDING_IS_SOLD;
    } else {
        building->building_flags |= BUILDING_IS_SOLD;
        building->ticks_to_destruction = (WORD)g_ticks_a_second * 5;
        building->building_flags &= ~BUILDING_DESTROYS_ITSELF;
    }
    building->set_changed();
}

// What a weather control can do, each once it has waited long enough
// (STATE_WEATHER_CHARGES) or is ready (STATE_WEATHER_READY)
static __forceinline void make_rain(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_WEATHER_CONTROL || !level_of(building)->can_rain())
        return;
    if (building->state != STATE_WEATHER_CHARGES && building->state != STATE_WEATHER_READY)
        return;
    if (building->state_ticks < 9000)
        return;
    send_weather(building, command->parameters[0], command->parameters[1], 0);
}

static __forceinline void make_snow(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_WEATHER_CONTROL || !level_of(building)->can_snow())
        return;
    if (building->state != STATE_WEATHER_CHARGES && building->state != STATE_WEATHER_READY)
        return;
    if (building->state_ticks < 9000)
        return;
    send_weather(building, command->parameters[0], command->parameters[1], 1);
}

static __forceinline void make_storm(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_WEATHER_CONTROL || !level_of(building)->can_rain())
        return;
    if (!level_of(building)->can_rain())
        return;
    if (building->state != STATE_WEATHER_READY)
        return;
    send_weather(building, command->parameters[0], command->parameters[1], 2);
}

static __forceinline void make_meteors(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_WEATHER_CONTROL || !level_of(building)->can_rain_meteors())
        return;
    if (building->state != STATE_WEATHER_READY)
        return;
    send_weather(building, command->parameters[0], command->parameters[1], 3);
}

static __forceinline void make_wind(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_WEATHER_CONTROL || !level_of(building)->can_have_wind())
        return;
    if (building->state != STATE_WEATHER_CHARGES && building->state != STATE_WEATHER_READY)
        return;
    if (building->state_ticks < 9000)
        return;
    send_weather(building, command->parameters[0], command->parameters[1], 4);
}

// A laser wall led on to another
static __forceinline void join_laser_wall(Building *building, UnitCommand *command)
{
    if (building->building_kind != BUILDING_LASER_WALL)
        return;
    if (!command->target_object || command->target_object == building)
        return;
    if (!has_kind(command->target_object, 0x10101))
        return;
    Building *other = (Building *)command->target_object;
    if (other->building_kind != BUILDING_LASER_WALL)
        return;
    if (!building->shares_with((Building *)command->target_object))
        return;
    if (!(command->target_object->flags & 2))
        return;
    building->toggle_join((Building *)command->target_object);
}

// Slot 377
int Building::own_give_command(UnitCommand *command)
{
    if (!(flags & 2) || !(flags & 4))
        return 0;
    switch (command->type) {
    case COMMAND_ATTACK:
        attack(this, command);
        return 1;
    case COMMAND_ATTACK_ON_POINT:
        attack_point(this, command);
        return 1;
    case COMMAND_SEND_SUPPLY_REQUEST:
        ask_for_supply();
        return 1;
    case COMMAND_SET_LIGHTS:
        ::set_lights(this, command);
        return 1;
    case 0x39:
        set_weapons_seek_targets(command->parameters[0]);
        set_changed();
        return 1;
    case COMMAND_BUILDING_SUPER_ATTACK:
        super_attack(this, command);
        return 1;
    case COMMAND_BUILDING_ADD_PART:
        if (values()->carried_building_entry == -1)
            return 1;
        add_carried_building(command->parameters[0], command->parameters[1], command->parameters[3]);
        set_changed();
        return 1;
    case COMMAND_SET_TELEPORT_DESTINATION:
        set_teleport_destination(this, command);
        return 1;
    case COMMAND_SET_ASSEMBLY_POINT:
        set_assembly_point(this, command);
        return 1;
    case COMMAND_SET_SUPPLIERS_RESPONSE:
        set_suppliers_response(this, command);
        return 1;
    case COMMAND_TRANSPORT_CENTER_ACTIVE:
        switch_transport_centre(this);
        return 1;
    case COMMAND_GET_MONEY_TO_TRANSPORT_BASE:
        put_money_by(this);
        return 1;
    case COMMAND_GET_MONEY_TO_SPACE_STATION:
        pay_space_station(this);
        return 1;
    case COMMAND_PUT_MONEY_FROM_SPACE_STATION:
        take_from_space_station(this);
        return 1;
    case COMMAND_UPGRADE_ALL_WEAPONS:
        improve_weapons();
        return 1;
    case COMMAND_BUILDING_TURN_ON_OFF:
        turn_on_or_off(this, command);
        return 1;
    case COMMAND_BUILDING_AUTODESTRUCTION:
        blow_up_or_stop(this);
        return 1;
    case COMMAND_SELL_BUILDING:
        sell_or_stop(this);
        return 1;
    case COMMAND_SET_REPEAT_PRODUCTION_MODE:
        set_repeat_production(this, command);
        return 1;
    case COMMAND_PRODUCE:
        if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
            || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE)
            change_production_queue(command->parameter, command->parameters[0]);
        return 1;
    case COMMAND_CREATE_RAIN:
        make_rain(this, command);
        return 1;
    case COMMAND_CREATE_SNOW:
        make_snow(this, command);
        return 1;
    case COMMAND_CREATE_RAIN_STORM:
        make_storm(this, command);
        return 1;
    case COMMAND_CREATE_METEOR_RAIN:
        make_meteors(this, command);
        return 1;
    case COMMAND_CREATE_WIND:
        make_wind(this, command);
        return 1;
    case COMMAND_REMOVE_CLOUD:
        remove_cloud(this, command);
        return 1;
    case 0x135:
        join_laser_wall(this, command);
        return 1;
    case COMMAND_CALL_TRANSPORTER:
        call_transporter(this);
        return 1;
    case COMMAND_CALL_RESOURCE_TRANSPORTER:
        call_resource_transporter(this);
        return 1;
    case COMMAND_HEADQUARTERS_AI:
        if (building_kind != BUILDING_HEADQUARTERS)
            return 1;
        start_headquarters_ai(command->parameters[0]);
        set_changed();
        return 1;
    case COMMAND_HEADQUARTERS_AI_STOP:
        stop_headquarters_ai(this);
        return 1;
    case COMMAND_SPY_PLAYER_0:
    case 0x13b:
    case 0x13c:
    case 0x13d:
    case 0x13e:
    case 0x13f:
    case 0x140:
    case 0x141:
    case 0x142:
    case 0x143:
    case 0x144:
    case 0x145:
    case 0x146:
    case 0x147:
    case 0x148:
    case 0x149:
        if (building_kind != BUILDING_HEADQUARTERS)
            return 1;
        player_part()->buy_sight_of(command->type - COMMAND_SPY_PLAYER_0);
        set_changed();
        return 1;
    default:
        return ::FUN_00478fe0(command);
    }
}
