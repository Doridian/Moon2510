// The weapons (Class_0072d8d4, src/weapon.h): made, put on a unit, loaded,
// given a target, turned to it and fired. The paths of the shots (0x453620 on)
// aren't here.
#include <windows.h>
#include <math.h>
#include "weapon.h"
#include "building.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "research.h"
#include "serial.h"
#include "unitbase.h"

// The null object the weapons store in a slot they clear: 0, in .rdata
static Class_0073d150 *const DAT_0072d8d0 = 0;

// The angle of a slope, in 256ths of a turn: by 256 times the slope, -256 to
// 256
extern "C" const int DAT_00757140[];

// The sine and cosine of a direction, 256 a turn
extern "C" float DAT_00a69900[256];
extern "C" float DAT_00a69d00[256];

// By tile: how high what stands on it is, and the ground
extern "C" WORD DAT_0099c8b8[256][256];
extern "C" WORD DAT_008180a0[256][256];

// By square of four tiles, 64 a row: the bits of the players that see it
extern "C" WORD DAT_008880a0[];

// What a shot meets at a point: 3 an object, held, and 4 the ground
extern "C" int __stdcall FUN_004a3020(const Type_004127b0 *position, Class_0073d150 **object,
                                      Class_00730aec *from, int a);
// How high it is at a tile, in its layer
extern "C" int __stdcall FUN_004a2f70(unsigned x, unsigned y, unsigned layer);

// Room for the two kinds of a shot's flash, from their pools
extern "C" void *__stdcall FUN_0045ff50(unsigned size);
extern "C" void *__stdcall FUN_004601b0(unsigned size);

// Room for a shot, from their pool
extern "C" void *__stdcall FUN_0045fcf0(unsigned size);

// An entry's id as it's saved: by its name (0x476ea0 reads, 0x476f40 writes)
extern "C" void __stdcall FUN_00476ea0(Class_0073d078 *stream, int *id);
extern "C" void __stdcall FUN_00476f40(Class_0073d078 *stream, int id);

// --- the parts of its functions they have inline ----------------------------

// The values of an entry of the parameters
static __forceinline Type_00550230 *values_of(int entry)
{
    return DAT_00767ac0.field_4.field_4[entry >> 16].entry((WORD)entry)->field_18;
}

// Whether an object is live, and on the map
static __forceinline int is_there(const Class_0073d150 *object)
{
    return object && object->field_4 & 2 && object->field_4 & 4;
}

// The best ammunition a player has for a weapon, or -1
static inline int better_ammunition(Class_00735134 *research, const Type_0044c910 *weapon)
{
    return research->FUN_0052bff0(weapon->field_64);
}

// The ticks until a weapon looks at its target again: fewer on a building
static __forceinline int look_again(const Class_0072d8d4 *weapon)
{
    return weapon->field_72 & 8 ? 30 : 40;
}

// Whether it has the ammunition it waits for
static __forceinline int is_loaded(const Class_0072d8d4 *weapon)
{
    return weapon->field_80 >= weapon->field_90 || !(weapon->field_72 & 1);
}

// Turned back, if it was turning or firing
static __forceinline void turn_back(Class_0072d8d4 *weapon)
{
    if (weapon->field_68 == 3 || weapon->field_68 == 4 || weapon->field_68 == 5) {
        weapon->field_78 = 40;
        weapon->field_68 = 6;
        weapon->field_6c = look_again(weapon);
    }
}

// Turned to its target
static __forceinline void turn_to(Class_0072d8d4 *weapon)
{
    if (weapon->field_72 & 0x60) {
        weapon->field_68 = 4;
        weapon->field_78 = 0;
        weapon->field_6c = 0;
    } else {
        weapon->field_68 = 3;
        weapon->field_78 = 0;
        weapon->field_6c = 0;
        weapon->field_d4 = 1;
        weapon->field_d8 = 1;
    }
}

// The frame of its mesh's third animation
static __forceinline void set_frame(Class_0072d8d4 *weapon, int frame)
{
    if (frame < weapon->field_14->frames(2))
        weapon->field_34[2] = (BYTE)frame;
}

// The next live element of an array, those no longer live let go of: as
// 0x455890 has it out of line and the others inline
template <class Release, class Array>
static __forceinline int next_shot(Array *&list, int *index, Release * = 0)
{
    if (!list)
        return 0;
    if (*index >= list->field_8)
        return 0;
    ++*index;
    while (*index < list->field_8) {
        if (list->field_4[*index]->field_4 & 1)
            return 1;
        Array *array = list;
        int at = *index;
        int move = array->field_8 - (at + 1);
        Class_0073d150 **gone = (Class_0073d150 **)array->field_4 + at;
        for (int count = 1; count; count--, gone++)
            Release::let_go(gone);
        if (move)
            memcpy(&array->field_4[at], &array->field_4[at + 1], move * sizeof *array->field_4);
        array->field_8--;
    }
    return 0;
}

// The same as 0x4526f0 has it: as the other lists' walks are (src/lists.h)
struct Listed {
};

static __forceinline int next_shot(Class_0072dd6c *&list, int *index, Listed *)
{
    return List<ByDeleting>::next_live_at(list, *index);
}

// Its shots ended, if it's firing, as its functions have it inline: the
// elements are let go of in one form (src/lists.h) as they're walked, in
// another as the array is emptied
template <class Walk, class Release>
struct Shots {
    static __forceinline void remove(Class_0072dd6c *shots)
    {
        if (shots && shots->field_8 > 0) {
            Class_0073d150 **gone = (Class_0073d150 **)shots->field_4;
            for (int count = shots->field_8; count; count--, gone++)
                Release::let_go(gone);
            shots->field_8 = 0;
        }
    }

    static __forceinline void end(Class_0072d8d4 *weapon)
    {
        if (weapon->field_68 == 5) {
            int i = -1;
            while (next_shot(weapon->field_dc, &i, (Walk *)0))
                weapon->field_dc->field_4[i]->FUN_0049e670();
            remove(weapon->field_dc);
            weapon->field_74 = 0;
            set_frame(weapon, 0);
        }
    }
};

// The same with the walk out of line
struct Walked {
    int index;
};

static __forceinline Walked walked(int index)
{
    Walked walked;
    walked.index = index;
    return walked;
}

static __forceinline void end_shots_called(Class_0072d8d4 *weapon)
{
    Walked shots = walked(-1);
    if (weapon->field_68 == 5) {
        shots = walked(-1);
        while (((Type_00455890 *)&weapon->field_dc)->FUN_00455890(&shots.index))
            weapon->field_dc->field_4[shots.index]->FUN_0049e670();
        Shots<ByDeleting, ByDeleting>::remove(weapon->field_dc);
        weapon->field_74 = 0;
        set_frame(weapon, 0);
    }
}

// Its target's fields cleared
static __forceinline void no_target(Class_0072d8d4 *weapon)
{
    weapon->field_a0 = 0;
    weapon->field_d0 = 0;
    weapon->field_d4 = 0;
    weapon->field_d8 = 1;
    weapon->field_bc = 0;
}

static __forceinline void drop_target(Class_0072d8d4 *weapon)
{
    clear(weapon->field_a8, DAT_0072d8d0);
    clear(weapon->field_e0, DAT_0072d8d0);
    no_target(weapon);
}

// Where it fires from
static __forceinline void muzzle(Class_0072d8d4 *weapon, Type_004127b0 *position, BYTE *facing)
{
    weapon->unit()->FUN_004152c0(position, facing);
    position->field_4 += weapon->field_66;
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5 || weapon->field_72 & 8)
        position->field_4 += weapon->field_ec;
}

// The same, as its own function has it
static __forceinline void muzzle_apart(Class_0072d8d4 *weapon, Type_004127b0 *position, BYTE *facing)
{
    weapon->unit()->FUN_004152c0(position, facing);
    position->field_4 += weapon->field_66;
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5)
        position->field_4 += weapon->field_ec;
    else if (weapon->field_72 & 8)
        position->field_4 += weapon->field_ec;
}

// A position cleared
static __forceinline void clear(Type_004127b0 &position)
{
    position.field_0 = 0;
    position.field_2 = 0;
    position.field_4 = 0;
}

// The higher of two
static __forceinline int higher(int a, int b)
{
    return a < b ? b : a;
}

// The nearest whole number, by the FPU (the original's code has it inline)
static __forceinline void nearest(float value, int *at)
{
#ifdef PORT
    *at = (int)lrintf(value);
#else
    __asm {
        fld value
        mov eax, at
        fistp dword ptr [eax]
    }
#endif
}

// A place turned by a heading
static __forceinline void turn(BYTE heading, const Type_004127b0 &place, int *x, int *y)
{
    float across = DAT_00a69d00[heading];
    float along = DAT_00a69900[heading];
    int a, b, c, d;
    nearest((short)place.field_0 * along, &a);
    nearest((short)place.field_2 * across, &b);
    nearest((short)place.field_0 * across, &c);
    nearest((short)place.field_2 * along, &d);
    *x = a - b;
    *y = d + c;
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// About how long a way is: the longest of its three, half the next and a
// quarter of the last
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

// How high a tile is, or the tunnels' middle under it
static __forceinline int height(int x, int y, WORD layer)
{
    if (!layer)
        return higher(DAT_0099c8b8[y][x], DAT_008180a0[y][x] & 0x1fff);
    return 0x800;
}

// Whether two parts' players are enemies
struct Players {
    unsigned bits;
};

static __forceinline Players both(WORD a, WORD b)
{
    Players players;
    players.bits = a & b;
    return players;
}

static __forceinline int is_enemy(Class_00733b90 *part, Class_00733b90 *other)
{
    return other && both(part->field_8->field_48, other->field_8->field_30).bits;
}

static __forceinline int is_unit(Class_0073d150 *object)
{
    return (object->FUN_00404110() & 0x101) == 0x101;
}

// Its rockets put on it, as many as it shows
static __forceinline void show_rockets(Class_0072d8d4 *weapon)
{
    if (weapon->field_80 > 4)
        weapon->field_80 = 4;
    int entry = values_of(weapon->field_7c)[0x64 / 4].word;
    if (entry == -1)
        entry = weapon->field_7c;
    for (int i = 0; i < weapon->field_80; i++) {
        Class_00733060 *made = (Class_00733060 *)FUN_006f32e0(sizeof(Class_00733060));
        Class_00733060 *rocket = made ? made->FUN_004bdae0() : 0;
        rocket->FUN_004768f0(entry);
        weapon->FUN_00630160_s34(rocket, -1);
        release(rocket);
    }
}

// How long it loads, by its unit's rank
static __forceinline void set_loading(Class_0072d8d4 *weapon)
{
    int ticks = weapon->values()->field_7c;
    weapon->field_84 = ticks - weapon->unit()->FUN_00410b80(3) * ticks / 100;
    weapon->field_88 = weapon->values()->field_84;
}

// The angle from a point to another: 0 up, 0x40 right
static inline int angle_to(int from_x, int from_y, int to_x, int to_y)
{
    int x = to_x - from_x;
    int y = to_y - from_y;
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return DAT_00757140[y * 256 / x] + 0x40;
            return 0x80 - DAT_00757140[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - DAT_00757140[-(y * 256 / x)] & 0xff;
        return DAT_00757140[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - DAT_00757140[-(y * 256 / x)];
        return DAT_00757140[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return DAT_00757140[y * 256 / x] + 0xc0;
    return 0x100 - DAT_00757140[x * 256 / y];
}

// An angle by its high three bits, up from the last of the low ones
static inline BYTE eighth(BYTE angle)
{
    if ((angle & 0x1f) < 15)
        return angle & 0xe0;
    return (angle & 0xe0) + 0x20;
}

// --- made and let go of ------------------------------------------------------

Class_0072d8d4 *Class_0072d8d4::FUN_0044c760()
{
    FUN_0045dac0();
    field_a8 = 0;
    clear(field_ae);
    clear(field_b4);
    clear(field_c2);
    clear(field_c8);
    field_dc = 0;
    field_e0 = 0;
    field_f0 = 0;
    clear(field_f4);
    clear(field_fa);
    set_vftable(this, &vftable);
    field_94 = 0;
    field_9c = 0;
    field_72 = 0;
    field_7c = -1;
    field_6c = 0;
    field_78 = 0;
    field_ac = 0xff;
    field_a4 = 1;
    field_68 = 0;
    field_101 = 0;
    return this;
}

Class_0072d8d4 *Class_0072d8d4::FUN_0044c840(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_f0);
    let_go(field_e0);
    if (field_dc) {
        field_dc->FUN_004559d0(1);
        field_dc = 0;
    }
    let_go(field_a8);
    FUN_0045dba0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072d8d4::FUN_0044c910(int entry)
{
    if (!FUN_0045dc30(entry))
        return 0;
    field_8c = values()->field_5c;
    switch (values()->field_78) {
    case 1:
        field_90 = field_8c;
        break;
    case 2:
        field_90 = field_8c / 2;
        break;
    case 0:
        field_90 = 1;
        break;
    default:
        field_90 = 1;
        break;
    }
    if (values()->field_68 == 9 || values()->field_68 == 2)
        field_72 |= 0x80;
    else
        field_72 &= ~0x80;
    if (values()->field_80)
        field_72 |= 1;
    else
        field_72 &= ~1;
    if (values()->field_6c & 2)
        field_72 |= 2;
    else
        field_72 &= ~2;
    if (values()->field_6c & 1)
        field_72 |= 0x100;
    else
        field_72 &= ~0x100;
    switch (values()->field_68) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 12:
    case 13:
        field_72 |= 0x20;
        break;
    case 8:
    case 11:
    case 14:
    case 17:
        field_72 &= ~0x20;
        break;
    default:
        field_72 &= ~0x20;
        break;
    }
    switch (values()->field_68) {
    case 2:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 14:
    case 17:
        field_72 &= ~0x40;
        break;
    default:
        field_72 |= 0x40;
        break;
    }
    if (values()->field_54 == 1)
        field_72 |= 0x10;
    else
        field_72 &= ~0x10;
    if (values()->field_54 == 2)
        field_72 &= ~0x40;
    if (field_72 & 0x10)
        field_72 &= ~0x40;
    field_d0 = 0;
    field_d4 = 0;
    field_d8 = 1;
    field_84 = 0;
    field_88 = 0;
    field_bc = 0;
    field_a0 = 0;
    field_74 = 0;
    field_e4 = 0;
    field_e8 = 0;
    field_ec = 0;
    field_70 = 0;
    return 1;
}

void Class_0072d8d4::FUN_0044cab0(int number)
{
    FUN_0045dcc0(number);
    Type_0044c910 *own = values();
    int entry = better_ammunition(FUN_0045e630()->field_8->field_58, own);
    if (entry != -1) {
        field_7c = entry;
        field_80 = values()->field_88;
    } else {
        field_7c = values()->field_64;
        field_80 = 0;
        field_68 = 1;
    }
    if (field_50->FUN_0049bd90_s45())
        field_72 |= 4;
    else
        field_72 &= ~4;
    if ((field_50->FUN_00404110() & 0x10101) == 0x10101) {
        FUN_00452990(1);
        field_72 |= 8;
    } else {
        field_72 &= ~8;
    }
    if (number == -1)
        field_98 = (BYTE)unit()->FUN_0040d390(this);
    else
        field_98 = (BYTE)number;
    if (field_72 & 0x10 && field_80 > 0)
        show_rockets(this);
    set_loading(this);
    if (values()->field_3c & 1) {
        field_60 = 0;
        field_61 = -((Class_0073af5c *)field_14)->FUN_00605f20(0);
    } else {
        field_60 = ((Class_0073af5c *)field_14)->FUN_00605f20(0);
        field_61 = 0;
    }
    Type_004127b0 spot(0, 0, 0);
    ((Class_0073af5c *)field_14)->FUN_00605f50((Type_00605f50 *)&spot, 0, 0);
    field_ec = spot.field_4;
}

void Class_0072d8d4::FUN_0044d070()
{
    clear(field_a8, DAT_0072d8d0);
    clear(field_f0, DAT_0072d8d0);
    if (field_dc) {
        field_dc->FUN_0056cee0(0, -1, 1);
        if (field_dc)
            field_dc->FUN_004559d0(1);
        field_dc = 0;
    }
    clear(field_e0, DAT_0072d8d0);
    FUN_0045de50();
}

void Class_0072d8d4::FUN_0044d160(Class_0073a940 *level)
{
    FUN_0045de90(level);
    if (field_a8 && ((Class_00730aec *)field_a8)->FUN_00477690()
        && ((Class_00730aec *)field_a8)->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_a8, DAT_0072d8d0);
    if (field_f0 && ((Class_00730aec *)field_f0)->FUN_00477690()
        && ((Class_00730aec *)field_f0)->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_f0, DAT_0072d8d0);
    if (field_e0 && ((Class_00730aec *)field_e0)->FUN_00477690()
        && ((Class_00730aec *)field_e0)->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_e0, DAT_0072d8d0);
}

void Class_0072d8d4::FUN_0044d2c0()
{
    Shots<Inline, Inline>::end(this);
    drop_target(this);
    FUN_0045e480();
}

// --- read and written --------------------------------------------------------

int Class_0072d8d4::FUN_0044d4e0(Class_0073d078 *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_68);
    read_value(stream, field_6c);
    read_value(stream, field_70);
    read_value(stream, field_72);
    read_value(stream, field_74);
    read_value(stream, field_78);
    FUN_00476ea0(stream, &field_7c);
    read_value(stream, field_80);
    read_value(stream, field_84);
    read_value(stream, field_88);
    read_value(stream, field_8c);
    read_value(stream, field_90);
    read_value(stream, field_94);
    read_value(stream, field_98);
    read_value(stream, field_9c);
    read_value(stream, field_a0);
    read_value(stream, field_a4);
    read_object(stream, field_a8);
    read_value(stream, field_ac);
    read_position(stream, field_ae);
    read_position(stream, field_b4);
    read_value(stream, field_bc);
    read_value(stream, field_c0);
    read_position(stream, field_c2);
    read_position(stream, field_c8);
    read_value(stream, field_d0);
    read_value(stream, field_d4);
    read_value(stream, field_d8);
    bool shots;
    read_value(stream, shots);
    if (shots) {
        Class_0072dd6c *made = (Class_0072dd6c *)FUN_006f32e0(sizeof(Class_0072dd6c));
        Class_0072dd6c *array = made ? made->FUN_00455980() : 0;
        field_dc = array;
        array->FUN_004159c0(stream);
    }
    read_object(stream, field_e0);
    read_value(stream, field_e4);
    read_value(stream, field_e8);
    read_value(stream, field_ec);
    read_object(stream, field_f0);
    read_position(stream, field_f4);
    read_position(stream, field_fa);
    read_value(stream, field_100);
    read_value(stream, field_101);
    return 1;
}

int Class_0072d8d4::FUN_0044d890(Class_0073d078 *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_68);
    write_value(stream, field_6c);
    write_value(stream, field_70);
    write_value(stream, field_72);
    write_value(stream, field_74);
    write_value(stream, field_78);
    FUN_00476f40(stream, field_7c);
    write_value(stream, field_80);
    write_value(stream, field_84);
    write_value(stream, field_88);
    write_value(stream, field_8c);
    write_value(stream, field_90);
    write_value(stream, field_94);
    write_value(stream, field_98);
    write_value(stream, field_9c);
    write_value(stream, field_a0);
    write_value(stream, field_a4);
    stream->FUN_006ef0b0(field_a8);
    write_value(stream, field_ac);
    write_position(stream, field_ae);
    write_position(stream, field_b4);
    write_value(stream, field_bc);
    write_value(stream, field_c0);
    write_position(stream, field_c2);
    write_position(stream, field_c8);
    write_value(stream, field_d0);
    write_value(stream, field_d4);
    write_value(stream, field_d8);
    write_value(stream, (bool)(field_dc != 0));
    if (field_dc)
        field_dc->FUN_00474150(stream);
    stream->FUN_006ef0b0(field_e0);
    write_value(stream, field_e4);
    write_value(stream, field_e8);
    write_value(stream, field_ec);
    stream->FUN_006ef0b0(field_f0);
    write_position(stream, field_f4);
    write_position(stream, field_fa);
    write_value(stream, field_100);
    write_value(stream, field_101);
    return 1;
}

// --- its ammunition ----------------------------------------------------------

// Whether it can hit an object: one in the air by bit 1, else by bit 8
static __forceinline int can_hit(Class_0072d8d4 *weapon, Class_00730aec *object)
{
    if (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
        return weapon->field_72 & 0x100;
    return weapon->field_72 & 2;
}

void Class_0072d8d4::FUN_0044ccf0(int entry, int count)
{
    field_7c = entry;
    field_80 += count;
    if (field_80 > values()->field_88)
        field_80 = values()->field_88;
    if (field_72 & 0x10) {
        FUN_005463a0_s35(-1);
        show_rockets(this);
    }
    set_loading(this);
    if (field_68 == 1) {
        Class_00730aec *target = (Class_00730aec *)field_a8;
        if (is_there(target)) {
            Type_004127b0 from(0, 0, 0);
            BYTE facing;
            FUN_0044e900(&from, &facing);
            if (FUN_00453580(target, &from, facing) == PATH_CLEAR
                && field_a8 && can_hit(this, (Class_00730aec *)field_a8)) {
                turn_to(this);
                return;
            }
        }
        clear(field_a8, DAT_0072d8d0);
        if (field_70 == 1) {
            field_68 = 2;
            field_6c = look_again(this);
        } else {
            clear(field_a8, DAT_0072d8d0);
            field_68 = 0;
        }
    }
}

void Class_0072d8d4::FUN_0044cfb0(int count)
{
    field_80 = count;
    if (count < field_90) {
        unit()->FUN_005463a0_s339(this);
        unit()->FUN_00414ea0(this);
    } else if (count <= values()->field_88 / 2) {
        unit()->FUN_005463a0_s338(this);
    }
    if (field_72 & 0x10 && field_80 < values()->field_88) {
        for (int i = 0; i < values()->field_88 - field_80; i++) {
            int place = 3;
            for (; place >= 0; place--)
                if (FUN_005463a0_s33(place))
                    break;
            if (place >= 0)
                FUN_005463a0_s35(place);
        }
    }
}

WORD Class_0072d8d4::FUN_00455410()
{
    WORD count = FUN_0045ea70();
    return field_80 + count;
}

WORD Class_0072d8d4::FUN_00455430()
{
    WORD count = FUN_0045ea90();
    return values()->field_88 + count;
}

// --- its target --------------------------------------------------------------

void Class_0072d8d4::FUN_0044e970(Class_0073d150 *object, int a, int b)
{
    if (!object || values()->field_68 == 2 || values()->field_68 == 9
        || b == -2 && values()->field_68 == 7 || object == field_50)
        return;
    if (!can_hit(this, (Class_00730aec *)object))
        return;
    if (object == field_a8) {
        if (field_68 == 3 || field_68 == 4) {
            field_78 = 0;
            return;
        }
        if (field_68 == 5)
            return;
    }
    FUN_0044ef20(object, a);
}

void Class_0072d8d4::FUN_0044ea00(int x, int y, int z, int a, int b)
{
    if (values()->field_68 == 2 || values()->field_68 == 9 || b == -2 && values()->field_68 == 7
        || !(field_72 & 0x100))
        return;
    if (field_a0 && (WORD)x == high_byte(field_ae.field_0) && (WORD)y == high_byte(field_ae.field_2)
        && (WORD)z == field_ae.field_4 >> 13) {
        if (field_68 == 3 || field_68 == 4) {
            field_78 = 0;
            return;
        }
        if (field_68 == 5)
            return;
    }
    FUN_0044f290(x * 256 + 128, y * 256 + 128,
                 z * 0x2000 + height((WORD)x, (WORD)y, (WORD)z), a);
}

void Class_0072d8d4::FUN_0044eb10()
{
    Shots<Inline, Inline>::end(this);
    drop_target(this);
}

void Class_0072d8d4::FUN_0044ed30()
{
    Shots<ByDeleting, ByDestructor>::end(this);
    drop_target(this);
    turn_back(this);
}

void Class_0072d8d4::FUN_0044ef20(Class_0073d150 *object, int a)
{
    end_shots_called(this);
    drop_target(this);
    hold(field_a8, object);
    field_9c = a;
    no_target(this);
    if (field_a8) {
        field_c2.copy(field_50->field_24);
        field_c0 = 0xff;
        field_ac = (BYTE)((Class_00730aec *)field_a8)->FUN_004777d0(&field_c2, &field_ae);
        field_c8.copy(field_ae);
        if (values()->field_68 == 6) {
            Type_004127b0 from(0, 0, 0);
            BYTE facing;
            muzzle(this, &from, &facing);
            field_a4 = FUN_00453bf0(field_a8, &field_ae, &from);
        } else if (values()->field_68 == 9) {
            field_a4 = 2;
        } else {
            field_a4 = 1;
        }
        if (is_loaded(this)) {
            turn_to(this);
        } else if (field_68 == 3 || field_68 == 4 || field_68 == 5) {
            field_78 = 40;
            field_68 = 6;
            field_6c = look_again(this);
        } else if (field_68 != 6 && field_68 != 7) {
            field_68 = 1;
        }
    } else {
        FUN_0044eb10();
        turn_back(this);
    }
}

void Class_0072d8d4::FUN_0044f290(WORD x, WORD y, WORD z, int a)
{
    end_shots_called(this);
    clear(field_a8, DAT_0072d8d0);
    clear(field_e0, DAT_0072d8d0);
    field_ae.field_0 = x;
    field_ae.field_2 = y;
    field_ae.field_4 = z;
    field_a0 = 1;
    field_9c = a;
    field_d0 = 0;
    field_d4 = 0;
    field_d8 = 1;
    field_bc = 0;
    field_c2.copy(field_50->field_24);
    field_c0 = 0xff;
    if (values()->field_68 == 6) {
        Type_004127b0 from(0, 0, 0);
        BYTE facing;
        muzzle(this, &from, &facing);
        field_a4 = FUN_00453ce0(by_value(field_ae), &from);
    } else if (values()->field_68 == 9) {
        field_a4 = 2;
    } else {
        field_a4 = 1;
    }
    if (is_loaded(this)) {
        turn_to(this);
    } else if (field_68 == 3 || field_68 == 4 || field_68 == 5) {
        field_78 = 40;
        field_68 = 6;
        field_6c = look_again(this);
    } else if (field_68 != 6 && field_68 != 7) {
        field_68 = 1;
    }
}

// A shot coming at it: bit 0 it knows of it, bit 1 it fires at it, if its
// kind does and the shot is near enough
BYTE Class_0072d8d4::FUN_00455450(Class_0073d150 *object)
{
    BYTE told = FUN_0045e790(object);
    if (values()->field_68 != 9 || told & 2)
        return told;
    if (!is_there(field_a8)) {
        const Type_004127b0 &at = ((Class_00730aec *)object)->field_24;
        Type_004127b0 from(unit()->field_24.field_0 + field_62, unit()->field_24.field_2 + field_64,
                           unit()->field_24.field_4 + field_66);
        if (length_of(magnitude(at.field_0 - from.field_0), magnitude(at.field_2 - from.field_2),
                      magnitude(at.field_4 - from.field_4)) <= FUN_004554c0() * 0x100
            && field_80 > 0) {
            FUN_0044ef20(object, -1);
            return told | 2;
        }
    }
    return told | 1;
}

void Class_0072d8d4::FUN_00455490(Class_0073d150 *object)
{
    if (!is_there(field_a8))
        FUN_0044ef20(object, -1);
}

void Class_0072d8d4::FUN_004526f0(Class_0073d150 *object, Class_00730aec *other)
{
    if (object != field_a8)
        return;
    if (other && is_unit(other)) {
        Class_00733b90 *part = other->FUN_00477690();
        if (is_enemy(FUN_0045e630(), part))
            return;
    }
    if (field_101 == 4)
        clear(field_f0, DAT_0072d8d0);
    unit()->FUN_00630160_s341(this, 1);
    Shots<Listed, ByDeleting>::end(this);
    drop_target(this);
    turn_back(this);
}

void Class_0072d8d4::FUN_00452990(int a)
{
    if (values()->field_68 == 2 || values()->field_68 == 9 || values()->field_68 == 7 || a == field_70)
        return;
    field_70 = (BYTE)a;
    end_shots_called(this);
    drop_target(this);
    turn_back(this);
    if (field_70 == 1) {
        if (field_68 == 0) {
            field_68 = 2;
            field_6c = look_again(this);
        } else if (field_68 == 6 || field_68 == 7) {
            field_6c = look_again(this);
        }
    } else if (field_68 == 2) {
        field_68 = 0;
    }
}

// What the way to an object is, from a point with its unit facing so
static __forceinline BYTE way_to(Class_0072d8d4 *weapon, Class_00730aec *object, Type_004127b0 *from,
                                 BYTE facing)
{
    Type_004127b0 to(0, 0, 0);
    Type_004127b0 aim(0, 0, 0);
    object->FUN_004777d0(from, &to);
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5)
        object->FUN_004777a0(&aim);
    else
        aim.copy(to);
    return weapon->FUN_00453620(object, &to, &aim, from, weapon->FUN_0045e680(facing));
}

// The same where it has the positions' functions out of line
static __forceinline BYTE way_to_called(Class_0072d8d4 *weapon, Class_00730aec *object,
                                        Type_004127b0 *from, BYTE facing)
{
    Type_004127b0 to;
    Type_004127b0 aim;
    object->FUN_004777d0(from, &to);
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5)
        object->FUN_004777a0(&aim);
    else
        aim.FUN_00413220(&to);
    return weapon->FUN_00453620(object, &to, &aim, from, weapon->FUN_0045e680(facing));
}

// Its range, with its unit's rank's
static __forceinline int range_of(Class_0072d8d4 *weapon)
{
    Type_0044c910 *values = weapon->values();
    return weapon->unit()->FUN_00410b80(4) + values->field_38;
}

// The found sorted: the first step of 0x415e30
static __forceinline void sort(Class_0072b6dc *found)
{
    int first = 0;
    int last = found->field_8 - 1;
    if (found->field_8) {
        int end = last;
        Type_0075e160 middle;
        middle.FUN_004559a0(found->field_4 + last / 2);
        while (first < last) {
            while (found->field_14(found->field_4 + first, &middle))
                first++;
            while (found->field_14(&middle, found->field_4 + last))
                last--;
            if (first > last)
                break;
            Type_0075e160 other;
            other.FUN_004559a0(found->field_4 + first);
            found->field_4[first].FUN_004a58b0(found->field_4 + last);
            found->field_4[last].FUN_004a58b0(&other);
            first++;
            last--;
        }
        if (last > 0)
            found->FUN_00415e30(0, last);
        if (first < end)
            found->FUN_00415e30(first, end);
    }
}

static __forceinline void empty(Class_0072b6dc *found)
{
    if (found->field_8 > 0) {
        Type_0075e160 *gone = found->field_4;
        for (int count = found->field_8; count; count--, gone++)
            ((Type_00404820 *)gone)->FUN_00404820(0);
        found->field_8 = 0;
    }
}

// One to fire at looked for: the first of those in its range, in their
// order, it can hit; or on a vehicle the one its unit finds
void Class_0072d8d4::FUN_00450e20()
{
    if (field_6c > 0) {
        field_6c--;
        return;
    }
    int kinds = 0x40;
    field_6c = look_again(this);
    if (field_72 & 0x100)
        kinds = 0x4d;
    if (field_72 & 2)
        kinds |= 2;
    if (field_72 & 8) {
        unit()->FUN_004786d0_s68(kinds, 1, 15, range_of(this));
        Class_0072b6dc *found = unit()->FUN_00413fa0();
        if (found->field_8 > 0) {
            Type_004127b0 from(0, 0, 0);
            BYTE facing;
            muzzle(this, &from, &facing);
            sort(found);
            int count = found->field_8;
            int i;
            for (i = 0; i < count; i++) {
                if (values()->field_68 == 12 && field_72 & 8 && is_unit(found->field_4[i].field_0)
                    && found->field_4[i].field_0->field_4 & 8)
                    continue;
                if (way_to_called(this, (Class_00730aec *)found->field_4[i].field_0, &from, facing)
                    == PATH_CLEAR)
                    break;
            }
            if (i < count)
                FUN_0044ef20(found->field_4[i].field_0, -1);
            empty(found);
        }
    } else {
        Class_0073d150 *object = (Class_0073d150 *)unit()->FUN_00630160_s75(kinds, range_of(this));
        if (object) {
            object->field_8++;
            if (!unit()->FUN_00630160_s340(this, object)) {
                Type_004127b0 from(0, 0, 0);
                BYTE facing;
                FUN_0044e900(&from, &facing);
                if (FUN_00453580((Class_00730aec *)object, &from, facing) == PATH_CLEAR)
                    FUN_0044ef20(object, -1);
            }
            object->give_up();
        }
    }
}

// Its burst over: back, with its unit's script told, or on to the next
void Class_0072d8d4::FUN_00450b40()
{
    if (field_a0) {
        if (!field_9c) {
            field_a0 = 0;
            clear(field_a8, DAT_0072d8d0);
            unit()->FUN_00630160_s341(this, 0);
            field_78 = 40;
            field_68 = 6;
            field_6c = look_again(this);
            return;
        }
        if (!is_loaded(this)) {
            field_a0 = 0;
            clear(field_a8, DAT_0072d8d0);
            unit()->FUN_00630160_s341(this, 2);
            field_78 = 40;
            field_68 = 6;
            field_6c = look_again(this);
            return;
        }
        field_6c = 10;
        field_78 = 0;
        if (field_d4)
            field_68 = 3;
        else
            field_68 = 4;
        return;
    }
    Class_00730aec *target = (Class_00730aec *)field_a8;
    if (is_there(target) && is_unit(target)) {
        Class_00733b90 *part = target->FUN_00477690();
        if (is_enemy(FUN_0045e630(), part)
            && !(values()->field_68 == 12 && field_72 & 8 && is_unit(field_a8)
                 && field_a8->field_4 & 8 << 0)
            && field_9c) {
            if (is_loaded(this)) {
                field_6c = 10;
                field_78 = 0;
                if (field_d4)
                field_68 = 3;
            else
                field_68 = 4;
                return;
            }
            if (field_70 == 1)
                clear(field_a8, DAT_0072d8d0);
            unit()->FUN_00630160_s341(this, 2);
            field_78 = 40;
            field_68 = 6;
            field_6c = look_again(this);
            return;
        }
    }
    clear(field_a8, DAT_0072d8d0);
    unit()->FUN_00630160_s341(this, 0);
    field_78 = 40;
    field_68 = 6;
    field_6c = look_again(this);
}

// --- fired -------------------------------------------------------------------

// The players that see a tile's square of the map
static inline WORD seen_by(const Type_004127b0 &position)
{
    return DAT_008880a0[(position.field_2 >> 10) * 64 + (position.field_0 >> 10)];
}

// Its shots' list, empty
static __forceinline Class_0072dd6c *new_shots()
{
    return new_array((Class_0072dd6c *)0);
}

// A shot, by its unit
static __forceinline Class_00732114 *make_shot(Class_0072d8d4 *weapon)
{
    Class_00732114 *made = (Class_00732114 *)FUN_0045fcf0(sizeof(Class_00732114));
    Class_00732114 *shot = made ? made->FUN_0049ba30() : 0;
    shot->FUN_004768f0(weapon->field_7c);
    return shot;
}

static __forceinline int distance_of(Class_0072d8d4 *weapon)
{
    Type_0044c910 *values = weapon->values();
    return weapon->unit()->FUN_00410b80(5) + values->field_70;
}

static __forceinline int harm_of(Class_0072d8d4 *weapon, Class_00732114 *shot)
{
    int harm = shot->values()->field_84;
    Type_0044c910 *values = weapon->values();
    return weapon->unit()->FUN_00410b80(2) * harm / 100 + values->field_74;
}

static __forceinline void shoot(Class_0072d8d4 *weapon, Class_00732114 *shot, int number)
{
    Class_00730aec *unit = weapon->field_50;
    int distance = distance_of(weapon);
    int harm = harm_of(weapon, shot);
    shot->FUN_0049bea0(harm, distance, unit, weapon->field_98, (BYTE)number);
}

// src/counted.h's, inline however long the function is
static __forceinline void release_shot(Class_0073d150 *object)
{
    if (object && --object->field_8 == 0) {
        if (object->field_4 & 1)
            object->FUN_006ffb80();
        object->FUN_006ef080(1);
    }
}

static __forceinline void hold_shot(Class_0073d150 *&slot, Class_0073d150 *object)
{
    Class_0073d150 *old = slot;
    slot = object;
    if (object)
        object->field_8++;
    release_shot(old);
}

static __forceinline void add_shot(Class_0072dd6c *shots, Class_00732114 *shot)
{
    int index = shots->field_8;
    shots->FUN_0056cee0(index + 1, -1, 1);
    hold_shot(((Class_0073d150 **)shots->field_4)[index], shot);
}

// The players that see it and an object, once it's a unit
static __forceinline WORD seen_with(Class_0072d8d4 *weapon, Class_0073d150 *object)
{
    WORD players = (WORD)((Class_00730aec *)object)->FUN_00477df0();
    return players |= (WORD)weapon->FUN_00477df0();
}

static __forceinline int is_hostile(Class_0072d8d4 *weapon, Class_0073d150 *object)
{
    return is_unit(object)
        && is_enemy(weapon->FUN_0045e630(), ((Class_00730aec *)object)->FUN_00477690());
}

// Where a shot ends that can't go all the way
static __forceinline void shorten(Type_004127b0 &end, const Type_004127b0 &from, int range,
                                  int distance)
{
    end.field_0 = (end.field_0 - from.field_0) * range / distance + from.field_0;
    end.field_2 = (end.field_2 - from.field_2) * range / distance + from.field_2;
    end.field_4 = (end.field_4 - from.field_4) * range / distance + from.field_4;
}

BYTE Class_0072d8d4::FUN_004511b0(const Type_004127b0 *from, int *ticks)
{
    Type_004127b0 position(0, 0, 0);
    Type_0044e700 angles;
    angles.field_0 = 0;
    angles.field_1 = 0;
    angles.field_2 = 0;
    switch (values()->field_68) {
    case 2: {
        if (!field_a8)
            return 2;
        FUN_0044e700(0, &position, &angles, 1);
        WORD players = seen_with(this, field_a8);
        for (int number = 0; number < field_90; number++) {
            Class_00732114 *shot = make_shot(this);
            shot->FUN_0054b6f0(players);
            shoot(this, shot, number);
            *ticks = shot->values()->field_70;
            if (!field_dc) {
                Class_0072dd6c *made = (Class_0072dd6c *)FUN_006f32e0(sizeof(Class_0072dd6c));
                field_dc = made ? made->FUN_00455980() : 0;
            }
            add_shot(field_dc, shot);
            release_shot(shot);
        }
        hold_shot(field_e0, field_a8);
        field_e4 = 1;
        field_e8 = 1;
        int i = -1;
        while (next_shot(field_dc, &i, (ByDeleting *)0)) {
            Type_004127b0 at(0, 0, 0);
            if (field_94)
                FUN_0044e700(field_94, &at, &angles, 1);
            else
                at.copy(position);
            field_dc->field_4[i]->FUN_00477700(&at, (const BYTE *)&angles, 1);
            FUN_004552f0(&at, (const BYTE *)&angles);
            field_dc->field_4[i]->FUN_0049cd60(field_e0, field_ac);
            field_94 = (field_94 + 1) % field_8c;
        }
        return 0;
    }
    case 1:
    case 3: {
        BYTE facing;
        muzzle(this, &position, &facing);
        if (!field_bc) {
            int distance;
            if (values()->field_68 == 3 && field_a8) {
                Type_004127b0 middle(0, 0, 0);
                ((Class_00730aec *)field_a8)->FUN_004777a0(&middle);
                FUN_0044dc40(&position, &middle, field_a8, &field_b4, &field_e0, &distance, 0);
                if (field_e0 == field_a8)
                    field_b4.copy(field_ae);
            } else {
                FUN_0044dc40(&position, &field_ae, field_a8, &field_b4, &field_e0, &distance, 0);
            }
            int hit = field_e0 && field_e0 == field_a8;
            field_bc = hit;
            field_e4 = field_e0 != 0;
            field_e8 = hit;
            int range = FUN_004554c0();
            if (distance > range) {
                shorten(field_b4, position, range, distance);
                field_e4 = 0;
                field_e8 = 0;
                field_bc = 0;
            }
        }
        if (field_a8) {
            if (!field_e8 && (!field_e0 || !is_hostile(this, field_e0)))
                return 2;
        } else if (field_e0 && !is_hostile(this, field_e0)) {
            return 2;
        }
        for (int number = 0; number < field_90; number++) {
            Class_00732114 *shot = make_shot(this);
            shoot(this, shot, number);
            *ticks = shot->values()->field_70;
            if (!field_dc)
                field_dc = new_shots();
            add_shot(field_dc, shot);
            release_shot(shot);
        }
        int shielded = 0;
        if (field_e4 && field_e0 && is_unit(field_e0)
            && ((Class_00730aec *)field_e0)->GetShield() > 0)
            shielded = 1;
        int i = -1;
        while (next_shot(field_dc, &i, (ByDestructor *)0)) {
            Type_004127b0 at(0, 0, 0);
            FUN_0044e700(field_94, &at, &angles, 1);
            field_dc->field_4[i]->FUN_00477700(&at, (const BYTE *)&angles, 1);
            FUN_004552f0(&at, (const BYTE *)&angles);
            if (field_e8) {
                if (field_e0 && is_unit(field_e0))
                    field_dc->field_4[i]->FUN_0054b6f0(seen_with(this, field_e0));
                else
                    field_dc->field_4[i]->FUN_0054b6f0((WORD)FUN_00477df0());
                field_dc->field_4[i]->FUN_0049cfe0(field_e0, &field_b4, field_ac, shielded);
            } else if (field_e4 && is_there(field_e0)) {
                if (is_unit(field_e0)) {
                    WORD players = (WORD)((Class_00730aec *)field_e0)->FUN_00477df0();
                    field_dc->field_4[i]->FUN_0054b6f0(players | (WORD)FUN_00477df0());
                } else
                    field_dc->field_4[i]->FUN_0054b6f0((WORD)FUN_00477df0());
                Type_004127b0 aim(0, 0, 0);
                BYTE part = (BYTE)((Class_00730aec *)field_e0)->FUN_004777d0(from, &aim);
                field_dc->field_4[i]->FUN_0049cfe0(field_e0, &field_b4, part, shielded);
            } else {
                WORD seen = seen_by(field_b4);
                field_dc->field_4[i]->FUN_0054b6f0((WORD)FUN_00477df0() | seen);
                field_dc->field_4[i]->FUN_0049ca20(&field_b4);
            }
            field_94 = (field_94 + 1) % field_8c;
        }
        return 0;
    }
    case 4:
    case 5: {
        BYTE facing;
        muzzle(this, &position, &facing);
        Class_0073d150 *object = 0;     // what the shot meets, held
        if (!field_bc) {
            int distance;
            if (field_a8) {
                Type_004127b0 middle(0, 0, 0);
                ((Class_00730aec *)field_a8)->FUN_004777a0(&middle);
                FUN_0044dc40(&position, &middle, field_a8, &field_b4, &object, &distance, 0);
                if (object == field_a8)
                    field_b4.copy(field_ae);
            } else {
                FUN_0044dc40(&position, &field_ae, 0, &field_b4, &object, &distance, 0);
            }
            field_bc = object == field_a8;
            int range = FUN_004554c0();
            if (distance > range) {
                field_bc = 0;
                shorten(field_b4, position, range, distance);
            }
        }
        if (field_a8) {
            if (!field_bc && (!object || !is_hostile(this, object))) {
                let_go(object);
                return 2;
            }
        } else if (object && !is_hostile(this, object)) {
            let_go(object);
            return 2;
        }
        Class_0072dd6c *shots = 0;
        for (int number = 0; number < field_90; number++) {
            Class_00732114 *shot = make_shot(this);
            shoot(this, shot, number);
            if (!shots)
                shots = new_shots();
            add_shot(shots, shot);
            release_shot(shot);
        }
        int i = -1;
        while (next_shot(shots, &i, (Inline *)0)) {
            Type_004127b0 at(0, 0, 0);
            FUN_0044e700(field_94, &at, &angles, 1);
            Class_00732114 *shot = shots->field_4[i];
            if (shot)
                shot->field_8++;
            shot->FUN_004a4790(&at, (const BYTE *)&angles);
            FUN_004552f0(&at, (const BYTE *)&angles);
            if (field_bc && is_there(field_a8)) {
                if (is_unit(field_a8))
                    shot->FUN_0054b6f0(seen_with(this, field_a8));
                else
                    shot->FUN_0054b6f0((WORD)FUN_00477df0());
                shot->FUN_0049cd60(field_a8, field_ac);
            } else if (is_there(object)) {
                if (is_unit(object))
                    shot->FUN_0054b6f0(seen_with(this, object));
                else
                    shot->FUN_0054b6f0((WORD)FUN_00477df0());
                shot->FUN_0049cd60(object, 0);
            } else {
                WORD seen = seen_by(field_b4);
                shot->FUN_0054b6f0((WORD)FUN_00477df0() | seen);
                shot->FUN_0049ca20(&field_b4);
            }
            field_94 = (field_94 + 1) % field_8c;
            release_shot(shot);
        }
        if (shots)
            shots->FUN_004559d0(1);
        let_go(object);
        return 1;
    }
    case 7:
    case 14:
        // None from the tunnels
        position.copy(field_50->field_24);
        if ((position.field_4 & 0xe000) == 0x2000)
            return 2;
        break;
    }
    if (field_72 & 0x10) {
        int place;
        for (place = 3; place >= 0; place--)
            if (FUN_005463a0_s33(place))
                break;
        if (place >= 0)
            FUN_005463a0_s35(place);
    }
    WORD players;
    if (field_a0) {
        WORD seen = seen_by(field_ae);
        players = (WORD)FUN_00477df0() | seen;
    } else if (field_a8 && is_unit(field_a8)) {
        players = seen_with(this, field_a8);
    } else {
        players = (WORD)FUN_00477df0();
    }
    for (int number = 0; number < field_90; number++) {
        Class_00732114 *shot = make_shot(this);
        shot->FUN_0054b6f0(players);
        shoot(this, shot, number);
        Type_004127b0 at(0, 0, 0);
        FUN_0044e700(field_94, &at, &angles, 1);
        if (values()->field_54 == 2)
            angles.field_1 = (signed char)values()->field_58;
        shot->FUN_00477700(&at, (const BYTE *)&angles, 1);
        FUN_004552f0(&at, (const BYTE *)&angles);
        if (field_a0)
            shot->FUN_0049ca20(&field_ae);
        else
            shot->FUN_0049cd60(field_a8, field_ac);
        field_94 = (field_94 + 1) % field_8c;
        release_shot(shot);
    }
    return 1;
}

// --- its tick ----------------------------------------------------------------

// Whether two points are within a quarter of a tile
static inline int is_near(const Type_004127b0 &a, const Type_004127b0 &b)
{
    return magnitude(a.field_0 - b.field_0) < 0x40 && magnitude(a.field_2 - b.field_2) <= 0x40
        && magnitude(a.field_4 - b.field_4) < 0x40;
}

// The same within half of one, and a few degrees: for the kind 9
static __forceinline int is_near_enough(BYTE a, BYTE b, const Type_004127b0 &from,
                                        const Type_004127b0 &to)
{
    return magnitude(a - b) <= 9 && magnitude(from.field_0 - to.field_0) < 0x80
        && magnitude(from.field_2 - to.field_2) <= 0x80
        && magnitude(from.field_4 - to.field_4) < 0x80;
}

static inline int differ(const Type_004127b0 &a, const Type_004127b0 &b)
{
    return a.field_0 != b.field_0 || a.field_2 != b.field_2 || a.field_4 != b.field_4;
}

// How far a point is on the map
static __forceinline int flat_distance(const Type_004127b0 &to, const Type_004127b0 &from)
{
    int y = magnitude(to.field_2 - from.field_2);
    int x = magnitude(to.field_0 - from.field_0);
    return x < y ? x / 2 + y : y / 2 + x;
}

// How far a point is; how high it is doesn't count for the kinds 8, 11 and 17,
// and what they fire at counts where it stands, if that's nearer
static __forceinline int distance_to(Class_0072d8d4 *weapon, const Type_004127b0 &to,
                                     const Type_004127b0 &from)
{
    if (weapon->values()->field_68 == 11 || weapon->values()->field_68 == 8
        || weapon->values()->field_68 == 17) {
        int distance = flat_distance(to, from);
        Class_00730aec *target = (Class_00730aec *)weapon->field_a8;
        if (target) {
            int other = flat_distance(target->field_24, from);
            if (other <= distance)
                distance = other;
        }
        return distance;
    }
    return length_of(magnitude(to.field_0 - from.field_0), magnitude(to.field_2 - from.field_2),
                     magnitude(to.field_4 - from.field_4));
}

// Its burst over, its unit's script told what of it
static __forceinline void stop(Class_0072d8d4 *weapon)
{
    weapon->field_78 = 40;
    weapon->field_68 = 6;
    weapon->field_6c = look_again(weapon);
}

// Whether what it fires at can't be fired at any more
static __forceinline int is_lost(Class_0072d8d4 *weapon)
{
    return !is_there(weapon->field_a8) || !can_hit(weapon, (Class_00730aec *)weapon->field_a8);
}

// The ticks it loads for, less by its unit's rank's
static __forceinline int loading(Class_0072d8d4 *weapon)
{
    int ticks = weapon->values()->field_7c;
    return ticks - weapon->unit()->FUN_00410b80(3) * ticks / 100;
}

int Class_0072d8d4::FUN_0044f560(int a)
{
    if (!FUN_0045e7d0(a))
        return 0;
    if (field_84 > 0)
        field_84--;
    if (!(field_72 & 1) && field_80 < values()->field_88) {
        if (field_88 > 0) {
            field_88--;
        } else {
            field_80++;
            if (field_72 & 0x10) {
                int entry = values_of(field_7c)[0x64 / 4].word;
                if (entry == -1)
                    entry = field_7c;
                Class_00733060 *made = (Class_00733060 *)FUN_006f32e0(sizeof(Class_00733060));
                Class_00733060 *rocket = made ? made->FUN_004bdae0() : 0;
                rocket->FUN_004768f0(entry);
                FUN_00630160_s34(rocket, -1);
                release(rocket);
            }
            field_88 = values()->field_84;
        }
    }
    if (field_74) {
        int frame = field_34[2];
        if (frame < field_14->frames(2) - 1) {
            set_frame(this, frame + 1);
        } else {
            set_frame(this, 0);
            if (!(field_74 & 2))
                field_74 = 0;
        }
    }
    switch (field_68) {
    case 3: {
        field_78++;
        if (field_6c-- > 0)
            break;
        field_6c = 10;
        if (field_78 > (field_70 == 1 ? 100 : 200)
                           + higher(values()->field_7c, values()->field_84)) {
            unit()->FUN_00630160_s341(this, 1);
            field_a0 = 0;
            clear(field_a8, DAT_0072d8d0);
            field_68 = 7;
            field_6c = look_again(this);
            return 1;
        }
        if (!field_a0 && is_lost(this)) {
            unit()->FUN_00630160_s341(this, 0);
            clear(field_a8, DAT_0072d8d0);
            stop(this);
            return 1;
        }
        Type_004127b0 from(0, 0, 0);
        from.copy(field_50->field_24);
        BYTE heading = FUN_0045e660();
        if (field_a0) {
            if (heading == field_c0 && is_near(from, field_c2)) {
                if (differ(from, field_c2))
                    field_d8 = 1;
            } else {
                field_c0 = heading;
                field_c2.copy(from);
                if (field_72 & 0x60) {
                    field_d4 = 0;
                    field_68 = 4;
                    field_6c = 10;
                    return 1;
                }
                field_bc = 0;
                field_d8 = 1;
            }
        } else {
            field_ac = (BYTE)((Class_00730aec *)field_a8)->FUN_004777d0(&from, &field_ae);
            if (values()->field_68 == 9) {
                if (!is_near_enough(heading, field_c0, from, field_c2)) {
                    field_c0 = heading;
                    field_c2.copy(from);
                    field_c8.copy(field_ae);
                    field_d4 = 0;
                    field_68 = 4;
                    field_6c = 10;
                    return 1;
                }
                if (differ(from, field_c2) || differ(field_ae, field_c8))
                    field_d8 = 1;
            } else if (heading == field_c0 && is_near(from, field_c2)
                       && is_near(field_ae, field_c8)) {
                if (differ(from, field_c2) || differ(field_ae, field_c8))
                    field_d8 = 1;
            } else {
                field_c0 = heading;
                field_c2.copy(from);
                field_c8.copy(field_ae);
                if (field_72 & 0x60) {
                    field_d4 = 0;
                    field_68 = 4;
                    field_6c = 10;
                    return 1;
                }
                field_bc = 0;
                field_d8 = 1;
            }
        }
        if (field_d8) {
            if (field_ae.layer() == from.layer()
                && distance_to(this, field_ae, from) <= FUN_004554c0() + 0x80)
                field_d0 = 1;
            else
                field_d0 = 0;
            field_d8 = 0;
        }
        if (field_d0 && field_d4 && field_84 <= 0 && field_80 >= field_90) {
            field_78 = 0;
            BYTE fired = FUN_004511b0(&from, &field_78);
            if (fired == 2) {
                if (field_101 == 4)
                    clear(field_f0, DAT_0072d8d0);
                unit()->FUN_00630160_s341(this, 1);
                field_9c = 0;
                clear(field_a8, DAT_0072d8d0);
                unit()->FUN_00630160_s341(this, 0);
                stop(this);
                return 1;
            }
            if (field_9c != -1)
                field_9c--;
            field_80 -= field_90;
            field_84 = loading(this);
            if (field_14->frames(2) > 1 && !(field_72 & 0x10)) {
                field_74 = 1;
                if (!fired)
                    field_74 = 3;
            } else {
                field_74 = 0;
            }
            FUN_004778a0(1);
            if (field_72 & 1) {
                if (field_80 < field_90) {
                    unit()->FUN_005463a0_s339(this);
                    unit()->FUN_00414ea0(this);
                } else {
                    int half = values()->field_88 / 2;
                    if (field_80 <= half && field_80 > half - field_90)
                        unit()->FUN_005463a0_s338(this);
                }
            }
            if (!fired) {
                field_c2.copy(from);
                if (field_e4)
                    field_c8.copy(field_ae);
                else
                    field_c8.copy(field_b4);
                field_68 = 5;
                return 1;
            }
            FUN_00450b40();
            return 1;
        }
        break;
    }
    case 4:
        field_78++;
        if (field_6c-- <= 0) {
            field_6c = 10;
            if (field_78 > (field_70 == 1 ? 100 : 200)) {
                unit()->FUN_00630160_s341(this, 1);
                field_a0 = 0;
                clear(field_a8, DAT_0072d8d0);
                field_68 = 7;
                field_6c = look_again(this);
                return 1;
            }
            if (!field_a0) {
                if (is_lost(this)) {
                    unit()->FUN_00630160_s341(this, 0);
                    clear(field_a8, DAT_0072d8d0);
                    stop(this);
                    return 1;
                }
                field_c2.copy(field_50->field_24);
                field_c0 = FUN_0045e660();
                field_ac = (BYTE)((Class_00730aec *)field_a8)->FUN_004777d0(&field_c2, &field_ae);
                field_c8.copy(field_ae);
            }
        }
        if (!field_d4)
            field_bc = 0;
        field_d4 = FUN_0044df20(&field_ae);
        if (field_d4) {
            field_d0 = 0;
            field_6c = 0;
            field_68 = 3;
            field_d8 = 1;
            return 1;
        }
        break;
    case 5: {
        if (field_78-- == 0) {
            Shots<Inline, Inline>::remove(field_dc);
            field_74 = 0;
            set_frame(this, 0);
            field_84 = loading(this);
            FUN_00450b40();
            return 1;
        }
        int moved = 0;
        int touched = 0;
        Type_004127b0 from(Type_004127b0::unset);
        from.copy(field_50->field_24);
        BYTE heading = FUN_0045e660();
        if (heading != field_c0) {
            field_c0 = heading;
            field_d4 = 0;
        }
        if (differ(from, field_c2)) {
            field_c2.copy(from);
            field_d0 = 0;
            field_d4 = 0;
            field_bc = 0;
            moved = 1;
        }
        if (!field_a0 && field_e4 && field_e0) {
            if (field_e0->field_4 & 2 && field_e0->field_4 & 4) {
                ((Class_00730aec *)field_e0)->FUN_00477770(field_ac, &field_ae);
                if (differ(field_ae, field_c8)) {
                    field_c8.copy(field_ae);
                    field_d0 = 0;
                    field_d4 = 0;
                    field_bc = 0;
                    moved = 1;
                    touched = 1;
                }
            } else {
                field_d0 = 1;
                field_d4 = 1;
                field_bc = 0;
                touched = 1;
                field_e8 = 0;
            }
        }
        if (!field_d0)
            field_d0 = distance_to(this, field_ae, from) <= FUN_004554c0() + 0x80;
        if (touched && field_e4 && !field_e8)
            field_d0 = 0;
        if (!field_d4)
            field_d4 = FUN_0044df20(&field_ae);
        if (field_d0 && field_d4) {
            int first = -1;
            if (moved && next_shot(field_dc, &first, (Inline *)0)) {
                Type_004127b0 position(0, 0, 0);
                Type_0044e700 angles;
                angles.field_0 = angles.field_1 = angles.field_2 = 0;
                int spot = (field_94 + field_90) % field_8c;
                int i = -1;
                while (next_shot(field_dc, &i, (Inline *)0)) {
                    FUN_0044e700(spot, &position, &angles, 1);
                    field_dc->field_4[i]->FUN_0049d4a0(&position, (BYTE *)&angles);
                    if (field_e4)
                        field_dc->field_4[i]->FUN_0049d4c0();
                    spot = (spot + 1) % field_8c;
                }
            }
            break;
        }
        int i = -1;
        while (next_shot(field_dc, &i, (Inline *)0))
            field_dc->field_4[i]->FUN_0049e670();
        Shots<Inline, Inline>::remove(field_dc);
        field_74 = 0;
        set_frame(this, 0);
        field_84 = loading(this) - field_78;
        if (field_84 < 0)
            field_84 = 0;
        FUN_00450b40();
        return 1;
    }
    case 6:
        if (field_78-- <= 0)
            field_68 = 7;
        else if (field_78 > 20)
            FUN_0044df20(&field_ae);
        if (field_70 == 1 && is_loaded(this))
            FUN_00450e20();
        break;
    case 7:
        if (FUN_0045e980()) {
            if (field_70 == 1) {
                if (is_loaded(this))
                    field_68 = 2;
                else
                    field_68 = 1;
            } else {
                if (is_loaded(this))
                    field_68 = 0;
                else
                    field_68 = 1;
            }
            return 1;
        }
        if (field_70 == 1 && is_loaded(this))
            FUN_00450e20();
        break;
    case 2:
        FUN_00450e20();
        break;
    }
    return 1;
}

// --- where it is, and where it points ----------------------------------------

void Class_0072d8d4::FUN_0044e900(Type_004127b0 *position, BYTE *facing)
{
    muzzle_apart(this, position, facing);
}

// The distance between two angles
static __forceinline BYTE apart(signed char angle)
{
    int off = angle;
    return (BYTE)(off < 0 ? -off : off);
}

int Class_0072d8d4::FUN_0044e4b0(char from, char to)
{
    signed char off;
    if (field_5c) {
        off = from - to;
        if (apart(off) <= field_54) {
            field_2a += to - from;
            return 1;
        }
        if (off > 0)
            field_2a -= field_54;
        else
            field_2a += field_54;
        return 0;
    }
    off = from - to;
    if (apart(off) <= field_54) {
        BYTE angle = field_2a + (to - from);
        signed char turned = angle - field_56;
        if (apart(turned) <= field_58)
            field_2a = angle;
        else if (turned > 0)
            field_2a = field_58 + field_56;
        else
            field_2a = field_56 - field_58;
        return 1;
    }
    BYTE angle = field_2a;
    signed char turned = angle - field_56;
    signed char wanted = turned - from + to;
    if (turned >= 0) {
        if (wanted < 0)
            angle -= field_54;
        else if (off > 0)
            angle -= field_54;
        else
            angle += field_54;
    } else {
        if (wanted < 0 && off > 0)
            angle -= field_54;
        else
            angle += field_54;
    }
    signed char past = angle - field_56;
    if (apart(past) <= field_58) {
        field_2a = angle;
        return 0;
    }
    if (past > 0)
        field_2a = field_58 + field_56;
    else
        field_2a = field_56 - field_58;
    signed char left = to - FUN_0045e660();
    left -= field_56;
    return apart(left) - field_58 <= (int)((unsigned)(values()->field_4c * 6) / 5);
}

int Class_0072d8d4::FUN_0044e650()
{
    int done = 0;
    if (field_72 & 0x40) {
        if (apart((signed char)field_2b) < field_55) {
            field_2b = 0;
            if ((signed char)field_60 < 0)
                field_2b = field_60;
            else if ((signed char)field_61 > 0)
                field_2b = field_61;
            done = 1;
        } else if ((signed char)field_2b < 0) {
            field_2b += field_55;
            if ((signed char)field_2b > (signed char)field_60) {
                field_2b = field_60;
                done = 1;
            }
        } else {
            field_2b -= field_55;
            if ((signed char)field_2b < (signed char)field_61) {
                field_2b = field_61;
                done = 1;
            }
        }
    } else if (field_72 & 0x10 && field_34[2] > 0) {
        set_frame(this, field_34[2] - 1);
        done = 0;
    } else {
        done = 1;
    }
    if ((!(field_72 & 0x20) || Class_0072f50c::FUN_0045e980()) && done)
        return 1;
    return 0;
}

// Where its muzzle is (a spot light of its mesh, by number), and its angles:
// turned is whether the barrel's place turns with it
void Class_0072d8d4::FUN_0044e700(int spot, Type_004127b0 *position, Type_0044e700 *angles,
                                  int turned)
{
    Type_004127b0 place(0, 0, 0);
    BYTE facing = field_50->field_2a;
    int x = 0, y = 0;
    if (turned) {
        BYTE heading = FUN_0045e6b0();
        ((Class_0073af5c *)field_14)->FUN_00605f50((Type_00605f50 *)&place, spot, field_2b);
        turn(heading, place, &x, &y);
    }
    place.field_0 = x + field_62;
    place.field_2 = y + field_64;
    place.field_4 += field_66;
    turn(facing, place, &x, &y);
    position->copy(field_50->field_24);
    position->field_0 += x;
    position->field_2 += y;
    position->field_4 += place.field_4;
    angles->field_0 = FUN_0045e660();
    angles->field_0 += field_2a;
    angles->field_1 = field_2b;
}

// The angle up a slope: how much higher, and how far
static __forceinline signed char slope(int up, int far_off)
{
    if (!up)
        return 0;
    if (!far_off)
        return up < 0 ? -0x40 : 0x40;
    if (up > 0) {
        if (up < far_off)
            return DAT_00757140[up * 256 / far_off];
        return 0x40 - DAT_00757140[far_off * 256 / up];
    }
    if (-up < far_off)
        return -DAT_00757140[-(up * 256 / far_off)];
    return DAT_00757140[-(far_off * 256 / up)] - 0x40;
}

int Class_0072d8d4::FUN_0044df20(const Type_004127b0 *to)
{
    int up = 0;
    Type_0044e700 angles;
    angles.field_0 = 0;
    angles.field_1 = 0;
    angles.field_2 = 0;
    Type_004127b0 at(0, 0, 0);
    signed char most = field_60;
    signed char least = field_61;
    if (field_72 & 0x40) {
        FUN_0044e700(0, &at, &angles, 0);
        int x = magnitude(at.field_0 - to->field_0);
        int y = magnitude(at.field_2 - to->field_2);
        signed char angle = slope((to->field_4 & 0x1fff) - (at.field_4 & 0x1fff),
                                  x < y ? x / 2 + y : y / 2 + x);
        switch (values()->field_68) {
        case 1:
        case 3:
        case 4:
        case 5:
        case 12:
        case 13:
            if (apart(angles.field_1 - angle) <= field_55) {
                up = 1;
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
                angles.field_1 = angle;
            } else if (angles.field_1 < angle) {
                angles.field_1 += field_55;
                if (angles.field_1 > most) {
                    angles.field_1 = most;
                    if (apart(most - angle) <= (int)((unsigned)(values()->field_50 * 6) / 5))
                        up = 1;
                }
            } else {
                angles.field_1 -= field_55;
                if (angles.field_1 < least) {
                    angles.field_1 = least;
                    if (apart(least - angle) <= (int)((unsigned)(values()->field_50 * 6) / 5))
                        up = 1;
                }
            }
            break;
        case 6:
        case 9:
            if (field_a4 == 1) {
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
            } else if (field_72 & 4) {
                angle = least;
            } else {
                angle = most;
            }
            if (apart(angles.field_1 - angle) < field_55) {
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
                angles.field_1 = angle;
                up = 1;
            } else if (angles.field_1 < angle) {
                angles.field_1 += field_55;
                if (angles.field_1 > most) {
                    angles.field_1 = most;
                    up = 1;
                }
            } else {
                angles.field_1 -= field_55;
                if (angles.field_1 < least) {
                    angles.field_1 = least;
                    up = 1;
                }
            }
            break;
        }
        field_2b = angles.field_1;
    } else if (field_72 & 0x10) {
        FUN_0044e700(0, &at, &angles, 0);
        int frames = field_14->frames(2);
        if (!frames)
            frames = 1;
        if (field_34[2] < frames - 1) {
            set_frame(this, field_34[2] + 1);
            up = 0;
        } else {
            field_2b = (BYTE)values()->field_58;
            up = 1;
        }
    } else {
        FUN_0044e700(0, &at, &angles, 0);
        up = 1;
    }
    int turned = 1;
    if (field_72 & 0x20)
        turned = FUN_0044e4b0(angles.field_0,
                              (char)angle_to(at.field_0, at.field_2, to->field_0, to->field_2));
    return up & turned;
}

// Whichever way it is, turned to an eighth
int Class_0072d8d4::FUN_00453200(Class_0073d150 *object)
{
    Type_004127b0 from(0, 0, 0);
    Type_004127b0 to(0, 0, 0);
    from.copy(field_50->field_24);
    ((Class_00730aec *)object)->FUN_004777d0(&from, &to);
    return eighth((BYTE)(angle_to(from.field_0, from.field_2, to.field_0, to.field_2) - field_56));
}

int Class_0072d8d4::FUN_004533e0(Type_004127b0 position)
{
    Type_004127b0 from(0, 0, 0);
    from.copy(field_50->field_24);
    return eighth((BYTE)(angle_to(from.field_0, from.field_2, position.field_0, position.field_2)
                         - field_56));
}

// --- whether it can hit ------------------------------------------------------

BYTE Class_0072d8d4::FUN_00452b90(Class_0073d150 *object)
{
    Type_004127b0 from(0, 0, 0);
    BYTE facing;
    muzzle(this, &from, &facing);
    return way_to(this, (Class_00730aec *)object, &from, facing);
}

BYTE Class_0072d8d4::FUN_00453580(Class_00730aec *object, Type_004127b0 *from, BYTE facing)
{
    return way_to(this, object, from, facing);
}

// The way of a shot from a point to another, a tile's quarter at a time: the
// object it meets first (held in *object), or the target it's aimed at, and
// where
void Class_0072d8d4::FUN_0044dc40(const Type_004127b0 *from, const Type_004127b0 *to,
                                  Class_0073d150 *target, Type_004127b0 *hit,
                                  Class_0073d150 **object, int *distance, int a)
{
    Type_004127b0 at(0, 0, 0);
    clear(*object, DAT_0072d8d0);
    int z;
    if (values()->field_68 >= 3 && values()->field_68 <= 5)
        z = from->field_4 + 0x50;
    else
        z = from->field_4;
    int x = from->field_0;
    int y = from->field_2;
    int way_x = to->field_0 - x;
    int way_y = to->field_2 - y;
    int way_z = (to->field_4 & 0x1fff) - (z & 0x1fff);
    x <<= 8;
    y <<= 8;
    z <<= 8;
    float f_z = (float)way_z;
    float f_y = (float)way_y;
    float f_x = (float)way_x;
    nearest((float)sqrt(f_x * f_x + f_y * f_y + f_z * f_z), distance);
    int length = *distance;
    if (length > 0) {
        way_x = way_x * 0x4000 / length;
        way_y = way_y * 0x4000 / length;
        way_z = way_z * 0x4000 / length;
    } else {
        way_x = 0;
        way_y = 0;
        way_z = 0;
    }
    int count = (length + 0x100) / 64;
    int i = 0;
    while (i < count) {
        i++;
        int last_x = x;
        int last_y = y;
        int last_z = z;
        x += way_x;
        y += way_y;
        z += way_z;
        at.field_0 = x >> 8;
        at.field_2 = y >> 8;
        at.field_4 = z >> 8;
        if ((short)at.field_4 < 0)
            at.field_4 = 0;
        switch (FUN_004a3020(&at, object, field_50, 0)) {
        case 3:
            if (*object == field_50)
                break;
            hit->field_0 = last_x >> 8;
            hit->field_2 = last_y >> 8;
            hit->field_4 = last_z >> 8;
            if (!*object && a) {
                int height = FUN_004a2f70(at.tile_x(), at.tile_y(), at.layer());
                int low = hit->field_4 & 0x1fff;
                if (low < height && height - low < 0x17d)
                    hit->field_4 = (hit->field_4 & 0xe000) + height + 0x40;
            }
            return;
        case 4:
            hit->field_0 = last_x >> 8;
            hit->field_2 = last_y >> 8;
            hit->field_4 = last_z >> 8;
            return;
        }
    }
    hold(*object, target);
    hit->copy(*to);
}

// Whether a shot straight from a point gets to an object, or within a tile
// of a point
int Class_0072d8d4::FUN_00453dd0(const Type_004127b0 *from, Class_0073d150 *object,
                                 const Type_004127b0 *to)
{
    Class_0073d150 *met = 0;
    Type_004127b0 hit(0, 0, 0);
    int distance;
    FUN_0044dc40(from, to, object, &hit, &met, &distance, 0);
    if (object) {
        int same = object == met;
        let_go(met);
        return same;
    }
    int z = magnitude((hit.field_4 & 0x1fff) - (to->field_4 & 0x1fff));
    int y = magnitude(hit.field_2 - to->field_2);
    int x = magnitude(hit.field_0 - to->field_0);
    if (length_of(x, y, z) < 0x100) {
        let_go(met);
        return 1;
    }
    let_go(met);
    return 0;
}

int Class_0072d8d4::FUN_00453bf0(Class_0073d150 *object, const Type_004127b0 *to,
                                  const Type_004127b0 *from)
{
    switch (values()->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 12:
    case 13:
        return FUN_00453dd0(from, object, to) != 0;
    case 10:
        return FUN_00454af0(from, object, to) != 0;
    case 6:
        return FUN_00453fc0(from, values()->field_3c & 1 ? 0 : (signed char)field_60, object, to);
    case 9:
        return 2;
    case 7:
    case 14:
        if ((to->field_4 & 0xe000) == 0x2000 || (from->field_4 & 0xe000) == 0x2000)
            return 0;
        break;
    case 17:
        break;
    }
    return 1;
}

int Class_0072d8d4::FUN_00453ce0(Type_0042cb30 to, const Type_004127b0 *from)
{
    switch (values()->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 12:
    case 13:
        return FUN_00453dd0(from, 0, to.position()) != 0;
    case 10:
        return FUN_00454af0(from, 0, to.position()) != 0;
    case 6:
        return FUN_00453fc0(from, values()->field_3c & 1 ? 0 : (signed char)field_60, 0, to.position());
    case 9:
        return 1;
    case 7:
    case 14:
        if ((to.field_4 & 0xe000) == 0x2000 || (from->field_4 & 0xe000) == 0x2000)
            return 0;
        break;
    case 17:
        break;
    }
    return 1;
}

// --- what it is --------------------------------------------------------------

int Class_0072d8d4::FUN_0044dc30()
{
    return values()->field_68 == 2;
}

int Class_0072d8d4::FUN_004554c0()
{
    if (values()->field_68 == 8 || values()->field_68 == 17) {
        int most = unit()->FUN_00410b80(5) + values()->field_70;
        most += values_of(field_7c)[0x74 / 4].word;
        return (unsigned)(most * 0x300) / 4;
    }
    int most = unit()->FUN_00410b80(5) + values()->field_70;
    most += values_of(field_7c)[0x74 / 4].word;
    return most * 0x100;
}

int Class_0072d8d4::FUN_00455560()
{
    return values()->field_38 + unit()->FUN_00410b80(4);
}

int Class_0072d8d4::FUN_00455670()
{
    switch (values()->field_68) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    case 5:
        return 4;
    case 6:
        if (field_7c != -1)
            return values_of(field_7c)[0x58 / 4].word == 1 ? 5 : 6;
        return 5;
    case 7:
        return 7;
    case 8:
        return 8;
    case 9:
        return 9;
    case 10:
        return 10;
    case 11:
        return 11;
    case 12:
        return 12;
    case 13:
        return 13;
    case 14:
        return 14;
    case 17:
        return 15;
    }
    return 3;
}

// What a weapon does in 20 ticks, by its parameters and its ammunition's
int Class_0072d8d4::FUN_00455580()
{
    if (field_7c == -1)
        return -1;
    Type_00550230 *shot = values_of(field_7c);
    Type_0044c910 *own = values();
    switch (own->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 17: {
        unsigned hit = shot[0x84 / 4].word;
        int all = (unit()->FUN_00410b80(2) * hit / 100 + own->field_74 + hit) * field_90;
        if (field_72 & 1 && values()->field_88 == 1)
            return all;
        int ticks = shot[0x70 / 4].word + values()->field_7c;
        if (ticks <= 0)
            return all;
        return all * 20 / ticks;
    }
    }
    return -1;
}

// The same of its parameters alone, with the best ammunition a player has
// for it; how far it shoots, whether it can hit what flies, and the most
// ammunition it holds
extern "C" void __stdcall FUN_00455750(const Type_0044c910 *weapon, int *hits, int *distance,
                                       int *flying, int *most, Class_00735134 *research)
{
    int entry = research->FUN_0052bff0(weapon->field_64);
    if (entry == -1)
        entry = weapon->field_64;
    int count = weapon->field_5c;
    switch (weapon->field_78) {
    case 1:
        break;
    case 2:
        count /= 2;
        break;
    case 0:
        count = 1;
        break;
    default:
        count = 1;
        break;
    }
    Type_00550230 *shot = values_of(entry);
    switch (weapon->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 17:
        *hits = (shot[0x84 / 4].word + weapon->field_74) * count;
        if (!(weapon->field_80 && weapon->field_88 == 1)) {
            int ticks = shot[0x70 / 4].word + weapon->field_7c;
            if (ticks > 0)
                *hits = *hits * 20 / ticks;
        }
        break;
    case 2:
    case 9:
        *hits = -1;
        break;
    default:
        *hits = -1;
        break;
    }
    *distance = shot[0x74 / 4].word + weapon->field_70;
    switch (weapon->field_68) {
    case 2:
    case 9:
        *flying = -1;
        break;
    default:
        *flying = weapon->field_6c >> 1 & 1;
        break;
    }
    *most = weapon->field_88;
}

// --- its shots ---------------------------------------------------------------

void Class_0072d8d4::FUN_004552f0(const Type_004127b0 *position, const BYTE *directions)
{
    int entry = values()->field_90;
    if (entry == -1)
        return;
    if (field_72 & 4) {
        Class_0072fed8 *made = (Class_0072fed8 *)FUN_004601b0(sizeof(Class_0072fed8));
        Class_0072fed8 *flash = made ? made->FUN_0045f5a0() : 0;
        flash->FUN_004768f0(entry);
        flash->FUN_0054b6f0(FUN_00477df0());
        flash->FUN_00477700(position, directions, 1);
        flash->FUN_0045f830(field_50, 1);
        flash->FUN_0045ebd0();
        if (flash)
            flash->give_up();
    } else {
        Class_0072f9b0 *made = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
        Class_0072f9b0 *flash = made ? made->FUN_0045eaf0() : 0;
        flash->FUN_004768f0(entry);
        flash->FUN_0054b6f0(FUN_00477df0());
        flash->FUN_00477700(position, directions, 1);
        flash->FUN_0045ebd0();
        if (flash)
            flash->give_up();
    }
}

Type_0075e160 *Type_0075e160::FUN_004559a0(const Type_0075e160 *other)
{
    start(field_0, other->field_0);
    field_4 = other->field_4;
    return this;
}

Class_0072dd6c *Class_0072dd6c::FUN_00455980()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0072dd6c *Class_0072dd6c::FUN_004559d0(unsigned flags)
{
    set_vftable(this, &Class_0072dd80::vftable);
    if (field_4) {
        int count = field_8;
        for (Class_0073d150 **gone = (Class_0073d150 **)field_4; count; count--, gone++)
            let_go(*gone);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Type_00455890::FUN_00455890(int *index)
{
    return next_shot(field_0, index, (Inline *)0);
}

void Class_00732114::FUN_0049e670()
{
    if (field_4 & 4) {
        field_68 = 1;
        field_84 = field_10c;
    }
}

// --- only in Lost Souls ---------------------------------------------------------

// Done with a target: its unit told, and it turns back
static __forceinline void done_with(Class_0072d8d4 *weapon, int how)
{
    weapon->unit()->FUN_00630160_s341(weapon, how);
    weapon->field_78 = 40;
    weapon->field_68 = 6;
    weapon->field_6c = look_again(weapon);
}

static __forceinline void turn_soon(Class_0072d8d4 *weapon)
{
    weapon->field_78 = 0;
    weapon->field_6c = 10;
    weapon->field_68 = weapon->field_d4 ? 3 : 4;
}

// Its target looked at again as it's loaded: turned to, if it's still one it
// can fire at; else let go of, and its unit told why (0 it's gone, 2 it has
// no ammunition)
void Class_0072d8d4::LS_00452740()
{
    if (field_a0) {
        if (field_9c) {
            if (is_loaded(this)) {
                turn_soon(this);
                return;
            }
            field_a0 = 0;
            clear(field_a8, DAT_0072d8d0);
            done_with(this, 2);
            return;
        }
        field_a0 = 0;
        clear(field_a8, DAT_0072d8d0);
        done_with(this, 0);
        return;
    }
    if (is_there(field_a8) && is_unit(field_a8)) {
        Class_00733b90 *other = ((Class_00730aec *)field_a8)->FUN_00477690();
        if (is_enemy(FUN_0045e630(), other)
            && (values()->field_68 != 12 || !(field_72 & 8) || !is_unit(field_a8)
                || !(field_a8->field_4 & 8))
            && field_9c) {
            if (is_loaded(this)) {
                turn_soon(this);
                return;
            }
            if (field_70 == 1)
                clear(field_a8, DAT_0072d8d0);
            done_with(this, 2);
            return;
        }
    }
    clear(field_a8, DAT_0072d8d0);
    done_with(this, 0);
}
