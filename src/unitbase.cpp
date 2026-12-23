// The units' base class (Class_0072b6fc, src/unit.h): the buildings, the
// vehicles and the units with a list derive from it. Its strings call it
// CActive (0x741084). Its own base's functions are in src/unitroot.cpp.
#include <windows.h>
#include <math.h>
#include "unitbase.h"
#include "player.h"
#include "game.h"
#include "mesh.h"
#include "building.h"
#include "vehicle.h"
#include "command.h"
#include "part.h"
#include "stream.h"
#include "serial.h"
#include "lists.h"
#include "shot.h"

// The game's debug output's texts, by address
extern "C" const char DAT_00740ff8[];
extern "C" const char DAT_00741040[];
extern "C" const char DAT_00741084[];
extern "C" const char DAT_007410ac[];
extern "C" const char DAT_007410f8[];

// A player's part read, and written, by its player's number and level
extern "C" int __stdcall FUN_00477350(Class_0073d078 *stream, Class_00733b90 **part);
extern "C" int __stdcall FUN_004773e0(Class_0073d078 *stream, Class_00733b90 *part);

// Random's step: 0 to 0x7fff
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 0x343fd + 0x269ec3;
    return (DAT_00757134 >> 16) & 0x7fff;
}

// Whether 0x7fff over it, times ten, isn't 0: most often it isn't
static __forceinline int chance()
{
    return 0x7fff / ((next_random() + 1) * 10);
}

int Class_0073d150::FUN_0040bb50()
{
    return give_up();
}

Class_0072b6fc *Class_0072b6fc::FUN_0040bb80()
{
    FUN_00546520();
    int i;
    for (i = 0; i < 4; i++)
        field_70[i] = 0;
    for (i = 0; i < 4; i++)
        field_80[i] = 0;
    field_94 = 0;
    field_cc = 0;
    field_d4 = 0;
    field_dc.construct();
    set_vftable(this, &vftable);
    field_68 = 0;
    field_6c = 0;
    for (i = 0; i < 4; i++)
        clear(field_70[i], DAT_0072b6d8);
    for (i = 0; i < 4; i++)
        clear(field_80[i], DAT_0072b6d8);
    field_98 = 0xff;
    field_a8 = -1;
    field_f0 = -1;
    field_90 = -1;
    field_9a = 0;
    field_a2 = 0;
    field_a4 = 0;
    field_b1 = 0;
    field_b4 = 0;
    field_58 = 0;
    field_bc = 0;
    field_be = 0;
    field_c0 = 0;
    field_c3 = 0;
    field_c4 = 0;
    field_c6 = 0;
    field_38 = 0;
    field_c7 = 0;
    field_c8 = 0xff;
    field_d8 = 0;
    field_c2 = 0;
    field_d0 = 0;
    return this;
}

Class_0072b6fc *Class_0072b6fc::FUN_0040bd30(unsigned flags)
{
    set_vftable(this, &vftable);
    field_dc.destruct();
    let_go(field_d4);
    let_go(field_cc);
    if (field_94)
        field_94->FUN_00675910();
    let_go_all(field_80, 4);
    let_go_all(field_70, 4);
    FUN_005465c0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0072b6fc::FUN_0040beb0()
{
    set_vftable(this, &vftable);
    field_dc.destruct();
    let_go(field_d4);
    let_go(field_cc);
    if (field_94)
        field_94->FUN_00675910();
    let_go_all(field_80, 4);
    let_go_all(field_70, 4);
    FUN_005465c0();
}

int Class_0072b6fc::FUN_0040c020(int a)
{
    if (!FUN_00546620(a))
        return 0;
    int i;
    for (i = 0; i < 4; i++)
        clear(field_70[i], DAT_0072b6d8);
    for (i = 0; i < 4; i++)
        clear(field_80[i], DAT_0072b6d8);
    DWORD *values = field_10;
    field_58 = 0;
    field_9c = (WORD)values[0x44 / 4];
    field_9e = 0;
    field_a0 = 0;
    int one;
    switch (field_14->field_1ac[0] & 0xffff) {
    case 0x1:
    case 0x2:
    case 0x4:
    case 0x8:
    case 0x10:
    case 0x20:
    case 0x40:
    case 0x80:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x800:
    case 0x1000:
    case 0x2000:
    case 0x4000:
    case 0x8000:
        one = 1;
        break;
    default:
        one = 0;
    }
    field_54 = one;
    field_b8 = 0;
    field_ba = 0;
    if (values[0x4c / 4] & 1)
        field_4 |= 0x40;
    else
        field_4 &= ~0x40;
    if (values[0x3c / 4] > 0) {
        field_4 |= 0x20;
        if (field_4 & 0x20)
            field_4 |= 0x10;
    } else
        field_4 &= ~0x20;
    return 1;
}

// Its temperature starts at the level's part of the most it can take: the
// level's (+0xe8, -45 to 300), from its lowest, over the whole range
void Class_0072b6fc::FUN_0040c260(int a)
{
    Class_00730aec::FUN_00547ac0(a);
    field_9e = field_a0 = (WORD)((FUN_00477690()->FUN_004c82b0()->field_ec + 45) * field_9c / 345);
    if (field_10[0x5c / 4] != -1 && FUN_00477690()->field_8->field_54) {
        Class_0073cc3c *held = FUN_00675a30(field_10[0x5c / 4]);
        if (held) {
            if (field_94)
                field_94->FUN_00675910();
            field_94 = held;
        }
    }
}

// As it's destroyed: its weapons told they have no unit, and let go of
void Class_0072b6fc::FUN_0040c300()
{
    int i;
    for (i = 0; i < 4; i++)
        if (field_70[i]) {
            field_70[i]->field_30 = 0;
            clear(field_70[i], DAT_0072b6d8);
        }
    for (i = 0; i < 4; i++)
        if (field_80[i]) {
            field_80[i]->field_30 = 0;
            clear(field_80[i], DAT_0072b6d8);
        }
    FUN_00546730();
}

void Class_0072b6fc::FUN_0040c3d0()
{
    Class_00730aec::FUN_004a7da0();
    int i;
    for (i = 0; i < 4; i++)
        if (field_70[i])
            field_70[i]->FUN_004a7da0_s14();
    for (i = 0; i < 4; i++)
        if (field_80[i])
            field_80[i]->FUN_004a7da0_s14();
    clear(field_d4, DAT_0072b6d8);
    clear(field_cc, DAT_0072b6d8);
    field_dc.remove_all();
}

// Its voice is found again, by its values' +0x5c, if its player has any
int Class_0072b6fc::FUN_0040c7b0(Class_0073d078 *stream)
{
    int result = FUN_005469b0(stream);
    if (!result)
        return result;
    result = FUN_00477350(stream, &field_68);
    if (!result)
        return result;
    stream->FUN_006ef240((Class_0073d150 **)&field_6c);
    int i;
    for (i = 0; i < 4; i++)
        read_object(stream, field_70[i]);
    for (i = 0; i < 4; i++)
        read_object(stream, field_80[i]);
    read_value(stream, field_90);
    if (field_10[0x5c / 4] != -1 && FUN_00477690()->field_8->field_54) {
        Class_0073cc3c *voice = FUN_00675a30(field_10[0x5c / 4]);
        if (!voice)
            return 0;
        if (field_94)
            field_94->FUN_00675910();
        field_94 = voice;
    }
    read_value(stream, field_98);
    read_value(stream, field_9a);
    read_value(stream, field_9c);
    read_value(stream, field_9e);
    read_value(stream, field_a0);
    read_value(stream, field_a2);
    read_value(stream, field_a4);
    read_value(stream, field_a8);
    read_value(stream, field_ac);
    read_value(stream, field_ae);
    read_value(stream, field_b0);
    read_value(stream, field_b1);
    read_value(stream, field_b4);
    read_value(stream, field_b8);
    read_value(stream, field_ba);
    read_value(stream, field_bc);
    read_value(stream, field_be);
    read_value(stream, field_c0);
    read_value(stream, field_c2);
    read_value(stream, field_c3);
    read_value(stream, field_c4);
    read_value(stream, field_c6);
    read_value(stream, field_c7);
    read_value(stream, field_c8);
    read_object(stream, field_cc);
    read_value(stream, field_d0);
    read_object(stream, field_d4);
    read_value(stream, field_d8);
    if (!field_dc.FUN_004159c0(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_f0);
    return 1;
}

int Class_0072b6fc::FUN_0040cba0(Class_0073d078 *stream)
{
    int result = FUN_00546ac0(stream);
    if (!result)
        return result;
    result = FUN_004773e0(stream, field_68);
    if (!result)
        return result;
    stream->FUN_006ef0b0((Class_0073d150 *)field_6c);
    int i;
    for (i = 0; i < 4; i++)
        stream->FUN_006ef0b0(field_70[i]);
    for (i = 0; i < 4; i++)
        stream->FUN_006ef0b0(field_80[i]);
    write_value(stream, field_90);
    write_value(stream, field_98);
    write_value(stream, field_9a);
    write_value(stream, field_9c);
    write_value(stream, field_9e);
    write_value(stream, field_a0);
    write_value(stream, field_a2);
    write_value(stream, field_a4);
    write_value(stream, field_a8);
    write_value(stream, field_ac);
    write_value(stream, field_ae);
    write_value(stream, (BYTE)field_b0);
    write_value(stream, (BYTE)field_b1);
    write_value(stream, field_b4);
    write_value(stream, field_b8);
    write_value(stream, field_ba);
    write_value(stream, field_bc);
    write_value(stream, field_be);
    write_value(stream, field_c0);
    write_value(stream, field_c2);
    write_value(stream, field_c3);
    write_value(stream, field_c4);
    write_value(stream, field_c6);
    write_value(stream, field_c7);
    write_value(stream, field_c8);
    stream->FUN_006ef0b0(field_cc);
    write_value(stream, field_d0);
    stream->FUN_006ef0b0(field_d4);
    write_value(stream, (int)field_d8);
    if (!field_dc.FUN_00474150(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_f0);
    return 1;
}

void Class_0072b6fc::FUN_0040cf00()
{
    Class_007372b8::FUN_00546bc0();     // slot 291's own: a jump to 0x54c020
    if (field_4 & 4)
        FUN_005474c0();
}

// For each row of a circle 32 tiles around, its first and last tile, 32 the
// middle; row 1 is another: its middle three tiles alone
extern "C" int DAT_0075a058[32][65][2];

extern "C" void FUN_0040d030()
{
    int id = DAT_00767ac0.FUN_004ba710(9) & 0xffff0000;
    for (int rank = 0; rank < 9; rank++) {
        Type_00550230 *values = entry_values(id + rank);
        for (int i = 0; i < 6; i++)
            DAT_0075e178[rank][i] = values[i].word;
    }
}

Class_00730aec *Class_0072b6fc::FUN_0040d0a0(int index)
{
    return field_70[index];
}

int Class_0072b6fc::FUN_0040d0b0(Class_00730aec *weapon, int index, int b)
{
    DWORD *values = field_10;
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!field_70[index] && values[0x6c / 4 + index])
                break;
    }
    if (index >= 4)
        return 0;
    if (field_70[index] && !b)
        return 0;
    if (b)
        field_70[index]->FUN_00667c90(weapon, -1, 0);
    else {
        hold(field_70[index], weapon);
        field_70[index]->set_owner(this);
    }
    if ((weapon->FUN_00404110() & 0x102) == 0x102)
        field_c2 |= 1;
    return 1;
}

int Class_0072b6fc::FUN_0040d180(Class_00730aec *weapon, int index)
{
    // The index found is dropped: the one tested is -1, the slot before
    int i;
    if (index == -1)
        for (i = 0; i < 4 && field_70[i] != weapon; i++)
            ;
    if (index < 4 && field_70[index] == weapon) {
        field_70[index]->field_30 = 0;
        clear(field_70[index], DAT_0072b6d8);
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_0040d210(int index)
{
    if (index != -1) {
        field_70[index]->field_30 = 0;
        clear(field_70[index], DAT_0072b6d8);
    } else
        for (int i = 0; i < 4; i++)
            if (field_70[i]) {
                field_70[i]->field_30 = 0;
                clear(field_70[i], DAT_0072b6d8);
            }
    return 1;
}

BYTE Class_0072b6fc::FUN_0040d2e0()
{
    return field_c2;
}

int Class_0072b6fc::FUN_0040d2f0()
{
    if (field_98 == 0xff)
        return FUN_00477690()->field_8->field_38;
    return field_98;
}

void Class_0072b6fc::FUN_0040d300(Class_00730aec *weapon, Type_004127b0 *out)
{
    for (int i = 0; i < 4; i++)
        if (field_70[i] == weapon) {
            field_14->FUN_005f0100(i, 0, out);
            return;
        }
}

void Class_0072b6fc::FUN_0040d340(Class_00730aec *weapon, BYTE *a, BYTE *b)
{
    for (int i = 0; i < 4; i++)
        if (field_70[i] == weapon) {
            *b = field_14->field_1e0[i].field_7;
            *a = field_14->field_1e0[i].field_6;
            return;
        }
}

int Class_0072b6fc::FUN_0040d390(Class_00730aec *weapon)
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *one = FUN_005463a0(i);
        if (one == weapon)
            return i * 2;
        if (one && one->FUN_005463a0(0) == weapon)
            return i * 2 + 1;
    }
    return -1;
}

Class_00730aec *Class_0072b6fc::FUN_0040d3e0(int index)
{
    return field_80[index];
}

int Class_0072b6fc::FUN_0040d400(Class_00730aec *object, int index)
{
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!field_80[index])
                break;
    }
    if (index >= 4 || field_80[index])
        return 0;
    hold(field_80[index], object);
    field_80[index]->set_owner(this);
    return 1;
}

int Class_0072b6fc::FUN_0040d4a0(Class_00730aec *object, int index)
{
    int i;
    if (index == -1)
        for (i = 0; i < 4 && field_80[i] != object; i++)
            ;
    if (index < 4 && field_80[index] == object) {
        field_80[index]->field_30 = 0;
        clear(field_80[index], DAT_0072b6d8);
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_0040d540(int index)
{
    if (index != -1) {
        field_80[index]->field_30 = 0;
        clear(field_80[index], DAT_0072b6d8);
    } else
        for (int i = 0; i < 4; i++)
            if (field_80[i]) {
                field_80[i]->field_30 = 0;
                clear(field_80[i], DAT_0072b6d8);
            }
    return 1;
}

void Class_0072b6fc::FUN_0040d610(int a)
{
    if (a == 0) {
        if (field_6c)
            field_6c->FUN_004c4150(this);
    } else if (a == 2) {
        field_dc.remove_all();
        field_f0 = -1;
    }
    FUN_005467b0(a);
}

void Class_0072b6fc::FUN_0040d6e0()
{
    for (int i = 0; i < 4; i++)
        if (field_70[i])
            field_70[i]->FUN_004a7da0_s61();
    if (!field_6c || field_6c->field_114.field_8 > 1)
        if ((FUN_00404110() & 0x10101) == 0x10101) {
            if (!(((Class_0072c744 *)this)->field_120 & 0x10))
                FUN_00477690()->FUN_004cb510(0x17, &field_24, 0);
        } else
            FUN_00477690()->FUN_004cb510(0xf, &field_24, 0);
    Class_00730aec::FUN_004a7da0();
}

void Class_0072b6fc::FUN_0040d750()
{
    Class_00730aec::FUN_00477960();
    for (int i = 0; i < 4; i++)
        if (field_70[i])
            field_70[i]->FUN_00477960();
}

int Class_0072b6fc::FUN_0040d780(int a, int b)
{
    int result = Class_00730aec::FUN_00477b80(a, b);
    for (int i = 0; i < 4; i++)
        if (field_70[i])
            field_70[i]->FUN_00477b80(0, 0);
    return result;
}

void Class_0072b6fc::FUN_0040d7d0(int shield)
{
    if (shield != -1 && field_10[0x64 / 4] != -1) {
        int id = (field_10[0x64 / 4] & 0xffff0000) + shield;
        field_a8 = shield;
        if (id == -1)
            return;
        Type_00550230 *values = entry_values(id);
        if (values) {
            field_a4 = 1;
            field_ae = field_ac = (WORD)values[1].word;
            field_b0 = (signed char)values[2].word;
            field_b1 = 0;
            return;
        }
    }
    field_a4 = 0;
}

void Class_0072b6fc::FUN_0040d860(int a)
{
    field_90 = a;
}

int Class_0072b6fc::FUN_0040d870()
{
    return field_90;
}

// Hit: a shield takes what it can of the kinds with bit 2, and lets bit 1's
// by; its strings call it Hit
int Class_0072b6fc::Hit(const Type_004127b0 *position, int b, int amount, unsigned kinds)
{
    if (field_a4 && field_ac > 0) {
        if (kinds & 4) {
            if (amount > field_ac) {
                amount -= field_ac;
                field_ac = 0;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, 0);
            } else {
                field_ac -= amount;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, field_ac);
                return 0;
            }
        } else if (!(kinds & 2))
            return 0;
    }
    return Class_007372b8::FUN_0054a1c0(position, b, amount, kinds);
}

// Hit by a shot. It tells its player, but for its friends' shots takes who
// shot it as the one to answer; the shield takes what it can as in Hit; then
// by the shot's kind it gets hotter, loses its electronics or is hit
int Class_0072b6fc::FUN_0040d880(Class_00732114 *shot, const Type_004127b0 *position, int b,
                                 int amount, int kinds, int *held, int now)
{
    *held = 0;
    if (now) {
        if ((FUN_00404110() & 0x10101) == 0x10101) {
            Class_0072c744 *building = (Class_0072c744 *)this;
            if (building->FUN_0042ea00())
                FUN_00477690()->FUN_004cb510(0, &field_24, 0);
            else if (building->field_fc == 0x1c)
                FUN_00477690()->FUN_004cb510(2, &field_24, 0);
            else
                FUN_00477690()->FUN_004cb510(1, &field_24, 0);
        } else
            FUN_00410720(5, &field_24);
        FUN_00477690()->FUN_004cb660();
        Class_00730aec *shooter = shot->field_b8;
        if (shooter) {
            Class_00733b90 *his = shooter->FUN_00477690();
            Class_00733b90 *mine = FUN_00477690();
            if (!mine->is_friend(his)) {
                hold(field_cc, (Class_0073d150 *)shooter);
                FUN_0049bd90_s337();
            }
            field_d0 = DAT_00767a50;
        }
        if (shot->FUN_0049d6b0() == 1)
            field_60 = 0;
    }
    if (field_a4 && field_ac > 0) {
        if (kinds & 4) {
            if (amount > field_ac) {
                amount -= field_ac;
                field_ac = 0;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, 0);
            } else {
                field_ac -= amount;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, field_ac);
                *held = 1;
                return 0;
            }
        } else if (!(kinds & 2))
            return 0;
    }
    if (shot->FUN_0049d6b0() == 1) {
        field_9e += amount;
        ::FUN_004a7da0(DAT_00741040, field_9e, field_9c);
        if (field_9e > field_9c) {
            FUN_004778d0(0, 0);
            return 1;
        }
        if (!field_a2)
            field_a2 = 10;
        return 0;
    }
    if (shot->FUN_0049d6b0() == 12) {
        field_9a += amount * 10;
        if (field_9a > 0x400)
            field_9a = 0x400;
        if (!(field_4 & 8) && field_9a > field_10[0x48 / 4])
            FUN_00411e50();
        ::FUN_004a7da0(DAT_00740ff8, field_9a);
        return 0;
    }
    if (shot->FUN_0049d6b0() == 3) {
        field_9a += amount;
        if (field_9a > 0x400)
            field_9a = 0x400;
        if (!(field_4 & 8) && field_9a > field_10[0x48 / 4])
            FUN_00411e50();
        ::FUN_004a7da0(DAT_00740ff8, field_9a);
        return Class_007372b8::FUN_0054a160(shot, position, b, amount, kinds, held, 1);
    }
    return Class_007372b8::FUN_0054a160(shot, position, b, amount, kinds, held, 1);
}

// Hit by a laser wall, as its strings call it: what the shield leaves goes
// to its temperature, and over the most it takes destroys it
int Class_0072b6fc::HitByLaserWall(int amount)
{
    if (field_a4 && field_ac > 0) {
        if (amount > field_ac) {
            amount -= field_ac;
            field_ac = 0;
            if (!field_b1)
                field_b1 = field_b0;
            ::FUN_004a7da0(DAT_007410f8, 0);
        } else {
            field_ac -= amount;
            if (!field_b1)
                field_b1 = field_b0;
            ::FUN_004a7da0(DAT_00741084, field_ac);
            return 0;
        }
    }
    field_9e += amount;
    ::FUN_004a7da0(DAT_007410ac, field_9e, field_9c);
    if (field_9e > field_9c) {
        FUN_004778d0(0, 0);
        return 1;
    }
    if (!field_a2)
        field_a2 = 10;
    return 0;
}

// What its weapons say to a shot coming at it, joined, up to the first bit 1
BYTE Class_0072b6fc::FUN_0040dde0(Class_0073d150 *object)
{
    BYTE all = 0;
    for (int i = 0; i < 4; i++)
        if (field_70[i]) {
            all |= field_70[i]->FUN_00547ac0_s17(object);
            if (all & 2)
                return all;
        }
    return all;
}

Class_0073d150 *Class_0072b6fc::FUN_0040de10()
{
    return field_cc;
}

void Class_0072b6fc::FUN_0040de20()
{
    clear(field_cc, DAT_0072b6d8);
}

int Class_0072b6fc::FUN_0040de70(Class_00733b90 *part)
{
    field_68 = part;
    if (part) {
        Class_00733b90 *own = FUN_00477690();
        field_58 |= own->field_22 | own->field_20;
    }
    return 1;
}

void Class_0072b6fc::FUN_0040deb0(int player)
{
    field_98 = (BYTE)player;
    if (FUN_0054b6c0(DAT_0078b094))
        FUN_00547ac0_s318(1);
}

Class_00733594 *Class_0072b6fc::FUN_0040def0()
{
    return field_6c;
}

int Class_0072b6fc::FUN_0040df00(Class_00733594 *list, int b)
{
    if (field_6c && b && !field_6c->FUN_004c25a0(this, 0, 0, 0))
        return 0;
    field_6c = list;
    if (list && !list->FUN_004c2a70(this)) {
        field_6c = 0;
        return 0;
    }
    return 1;
}

int Class_0072b6fc::FUN_0040df50(Class_00733594 *list)
{
    field_6c = list;
    return 1;
}

// A command done, or dropped (done 0): the next begun. While they repeat,
// one dropped is taken out, and after the last comes the first again
void Class_0072b6fc::FUN_0040e4b0(Class_0072dd94 *command, int done)
{
    if (field_6c) {
        field_6c->FUN_0040e4b0(command, done);
        return;
    }
    if (!(field_d8 & 4) || field_f0 == -1 || field_f0 >= field_dc.field_8)
        return;
    if (field_f0 == -2) {
        if (field_dc.field_8 > 0) {
            field_f0 = 0;
            hold(field_d4, field_dc.field_4[field_f0]);
        }
        return;
    }
    if (field_dc.field_4[field_f0] != command)
        return;
    if (!done && (field_d8 & 8))
        field_dc.remove_at(field_f0);
    else
        field_f0++;
    if (field_f0 < field_dc.field_8)
        hold(field_d4, field_dc.field_4[field_f0]);
    else if (field_d8 & 8) {
        if (field_dc.field_8 > 0) {
            field_f0 = 0;
            hold(field_d4, field_dc.field_4[field_f0]);
        } else {
            field_f0 = -1;
            field_d8 &= ~0xc;
        }
    } else {
        field_f0 = -1;
        field_d8 &= ~4;
    }
}

// The parts of its tick: what heats it cools, and its electronics come back;
// 0 while they're over what it takes, as it does no more
__forceinline BYTE Class_0072b6fc::repaired_by()
{
    return (field_c4 >> 4) & 0xf;
}

__forceinline void Class_0072b6fc::cool()
{
    if (field_a2 > 0 && --field_a2 == 0 && --field_9e > field_a0)
        field_a2 = 10;
}

__forceinline void Class_0072b6fc::move_with(int a)
{
    if (a & 1)
        LS_0040ed90();
}

__forceinline int Class_0072b6fc::recover(int a)
{
    if (field_9a > 0) {
        if (field_9a < 0x400 || (field_4 & 0x40)) {
            field_9a--;
            if ((field_4 & 8) && field_9a <= field_10[0x48 / 4])
                FUN_00411e70();
        }
        if (field_4 & 8) {
            if (field_38)
                FUN_00477de0(0);
            move_with(a);
            return 0;
        }
    }
    return 1;
}

__forceinline void Class_0072b6fc::recharge()
{
    if (field_b1 > 0) {
        if (field_c3 & 0x88) {
            field_b1 -= (field_c4 >> 8) & 0xf;
            while (field_b1 <= 0 && field_ac < field_ae) {
                field_ac++;
                if (field_ac < field_ae)
                    field_b1 += field_b0;
                else
                    field_b1 = 0;
            }
        } else if (--field_b1 == 0 && field_ac < field_ae) {
            field_ac++;
            if (field_ac < field_ae)
                field_b1 = field_b0;
        }
    }
}

int Class_0072b6fc::FUN_0040e800(int a)
{
    if (!Class_00730aec::FUN_004776d0(a))
        return 0;
    if (field_d4) {
        Class_0072dd94 *command;
        start(command, field_d4);
        clear(field_d4, DAT_0072b6d8);
        FUN_005463a0_s346(command);
        let_go(command);
    }
    if (!field_c6)
        FUN_0040e6e0();
    cool();
    if (!recover(a))
        return 0;
    if (!(DAT_00767a50 & 0xf) && (field_4 & 0x10)) {
        if (field_c3 & 0x44)
            field_3c += repaired_by() * (WORD)field_10[0x3c / 4];
        else
            field_3c += (WORD)field_10[0x3c / 4];
        if (field_3c > FUN_005463b0_s49())
            field_3c = FUN_005463b0_s49();
    }
    recharge();
    for (int i = 0; i < 4; i++)
        if (field_70[i])
            field_70[i]->FUN_004776d0(a);
    move_with(a);
    return 1;
}

int Class_0072b6fc::FUN_0040eaf0(int a)
{
    if (!field_c6)
        FUN_0040e6e0();
    cool();
    if (!recover(a))
        return 0;
    if (!(DAT_00767a50 & 0xf) && (field_4 & 0x10)) {
        int repaired = field_10[0x3c / 4];
        if (repaired > 0) {
            if (field_c3 & 0x44)
                field_3c += repaired_by() * repaired;
            else
                field_3c += repaired;
            if (field_3c > FUN_005463b0_s49())
                field_3c = FUN_005463b0_s49();
        }
    }
    recharge();
    move_with(a);
    return 1;
}

// Slot 20 called with 0xff or 0, by the time of day (the tick's bits 6 to
// 13): 0 from 0x51 to 0xc2, at a random tick of the eleven values before
// and after, and 0xff the rest of the time or in a tunnel
void Class_0072b6fc::FUN_0040e6e0()
{
    if ((field_24.field_4 & 0xe000) == 0x2000) {
        FUN_00477de0(0xff);
        return;
    }
    int time = (DAT_00767a50 >> 6) & 0xff;
    if (time > 0x50 && time < 0xc3) {
        if (field_38 != 0)
            FUN_00477de0(0);
    } else if (time < 0x46 || time > 0xcd) {
        if (field_38 != 0xff)
            FUN_00477de0(0xff);
    } else if (time <= 0x50) {
        if (field_38 != 0 && chance())
            FUN_00477de0(0);
    } else if (time >= 0xc3) {
        if (field_38 == 0 && chance())
            FUN_00477de0(0xff);
    } else
        FUN_00477de0(0xff);
}

int Class_0072b6fc::FUN_0040ed30()
{
    int most = field_10[0x54 / 4];
    for (int i = 0; i < 4; i++)
        if (field_70[i]) {
            int one = field_70[i]->FUN_0049bd90();
            if (one > most)
                most = one;
        }
    return DAT_0075e178[(WORD)FUN_005463b0_s52()][4] + most;
}

// Repaired by so many hit points and so much of the electronics: both at
// once, or the electronics first. Whether it's done, the electronics down
// to half its values' +0x48
int Class_0072b6fc::FUN_0040ff20(WORD hp, int electronics, int both)
{
    WORD most = FUN_005463b0_s49();
    int hurt = field_3c < most;
    int jammed = field_9a > 0;
    if (both) {
        if (hurt) {
            if ((field_3c += hp) >= most) {
                field_3c = most;
                hurt = 0;
            }
        } else if (jammed) {
            int left = field_9a - electronics;
            if (left < 0)
                left = 0;
            field_9a = (WORD)left;
            if ((field_4 & 8) && field_9a <= field_10[0x48 / 4])
                FUN_00411e70();
        }
    } else {
        if (jammed) {
            int left = field_9a - electronics;
            if (left < 0)
                left = 0;
            field_9a = (WORD)left;
            if ((field_4 & 8) && field_9a <= field_10[0x48 / 4])
                FUN_00411e70();
        } else if (hurt) {
            if ((field_3c += hp) >= most) {
                field_3c = most;
                hurt = 0;
            }
        }
    }
    if (!hurt && field_9a <= field_10[0x48 / 4] >> 1)
        return 1;
    return 0;
}

// Given to a player's part, from its own: out of the list it's in, its
// commands dropped unless the two are friends, and its cell's counts moved
void Class_0072b6fc::FUN_00410030(Class_00733b90 *part, int b)
{
    field_c7 = 0;
    if (field_6c)
        field_6c->FUN_004c25a0(this, 0, 0, 1);
    field_90 = -1;
    Class_00733b90 *old = FUN_00477690();
    if (!old->is_friend(part)) {
        field_dc.FUN_0056cee0(0, -1, 1);
        field_d8 = 0;
        field_f0 = -1;
    }
    if (field_4 & 4)
        count_out(field_24.field_0 >> 10, field_24.field_2 >> 10, FUN_00477690()->field_1c);
    FUN_004776b0(part);
    if (!field_94 && field_10[0x5c / 4] != -1 && FUN_00477690()->field_8->field_54) {
        Class_0073cc3c *held = FUN_00675a30(field_10[0x5c / 4]);
        if (held) {
            if (field_94)
                field_94->FUN_00675910();
            field_94 = held;
        }
    }
    if (FUN_0049bd90_s295() && DAT_00767a68)
        DAT_00767a68->FUN_0047f9e0(this);
    if (field_4 & 4)
        count_in(field_24.field_0 >> 10, field_24.field_2 >> 10, FUN_00477690()->field_1c);
    field_98 = 0xff;
    if (FUN_0054b6c0(DAT_0078b094))
        FUN_00547ac0_s318(1);
}

void Class_0072b6fc::FUN_00410200()
{
    field_9a = 0;
    FUN_00411e70();
}

WORD Class_0072b6fc::FUN_00410220()
{
    WORD most = FUN_0054b6a0();
    return (WORD)(most + most * DAT_0075e178[field_ba][1] / 100);
}

WORD Class_0072b6fc::FUN_00410260()
{
    if (field_a4)
        return field_ac;
    return 0;
}

WORD Class_0072b6fc::FUN_00410280()
{
    if (field_a4)
        return field_ae;
    return 0;
}

WORD Class_0072b6fc::FUN_004102a0()
{
    if (field_c3 & 0x22) {
        int rank = (field_c4 & 0xf) + field_ba;
        if (rank > 8)
            return 8;
        return (WORD)rank;
    }
    return field_ba;
}

WORD Class_0072b6fc::FUN_004102d0()
{
    return 8;
}

WORD Class_0072b6fc::FUN_004102e0()
{
    return field_9e;
}

WORD Class_0072b6fc::FUN_004102f0()
{
    return field_9c;
}

WORD Class_0072b6fc::FUN_00410300()
{
    return field_9a;
}

WORD Class_0072b6fc::FUN_00410310()
{
    return 0x400;
}

WORD Class_0072b6fc::FUN_00410320()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (field_70[i])
            sum += field_70[i]->GetAmmo();
    return sum;
}

WORD Class_0072b6fc::FUN_00410350()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (field_70[i])
            sum += field_70[i]->FUN_005463b0_s59();
    return sum;
}

void Class_0072b6fc::FUN_00410380(int a)
{
    field_a0 = (WORD)((a + 45) * field_9c / 345);
    if (field_9e <= field_a0) {
        field_9e = field_a0;
        field_a2 = 0;
    } else if (!field_a2)
        field_a2 = 10;
}

void Class_0072b6fc::FUN_004103e0(int a)
{
    if ((field_bc & DAT_0078b094) && !(field_58 & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_bc = field_58;
    Class_00733b90 *part = FUN_00477690();
    field_58 = part->field_22 | part->field_20;
    field_c0 = field_be;
    if (!field_38 && field_10[0x4c / 4] & 4) {
        part = FUN_00477690();
        field_be |= ~(part->field_22 | part->field_20);
    } else {
        field_be = 0;
    }
    field_c3 <<= 4;
}

int Class_0072b6fc::FUN_00410450(WORD bits)
{
    return (field_bc | field_58) & bits;
}

WORD Class_0072b6fc::FUN_00410480()
{
    return field_58 | field_bc;
}

int Class_0072b6fc::FUN_00410490(WORD bits)
{
    return (field_c0 | field_be) & bits;
}

int Class_0072b6fc::FUN_004104c0(WORD bits)
{
    WORD all = field_c0 | field_be;
    if (all && !(all & bits)) {
        Class_00733b90 *part = FUN_00477690();
        if (!(WORD)((field_bc | field_58) & ~(part->field_22 | part->field_20)))
            return 1;
    }
    return 0;
}

void Class_0072b6fc::FUN_00410520(WORD bits)
{
    if ((DAT_0078b094 & bits) && !(field_bc & bits)) {
        field_58 |= bits;
        FUN_00547ac0_s318(1);
        return;
    }
    field_58 |= bits;
}

void Class_0072b6fc::FUN_00410560(WORD bits)
{
    field_58 |= bits;
}

void Class_0072b6fc::FUN_00410570(WORD bits)
{
    if (!field_38 && !(field_10[0x4c / 4] & 0x20))
        field_be |= bits;
}

void Class_0072b6fc::FUN_00410590()
{
    field_c3 |= 1;
}

void Class_0072b6fc::FUN_004105a0(BYTE a)
{
    field_c3 |= 2;
    field_c4 = (field_c4 & 0xfff0) | a;
}

void Class_0072b6fc::FUN_004105d0(BYTE a)
{
    field_c3 |= 4;
    field_c4 = (field_c4 & 0xff0f) | (a << 4);
}

void Class_0072b6fc::FUN_00410610(BYTE a)
{
    field_c3 |= 8;
    field_c4 = (field_c4 & 0xf0ff) | (a << 8);
}

void Class_0072b6fc::FUN_00410640(int on, int told)
{
    if (on) {
        field_4 |= 0x80;
        if (told)
            FUN_00410690(0);
    } else
        field_4 &= ~0x80;
}

int Class_0072b6fc::FUN_00410680()
{
    return field_4 & 0x80;
}

void Class_0072b6fc::FUN_00410690(int a)
{
    if (FUN_00477690()->FUN_004c8260()) {
        WORD most = FUN_005463b0_s49();
        FUN_00477690()->FUN_004cb390(
            field_94, a, field_3c > most * 2 / 3 ? 0 : field_3c > most / 3 ? 1 : 2);
    }
}

void Class_0072b6fc::FUN_00410720(int a, const Type_004127b0 *position)
{
    if (FUN_00477690()->FUN_004c8260()) {
        WORD most = FUN_005463b0_s49();
        FUN_00477690()->FUN_004cb3d0(
            field_94, a, position, field_3c > most * 2 / 3 ? 0 : field_3c > most / 3 ? 1 : 2);
    }
}

void Class_0072b6fc::FUN_004107b0(int message, int a)
{
    FUN_00477690()->FUN_004cb420(message, a);
}

void Class_0072b6fc::FUN_004107d0(int message, Type_004127b0 *position, int a)
{
    FUN_00477690()->FUN_004cb510(message, position, a);
}

void Class_0072b6fc::FUN_00410800()
{
    if (FUN_00477690()->field_24 == 1)
        FUN_00477690()->FUN_004cb420(5, 0);
    else
        FUN_00477690()->FUN_004cb420(4, 0);
}

void Class_0072b6fc::FUN_00410840()
{
    if (FUN_00477690()->field_24 == 1)
        FUN_00477690()->FUN_004cb510(7, &field_24, 0);
    else
        FUN_00477690()->FUN_004cb510(6, &field_24, 0);
}

void Class_0072b6fc::FUN_00410890(int x, int y)
{
    x = (x + 1) << 10;
    y = (y + 1) << 10;
    {
        Type_004127b0 position((WORD)x, (WORD)y, 0);
        FUN_00477690()->FUN_004cb510(0x15, &position, 0);
    }
    int level = level_index(FUN_00477690()->FUN_004c82b0());
    WORD allies = FUN_00477690()->field_8->field_3c;
    for (int i = 0; i < 16; i++)
        if ((allies & (1 << i)) && DAT_00767a6c[i] && DAT_00767a6c[i]->FUN_0046ded0(level)) {
            DAT_00767a6c[i]->FUN_0046ded0(level)->FUN_004cb510(
                0x15, &Type_004127b0((WORD)x, (WORD)y, 0), 0);
        }
}

// It has destroyed another unit: an enemy's counts towards its rank, whose
// hit points it then has in the same proportion, and its player's part
// counts the vehicles and the buildings, not some kinds of them
void Class_0072b6fc::FUN_004109a0(Class_0072b6fc *other)
{
    if (!other->FUN_00477690())
        return;
    Class_00733b90 *its = other->FUN_00477690();
    Class_00733b90 *part = FUN_00477690();
    if (part->is_enemy(its)) {
        field_b8++;
        int rank;
        for (rank = 0; rank <= 8; rank++)
            if (field_b8 < DAT_00740fd0[rank])
                break;
        if (rank != field_ba) {
            WORD before = FUN_005463b0_s49();
            field_ba = (BYTE)rank;
            WORD after = FUN_005463b0_s49();
            field_3c = (WORD)(field_3c * after / before);
        }
    }
    part = FUN_00477690();
    if ((other->FUN_00404110() & 0xc00101) == 0xc00101) {
        int player = other->FUN_00477690()->field_1c;
        part->field_134.field_ac[player]++;
        return;
    }
    if ((other->FUN_00404110() & 0x10101) == 0x10101) {
        int kind = other->field_10[0x7c / 4];
        if (kind != 0x1b
            && !(((Class_0072c744 *)other)->field_fc == 0x19
                 && (other->field_24.field_4 & 0xe000) == 0x2000)
            && kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15)
        {
            int player = other->FUN_00477690()->field_1c;
            part->field_134.field_6c[player]++;
        }
    }
}

void Class_0072b6fc::FUN_00410b20(int number, Class_0073d150 *object, Class_0073d150 *other)
{
    if (number != -1) {
        Class_00730aec *weapon = FUN_005463a0(number / 2);
        if (weapon) {
            if (number & 1) {
                weapon = weapon->FUN_005463a0(0);
                if (weapon)
                    weapon->FUN_005e4480(object, other);
            } else
                weapon->FUN_005e4480(object, other);
        }
    }
}

int Class_0072b6fc::FUN_00410b80(int column)
{
    return DAT_0075e178[(WORD)FUN_005463b0_s52()][column];
}

void Class_0072b6fc::FUN_00410bb0(int a)
{
    for (int i = 0; i < 4; i++)
        if (field_70[i])
            field_70[i]->FUN_00477de0(a);
    field_38 = (BYTE)a;
}

void Class_0072b6fc::FUN_00410bf0(BYTE a)
{
    field_c6 = a;
    if (a == 1) {
        if (!(field_4 & 8))
            FUN_00477de0(0xff);
    } else if (a == 2)
        FUN_00477de0(0);
}

int Class_0072b6fc::FUN_00410c30()
{
    return field_c6;
}

void Class_0072b6fc::FUN_00410c40(Type_004127b0 *position, int *facing)
{
    position->field_0 = field_24.field_0;
    position->field_2 = field_24.field_2;
    position->field_4 = field_24.field_4;
    if ((char)(*facing & 0x1f) < 0xf)
        *facing = (BYTE)*facing & 0xe0;
    else
        *facing = (BYTE)(((BYTE)*facing & 0xe0) + 0x20);
}

int Class_0072b6fc::FUN_00410c90()
{
    DWORD *values = field_10;
    if (values[0x64 / 4] != -1 && field_a8 != (int)values[0x68 / 4]) {
        int id = FUN_00477690()->field_8->field_58->better_shield(values);
        if (id != -1)
            return (int)(id & 0xffff) > field_a8;
    }
    return 0;
}

int Class_0072b6fc::FUN_00410cf0()
{
    DWORD *values = field_10;
    if (values[0x64 / 4] != -1 && field_a8 != (int)values[0x68 / 4]) {
        int id = FUN_00477690()->field_8->field_58->better_shield(values);
        if (id != -1 && (int)(id & 0xffff) > field_a8) {
            if ((unsigned)(id & 0xffff) > field_10[0x68 / 4])
                return (field_10[0x64 / 4] & 0xffff0000) + field_10[0x68 / 4];
            return id;
        }
    }
    return -1;
}

int Class_0072b6fc::FUN_00411280()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon) {
            int id = FUN_00477690()->field_8->field_58->better_part(weapon->field_c);
            if (id != -1 && (unsigned)(id & 0xffff) > (weapon->field_c & 0xffff))
                return 1;
            weapon = weapon->FUN_005463a0(0);
            if (weapon) {
                id = FUN_00477690()->field_8->field_58->better_part(weapon->field_c);
                if (id != -1 && (unsigned)(id & 0xffff) > (weapon->field_c & 0xffff))
                    return 1;
            }
        }
    }
    return 0;
}

int Class_0072b6fc::FUN_00411330()
{
    int id = FUN_00477690()->field_8->field_58->better_kind(field_c);
    if (id != -1 && (unsigned)(id & 0xffff) > (field_c & 0xffff))
        return 1;
    return 0;
}

int Class_0072b6fc::FUN_00411370()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon && (weapon->FUN_00404110() & 0x1002) == 0x1002)
            return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00411b00(int a)
{
    return -1;
}

void Class_0072b6fc::FUN_00411b10()
{
    int id = FUN_00410cf0();
    if (id != -1)
        FUN_00411b30(id & 0xffff);
}

// A shield bought, its entry's cost less its own one's: short of money, a
// message; or taken off, with -1. Its player's part told
void Class_0072b6fc::FUN_00411b30(int shield)
{
    if (!FUN_00477690())
        return;
    int group = field_10[0x64 / 4];
    if (group == -1)
        return;
    if (shield != -1) {
        group &= 0xffff0000;
        Type_00550230 *values = entry_values(shield + group);
        if (!values)
            return;
        int cost = values[0].word;
        if (field_a8 != -1) {
            values = entry_values(field_a8 + group);
            if (!values)
                return;
            cost -= values[0].word;
        }
        if (FUN_00477690()->field_48 < cost) {
            if (FUN_00477690()->field_24 == 1)
                FUN_00477690()->FUN_004cb420(5, 0);
            else
                FUN_00477690()->FUN_004cb420(4, 0);
            FUN_00477690()->FUN_004cdbb0(this, 0);
        } else {
            if ((FUN_00404110() & 0x10101) == 0x10101)
                FUN_00477690()->FUN_004c9110(cost, 10);
            else
                FUN_00477690()->FUN_004c9110(cost, 11);
            field_b4 += cost;
            FUN_00547ac0_s10(shield);
            Class_00733b90 *part = FUN_00477690();
            part->field_134.field_4c++;
            FUN_00477690()->FUN_004cdbb0(this, 3);
        }
    } else {
        field_a4 = 0;
        field_ac = 0;
        field_ae = 0;
        field_b0 = 0;
        field_b1 = 0;
        field_a8 = -1;
        Class_00733b90 *part = FUN_00477690();
        part->field_134.field_4c++;
        FUN_00477690()->FUN_004cdbb0(this, 3);
    }
}

// Made the better one of its kind its player has, if that's of the same
// kind of object: its values, its mesh, its hit points in proportion
void Class_0072b6fc::FUN_00411ce0()
{
    int id = FUN_00477690()->field_8->field_58->better_kind(field_c);
    if (id != -1 && (unsigned)(id & 0xffff) > (field_c & 0xffff)) {
        DWORD *values = (DWORD *)entry_values(id);
        if (values && values[0] == field_10[0]) {
            field_c = id;
            field_10 = values;
            Class_0073ae94 *mesh = FUN_005ef7a0((const char *)values[1]);
            if (mesh) {
                if (field_14)
                    field_14->FUN_005efa20();
                field_14 = mesh;
                WORD before = FUN_005463b0_s49();
                field_3e = (WORD)field_10[0x38 / 4];
                WORD after = FUN_005463b0_s49();
                field_3c = (WORD)(field_3c * after / before);
                field_9c = (WORD)field_10[0x44 / 4];
                field_a0 = (WORD)((FUN_00477690()->FUN_004c82b0()->field_ec + 45) * field_9c / 345);
                FUN_004a7da0_s19();
            }
        }
    }
}

void Class_0072b6fc::FUN_00411e20()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon)
            weapon->FUN_004a7da0_s19();
    }
}

void Class_0072b6fc::FUN_00411e50()
{
    field_4 |= 8;
    field_c7 = field_1c & 0xf0;
    field_1c &= 0xf;
}

void Class_0072b6fc::FUN_00411e70()
{
    field_4 &= ~8;
    field_1c |= field_c7;
    if (field_c6 == 1)
        FUN_00477de0(0xff);
}

int Class_0072b6fc::FUN_00414dc0(int x, int y, int layer)
{
    RECT rect = FUN_00477690()->FUN_004c82b0()->field_8;
    if (x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom && layer >= 0 && layer < 2)
        return 1;
    return 0;
}

int Class_0072b6fc::FUN_00414e20(int a)
{
    if (a >= 0 && a < 4)
        return 1;
    return 0;
}

int Class_0072b6fc::FUN_00414e40(int id)
{
    Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[id >> 16];
    if (group->field_10[id & 0xffff].field_18 && group->field_8 == 4) {
        int race = group->field_4;
        if (race == FUN_00477690()->field_8->field_2c)
            return 1;
    }
    return 0;
}

void Class_0072b6fc::FUN_00414ea0(Class_00730aec *weapon)
{
    FUN_00477690()->FUN_004ce360(this, 0);
}

void Class_0072b6fc::FUN_00414ec0()
{
    LS_0040ed90();
}

// Its position with its mesh's slot 0 on top, turned as it is, and the
// first cell's height of its first weapon's mesh, or of its own if it has
// no such slot
void Class_0072b6fc::FUN_00414f00(Type_004127b0 *position, int *facing)
{
    Type_004127b0 slot(0, 0, 0);
    field_14->FUN_005f0030(0, field_2a, &slot);
    if (slot.field_0 != 0x8000) {
        position->copy(field_24);
        position->field_0 += slot.field_0;
        position->field_2 += slot.field_2;
        position->field_4 += slot.field_4;
        if (FUN_005463a0(0))
            position->field_4 += FUN_005463a0(0)->field_14->field_17c[0];
    } else {
        position->copy(field_24);
        position->field_4 += field_14->field_17c[0];
    }
    *facing = field_2a;
}

int Class_0072b6fc::FUN_00414fe0()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon) {
            if ((weapon->FUN_00404110() & 0x102) == 0x102
                && (((Class_0072d8d4 *)weapon)->field_72 & 1))
                return 1;
            weapon = weapon->FUN_005463a0(0);
            if (weapon && (weapon->FUN_00404110() & 0x102) == 0x102
                && (((Class_0072d8d4 *)weapon)->field_72 & 1))
                return 1;
        }
    }
    return (FUN_00404110() & 0x8c00101) == 0x8c00101;
}

int Class_0072b6fc::FUN_00415120()
{
    int sum = -1;
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon) {
            if ((weapon->FUN_00404110() & 0x102) == 0x102) {
                int one = ((Class_0072d8d4 *)weapon)->FUN_00455580();
                if (one != -1) {
                    if (sum == -1)
                        sum = one;
                    else
                        sum += one;
                }
            }
            weapon = weapon->FUN_005463a0(0);
            if (weapon && (weapon->FUN_00404110() & 0x102) == 0x102) {
                int one = ((Class_0072d8d4 *)weapon)->FUN_00455580();
                if (one != -1) {
                    if (sum == -1)
                        sum = one;
                    else
                        sum += one;
                }
            }
        }
    }
    return sum;
}

int Class_0072b6fc::FUN_004151b0()
{
    int most = -1;
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon) {
            if ((weapon->FUN_00404110() & 0x102) == 0x102) {
                int one = ((Class_0072d8d4 *)weapon)->FUN_004554c0();
                if (one > most)
                    most = one;
            }
            // The unit's own first weapon, not the weapon's
            weapon = FUN_005463a0(0);
            if (weapon && (weapon->FUN_00404110() & 0x102) == 0x102) {
                int one = ((Class_0072d8d4 *)weapon)->FUN_004554c0();
                if (one > most)
                    most = one;
            }
        }
    }
    return most >> 8;
}

int Class_0072b6fc::FUN_00415240()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon) {
            if ((weapon->FUN_00404110() & 0x102) == 0x102) {
                int one = ((Class_0072d8d4 *)weapon)->FUN_00455670();
                switch (one) {
                case 1:
                case 9:
                    break;
                default:
                    return 1;
                }
            }
            weapon = weapon->FUN_005463a0(0);
            if (weapon && (weapon->FUN_00404110() & 0x102) == 0x102) {
                int one = ((Class_0072d8d4 *)weapon)->FUN_00455670();
                switch (one) {
                case 1:
                case 9:
                    break;
                default:
                    return 1;
                }
            }
        }
    }
    return 0;
}

void Class_0072b6fc::FUN_004152c0(Type_004127b0 *position, BYTE *facing)
{
    position->field_0 = field_24.field_0;
    position->field_2 = field_24.field_2;
    position->field_4 = field_24.field_4;
    *facing = field_2a;
}

int Class_0072b6fc::FUN_004152f0()
{
    WORD most = FUN_005463b0_s49();
    if (field_3c < most) {
        field_3c = most;
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415310()
{
    if (field_a2) {
        field_a2 = 0;
        field_9e = field_a0;
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415340()
{
    if (field_9a > 0) {
        field_9a = 0;
        if (field_4 & 8)
            FUN_00411e70();
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415370()
{
    if (field_a4 && field_b1 > 0) {
        field_b1 = 0;
        field_ac = field_ae;
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415750(int shield)
{
    if ((field_a4 && field_a8 < min(shield, (int)field_10[0x68 / 4]))
        || (!field_a4 && field_10[0x64 / 4] != -1)) {
        FUN_00547ac0_s10(min(shield, (int)field_10[0x68 / 4]));
        return 1;
    }
    return 0;
}

void Class_0072b6fc::FUN_004157b0()
{
    field_4 |= 0x100;
}

// The rows of the circle (0x75a058): the first and the last tile of a
// circle's row around the middle
extern "C" void FUN_0040cf20()
{
    for (int row = 0; row < 32; row++) {
        if (row != 1) {
            for (int x = -32; x + 32 < 65; x++) {
                int across = x >= 0 ? x : -x;
                if (across <= row) {
                    int half = (int)sqrt((double)(row * row - x * x));
                    int *ends = DAT_0075a058[row][x + 32];
                    ends[0] = 32 - half;
                    ends[1] = half + 32;
                } else {
                    int *ends = DAT_0075a058[row][x + 32];
                    ends[0] = 0;
                    ends[1] = -1;
                }
            }
        } else {
            int x;
            for (x = 0; x < 31; x++) {
                DAT_0075a058[1][x][0] = 0;
                DAT_0075a058[1][x][1] = -1;
            }
            for (x = 31; x <= 33; x++) {
                DAT_0075a058[1][x][0] = 31;
                DAT_0075a058[1][x][1] = 33;
            }
            for (x = 34; x < 65; x++) {
                DAT_0075a058[1][x][0] = 0;
                DAT_0075a058[1][x][1] = -1;
            }
        }
    }
}

static __forceinline DWORD tile_at(const Type_004127b0 &position)
{
    return DAT_008dc8a0[position.field_2 >> 8][position.field_0 >> 8];
}

int __stdcall Class_0072b6fc::FUN_0040fc20(int x, int y, int to_x, int to_y)
{
    to_y -= y;
    int down = to_y < 0 ? -to_y : to_y;
    int across = to_x - x;
    int over = across < 0 ? -across : across;
    int length = over < down ? over / 2 + down : down / 2 + over;
    Type_004127b0 at((WORD)x, (WORD)y, 0);
    int step_x, step_y;
    if (length > 0) {
        step_x = across * 192 / length;
        step_y = to_y * 192 / length;
    } else {
        step_x = 0;
        step_y = 0;
    }
    int steps = length / 192 - 1;
    for (int i = 0; i < steps; i++) {
        at.field_0 += step_x;
        at.field_2 += step_y;
        if (!(tile_at(at) & 0x80000))
            return 0;
    }
    return 1;
}

static __forceinline Type_0075e160 &found_at(int index)
{
    return DAT_0075e164[index];
}

static __forceinline void let_go_of_found(Type_0075e160 *found, int count)
{
    for (; count; count--, found++)
        if (found->field_0)
            found->field_0->give_up();
}

int Class_0072b6fc::FUN_004141b0()
{
    return DAT_0075e168;
}

int Class_0072b6fc::FUN_004141c0()
{
    if (DAT_0075e168 > 0) {
        DAT_00740ff4 = 0;
        return 1;
    }
    return 0;
}

Class_0073d150 *Class_0072b6fc::FUN_004141e0()
{
    if (DAT_00740ff4 < DAT_0075e168)
        return found_at(DAT_00740ff4++).field_0;
    return 0;
}

void Class_0072b6fc::FUN_00414210()
{
    if (DAT_0075e168 > 0) {
        let_go_of_found(DAT_0075e164, DAT_0075e168);
        DAT_0075e168 = 0;
    }
}

int Class_0072b6fc::FUN_00414270(int a)
{
    return FUN_0049bd80_s67(15, 1, 1, 15, a);
}

int Class_0072b6fc::FUN_00414290(int a, int b)
{
    return FUN_0049bd80_s67(a, 1, 1, 15, b);
}

// Whether it's short of ammunition: a weapon with bit 8 of +0x78, or a
// vehicle of the kind 0x8c00101 itself
int Class_0072b6fc::FUN_00415060()
{
    for (int i = 0; i < 4; i++) {
        Class_0072d8d4 *weapon = (Class_0072d8d4 *)FUN_005463a0(i);
        if (weapon) {
            if ((weapon->FUN_00404110() & 0x102) == 0x102 && (weapon->field_72 & 1)
                && weapon->field_10[0x88 / 4] - weapon->field_80 != 0)
                return 1;
            weapon = (Class_0072d8d4 *)weapon->FUN_005463a0(0);
            if (weapon && (weapon->FUN_00404110() & 0x102) == 0x102
                && (weapon->field_72 & 1)
                && weapon->field_10[0x88 / 4] - weapon->field_80 != 0)
                return 1;
        }
    }
    if ((FUN_00404110() & 0x8c00101) == 0x8c00101
        && field_10[0xd0 / 4] - ((Class_00735bc4 *)this)->field_198 != 0)
        return 1;
    return 0;
}

// A weapon's ammunition filled up, of the best its player has: whether any
// went in
#define FILL_UP(test)                                                                         \
    if ((weapon->FUN_00404110() & 0x102) == 0x102) {                                          \
        int id = FUN_00477690()->field_8->field_58->better_ammunition(weapon->field_10);      \
        if (id != -1 test) {                                                                  \
            int count = weapon->field_10[0x88 / 4] - weapon->field_80;                        \
            if (count) {                                                                      \
                any = 1;                                                                      \
                weapon->FUN_0044ccf0(id, count);                                              \
            }                                                                                 \
        }                                                                                     \
    }
#define FILL_WEAPONS(test)                                                                    \
    int any = 0;                                                                              \
    for (int i = 0; i < 4; i++) {                                                             \
        Class_0072d8d4 *weapon = (Class_0072d8d4 *)FUN_005463a0(i);                           \
        if (weapon) {                                                                         \
            FILL_UP(test)                                                                     \
            weapon = (Class_0072d8d4 *)weapon->FUN_005463a0(0);                               \
            if (weapon) {                                                                     \
                FILL_UP(test)                                                                 \
            }                                                                                 \
        }                                                                                     \
    }
#define FILL_VEHICLE                                                                          \
    if ((FUN_00404110() & 0x8c00101) == 0x8c00101) {                                          \
        DWORD *values = field_10;                                                             \
        int count = values[0xd0 / 4] - ((Class_00735bc4 *)this)->field_198;                   \
        if (count) {                                                                          \
            any = 1;                                                                          \
            ((Class_00735bc4 *)this)->FUN_00533de0(values[0xcc / 4], count);                  \
        }                                                                                     \
    }

int Class_0072b6fc::FUN_004153b0()
{
    FILL_WEAPONS(&& 1)
    if ((FUN_00404110() & 0x10101) == 0x10101) {
        Class_0072c744 *building = (Class_0072c744 *)this;
        if (building->field_fc == 0x14) {
            int id = FUN_00477690()->field_8->field_58->FUN_0052bff0(building->field_224);
            if (id != -1 && building->field_150 == 0xd)
                building->FUN_0042f5b0(id);
        }
    }
    FILL_VEHICLE
    return any;
}

int Class_0072b6fc::FUN_004154f0()
{
    FILL_WEAPONS(&& (weapon->field_72 & 1))
    FILL_VEHICLE
    return any;
}

int Class_0072b6fc::FUN_00415640()
{
    FILL_WEAPONS(&& !(weapon->field_72 & 1))
    return any;
}

void Type_004127b0::FUN_00413220(const Type_004127b0 *from)
{
    copy(*from);
}

void Class_0072b6fc::FUN_0040c7a0()
{
    Class_00730aec::FUN_004a7da0();
}

// How long a way is, about: its longest side, half the next and a quarter
// of the shortest
static __forceinline int length_of(int x, int y, int z)
{
    if (x > z) {
        if (x > y) {
            if (y > z)
                return x + y / 2 + z / 4;
            return x + y / 4 + z / 2;
        }
        return y + x / 2 + z / 4;
    }
    if (z > y) {
        if (y > x)
            return z + x / 4 + y / 2;
        return z + x / 2 + y / 4;
    }
    return y + x / 4 + z / 2;
}

// By a circle's radius, in cells, and the row of its square, from 32 before
// the middle: the first and the last column in it, the middle one 32
extern "C" int DAT_0075a158[][64][2];

extern "C" WORD DAT_0073a894;           // the kinds of ground with water, by bit

// The kind of ground a unit stands on
static __forceinline int ground_under(Class_0072b6fc *unit)
{
    return ground(DAT_008dc8a0[unit->field_24.field_2 >> 8][unit->field_24.field_0 >> 8],
                  unit->field_24.layer());
}

Class_0072b6fc *Class_0072b6fc::FUN_004127c0(int kinds, unsigned players, int measure, int layers,
                                             int radius)
{
    int nearest = 0x7fffffff;
    int least = 0x7fffffff;
    int most = -1;
    int hottest = -1;
    Class_0072b6fc *best = 0;
    WORD bits = 0;
    WORD own = FUN_00477690()->field_8->field_30;
    if (players & 1)
        bits = FUN_00477690()->field_8->field_48;
    if (players & 2)
        bits |= FUN_00477690()->field_8->field_3c;
    if (players & 4)
        bits |= FUN_00477690()->field_8->field_46;
    if (players & 8)
        bits |= FUN_00477690()->field_8->field_30;
    if (kinds & 0x30)
        bits |= 0x8000;
    else
        bits &= 0x7fff;
    int x = field_24.field_0 >> 10;
    int y = field_24.field_2 >> 10;
    int layer = field_24.layer();
    const RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - radius < edges.left >> 2 ? edges.left >> 2 : x - radius;
    int right = x + radius < edges.right >> 2 ? x + radius : (edges.right - 1) >> 2;
    int top = y - radius < edges.top >> 2 ? edges.top >> 2 : y - radius;
    int bottom = y + radius < edges.bottom >> 2 ? y + radius : (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(DAT_008880a0[cell] & bits))
                continue;
            int i = -1;
            while (List<Inline>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object = ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (!(object->FUN_00477690() && (object->FUN_00477690()->field_8->field_30 & bits))
                    && !((kinds & 0x10) && (object->FUN_00404110() & 0x201) == 0x201
                         && (object->field_10[0x54 / 4] & 6))
                    && !((kinds & 0x20) && (object->FUN_00404110() & 0x201) == 0x201
                         && (object->field_10[0x54 / 4] & 0x80)
                         && (object->FUN_00404110() & 0x20201) != 0x20201))
                    continue;
                if (!object->FUN_0054b6c0(own) || object == this)
                    continue;
                if (object->field_10[0x4c / 4] & 8)
                    continue;
                Type_004127b0 at(object->field_24.field_0, object->field_24.field_2,
                                 object->field_24.field_4);
                if (at.layer() != layer)
                    continue;
                if (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46() && !(kinds & 2))
                    continue;
                if ((object->FUN_00404110() & 0xc00101) == 0xc00101) {
                    int moves = object->field_10[0x98 / 4] >> 3 & 7;
                    if ((moves == 2 || moves == 1 && 1 << ground_under(object) & DAT_0073a894)
                        && !(kinds & 1))
                        continue;
                }
                if ((object->FUN_00404110() & 0xc00101) == 0xc00101) {
                    int moves = object->field_10[0x98 / 4] >> 3 & 7;
                    if ((moves == 0 || moves == 1 && 1 << ground_under(object) & (WORD)DAT_0073a890
                         || object->FUN_0049bd90_s45()
                                && ((Class_00732688 *)object)->is_down())
                        && !(kinds & 4))
                        continue;
                }
                if ((object->FUN_00404110() & 0x10101) == 0x10101) {
                    if (!(kinds & 8))
                        continue;
                    if ((kinds & 0x40)
                        && (((Class_0072c744 *)object)->field_fc == 0x19
                            || ((Class_0072c744 *)object)->field_fc == 0x10))
                        continue;
                }
                int on = object->FUN_00546c40_s294();
                if (on & 1) {
                    if (!(layers & 2))
                        continue;
                } else if (on & 2) {
                    if (!(layers & 4))
                        continue;
                } else if (on & 0x10) {
                    if (!(layers & 8))
                        continue;
                } else if (!(layers & 1))
                    continue;
                switch (measure) {
                case 1: {
                    int length = length_of(size_of(field_24.field_0 - at.field_0),
                                           size_of(field_24.field_2 - at.field_2),
                                           size_of(field_24.field_4 - at.field_4));
                    if (length < nearest) {
                        nearest = length;
                        hold(best, object);
                    }
                    break;
                }
                case 2: {
                    int hp = object->GetHP();
                    if (hp < least) {
                        least = hp;
                        hold(best, object);
                    }
                    break;
                }
                case 4: {
                    int hp = object->GetHP();
                    if (hp > most) {
                        most = hp;
                        hold(best, object);
                    }
                    break;
                }
                case 8:
                    if ((object->FUN_00404110() & 0x101) == 0x101) {
                        int over = object->field_9a - object->field_10[0x48 / 4];
                        if (over > hottest) {
                            hottest = over;
                            hold(best, object);
                        }
                    }
                    break;
                case 16:
                    if (object->GetHP() < object->FUN_005463b0_s49()) {
                        int part = object->GetHP() * 100 / object->FUN_005463b0_s49();
                        if (part < least) {
                            least = part;
                            hold(best, object);
                        }
                    }
                    break;
                }
            }
        }
    }
    let_go(best);
    return best;
}

Class_0072c744 *Class_0072b6fc::FUN_00412f80(int kind)
{
    Type_004127b0 at(0, 0, 0);
    Class_0072c744 *best = 0;
    int nearest = 0x7fffffff;
    Class_0072bcd4 **buildings = FUN_00477690()->FUN_004cb610();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*buildings, i)) {
        Class_0072c744 *building = (Class_0072c744 *)(*buildings)->field_4[i];
        if (building->field_fc != kind)
            continue;
        if (best && !best->field_114 && building->field_114) {
            hold(best, building);
            at.FUN_00413220(&building->field_24);
            nearest = far_apart(field_24, at);
        } else {
            if (best && best->field_114 && !building->field_114)
                continue;
            at.field_0 = building->field_24.field_0;
            at.field_2 = building->field_24.field_2;
            at.field_4 = building->field_24.field_4;
            int length = far_apart(field_24, at);
            if (length < nearest) {
                nearest = length;
                hold(best, building);
            }
        }
    }
    let_go(best);
    return best;
}

// --- the base's own slots, empty, which other classes' share ---------------------

void Class_00730aec::FUN_004a7da0()
{
}

void Class_00730aec::FUN_0054b720(int, int, int, int, int)
{
}

Class_00730aec *Class_00730aec::FUN_005463a0(int)
{
    return 0;
}
