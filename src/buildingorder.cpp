// What a building (Building, src/building.h) does with a command it's
// given: the scripts', the panel's, another player's.
#include <windows.h>
#include "building.h"
#include "command.h"
#include "level.h"
#include "player.h"
#include "weapon.h"
#include "state.h"
#include "mesh.h"
#include "buildingkind.h"
#include "commandnumbers.h"

// The slot's own, for what no class of units knows: 0
extern "C" int __stdcall FUN_005463a0(UnitCommand *command);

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
    building->field_2ec[0] = x;
    building->field_2ec[1] = y;
    building->field_2ec[2] = which;
    building->state_ticks = 0;
    building->state = 0x27;
    if (building->mesh->frames(2) > 0)
        building->animation_frames[2] = 0;
    building->set_changed();
}

// Slot 377
int Building::FUN_00424100(UnitCommand *command)
{
    if (!(flags & 2) || !(flags & 4))
        return 0;
    switch (command->type) {
    case COMMAND_ATTACK: {
        for (int i = 0; i < 4; i++) {
            MapObject *part = child(i);
            if (!part)
                continue;
            if (has_kind(part, 0x102))
                ((Weapon *)part)->FUN_0044e970(command->target_object, -1, -1);
            MapObject *upper = part->child(0);
            if (upper && has_kind(upper, 0x102))
                ((Weapon *)upper)->FUN_0044e970(command->target_object, -1, -1);
        }
        return 1;
    }
    case COMMAND_ATTACK_ON_POINT: {
        for (int i = 0; i < 4; i++) {
            MapObject *part = child(i);
            if (!part)
                continue;
            if (has_kind(part, 0x102))
                ((Weapon *)part)->FUN_0044ea00(command->parameters[0], command->parameters[1],
                                               command->parameters[2], 1, -1);
            MapObject *upper = part->child(0);
            if (upper && has_kind(upper, 0x102))
                ((Weapon *)upper)->FUN_0044ea00(command->parameters[0], command->parameters[1],
                                                command->parameters[2], 1, -1);
        }
        return 1;
    }
    case COMMAND_SEND_SUPPLY_REQUEST:
        FUN_004a7da0_s118();
        return 1;
    case COMMAND_SET_LIGHTS:
        // Its lights: the next way, or the one given
        if (command->parameters[0] == 0xff)
            FUN_00410bf0((field_c6 + 1) % 3);
        else
            FUN_00410bf0(command->parameters[0]);
        if ((!is_to_be_on || !is_on) && lights_on)
            FUN_00477de0(0);
        set_changed();
        return 1;
    case 0x39:
        LS_004353d0(command->parameters[0]);
        set_changed();
        return 1;
    case COMMAND_BUILDING_SUPER_ATTACK:
        if (building_kind == BUILDING_BALLISTIC_CONTROL || building_kind == BUILDING_PLASMA_CONTROL
            || building_kind == BUILDING_SILO || building_kind == BUILDING_PLASMA_CANNON)
            FUN_0042f0c0(command->parameters[0], command->parameters[1], command->parameters[2]);
        return 1;
    case COMMAND_BUILDING_ADD_PART:
        if (values()->field_dc == -1)
            return 1;
        FUN_0041df00(command->parameters[0], command->parameters[1], command->parameters[3]);
        set_changed();
        return 1;
    case COMMAND_SET_TELEPORT_DESTINATION: {
        if (building_kind != BUILDING_TELEPORT)
            return 1;
        if (!command->target_object || command->target_object == this)
            return 1;
        if (!has_kind(command->target_object, 0x10101))
            return 1;
        Building *other = (Building *)command->target_object;
        if (other->building_kind != BUILDING_TELEPORT)
            return 1;
        if (!((Building *)command->target_object)->player_part())
            return 1;
        if (!shares_with((Building *)command->target_object))
            return 1;
        FUN_00430ba0((Building *)command->target_object);
        return 1;
    }
    case COMMAND_SET_ASSEMBLY_POINT:
        if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
            || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE
            || building_kind == BUILDING_SUPPLY_CENTER
            || building_kind == BUILDING_TRANSPORT_CENTER
            || building_kind == BUILDING_TUNNEL_ENTRANCE || building_kind == BUILDING_TELEPORT) {
            BYTE y = command->parameters[1];
            BYTE layer = command->parameters[2];
            field_1d8.x = command->parameters[0];
            field_1d8.y = y;
            field_1d8.z = layer;
        }
        return 1;
    case COMMAND_SET_SUPPLIERS_RESPONSE:
        if (building_kind == BUILDING_SUPPLY_CENTER) {
            if (command->parameters[0] == 0xff)
                field_2a0 = (field_2a0 + 1) % 3;
            else
                field_2a0 = 0;
        }
        set_changed();
        return 1;
    case COMMAND_TRANSPORT_CENTER_ACTIVE:
        if (building_kind == BUILDING_TRANSPORT_CENTER
            && player_part()->FUN_004cf3e0(this, field_2e8 == 0))
            field_2e8 = field_2e8 == 0;
        set_changed();
        return 1;
    case COMMAND_GET_MONEY_TO_TRANSPORT_BASE: {
        // Money put by to be sent to the base
        if (building_kind != BUILDING_RESOURCE_TRANSPORT_BASE
            && building_kind != BUILDING_MINE_TRANSPORT_LC)
            return 1;
        if (!player_part()->field_124)
            return 1;
        int amount;
        if (player_part()->money < 2000) {
            amount = player_part()->money;
            if (amount < 1)
                return 1;
        } else
            amount = 2000;
        player_part()->FUN_004c9150(amount);
        if (!money)
            set_changed();
        money += amount;
        if (money_to_go + money < values()->field_108)
            return 1;
        if (!player_part()->field_124)
            return 1;
        player_part()->FUN_004ce220(this);
        return 1;
    }
    case COMMAND_GET_MONEY_TO_SPACE_STATION: {
        if (building_kind != BUILDING_SPACE_STATION)
            return 1;
        int amount;
        if (player_part()->money < 5000) {
            amount = player_part()->money;
            if (amount < 1)
                return 1;
        } else
            amount = 5000;
        player_part()->pay(amount, 14);
        money_to_go += amount;
        FUN_00423f50();
        return 1;
    }
    case COMMAND_PUT_MONEY_FROM_SPACE_STATION: {
        if (building_kind != BUILDING_SPACE_STATION)
            return 1;
        int amount = money_to_go - field_28c;
        if (amount < 1)
            return 1;
        if (amount > 5000)
            amount = 5000;
        player_part()->FUN_004c90d0(amount, 14);
        money_to_go -= amount;
        return 1;
    }
    case COMMAND_UPGRADE_ALL_WEAPONS:
        FUN_004113b0();
        return 1;
    case COMMAND_BUILDING_TURN_ON_OFF:
        if (command->parameters[0] == 0xff) {
            if (is_to_be_on)
                switch_off();
            else
                FUN_0041d550();
        } else if (command->parameters[0] == 0) {
            if (is_to_be_on)
                switch_off();
        } else if (command->parameters[0] == 1) {
            if (!is_to_be_on)
                FUN_0041d550();
        }
        set_changed();
        return 1;
    case COMMAND_BUILDING_AUTODESTRUCTION:
        // Blowing itself up, begun or stopped
        if (building_flags & 4)
            return 1;
        if (building_flags & 1) {
            field_122 = 0x7fff;
            building_flags &= ~1;
        } else {
            building_flags |= 1;
            field_122 = (WORD)g_ticks_a_second * 5;
            building_flags &= ~8;
        }
        set_changed();
        return 1;
    case COMMAND_SELL_BUILDING:
        // And being sold
        if (building_flags & 4)
            return 1;
        if (building_flags & 8) {
            field_122 = 0x7fff;
            building_flags &= ~8;
        } else {
            building_flags |= 8;
            field_122 = (WORD)g_ticks_a_second * 5;
            building_flags &= ~1;
        }
        set_changed();
        return 1;
    case COMMAND_SET_REPEAT_PRODUCTION_MODE:
        if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
            || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE) {
            if (command->parameters[0] == 0xff)
                field_1cc = field_1cc == 0;
            else
                field_1cc = 0;
        }
        set_changed();
        return 1;
    case COMMAND_PRODUCE:
        if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
            || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE)
            FUN_0042ea30(command->field_18, command->parameters[0]);
        return 1;
    case COMMAND_CREATE_RAIN:
        if (building_kind != BUILDING_WEATHER_CONTROL || !level_of(this)->FUN_00568160())
            return 1;
        if (state != 0x25 && state != 0x26)
            return 1;
        if (state_ticks < 9000)
            return 1;
        send_weather(this, command->parameters[0], command->parameters[1], 0);
        return 1;
    case COMMAND_CREATE_SNOW:
        if (building_kind != BUILDING_WEATHER_CONTROL || !level_of(this)->FUN_00568150())
            return 1;
        if (state != 0x25 && state != 0x26)
            return 1;
        if (state_ticks < 9000)
            return 1;
        send_weather(this, command->parameters[0], command->parameters[1], 1);
        return 1;
    case COMMAND_CREATE_RAIN_STORM:
        if (building_kind != BUILDING_WEATHER_CONTROL || !level_of(this)->FUN_00568160())
            return 1;
        if (!level_of(this)->FUN_00568160())
            return 1;
        if (state != 0x26)
            return 1;
        send_weather(this, command->parameters[0], command->parameters[1], 2);
        return 1;
    case COMMAND_CREATE_METEOR_RAIN:
        if (building_kind != BUILDING_WEATHER_CONTROL || !level_of(this)->FUN_00568180())
            return 1;
        if (state != 0x26)
            return 1;
        send_weather(this, command->parameters[0], command->parameters[1], 3);
        return 1;
    case COMMAND_CREATE_WIND:
        if (building_kind != BUILDING_WEATHER_CONTROL || !level_of(this)->FUN_005681a0())
            return 1;
        if (state != 0x25 && state != 0x26)
            return 1;
        if (state_ticks < 9000)
            return 1;
        send_weather(this, command->parameters[0], command->parameters[1], 4);
        return 1;
    case COMMAND_REMOVE_CLOUD: {
        if (building_kind != BUILDING_WEATHER_CONTROL)
            return 1;
        if (!level_of(this)->FUN_00568160() && !level_of(this)->FUN_00568150())
            return 1;
        if (!level_of(this)->FUN_00568100())
            return 1;
        if (state != 0x26)
            return 1;
        BYTE y = command->parameters[1];
        BYTE x = command->parameters[0];
        if (!level_of(this)->FUN_00568130(x, y))
            return 1;
        send_weather(this, x, y, 5);
        return 1;
    }
    case 0x135: {
        if (building_kind != BUILDING_LASER_WALL)
            return 1;
        if (!command->target_object || command->target_object == this)
            return 1;
        if (!has_kind(command->target_object, 0x10101))
            return 1;
        Building *other = (Building *)command->target_object;
        if (other->building_kind != BUILDING_LASER_WALL)
            return 1;
        if (!shares_with((Building *)command->target_object))
            return 1;
        if (!(command->target_object->flags & 2))
            return 1;
        FUN_0042d6a0((Building *)command->target_object);
        return 1;
    }
    case COMMAND_CALL_TRANSPORTER:
        if (building_kind != BUILDING_TRANSPORT_CENTER)
            return 1;
        if (field_2e8 && player_part()->player->FUN_00472f60(this))
            player_part()->player->FUN_00472ff0(this);
        set_changed();
        return 1;
    case COMMAND_CALL_RESOURCE_TRANSPORTER:
        if (building_kind != BUILDING_RESOURCE_TRANSPORT_BASE
            && building_kind != BUILDING_MINE_TRANSPORT_LC)
            return 1;
        if (money + money_to_go > 0 && player_part()->field_124)
            player_part()->FUN_004ce220(this);
        set_changed();
        return 1;
    case COMMAND_HEADQUARTERS_AI:
        if (building_kind != BUILDING_HEADQUARTERS)
            return 1;
        FUN_00434a60(command->parameters[0]);
        set_changed();
        return 1;
    case COMMAND_HEADQUARTERS_AI_STOP:
        if (building_kind != BUILDING_HEADQUARTERS)
            return 1;
        if (field_2ef != -1) {
            player_part()->FUN_004cfa80((BYTE)field_2ef, 0);
            field_2ef = -1;
        }
        set_changed();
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
        player_part()->LS_004cff70(command->type - 0x13a);
        set_changed();
        return 1;
    default:
        return ::FUN_005463a0(command);
    }
}
