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
#include "command.h"

// The game's debug output's texts, by address
extern "C" const char DAT_00741084[];
extern "C" const char DAT_007410ac[];
extern "C" const char DAT_007410f8[];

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

int Class_0072b6fc::FUN_0040c020(int a)
{
    if (!FUN_00546620(a))
        return 0;
    int i;
    for (i = 0; i < 4; i++)
        clear(field_78[i], DAT_0072b6d8);
    for (i = 0; i < 4; i++)
        clear(field_88[i], DAT_0072b6d8);
    DWORD *values = field_10;
    field_60 = 0;
    field_a4 = (WORD)values[0x44 / 4];
    field_a6 = 0;
    field_a8 = 0;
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
    field_5c = one;
    field_c0 = 0;
    field_c2 = 0;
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
    field_a6 = field_a8 = (WORD)((FUN_00477690()->FUN_004c82b0()->field_e8 + 45) * field_a4 / 345);
    if (field_10[0x5c / 4] != -1 && FUN_00477690()->field_8->field_50) {
        Type_00675a30 *held = FUN_00675a30(field_10[0x5c / 4]);
        if (held) {
            if (field_9c)
                field_9c->FUN_00675910();
            field_9c = held;
        }
    }
}

// As it's destroyed: its weapons told they have no unit, and let go of
void Class_0072b6fc::FUN_0040c300()
{
    int i;
    for (i = 0; i < 4; i++)
        if (field_78[i]) {
            field_78[i]->field_38 = 0;
            clear(field_78[i], DAT_0072b6d8);
        }
    for (i = 0; i < 4; i++)
        if (field_88[i]) {
            field_88[i]->field_38 = 0;
            clear(field_88[i], DAT_0072b6d8);
        }
    FUN_00546730();
}

void Class_0072b6fc::FUN_0040c3d0()
{
    Class_00730aec::FUN_004a7da0();
    int i;
    for (i = 0; i < 4; i++)
        if (field_78[i])
            field_78[i]->FUN_004a7da0_s14();
    for (i = 0; i < 4; i++)
        if (field_88[i])
            field_88[i]->FUN_004a7da0_s14();
    clear(field_d4, DAT_0072b6d8);
    clear(field_d0, DAT_0072b6d8);
    field_dc.remove_all();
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
    return field_78[index];
}

int Class_0072b6fc::FUN_0040d0b0(Class_00730aec *weapon, int index, int b)
{
    DWORD *values = field_10;
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!field_78[index] && values[0x6c / 4 + index])
                break;
    }
    if (index >= 4)
        return 0;
    if (field_78[index] && !b)
        return 0;
    if (b)
        field_78[index]->FUN_00667c90(weapon, -1, 0);
    else {
        hold(field_78[index], weapon);
        field_78[index]->set_owner(this);
    }
    if ((weapon->FUN_00404110() & 0x102) == 0x102)
        field_ca |= 1;
    return 1;
}

int Class_0072b6fc::FUN_0040d180(Class_00730aec *weapon, int index)
{
    // The index found is dropped: the one tested is -1, the slot before
    int i;
    if (index == -1)
        for (i = 0; i < 4 && field_78[i] != weapon; i++)
            ;
    if (index < 4 && field_78[index] == weapon) {
        field_78[index]->field_38 = 0;
        clear(field_78[index], DAT_0072b6d8);
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_0040d210(int index)
{
    if (index != -1) {
        field_78[index]->field_38 = 0;
        clear(field_78[index], DAT_0072b6d8);
    } else
        for (int i = 0; i < 4; i++)
            if (field_78[i]) {
                field_78[i]->field_38 = 0;
                clear(field_78[i], DAT_0072b6d8);
            }
    return 1;
}

BYTE Class_0072b6fc::FUN_0040d2e0()
{
    return field_ca;
}

int Class_0072b6fc::FUN_0040d2f0()
{
    return field_a0;
}

void Class_0072b6fc::FUN_0040d300(Class_00730aec *weapon, Type_004127b0 *out)
{
    for (int i = 0; i < 4; i++)
        if (field_78[i] == weapon) {
            field_14->FUN_005f0100(i, 0, out);
            return;
        }
}

void Class_0072b6fc::FUN_0040d340(Class_00730aec *weapon, BYTE *a, BYTE *b)
{
    for (int i = 0; i < 4; i++)
        if (field_78[i] == weapon) {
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
    return field_88[index];
}

int Class_0072b6fc::FUN_0040d400(Class_00730aec *object, int index)
{
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!field_88[index])
                break;
    }
    if (index >= 4 || field_88[index])
        return 0;
    hold(field_88[index], object);
    field_88[index]->set_owner(this);
    return 1;
}

int Class_0072b6fc::FUN_0040d4a0(Class_00730aec *object, int index)
{
    int i;
    if (index == -1)
        for (i = 0; i < 4 && field_88[i] != object; i++)
            ;
    if (index < 4 && field_88[index] == object) {
        field_88[index]->field_38 = 0;
        clear(field_88[index], DAT_0072b6d8);
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_0040d540(int index)
{
    if (index != -1) {
        field_88[index]->field_38 = 0;
        clear(field_88[index], DAT_0072b6d8);
    } else
        for (int i = 0; i < 4; i++)
            if (field_88[i]) {
                field_88[i]->field_38 = 0;
                clear(field_88[i], DAT_0072b6d8);
            }
    return 1;
}

void Class_0072b6fc::FUN_0040d610(int a)
{
    if (a == 0) {
        if (field_74)
            field_74->FUN_004c4150(this);
    } else if (a == 2) {
        field_dc.remove_all();
        field_f0 = -1;
    }
    FUN_005467b0(a);
}

void Class_0072b6fc::FUN_0040d6e0()
{
    for (int i = 0; i < 4; i++)
        if (field_78[i])
            field_78[i]->FUN_004a7da0_s61();
    if (!field_74 || field_74->field_11c > 1)
        if ((FUN_00404110() & 0x10101) == 0x10101)
            FUN_00477690()->FUN_004cb510(0x17, &field_28, 0);
        else
            FUN_00477690()->FUN_004cb510(0xf, &field_28, 0);
    Class_00730aec::FUN_004a7da0();
}

void Class_0072b6fc::FUN_0040d750()
{
    Class_00730aec::FUN_00477960();
    for (int i = 0; i < 4; i++)
        if (field_78[i])
            field_78[i]->FUN_00477960();
}

int Class_0072b6fc::FUN_0040d780(int a, int b)
{
    int result = Class_00730aec::FUN_00477b80(a, b);
    for (int i = 0; i < 4; i++)
        if (field_78[i])
            field_78[i]->FUN_00477b80(0, 0);
    return result;
}

void Class_0072b6fc::FUN_0040d7d0(int shield)
{
    if (shield != -1 && field_10[0x64 / 4] != -1) {
        int id = (field_10[0x64 / 4] & 0xffff0000) + shield;
        field_b0 = shield;
        if (id == -1)
            return;
        Type_00550230 *values = entry_values(id);
        if (values) {
            field_ac = 1;
            field_b6 = field_b4 = (WORD)values[1].word;
            field_b8 = (signed char)values[2].word;
            field_b9 = 0;
            return;
        }
    }
    field_ac = 0;
}

void Class_0072b6fc::FUN_0040d860(int a)
{
    field_98 = a;
}

int Class_0072b6fc::FUN_0040d870()
{
    return field_98;
}

// Hit: a shield takes what it can of the kinds with bit 2, and lets bit 1's
// by; its strings call it Hit
int Class_0072b6fc::Hit(const Type_004127b0 *position, int b, int amount, unsigned kinds)
{
    if (field_ac && field_b4 > 0) {
        if (kinds & 4) {
            if (amount > field_b4) {
                amount -= field_b4;
                field_b4 = 0;
                if (!field_b9)
                    field_b9 = field_b8;
                ::FUN_004a7da0(DAT_00741084, 0);
            } else {
                field_b4 -= amount;
                if (!field_b9)
                    field_b9 = field_b8;
                ::FUN_004a7da0(DAT_00741084, field_b4);
                return 0;
            }
        } else if (!(kinds & 2))
            return 0;
    }
    return Class_007372b8::FUN_0054a1c0(position, b, amount, kinds);
}

// Hit by a laser wall, as its strings call it: what the shield leaves goes
// to its temperature, and over the most it takes destroys it
int Class_0072b6fc::HitByLaserWall(int amount)
{
    if (field_ac && field_b4 > 0) {
        if (amount > field_b4) {
            amount -= field_b4;
            field_b4 = 0;
            if (!field_b9)
                field_b9 = field_b8;
            ::FUN_004a7da0(DAT_007410f8, 0);
        } else {
            field_b4 -= amount;
            if (!field_b9)
                field_b9 = field_b8;
            ::FUN_004a7da0(DAT_00741084, field_b4);
            return 0;
        }
    }
    field_a6 += amount;
    ::FUN_004a7da0(DAT_007410ac, field_a6, field_a4);
    if (field_a6 > field_a4) {
        FUN_004778d0(0, 0);
        return 1;
    }
    if (!field_aa)
        field_aa = 10;
    return 0;
}

void Class_0072b6fc::FUN_0040dde0(int a)
{
    for (int i = 0; i < 4; i++)
        if (field_78[i])
            field_78[i]->FUN_00547ac0_s17(a);
}

Class_0073d150 *Class_0072b6fc::FUN_0040de10()
{
    return field_d0;
}

void Class_0072b6fc::FUN_0040de20()
{
    clear(field_d0, DAT_0072b6d8);
}

int Class_0072b6fc::FUN_0040de70(Class_00733b90 *part)
{
    field_70 = part;
    if (part) {
        int held = part->field_20;
        field_a0 = (BYTE)held;
        field_60 |= FUN_00477690()->field_24;
    }
    return 1;
}

void Class_0072b6fc::FUN_0040deb0(int player)
{
    field_a0 = (BYTE)player;
    if (FUN_0054b6c0(DAT_0078b094))
        FUN_00547ac0_s318(1);
}

Class_00733594 *Class_0072b6fc::FUN_0040def0()
{
    return field_74;
}

int Class_0072b6fc::FUN_0040df00(Class_00733594 *list, int b)
{
    if (field_74 && b && !field_74->FUN_004c25a0(this, 0, 0, 0))
        return 0;
    field_74 = list;
    if (list && !list->FUN_004c2a70(this)) {
        field_74 = 0;
        return 0;
    }
    return 1;
}

int Class_0072b6fc::FUN_0040df50(Class_00733594 *list)
{
    field_74 = list;
    return 1;
}

// A command done, or dropped (done 0): the next begun. While they repeat,
// one dropped is taken out, and after the last comes the first again
void Class_0072b6fc::FUN_0040e4b0(Class_0072dd94 *command, int done)
{
    if (field_74) {
        field_74->FUN_0040e4b0(command, done);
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

// Slot 20 called with 0xff or 0, by the time of day (the tick's bits 6 to
// 13): 0 from 0x51 to 0xc2, at a random tick of the eleven values before
// and after, and 0xff the rest of the time or in a tunnel
void Class_0072b6fc::FUN_0040e6e0()
{
    if ((field_28.field_4 & ~0x1fff) == 0x2000) {
        FUN_00477de0(0xff);
        return;
    }
    int time = (DAT_00767a50 >> 6) & 0xff;
    if (time > 0x50 && time < 0xc3) {
        if (field_40 != 0)
            FUN_00477de0(0);
    } else if (time < 0x46 || time > 0xcd) {
        if (field_40 != 0xff)
            FUN_00477de0(0xff);
    } else if (time <= 0x50) {
        if (field_40 != 0 && chance())
            FUN_00477de0(0);
    } else if (time >= 0xc3) {
        if (field_40 == 0 && chance())
            FUN_00477de0(0xff);
    } else
        FUN_00477de0(0xff);
}

int Class_0072b6fc::FUN_0040ed30()
{
    int most = field_10[0x54 / 4];
    for (int i = 0; i < 4; i++)
        if (field_78[i]) {
            int one = field_78[i]->FUN_0049bd90();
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
    int hurt = field_44 < most;
    int jammed = field_a2 > 0;
    if (both) {
        if (hurt) {
            if ((field_44 += hp) >= most) {
                field_44 = most;
                hurt = 0;
            }
        } else if (jammed) {
            int left = field_a2 - electronics;
            if (left < 0)
                left = 0;
            field_a2 = (WORD)left;
            if ((field_4 & 8) && field_a2 <= field_10[0x48 / 4])
                FUN_00411e70();
        }
    } else {
        if (jammed) {
            int left = field_a2 - electronics;
            if (left < 0)
                left = 0;
            field_a2 = (WORD)left;
            if ((field_4 & 8) && field_a2 <= field_10[0x48 / 4])
                FUN_00411e70();
        } else if (hurt) {
            if ((field_44 += hp) >= most) {
                field_44 = most;
                hurt = 0;
            }
        }
    }
    if (!hurt && field_a2 <= field_10[0x48 / 4] >> 1)
        return 1;
    return 0;
}

// Given to a player's part, from its own: out of the list it's in, its
// commands dropped unless the two are friends, and its cell's counts moved
void Class_0072b6fc::FUN_00410030(Class_00733b90 *part, int b)
{
    field_cf = 0;
    if (field_74)
        field_74->FUN_004c25a0(this, 0, 0, 1);
    field_98 = -1;
    Class_00733b90 *old = FUN_00477690();
    if (!old->is_friend(part)) {
        field_dc.FUN_0056cee0(0, -1, 1);
        field_d8 = 0;
        field_f0 = -1;
    }
    if (field_4 & 4)
        count_out(field_28.field_0 >> 10, field_28.field_2 >> 10, FUN_00477690()->field_1c);
    FUN_004776b0(part);
    if (!field_9c && field_10[0x5c / 4] != -1 && FUN_00477690()->field_8->field_50) {
        Type_00675a30 *held = FUN_00675a30(field_10[0x5c / 4]);
        if (held) {
            if (field_9c)
                field_9c->FUN_00675910();
            field_9c = held;
        }
    }
    if (FUN_0049bd90_s295() && DAT_00767a68)
        DAT_00767a68->FUN_0047f9e0(this);
    if (field_4 & 4)
        count_in(field_28.field_0 >> 10, field_28.field_2 >> 10, FUN_00477690()->field_1c);
    field_a0 = (BYTE)FUN_00477690()->field_20;
    if (FUN_0054b6c0(DAT_0078b094))
        FUN_00547ac0_s318(1);
}

void Class_0072b6fc::FUN_00410200()
{
    field_a2 = 0;
    FUN_00411e70();
}

WORD Class_0072b6fc::FUN_00410220()
{
    WORD most = FUN_0054b6a0();
    return (WORD)(most + most * DAT_0075e178[field_c2][1] / 100);
}

WORD Class_0072b6fc::FUN_00410260()
{
    if (field_ac)
        return field_b4;
    return 0;
}

WORD Class_0072b6fc::FUN_00410280()
{
    if (field_ac)
        return field_b6;
    return 0;
}

WORD Class_0072b6fc::FUN_004102a0()
{
    if (field_cb & 0x22) {
        int rank = (field_cc & 0xf) + field_c2;
        if (rank > 8)
            return 8;
        return (WORD)rank;
    }
    return field_c2;
}

WORD Class_0072b6fc::FUN_004102d0()
{
    return 8;
}

WORD Class_0072b6fc::FUN_004102e0()
{
    return field_a6;
}

WORD Class_0072b6fc::FUN_004102f0()
{
    return field_a4;
}

WORD Class_0072b6fc::FUN_00410300()
{
    return field_a2;
}

WORD Class_0072b6fc::FUN_00410310()
{
    return 0x400;
}

WORD Class_0072b6fc::FUN_00410320()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (field_78[i])
            sum += field_78[i]->GetAmmo();
    return sum;
}

WORD Class_0072b6fc::FUN_00410350()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (field_78[i])
            sum += field_78[i]->FUN_005463b0_s59();
    return sum;
}

void Class_0072b6fc::FUN_00410380(int a)
{
    field_a8 = (WORD)((a + 45) * field_a4 / 345);
    if (field_a6 <= field_a8) {
        field_a6 = field_a8;
        field_aa = 0;
    } else if (!field_aa)
        field_aa = 10;
}

void Class_0072b6fc::FUN_004103e0(int a)
{
    if ((field_c4 & DAT_0078b094) && !(field_60 & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_c4 = field_60;
    field_60 = FUN_00477690()->field_24;
    field_c8 = field_c6;
    field_c6 = 0;
    field_cb <<= 4;
}

int Class_0072b6fc::FUN_00410450(WORD bits)
{
    return (field_c4 | field_60) & bits;
}

WORD Class_0072b6fc::FUN_00410480()
{
    return field_60 | field_c4;
}

int Class_0072b6fc::FUN_00410490(WORD bits)
{
    return (field_c8 | field_c6) & bits;
}

int Class_0072b6fc::FUN_004104c0(WORD bits)
{
    WORD all = field_c8 | field_c6;
    if (all && !(all & bits)) {
        Class_00733b90 *part = FUN_00477690();
        if (!((field_c4 | field_60) & ~part->field_24))
            return 1;
    }
    return 0;
}

void Class_0072b6fc::FUN_00410520(WORD bits)
{
    if ((DAT_0078b094 & bits) && !(field_c4 & bits)) {
        field_60 |= bits;
        FUN_00547ac0_s318(1);
        return;
    }
    field_60 |= bits;
}

void Class_0072b6fc::FUN_00410560(WORD bits)
{
    field_60 |= bits;
}

void Class_0072b6fc::FUN_00410570(WORD bits)
{
    if (!field_40)
        field_c6 |= bits;
}

void Class_0072b6fc::FUN_00410590()
{
    field_cb |= 1;
}

void Class_0072b6fc::FUN_004105a0(BYTE a)
{
    field_cb |= 2;
    field_cc = (field_cc & 0xfff0) | a;
}

void Class_0072b6fc::FUN_004105d0(BYTE a)
{
    field_cb |= 4;
    field_cc = (field_cc & 0xff0f) | (a << 4);
}

void Class_0072b6fc::FUN_00410610(BYTE a)
{
    field_cb |= 8;
    field_cc = (field_cc & 0xf0ff) | (a << 8);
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
            field_9c, a, field_44 > most * 2 / 3 ? 0 : field_44 > most / 3 ? 1 : 2);
    }
}

void Class_0072b6fc::FUN_00410720(int a, const Type_004127b0 *position)
{
    if (FUN_00477690()->FUN_004c8260()) {
        WORD most = FUN_005463b0_s49();
        FUN_00477690()->FUN_004cb3d0(
            field_9c, a, position, field_44 > most * 2 / 3 ? 0 : field_44 > most / 3 ? 1 : 2);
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
    if (FUN_00477690()->field_26 == 1)
        FUN_00477690()->FUN_004cb420(5, 0);
    else
        FUN_00477690()->FUN_004cb420(4, 0);
}

void Class_0072b6fc::FUN_00410840()
{
    if (FUN_00477690()->field_26 == 1)
        FUN_00477690()->FUN_004cb510(7, &field_28, 0);
    else
        FUN_00477690()->FUN_004cb510(6, &field_28, 0);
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
        field_c0++;
        int rank;
        for (rank = 0; rank <= 8; rank++)
            if (field_c0 < DAT_00740fd0[rank])
                break;
        if (rank != field_c2) {
            WORD before = FUN_005463b0_s49();
            field_c2 = (BYTE)rank;
            WORD after = FUN_005463b0_s49();
            field_44 = (WORD)(field_44 * after / before);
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
                 && (other->field_28.field_4 & ~0x1fff) == 0x2000)
            && kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15)
        {
            int player = other->FUN_00477690()->field_1c;
            part->field_134.field_6c[player]++;
        }
    }
}

void Class_0072b6fc::FUN_00410b20(int number, int a, int b)
{
    if (number != -1) {
        Class_00730aec *weapon = FUN_005463a0(number / 2);
        if (weapon) {
            if (number & 1) {
                weapon = weapon->FUN_005463a0(0);
                if (weapon)
                    weapon->FUN_005e4480(a, b);
            } else
                weapon->FUN_005e4480(a, b);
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
        if (field_78[i])
            field_78[i]->FUN_00477de0(a);
    field_40 = (BYTE)a;
}

void Class_0072b6fc::FUN_00410bf0(BYTE a)
{
    field_ce = a;
    if (a == 1) {
        if (!(field_4 & 8))
            FUN_00477de0(0xff);
    } else if (a == 2)
        FUN_00477de0(0);
}

int Class_0072b6fc::FUN_00410c30()
{
    return field_ce;
}

void Class_0072b6fc::FUN_00410c40(Type_004127b0 *position, int *facing)
{
    position->field_0 = field_28.field_0;
    position->field_2 = field_28.field_2;
    position->field_4 = field_28.field_4;
    if ((char)(*facing & 0x1f) < 0xf)
        *facing = (BYTE)*facing & 0xe0;
    else
        *facing = (BYTE)(((BYTE)*facing & 0xe0) + 0x20);
}

int Class_0072b6fc::FUN_00410c90()
{
    DWORD *values = field_10;
    if (values[0x64 / 4] != -1 && field_b0 != (int)values[0x68 / 4]) {
        int id = FUN_00477690()->field_8->field_54->better_shield(values);
        if (id != -1)
            return (int)(id & 0xffff) > field_b0;
    }
    return 0;
}

int Class_0072b6fc::FUN_00410cf0()
{
    DWORD *values = field_10;
    if (values[0x64 / 4] != -1 && field_b0 != (int)values[0x68 / 4]) {
        int id = FUN_00477690()->field_8->field_54->better_shield(values);
        if (id != -1 && (int)(id & 0xffff) > field_b0) {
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
            int id = FUN_00477690()->field_8->field_54->better_part(weapon->field_c);
            if (id != -1 && (unsigned)(id & 0xffff) > (weapon->field_c & 0xffff))
                return 1;
            weapon = weapon->FUN_005463a0(0);
            if (weapon) {
                id = FUN_00477690()->field_8->field_54->better_part(weapon->field_c);
                if (id != -1 && (unsigned)(id & 0xffff) > (weapon->field_c & 0xffff))
                    return 1;
            }
        }
    }
    return 0;
}

int Class_0072b6fc::FUN_00411330()
{
    int id = FUN_00477690()->field_8->field_54->better_kind(field_c);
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
        if (field_b0 != -1) {
            values = entry_values(field_b0 + group);
            if (!values)
                return;
            cost -= values[0].word;
        }
        if (FUN_00477690()->field_48 < cost) {
            if (FUN_00477690()->field_26 == 1)
                FUN_00477690()->FUN_004cb420(5, 0);
            else
                FUN_00477690()->FUN_004cb420(4, 0);
            FUN_00477690()->FUN_004cdbb0(this, 0);
        } else {
            if ((FUN_00404110() & 0x10101) == 0x10101)
                FUN_00477690()->FUN_004c9110(cost, 10);
            else
                FUN_00477690()->FUN_004c9110(cost, 11);
            field_bc += cost;
            FUN_00547ac0_s10(shield);
            Class_00733b90 *part = FUN_00477690();
            part->field_134.field_4c++;
            FUN_00477690()->FUN_004cdbb0(this, 3);
        }
    } else {
        field_ac = 0;
        field_b4 = 0;
        field_b6 = 0;
        field_b8 = 0;
        field_b9 = 0;
        field_b0 = -1;
        Class_00733b90 *part = FUN_00477690();
        part->field_134.field_4c++;
        FUN_00477690()->FUN_004cdbb0(this, 3);
    }
}

// Made the better one of its kind its player has, if that's of the same
// kind of object: its values, its mesh, its hit points in proportion
void Class_0072b6fc::FUN_00411ce0()
{
    int id = FUN_00477690()->field_8->field_54->better_kind(field_c);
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
                field_46 = (WORD)field_10[0x38 / 4];
                WORD after = FUN_005463b0_s49();
                field_44 = (WORD)(field_44 * after / before);
                field_a4 = (WORD)field_10[0x44 / 4];
                field_a8 = (WORD)((FUN_00477690()->FUN_004c82b0()->field_e8 + 45) * field_a4 / 345);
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
    field_cf = field_1c & 0xf0;
    field_1c &= 0xf;
}

void Class_0072b6fc::FUN_00411e70()
{
    field_4 &= ~8;
    field_1c |= field_cf;
    if (field_ce == 1)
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
    if ((field_28.field_4 & ~0x1fff) == 0) {
        FUN_0040ed90();
    } else
        FUN_0040f650();
    FUN_004a7da0_s354();
}

// Its position with its mesh's slot 0 on top, turned as it is, and the
// first cell's height of its first weapon's mesh, or of its own if it has
// no such slot
void Class_0072b6fc::FUN_00414f00(Type_004127b0 *position, int *facing)
{
    Type_004127b0 slot(0, 0, 0);
    field_14->FUN_005f0030(0, field_2e, &slot);
    if (slot.field_0 != 0x8000) {
        position->copy(field_28);
        position->field_0 += slot.field_0;
        position->field_2 += slot.field_2;
        position->field_4 += slot.field_4;
        if (FUN_005463a0(0))
            position->field_4 += FUN_005463a0(0)->field_14->field_17c[0];
    } else {
        position->copy(field_28);
        position->field_4 += field_14->field_17c[0];
    }
    *facing = field_2e;
}

int Class_0072b6fc::FUN_00414fe0()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon) {
            if ((weapon->FUN_00404110() & 0x102) == 0x102
                && (((Class_0072d8d4 *)weapon)->field_78_bytes[1] & 1))
                return 1;
            weapon = weapon->FUN_005463a0(0);
            if (weapon && (weapon->FUN_00404110() & 0x102) == 0x102
                && (((Class_0072d8d4 *)weapon)->field_78_bytes[1] & 1))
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
    position->field_0 = field_28.field_0;
    position->field_2 = field_28.field_2;
    position->field_4 = field_28.field_4;
    *facing = field_2e;
}

int Class_0072b6fc::FUN_004152f0()
{
    WORD most = FUN_005463b0_s49();
    if (field_44 < most) {
        field_44 = most;
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415310()
{
    if (field_aa) {
        field_aa = 0;
        field_a6 = field_a8;
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415340()
{
    if (field_a2 > 0) {
        field_a2 = 0;
        if (field_4 & 8)
            FUN_00411e70();
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415370()
{
    if (field_ac && field_b9 > 0) {
        field_b9 = 0;
        field_b4 = field_b6;
        return 1;
    }
    return 0;
}

int Class_0072b6fc::FUN_00415750(int shield)
{
    if ((field_ac && field_b0 < min(shield, (int)field_10[0x68 / 4]))
        || (!field_ac && field_10[0x64 / 4] != -1)) {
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
    for (; count--; found++)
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
            if ((weapon->FUN_00404110() & 0x102) == 0x102 && (weapon->field_78_bytes[1] & 1)
                && weapon->field_10[0x88 / 4] - weapon->field_84 != 0)
                return 1;
            weapon = (Class_0072d8d4 *)weapon->FUN_005463a0(0);
            if (weapon && (weapon->FUN_00404110() & 0x102) == 0x102
                && (weapon->field_78_bytes[1] & 1)
                && weapon->field_10[0x88 / 4] - weapon->field_84 != 0)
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
        int id = FUN_00477690()->field_8->field_54->better_ammunition(weapon->field_10);      \
        if (id != -1 test) {                                                                  \
            int count = weapon->field_10[0x88 / 4] - weapon->field_84;                        \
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
    FILL_VEHICLE
    return any;
}

int Class_0072b6fc::FUN_004154f0()
{
    FILL_WEAPONS(&& (weapon->field_78_bytes[1] & 1))
    FILL_VEHICLE
    return any;
}

int Class_0072b6fc::FUN_00415640()
{
    FILL_WEAPONS(&& !(weapon->field_78_bytes[1] & 1))
    return any;
}

void Type_004127b0::FUN_00413220(const Type_004127b0 *from)
{
    copy(*from);
}

int Class_0072b6fc::FUN_0040c7a0()
{
    return Class_00730aec::FUN_004a7da0();
}
