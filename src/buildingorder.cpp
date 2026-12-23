// What a building (Class_0072c744, src/building.h) does with a command it's
// given: the scripts', the panel's, another player's.
#include <windows.h>
#include "building.h"
#include "command.h"
#include "level.h"
#include "player.h"
#include "weapon.h"
#include "state.h"
#include "mesh.h"

// The slot's own, for what no class of units knows: 0
extern "C" int __stdcall FUN_005463a0(Class_0072dd94 *command);

static __forceinline int has_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

// Its player's level
static __forceinline Class_0073a940 *level_of(Class_0072c744 *building)
{
    return building->FUN_00477690()->FUN_004c82b0();
}

// The weather it makes sent to a tile: which of them, 0 to 5
static __forceinline void send_weather(Class_0072c744 *building, BYTE x, BYTE y, int which)
{
    building->field_2ec[0] = x;
    building->field_2ec[1] = y;
    building->field_2ec[2] = which;
    building->field_1a0 = 0;
    building->field_150 = 0x27;
    if (building->field_14->frames(2) > 0)
        building->field_34[2] = 0;
    building->FUN_004157b0();
}

// Slot 377
int Class_0072c744::FUN_00424100(Class_0072dd94 *command)
{
    if (!(field_4 & 2) || !(field_4 & 4))
        return 0;
    switch (command->field_c) {
    case 8: {
        for (int i = 0; i < 4; i++) {
            Class_00730aec *part = FUN_005463a0(i);
            if (!part)
                continue;
            if (has_kind(part, 0x102))
                ((Class_0072d8d4 *)part)->FUN_0044e970(command->field_24, -1, -1);
            Class_00730aec *upper = part->FUN_005463a0(0);
            if (upper && has_kind(upper, 0x102))
                ((Class_0072d8d4 *)upper)->FUN_0044e970(command->field_24, -1, -1);
        }
        return 1;
    }
    case 9: {
        for (int i = 0; i < 4; i++) {
            Class_00730aec *part = FUN_005463a0(i);
            if (!part)
                continue;
            if (has_kind(part, 0x102))
                ((Class_0072d8d4 *)part)->FUN_0044ea00(command->field_10[0], command->field_10[1],
                                                       command->field_10[2], 1, -1);
            Class_00730aec *upper = part->FUN_005463a0(0);
            if (upper && has_kind(upper, 0x102))
                ((Class_0072d8d4 *)upper)->FUN_0044ea00(command->field_10[0], command->field_10[1],
                                                        command->field_10[2], 1, -1);
        }
        return 1;
    }
    case 0x1e:
        FUN_004a7da0_s118();
        return 1;
    case 0x38:
        // Its lights: the next way, or the one given
        if (command->field_10[0] == 0xff)
            FUN_00410bf0((field_c6 + 1) % 3);
        else
            FUN_00410bf0(command->field_10[0]);
        if ((!field_110 || !field_114) && field_38)
            FUN_00477de0(0);
        FUN_004157b0();
        return 1;
    case 0x39:
        LS_004353d0(command->field_10[0]);
        FUN_004157b0();
        return 1;
    case 0x120:
        if (field_fc == 0xe || field_fc == 0xf || field_fc == 0x14 || field_fc == 0x15)
            FUN_0042f0c0(command->field_10[0], command->field_10[1], command->field_10[2]);
        return 1;
    case 0x121:
        if (values()->field_dc == -1)
            return 1;
        FUN_0041df00(command->field_10[0], command->field_10[1], command->field_10[3]);
        FUN_004157b0();
        return 1;
    case 0x122: {
        if (field_fc != 0x10)
            return 1;
        if (!command->field_24 || command->field_24 == this)
            return 1;
        if (!has_kind(command->field_24, 0x10101))
            return 1;
        Class_0072c744 *other = (Class_0072c744 *)command->field_24;
        if (other->field_fc != 0x10)
            return 1;
        if (!((Class_0072c744 *)command->field_24)->FUN_00477690())
            return 1;
        if (!shares_with((Class_0072c744 *)command->field_24))
            return 1;
        FUN_00430ba0((Class_0072c744 *)command->field_24);
        return 1;
    }
    case 0x123:
        if (field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7 || field_fc == 8
            || field_fc == 0x1d || field_fc == 0x19 || field_fc == 0x10) {
            BYTE y = command->field_10[1];
            BYTE layer = command->field_10[2];
            field_1d8.field_0 = command->field_10[0];
            field_1d8.field_2 = y;
            field_1d8.field_4 = layer;
        }
        return 1;
    case 0x124:
        if (field_fc == 8) {
            if (command->field_10[0] == 0xff)
                field_2a0 = (field_2a0 + 1) % 3;
            else
                field_2a0 = 0;
        }
        FUN_004157b0();
        return 1;
    case 0x125:
        if (field_fc == 0x1d && FUN_00477690()->FUN_004cf3e0(this, field_2e8 == 0))
            field_2e8 = field_2e8 == 0;
        FUN_004157b0();
        return 1;
    case 0x126: {
        // Money put by to be sent to the base
        if (field_fc != 0xb && field_fc != 0x20)
            return 1;
        if (!FUN_00477690()->field_124)
            return 1;
        int amount;
        if (FUN_00477690()->field_48 < 2000) {
            amount = FUN_00477690()->field_48;
            if (amount < 1)
                return 1;
        } else
            amount = 2000;
        FUN_00477690()->FUN_004c9150(amount);
        if (!field_21c)
            FUN_004157b0();
        field_21c += amount;
        if (field_218 + field_21c < values()->field_108)
            return 1;
        if (!FUN_00477690()->field_124)
            return 1;
        FUN_00477690()->FUN_004ce220(this);
        return 1;
    }
    case 0x127: {
        if (field_fc != 0x1c)
            return 1;
        int amount;
        if (FUN_00477690()->field_48 < 5000) {
            amount = FUN_00477690()->field_48;
            if (amount < 1)
                return 1;
        } else
            amount = 5000;
        FUN_00477690()->FUN_004c9110(amount, 14);
        field_218 += amount;
        FUN_00423f50();
        return 1;
    }
    case 0x128: {
        if (field_fc != 0x1c)
            return 1;
        int amount = field_218 - field_28c;
        if (amount < 1)
            return 1;
        if (amount > 5000)
            amount = 5000;
        FUN_00477690()->FUN_004c90d0(amount, 14);
        field_218 -= amount;
        return 1;
    }
    case 0x129:
        FUN_004113b0();
        return 1;
    case 0x12a:
        if (command->field_10[0] == 0xff) {
            if (field_110)
                FUN_0041d460();
            else
                FUN_0041d550();
        } else if (command->field_10[0] == 0) {
            if (field_110)
                FUN_0041d460();
        } else if (command->field_10[0] == 1) {
            if (!field_110)
                FUN_0041d550();
        }
        FUN_004157b0();
        return 1;
    case 0x12b:
        // Selling itself, begun or stopped
        if (field_120 & 4)
            return 1;
        if (field_120 & 1) {
            field_122 = 0x7fff;
            field_120 &= ~1;
        } else {
            field_120 |= 1;
            field_122 = (WORD)DAT_00740f20 * 5;
            field_120 &= ~8;
        }
        FUN_004157b0();
        return 1;
    case 0x12c:
        // And blowing itself up
        if (field_120 & 4)
            return 1;
        if (field_120 & 8) {
            field_122 = 0x7fff;
            field_120 &= ~8;
        } else {
            field_120 |= 8;
            field_122 = (WORD)DAT_00740f20 * 5;
            field_120 &= ~1;
        }
        FUN_004157b0();
        return 1;
    case 0x12d:
        if (field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7) {
            if (command->field_10[0] == 0xff)
                field_1cc = field_1cc == 0;
            else
                field_1cc = 0;
        }
        FUN_004157b0();
        return 1;
    case 0x12e:
        if (field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7)
            FUN_0042ea30(command->field_18, command->field_10[0]);
        return 1;
    case 0x12f:
        if (field_fc != 0x18 || !level_of(this)->FUN_00568160())
            return 1;
        if (field_150 != 0x25 && field_150 != 0x26)
            return 1;
        if (field_1a0 < 9000)
            return 1;
        send_weather(this, command->field_10[0], command->field_10[1], 0);
        return 1;
    case 0x130:
        if (field_fc != 0x18 || !level_of(this)->FUN_00568150())
            return 1;
        if (field_150 != 0x25 && field_150 != 0x26)
            return 1;
        if (field_1a0 < 9000)
            return 1;
        send_weather(this, command->field_10[0], command->field_10[1], 1);
        return 1;
    case 0x131:
        if (field_fc != 0x18 || !level_of(this)->FUN_00568160())
            return 1;
        if (!level_of(this)->FUN_00568160())
            return 1;
        if (field_150 != 0x26)
            return 1;
        send_weather(this, command->field_10[0], command->field_10[1], 2);
        return 1;
    case 0x132:
        if (field_fc != 0x18 || !level_of(this)->FUN_00568180())
            return 1;
        if (field_150 != 0x26)
            return 1;
        send_weather(this, command->field_10[0], command->field_10[1], 3);
        return 1;
    case 0x133:
        if (field_fc != 0x18 || !level_of(this)->FUN_005681a0())
            return 1;
        if (field_150 != 0x25 && field_150 != 0x26)
            return 1;
        if (field_1a0 < 9000)
            return 1;
        send_weather(this, command->field_10[0], command->field_10[1], 4);
        return 1;
    case 0x134: {
        if (field_fc != 0x18)
            return 1;
        if (!level_of(this)->FUN_00568160() && !level_of(this)->FUN_00568150())
            return 1;
        if (!level_of(this)->FUN_00568100())
            return 1;
        if (field_150 != 0x26)
            return 1;
        BYTE y = command->field_10[1];
        BYTE x = command->field_10[0];
        if (!level_of(this)->FUN_00568130(x, y))
            return 1;
        send_weather(this, x, y, 5);
        return 1;
    }
    case 0x135: {
        if (field_fc != 0x1b)
            return 1;
        if (!command->field_24 || command->field_24 == this)
            return 1;
        if (!has_kind(command->field_24, 0x10101))
            return 1;
        Class_0072c744 *other = (Class_0072c744 *)command->field_24;
        if (other->field_fc != 0x1b)
            return 1;
        if (!shares_with((Class_0072c744 *)command->field_24))
            return 1;
        if (!(command->field_24->field_4 & 2))
            return 1;
        FUN_0042d6a0((Class_0072c744 *)command->field_24);
        return 1;
    }
    case 0x136:
        if (field_fc != 0x1d)
            return 1;
        if (field_2e8 && FUN_00477690()->field_8->FUN_00472f60(this))
            FUN_00477690()->field_8->FUN_00472ff0(this);
        FUN_004157b0();
        return 1;
    case 0x137:
        if (field_fc != 0xb && field_fc != 0x20)
            return 1;
        if (field_21c + field_218 > 0 && FUN_00477690()->field_124)
            FUN_00477690()->FUN_004ce220(this);
        FUN_004157b0();
        return 1;
    case 0x138:
        if (field_fc != 0xd)
            return 1;
        FUN_00434a60(command->field_10[0]);
        FUN_004157b0();
        return 1;
    case 0x139:
        if (field_fc != 0xd)
            return 1;
        if (field_2ef != -1) {
            FUN_00477690()->FUN_004cfa80((BYTE)field_2ef, 0);
            field_2ef = -1;
        }
        FUN_004157b0();
        return 1;
    case 0x13a:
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
        if (field_fc != 0xd)
            return 1;
        FUN_00477690()->LS_004cff70(command->field_c - 0x13a);
        FUN_004157b0();
        return 1;
    default:
        return ::FUN_005463a0(command);
    }
}
