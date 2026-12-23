// The transports (src/transport.h): their base, those between buildings,
// Class_00738d7c, and the one between a player's base and its mission.
#include <windows.h>
#include "transport.h"
#include "command.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "vehicle.h"
#include "level.h"
#include "mapfind.h"
#include "interface.h"
#include "port.h"

// The null references, in .rdata: each class has its own
static Class_0073d150 *const DAT_00738d78 = 0;
static Class_0073d150 *const DAT_00739338 = 0;
static Class_0073d150 *const DAT_007398ec = 0;

// The sines and cosines, by 256ths of a turn
extern "C" float DAT_00a69900[256];
extern "C" float DAT_00a69d00[256];

// What the values a thing is drawn with are at first (src/objects.cpp)
extern "C" const Class_0072eaac::Values DAT_0072e9e0;

// By tile, y first: the ground's height, and what is on it (bits 12 to 14 on
// the surface)
extern "C" WORD DAT_0099c8b8[256][256];
extern "C" DWORD DAT_008dc8a0[256][256];

static __forceinline float sine(BYTE angle) { return DAT_00a69900[angle]; }
static __forceinline float cosine(BYTE angle) { return DAT_00a69d00[angle]; }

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

// Whether the program that saved the game was at least this version
// (src/setup.cpp)
extern "C" int __stdcall FUN_00464ae0(int major, int minor);

// Whether a building of kind 0x1b can stand
extern "C" int __stdcall FUN_0043fc90(int what, int x, int y, int layer,
                                      const Type_004127b0 *position, const RECT *edges, int a, int b);

static __forceinline Class_007367d0 *new_trail()
{
    Class_007367d0 *trail = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
    return trail ? trail->FUN_00544f50() : 0;
}

// --- 0x7387c8: their base ---------------------------------------------------

Class_007387c8 *Class_007387c8::FUN_00553f00()
{
    FUN_0040bb80();
    field_f4.field_0 = 0;
    field_f4.field_2 = 0;
    field_f4.field_4 = 0;
    field_fa.field_0 = 0;
    field_fa.field_1 = 0;
    field_fa.field_2 = 0;
    field_105 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_007387c8 *Class_007387c8::FUN_00553f50(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0040beb0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_007387c8::FUN_00553f80()
{
    set_vftable(this, &vftable);
    FUN_0040beb0();
}

int Class_007387c8::FUN_00553f90(Class_0073d078 *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    if (!field_f4.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_fa.FUN_006ff9e0(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_100);
    read_value(stream, field_104);
    read_value(stream, field_105);
    return 1;
}

int Class_007387c8::FUN_00554020(Class_0073d078 *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    if (!field_f4.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_fa.FUN_006ffa30(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_100);
    write_value(stream, field_104);
    write_value(stream, field_105);
    return 1;
}

void Class_007387c8::FUN_005540c0()
{
    FUN_0040cf00();
    if (field_4 & 4) {
        int y = field_24.tile_y();
        int x = field_24.tile_x();
        DAT_007e80a0[y][x] |= 0x8000;
    }
}

int Class_007387c8::FUN_00554100(unsigned entry)
{
    if (!FUN_0040c020(entry))
        return 0;
    field_104 = (BYTE)field_10[0x80 / 4];
    FUN_00477830(0x10);
    return 1;
}

void Class_007387c8::FUN_00554140(int a)
{
    if (field_4 & 4) {
        int y = field_24.tile_y();
        int x = field_24.tile_x();
        DAT_007e80a0[y][x] &= 0x7fff;
    }
    FUN_0040d610(a);
}

void Class_007387c8::FUN_00554180(Class_0072eaac *values)
{
    values->field_4 = DAT_0072e9e0;
}

BYTE Class_007387c8::FUN_005541a0()
{
    return field_105;
}

void Class_007387c8::FUN_005541b0()
{
    FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
}

void Class_007387c8::FUN_005541d0(const Type_004127b0 *position, const BYTE *angles)
{
    int from_x = field_24.tile_x();
    int to_x = position->tile_x();
    int from_y = field_24.tile_y();
    int to_y = position->tile_y();
    if (from_x != to_x || from_y != to_y) {
        DAT_007e80a0[from_y][from_x] &= 0x7fff;
        DAT_007e80a0[to_y][to_x] |= 0x8000;
    }
    FUN_00477700(position, angles, 3);
}

void Class_007387c8::FUN_00554250(const Type_004127b0 *position, const BYTE *angles)
{
    FUN_00477700(position, angles, 1);
    int y = position->tile_y();
    int x = position->tile_x();
    DAT_007e80a0[y][x] |= 0x8000;
    FUN_0054c020();
    field_100 = field_10[0x7c / 4];
}

void Class_007387c8::FUN_005542b0(const Type_004127b0 *position, const BYTE *angles)
{
    field_f4.copy(*position);
    field_fa.field_0 = angles[0];
    field_fa.field_1 = angles[1];
    field_fa.field_2 = angles[2];
}

int Class_007387c8::FUN_00554300()
{
    fade();
    if (field_24.field_4 - field_100 <= field_f4.field_4) {
        move(Type_004127b0(field_24.field_0, field_24.field_2, field_f4.field_4));
        return 0;
    }
    move(Type_004127b0(field_24.field_0, field_24.field_2, field_24.field_4 - field_100));
    return 1;
}

void Class_007387c8::FUN_005543b0()
{
    field_100 = field_10[0x7c / 4];
    int z = field_f4.field_4 + 0x1000;
    if (z >= 0x1f00) {
        field_f4.field_4 = 0x1f00;
        return;
    }
    field_f4.field_4 = z;
}

int Class_007387c8::FUN_005543f0()
{
    Type_004127b0 position(0, 0, 0);
    fade();
    if (!(field_104 & 2)) {
        if (field_24.field_4 + field_100 >= field_f4.field_4) {
            position.field_0 = field_24.field_0;
            position.field_2 = field_24.field_2;
            position.field_4 = field_f4.field_4;
            FUN_005541d0(&position, &field_2a);
            return 0;
        }
        position.field_0 = field_24.field_0;
        position.field_2 = field_24.field_2;
        position.field_4 = field_100 + field_24.field_4;
        FUN_005541d0(&position, &field_2a);
        return 1;
    }
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int x;
    int y;
    nearest(cosine(field_2a) * (field_100 / 2), &x);
    nearest(sine(field_2a) * -(field_100 / 2), &y);
    position.field_0 = x + field_24.field_0;
    position.field_2 = y + field_24.field_2;
    position.field_4 = field_100 + field_24.field_4;
    x = position.tile_x();
    y = position.tile_y();
    if (position.field_4 < field_f4.field_4 && x >= edges.left && x < edges.right
        && y >= edges.top && y < edges.bottom) {
        FUN_005541d0(&position, &field_2a);
        return 1;
    }
    return 0;
}

// The second animation's frame 8 on the ground and 0x18 in flight; the
// third's one further, up to its half on the way down and all of it up
void Class_007387c8::FUN_005545e0(int way)
{
    if (field_104 & 1) {
        if (way == 0) {
            field_105 += 12;
            set_frame(1, 8);
        } else {
            field_105 += 22;
            set_frame(1, 24);
        }
    } else if (field_104 & 2) {
        if (way > 0) {
            int frame = field_34[2];
            if (frame < field_14->frames(2) - 1)
                set_frame(2, frame + 1);
        } else {
            int frame = field_34[2];
            if (frame < field_14->frames(2) / 2)
                set_frame(2, frame + 1);
        }
    }
}

// --- 0x73933c: between buildings --------------------------------------------

Class_0073933c *Class_0073933c::FUN_00556310()
{
    FUN_00553f00();
    field_110 = 0;
    field_118 = 0;
    field_108 = 0;
    field_114 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0073933c *Class_0073933c::FUN_00556340(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_118);
    let_go(field_110);
    FUN_00553f80();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073933c::FUN_005563d0(Class_0073d078 *stream)
{
    if (!FUN_00553f90(stream))
        return 0;
    read_value(stream, field_108);
    read_value(stream, field_10c);
    let_go(field_110);
    field_110 = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_110);
    read_value(stream, field_114);
    let_go(field_118);
    field_118 = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_118);
    return 1;
}

int Class_0073933c::FUN_005564b0(Class_0073d078 *stream)
{
    if (!FUN_00554020(stream))
        return 0;
    write_value(stream, field_108);
    write_value(stream, field_10c);
    stream->FUN_006ef0b0(field_110);
    write_value(stream, field_114);
    stream->FUN_006ef0b0(field_118);
    return 1;
}

void Class_0073933c::FUN_00556540(int a)
{
    if (field_118) {
        field_118->FUN_005461a0();
        clear(field_118, DAT_00739338);
    }
    FUN_00554140(a);
}

void Class_0073933c::FUN_005565b0()
{
    clear(field_110, DAT_00739338);
    clear(field_118, DAT_00739338);
    FUN_0040c3d0();
}

void Class_0073933c::FUN_00556640()
{
    FUN_00477690()->FUN_004ce260(this);
    FUN_0040d6e0();
}

void Class_0073933c::FUN_00556660(const Type_004127b0 *position, const BYTE *angles)
{
    if (field_118)
        field_118->FUN_00545fb0(position, 0);
    Class_007387c8::FUN_005541d0(position, angles);
}

int Class_0073933c::FUN_00556690(int a)
{
    if (++field_34[0] == field_14->frames(0))
        field_34[0] = 0;
    FUN_0040e6e0();
    int entry;
    switch (field_108) {
    case 1:
    case 4:
        FUN_005545e0(-1);
        if (!(field_110->field_4 & 2)) {
            FUN_005543b0();
            field_108 = field_108 == 1 ? 2 : 5;
            return 1;
        }
        if (FUN_00554300())
            return 1;
        if (field_108 == 1) {
            field_10c = 100;
            field_108 = 6;
            return 1;
        }
        if (field_10[0x84 / 4] == 1)
            field_10c = 100;
        else if (field_10[0x84 / 4] == 3)
            field_10c = 40;
        else
            field_10c = 0;
        field_108 = 7;
        return 1;
    case 6:
    case 7:
        FUN_005545e0(0);
        if (field_10c <= 0) {
            int ready;
            if (field_108 == 6)
                ready = field_110->FUN_00423aa0();
            else if (field_10[0x84 / 4] == 1)
                ready = field_110->FUN_00423aa0();
            else
                ready = field_110->FUN_00423ab0();
            if (ready) {
                if (field_108 == 6) {
                    field_114 = field_110->FUN_00423bc0();
                } else if (field_10[0x84 / 4] == 1) {
                    field_110->FUN_00423f10(field_114);
                    field_114 = 0;
                } else if (field_10[0x84 / 4] == 3) {
                    Held<Class_00730aec> object = field_110->FUN_00423e10(&field_114);
                    if (object.field_0)
                        FUN_00630160_s34(object.field_0, 0);
                } else {
                    field_114 = field_110->FUN_00423ed0();
                }
                FUN_005543b0();
                if (field_108 == 6) {
                    field_108 = 2;
                    return 1;
                }
                field_108 = field_10[0x84 / 4] == 4 ? 10 : 5;
                return 1;
            }
            field_10c = 1;
            return 1;
        }
        --field_10c;
        if (!(field_110->field_4 & 2)) {
            FUN_005543b0();
            field_108 = field_108 == 6 ? 2 : 5;
        }
        return 1;
    case 2:
    case 5:
        FUN_005545e0(1);
        if (FUN_005543f0())
            return 1;
        if (field_108 == 2) {
            int loaded = field_114 > 0;
            FUN_00477690()->FUN_004ce240(this, field_110, loaded);
            clear(field_110, DAT_00739338);
            FUN_00476a20(2);
            return 0;
        }
        entry = field_10[0x84 / 4];
        if (entry == 1) {
            FUN_00477690()->FUN_004ce280(this);
            clear(field_110, DAT_00739338);
        } else {
            FUN_00477690()->FUN_004ce2a0(this);
            clear(field_110, DAT_00739338);
        }
        FUN_00476a20(0);
        return 0;
    case 3:
        if (field_10c-- > 0)
            return 0;
        break;
    case 9: {
        int frame = field_34[2] + 1;
        set_frame(2, frame);
        if (frame >= (int)field_10[0x88 / 4]) {
            field_10c = 100;
            field_108 = 7;
        }
        return 1;
    }
    case 10:
        if (field_34[2] < field_14->frames(2) - 1) {
            set_frame(2, field_34[2] + 1);
            return 1;
        }
        set_frame(2, 0);
        FUN_00477690()->FUN_004ce2a0(this);
        clear(field_110, DAT_00739338);
        FUN_00476a20(0);
        return 0;
    }
    return 1;
}

void Class_0073933c::FUN_00556bb0(Class_0072c744 *building)
{
    hold(field_110, building);
    Type_004127b0 position(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    int direction;
    if (field_10[0x84 / 4] == 1)
        building->FUN_00423b40(&position, &direction);
    else
        building->FUN_00423d90(&position, &direction);
    angles[0] = (BYTE)direction;
    FUN_005542b0(&position, angles);
    if (field_10[0x84 / 4] != 4) {
        int z = position.field_4 + 0x1000;
        position.field_4 = 0x1f00;
        if (z < 0x1f00)
            position.field_4 = z;
    }
    FUN_00554250(&position, angles);
    switch (field_110->field_fc) {
    case 0xb:
    case 0x20:
        field_108 = 1;
        break;
    default:
        if (field_10[0x84 / 4] == 4) {
            set_frame(2, 1);
            field_108 = 9;
        } else {
            field_108 = 4;
        }
    }
}

void Class_0073933c::FUN_00556d00(int ticks)
{
    field_108 = 3;
    field_10c = ticks;
}

void Class_0073933c::FUN_00556d20(Class_0072c744 *building)
{
    Type_004127b0 position(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    field_114 = building->FUN_00423ed0();
    int direction;
    building->FUN_00423d90(&position, &direction);
    angles[0] = (BYTE)direction;
    FUN_005542b0(&position, angles);
    FUN_00554250(&position, angles);
    FUN_005543b0();
    if (field_10[0x24 / 4] != -1) {
        Class_007367d0 *trail = new_trail();
        let_go(field_118);
        field_118 = trail;
        field_118->FUN_004768f0(field_10[0x24 / 4]);
        field_118->FUN_00546100();
        Class_007367d0 *held = field_118;
        held->FUN_0054b6f0(FUN_00477df0());
        field_118->FUN_00477700(&field_24, &field_2a, 1);
        field_118->FUN_005460f0();
        field_118->FUN_00545d80(this);
    }
    field_108 = 8;
}

void Class_0073933c::FUN_00556e60()
{
    field_108 = 5;
}

// --- 0x738d7c: with a building ----------------------------------------------

Class_00738d7c *Class_00738d7c::FUN_005546e0()
{
    FUN_00553f00();
    field_114 = 0;
    field_118 = 0;
    field_11c = 0;
    field_120 = 0;
    field_124 = 0;
    field_108 = 0;
    field_110 = 0;
    field_128 = 0;
    field_12c = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_00738d7c *Class_00738d7c::FUN_00554730(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_124);
    let_go(field_120);
    let_go(field_11c);
    let_go(field_118);
    let_go(field_114);
    FUN_00553f80();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A held object read: the old one let go of first
template <class T>
static __forceinline void read_held(Class_0073d078 *stream, T *&slot)
{
    let_go(slot);
    slot = 0;
    stream->FUN_006ef240((Class_0073d150 **)&slot);
}

int Class_00738d7c::FUN_00554840(Class_0073d078 *stream)
{
    if (!FUN_00553f90(stream))
        return 0;
    read_value(stream, field_108);
    read_value(stream, field_10c);
    read_value(stream, field_110);
    read_held(stream, field_114);
    read_held(stream, field_118);
    read_held(stream, field_11c);
    read_held(stream, field_120);
    read_held(stream, field_124);
    read_value(stream, field_128);
    read_value(stream, field_12c);
    read_value(stream, field_130);
    read_value(stream, field_134);
    read_value(stream, field_138);
    read_value(stream, field_13c);
    read_value(stream, field_140);
    read_value(stream, field_144);
    read_value(stream, field_148);
    return 1;
}

int Class_00738d7c::FUN_00554a90(Class_0073d078 *stream)
{
    if (!FUN_00554020(stream))
        return 0;
    write_value(stream, field_108);
    write_value(stream, field_10c);
    write_value(stream, field_110);
    stream->FUN_006ef0b0(field_114);
    stream->FUN_006ef0b0(field_118);
    stream->FUN_006ef0b0(field_11c);
    stream->FUN_006ef0b0(field_120);
    stream->FUN_006ef0b0(field_124);
    write_value(stream, field_128);
    write_value(stream, field_12c);
    write_value(stream, field_130);
    write_value(stream, field_134);
    write_value(stream, field_138);
    write_value(stream, field_13c);
    write_value(stream, field_140);
    write_value(stream, field_144);
    write_value(stream, field_148);
    return 1;
}

void Class_00738d7c::FUN_00554c30()
{
    clear(field_114, DAT_00738d78);
    clear(field_118, DAT_00738d78);
    clear(field_11c, DAT_00738d78);
    clear(field_120, DAT_00738d78);
    clear(field_124, DAT_00738d78);
    FUN_0040c3d0();
}

void Class_00738d7c::FUN_00554d60()
{
    if (field_120) {
        field_120->FUN_00417250();
        clear(field_120, DAT_00738d78);
    }
    FUN_00477690()->FUN_004ce260(this);
    if (field_110) {
        if (field_124) {
            if (field_124->field_10[0x7c / 4] != 0x1b)
                told_ai();
            told(0);
        } else if (field_114 && field_10c == 2)
            told_taken(0);
        if (field_114 && field_10c != 2)
            field_114->FUN_0041eae0(field_130, field_134);
        if (field_108 == 3 && field_10c == 2 && has_load())
            field_114->LS_00435370();
        clear(field_114, DAT_00738d78);
        if (field_124 && (field_124->field_4 & 2))
            field_124->FUN_0041a7a0(field_12c);
        clear(field_124, DAT_00738d78);
        if (field_118)
            field_118->drop_light(DAT_00738d78);
        if (field_11c)
            field_11c->drop_light(DAT_00738d78);
        if (field_118)
            field_118->leave(field_11c, field_12c, field_114, DAT_00738d78);
        else if (field_11c)
            field_11c->leave(0, field_12c, field_114, DAT_00738d78);
        clear(field_118, DAT_00738d78);
        clear(field_11c, DAT_00738d78);
    }
    FUN_0040d6e0();
}

// Whether an object is off the map
static __forceinline BYTE gone(const Class_0073d150 *object)
{
    return (BYTE)~(object->field_4 >> 1) & 1;
}

int Class_00738d7c::FUN_00555100(int a)
{
    if (++field_34[0] == field_14->frames(0))
        field_34[0] = 0;
    FUN_0040e6e0();
    switch (field_108) {
    case 3:
        if ((field_10c == 2 && field_114 && gone(field_114)) || (field_118 && gone(field_118))
            || (field_11c && gone(field_11c))) {
            if (field_10c == 2 && has_load())
                field_114->LS_00435370();
            if (field_10c == 2 && field_114) {
                told_taken(0);
                clear(field_114, DAT_00738d78);
            }
            if (field_118 && gone(field_118))
                clear(field_118, DAT_00738d78);
            if (field_11c && gone(field_11c))
                clear(field_11c, DAT_00738d78);
            if (field_10c == 2) {
                drop_light(DAT_00738d78);
                if (field_118)
                    field_118->drop_light(DAT_00738d78);
                if (field_11c)
                    field_11c->drop_light(DAT_00738d78);
            }
        }
        if (FUN_005543f0()) {
            if (has_load() && field_10c == 2) {
                Type_004127b0 position(field_114->field_24.field_0, field_114->field_24.field_2,
                                       field_114->field_24.field_4 + field_100);
                BYTE angles[3] = {field_114->field_2a, field_114->field_2b, field_114->field_2c};
                field_114->FUN_0041b270(&position, angles);
            }
            if (field_118 && gone(field_118))
                clear(field_118, DAT_00738d78);
            if (field_11c && gone(field_11c))
                clear(field_11c, DAT_00738d78);
            level_with(field_118);
            level_with(field_11c);
        } else {
            if (field_10c == 2 && has_load()) {
                // What it's worth, by its hit points
                DWORD amount = field_114->field_10[0x10 / 4] * field_114->LS_00415d20();
                if (field_114->FUN_005463b0_s49())
                    amount = field_114->GetHP() * amount / field_114->FUN_005463b0_s49();
                amount /= 100;
                field_114->FUN_00477690()->LS_004c9a60(amount);
                told_taken(1);
                field_114->LS_004353b0();
                clear(field_114, DAT_00738d78);
                drop_light(DAT_00738d78);
                if (field_118)
                    field_118->drop_light(DAT_00738d78);
                if (field_11c)
                    field_11c->drop_light(DAT_00738d78);
            }
            int count = 1;
            if (field_118) {
                count++;
                field_118->FUN_00476a20(0);
            }
            if (field_11c) {
                count++;
                field_11c->FUN_00476a20(0);
            }
            FUN_00477690()->FUN_004ce310(this, count, field_100);
            FUN_00476a20(0);
        }
        break;
    case 2:
        if (field_124)
            told(1);
        else if (field_114 && field_10c != 2)
            told_taken(1);
        if (field_10c == 1 && field_114) {
            hold(field_124->field_154, field_114);
            field_114->FUN_0041eae0(field_130, field_134);
        }
        if (field_10c == 2) {
            if (has_load()) {
                field_114->LS_00435120();
                light_on(field_114);
                if (field_118) {
                    Class_0072c744 *load = field_114;
                    field_118->light_on(load);
                }
                if (field_11c) {
                    Class_0072c744 *load = field_114;
                    field_11c->light_on(load);
                }
            }
        } else {
            field_124->FUN_0041ad80(field_130, field_134, field_138);
            if (field_124->field_fc == 0x1b)
                field_124->FUN_0042d920(field_13c, field_140, field_144, field_148);
            clear(field_124, DAT_00738d78);
            clear(field_114, DAT_00738d78);
            drop_light(DAT_00738d78);
            if (field_118)
                field_118->drop_light(DAT_00738d78);
            if (field_11c)
                field_11c->drop_light(DAT_00738d78);
        }
        FUN_005543b0();
        field_100 = field_10c == 2 ? field_10[0x7c / 4] : field_10[0x7c / 4] * 2;
        field_108 = 3;
        break;
    case 1:
        if ((!field_124 || !gone(field_124)) && (!field_114 || !gone(field_114))
            && (!field_118 || !gone(field_118)) && (!field_11c || !gone(field_11c))) {
            if (!field_124) {
                if (FUN_00554300()) {
                    level_with(field_118);
                    level_with(field_11c);
                } else {
                    level_with(field_118);
                    level_with(field_11c);
                    field_108 = 2;
                }
                break;
            }
            Type_004127b0 position(0, 0, 0);
            BYTE angles[3] = {0, 0, 0};
            position.copy(field_124->field_24);
            angles[0] = field_124->field_2a;
            angles[1] = field_124->field_2b;
            angles[2] = field_124->field_2c;
            if (FUN_00554300()) {
                if (field_100 < position.field_4)
                    position.field_4 -= field_100;
                else
                    position.field_4 = 0;
                field_124->FUN_0041b270(&position, angles);
                level_with(field_118);
                level_with(field_11c);
            } else {
                if (field_12c > 0)
                    position.field_4 = field_12c;
                else
                    position.field_4 = 0;
                field_124->FUN_0041b270(&position, angles);
                level_with(field_118);
                level_with(field_11c);
                field_108 = 2;
            }
            if (!field_128 && position.field_4 - field_12c <= 30) {
                field_128 = 1;
                field_124->FUN_0041a7d0(field_130, field_134, 0, field_138);
            }
            break;
        }
        if (field_124 && field_124->field_10[0x7c / 4] != 0x1b)
            told_ai();
        if (field_124)
            told(0);
        else if (field_114 && field_10c == 2)
            told_taken(0);
        if (field_114 && field_10c != 2)
            field_114->FUN_0041eae0(field_130, field_134);
        clear(field_114, DAT_00738d78);
        if (field_124 && (field_124->field_4 & 2)) {
            field_124->FUN_0041a7a0(field_12c);
            clear(field_124, DAT_00738d78);
        }
        if (field_118 && gone(field_118))
            clear(field_118, DAT_00738d78);
        if (field_11c && gone(field_11c))
            clear(field_11c, DAT_00738d78);
        drop_light(DAT_00738d78);
        if (field_118)
            field_118->drop_light(DAT_00738d78);
        if (field_11c)
            field_11c->drop_light(DAT_00738d78);
        go();
        break;
    }
    return 1;
}

static __forceinline int entrance_fits(Class_0072c744 *building, const Type_004127b0 &position,
                                       int direction)
{
    return building->FUN_00428600(&position, direction, 0) != 0;
}

static __forceinline int tile_fits(int x, int y, const Type_004127b0 &position,
                                   const RECT *edges)
{
    return FUN_0043fc90(2, x, y, 0, &position, edges, 0, 1) != 0;
}

int Class_00738d7c::FUN_00555a50()
{
    if (field_114)
        return field_114->FUN_0041e4c0(field_124, field_130, field_134, 0, 1, 0) != 0;
    if (field_124->field_fc != 0x1b)
        return entrance_fits(field_124, Type_004127b0(field_130, field_134, 0), field_138 >> 6);
    return tile_fits(field_130, field_134, Type_004127b0(0, 0, 0),
                     &FUN_00477690()->FUN_004c82b0()->field_8)
        && field_124->FUN_00477690()->LS_004d1090(field_130, field_134, 0);
}

int Class_00738d7c::FUN_00555b30(int x, int y, int direction, int entry, Class_0072c744 *from,
                                 int a, int b, int c, int d)
{
    Type_004127b0 below(0, 0, 0);
    Type_004127b0 offset(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    Type_004127b0 position(0, 0, 0);
    if (from) {
        hold(field_114, from);
        if (entry == -1)
            field_10c = 2;
        else
            field_10c = 1;
    } else {
        if (entry == -1)
            return 0;
        clear(field_114, DAT_00738d78);
        field_10c = 0;
    }
    field_110 = 1;
    field_13c = a;
    field_140 = b;
    field_144 = c;
    field_148 = d;
    field_130 = x;
    field_134 = y;
    field_138 = direction;
    if (entry != -1) {
        Class_0072c744 *building =
            (Class_0072c744 *)(Class_0072b6fc *)FUN_00475550(entry, FUN_00477690(), 1);
        let_go(field_124);
        field_124 = building;
        if (!FUN_00555a50()) {
            if (from) {
                from->FUN_0041eae0(field_130, field_134);
                FUN_00477690()->FUN_004cc8e0(x, y, 0, direction, entry, from);
            } else if (field_124->field_fc != 0x1b && field_124->field_10[0x7c / 4] != 0x1b) {
                FUN_00477690()->FUN_004cc8e0(x, y, 0, direction, entry, 0);
            }
            return 0;
        }
    }
    angles[0] = (BYTE)field_138;
    if (field_124) {
        field_12c = field_124->FUN_0041a4f0(field_130, field_134, field_138);
        field_124->FUN_0041a4c0(field_130, field_134, field_138, &below);
        field_124->field_14->FUN_005f0030(0x2d, field_138, &offset);
    } else {
        field_12c = field_114->field_24.field_4;
        field_114->FUN_0041a4c0(field_130, field_134, field_138, &below);
        field_114->field_14->FUN_005f0030(0x2d, field_138, &offset);
    }
    position.copy(below);
    position.add(offset);
    int z = DAT_0099c8b8[field_134][field_130] + 0x1000;
    if (z >= 0x1f00)
        z = 0x1f00;
    position.field_4 = z;
    below.field_4 = z - 0x300;
    if (field_124)
        field_124->FUN_0041a5c0(&below, angles, field_12c);
    field_108 = 1;
    field_14->FUN_005f0030(0x2d, field_138, &offset);
    position.field_0 -= offset.field_0;
    position.field_2 -= offset.field_2;
    if ((field_124 ? field_124 : field_114)->field_54) {
        FUN_005542b0(TEMPORARY(Type_004127b0(position.field_0, position.field_2, field_12c + 0x300)),
                     angles);
        FUN_00554250(&position, angles);
        if (field_124)
            light_on(field_124);
    } else {
        Type_004127b0 place(0, 0, 0);
        BYTE turned[3] = {(BYTE)field_138, 0, 0};
        place.field_4 = position.field_4;
        Class_00738d7c *other = (Class_00738d7c *)(Class_0072b6fc *)FUN_00475550(field_c, FUN_00477690(), 1);
        let_go(field_118);
        field_118 = other;
        place.field_0 = (WORD)(position.field_0 + sine(field_138 + 0x40) * 384.0);
        place.field_2 = (WORD)(position.field_2 + cosine(field_138 + 0x40) * 384.0);
        field_118->FUN_005561f0(&place, turned, field_124, field_10c);
        field_118->FUN_005542b0(TEMPORARY(Type_004127b0(place.field_0, place.field_2, field_12c + 0x300)),
                                turned);
        other = (Class_00738d7c *)(Class_0072b6fc *)FUN_00475550(field_c, FUN_00477690(), 1);
        let_go(field_11c);
        field_11c = other;
        place.field_0 = (WORD)(position.field_0 + sine(field_138 - 0x6b) * 384.0);
        place.field_2 = (WORD)(position.field_2 + cosine(field_138 - 0x6b) * 384.0);
        field_11c->FUN_005561f0(&place, turned, field_124, field_10c);
        field_11c->FUN_005542b0(TEMPORARY(Type_004127b0(place.field_0, place.field_2, field_12c + 0x300)),
                                turned);
        position.field_0 = (WORD)(position.field_0 + sine(field_138 - 0x16) * 384.0);
        position.field_2 = (WORD)(position.field_2 + cosine(field_138 - 0x16) * 384.0);
        FUN_005542b0(TEMPORARY(Type_004127b0(position.field_0, position.field_2, field_12c + 0x300)),
                     angles);
        FUN_00554250(&position, angles);
        field_100 = field_10c == 2 ? field_10[0x7c / 4] * 2 : field_10[0x7c / 4];
        if (field_124)
            light_on(field_124);
    }
    return (field_124 ? field_124->field_54 : field_114->field_54) ? 1 : 3;
}

void Class_00738d7c::FUN_005561f0(const Type_004127b0 *position, const BYTE *angles,
                                  Class_0072c744 *building, int how)
{
    hold(field_124, building);
    FUN_00554250(position, angles);
    if (field_124)
        light_on(field_124);
    field_10c = how;
    field_108 = 4;
    field_110 = 0;
    if (how == 2)
        field_100 = field_10[0x7c / 4] * 2;
    else
        field_100 = field_10[0x7c / 4];
}

void Class_00738d7c::FUN_005562e0(const Type_004127b0 *position, const BYTE *angles)
{
    Class_007387c8::FUN_005541d0(position, angles);
    if (field_120)
        field_120->FUN_004171a0();
}

// --- 0x7398f0: between the base and the mission -----------------------------

Class_007398f0 *Class_007398f0::FUN_00556e70()
{
    FUN_00553f00();
    field_124 = 0;
    field_12c.field_4 = 0;
    field_12c.field_10 = 0;
    field_12c.field_c = 0;
    field_12c.field_8 = 0;
    set_vftable(&field_12c, &Class_00733c50::vftable);
    field_140 = 0;
    field_144.field_0 = 0;
    field_144.field_2 = 0;
    field_144.field_4 = 0;
    set_vftable(this, &vftable);
    field_108 = -1;
    field_10c = -1;
    field_128 = 0;
    field_110 = 3;
    FUN_004157b0();
    field_14c = 0;
    field_150 = 0;
    field_120 = 3;
    return this;
}

Class_007398f0 *Class_007398f0::FUN_00556f10(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_140);
    set_vftable(&field_12c, &Class_00733ca0::vftable);
    if (field_12c.field_4) {
        Class_0073d150 **element = field_12c.field_4;
        for (int count = field_12c.field_8; count; count--, element++)
            let_go(*element);
        FUN_0071e2bc(field_12c.field_4);
        field_12c.field_4 = 0;
    }
    set_vftable(&field_12c, &Class_0072b394::vftable);
    let_go(field_124);
    FUN_00553f80();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007398f0::FUN_00557020(Class_0073d078 *stream)
{
    if (!FUN_00553f90(stream))
        return 0;
    read_value(stream, field_108);
    read_value(stream, field_110);
    read_value(stream, field_114);
    read_value(stream, field_118);
    read_value(stream, field_11c);
    read_value(stream, field_120);
    read_held(stream, field_124);
    stream->FUN_006ef240((Class_0073d150 **)&field_128);
    if (!field_12c.FUN_004159c0(stream))
        stream->field_8 = STATUS_MISUSE;
    read_held(stream, field_140);
    if (!field_144.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_14c);
    read_value(stream, field_150);
    read_value(stream, field_10c);
    return 1;
}

int Class_007398f0::FUN_005571e0(Class_0073d078 *stream)
{
    if (!FUN_00554020(stream))
        return 0;
    write_value(stream, field_108);
    write_value(stream, field_110);
    write_value(stream, field_114);
    write_value(stream, field_118);
    write_value(stream, field_11c);
    write_value(stream, field_120);
    stream->FUN_006ef0b0(field_124);
    stream->FUN_006ef0b0((Class_0073d150 *)field_128);
    if (!field_12c.FUN_00474150(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef0b0(field_140);
    if (!field_144.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_14c);
    write_value(stream, field_150);
    write_value(stream, field_10c);
    return 1;
}

void Class_007398f0::FUN_00557350()
{
    FUN_005540c0();
    if (field_14c) {
        int y = field_24.tile_y();
        int x = field_24.tile_x();
        DAT_008dc8a0[y][x] &= ~0x6000;
        DAT_008dc8a0[y][x] |= 0x1000;
    }
    if (field_108 != -1) {
        for (int bit = 14; bit >= field_108; bit--) {
            int y = field_24.tile_y();
            int x = field_24.tile_x();
            DAT_007e80a0[y][x] |= 1 << bit;
        }
    }
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = field_24.tile_y();
            int x = field_24.tile_x();
            DAT_007e80a0[y][x] |= 1 << bit;
        }
    }
}

void Class_007398f0::FUN_00557420(int a)
{
    if (field_108 != -1) {
        for (int bit = 14; bit >= field_108; bit--) {
            int y = field_24.tile_y();
            int x = field_24.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_108 = -1;
    }
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = field_24.tile_y();
            int x = field_24.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_10c = -1;
    }
    field_10c = -1;
    if (field_14c) {
        int y = field_24.tile_y();
        int x = field_24.tile_x();
        DAT_008dc8a0[y][x] &= ~0x7000;
        field_14c = 0;
    }
    FUN_00554140(a);
}

void Class_007398f0::FUN_00557520()
{
    clear(field_140, DAT_007398ec);
    clear(field_124, DAT_007398ec);
    FUN_0040c3d0();
}

// What it holds of the level let go of. The original guards each vehicle's
// own slot 15: one that faults is passed over
void Class_007398f0::FUN_005575b0(Class_0073a940 *level)
{
    FUN_0040c510(level);
    if (field_140 && field_140->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_140, DAT_007398ec);
    if (field_124 && field_124->field_24
        && static_cast<Class_00730aec *>(field_124->field_24)->FUN_00477690()
        && static_cast<Class_00730aec *>(field_124->field_24)->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_124, DAT_007398ec);
    int count = field_12c.field_8;
    int i;
    for (i = 0; i < count; i++) {
        __try {
            static_cast<Class_00730aec *>(field_12c.field_4[i])->FUN_00547ac0_s15(level);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    i = 0;
    while (i < count) {
        if (static_cast<Class_00730aec *>(field_12c.field_4[i])->FUN_00477690()->FUN_004c82b0()
            == level) {
            if (FUN_00477690()->field_8->LS_0054c0a0()) {
                FUN_00477690();
                int cost = LS_004cc3f0(static_cast<Class_0072b6fc *>(field_12c.field_4[i]));
                if (cost > 0) {
                    Class_00733b90 *part = FUN_00477690();
                    part->field_8->FUN_004734f0(cost);
                }
            }
            List<Inline>::remove_at(&field_12c, i);
            count--;
        } else {
            i++;
        }
    }
}

void Class_007398f0::FUN_00557840()
{
    FUN_00477690()->FUN_004ce260(this);
    if (FUN_00477690()->field_8->LS_0054c0a0()) {
        int count = field_12c.field_8;
        for (int i = 0; i < count; i++) {
            FUN_00477690();
            Class_0072b6fc *vehicle = static_cast<Class_0072b6fc *>(field_12c.field_4[i]);
            int cost = LS_004cc3f0(vehicle);
            if (cost > 0) {
                Class_00733b90 *part = FUN_00477690();
                part->field_8->FUN_004734f0(cost);
            }
        }
    }
    field_12c.FUN_0056cee0(0, -1, 1);
    if (field_14c) {
        int y = field_24.tile_y();
        int x = field_24.tile_x();
        DAT_008dc8a0[y][x] &= ~0x7000;
        field_14c = 0;
    }
    FUN_0040d6e0();
}

int Class_007398f0::FUN_00557920(Class_0072dd94 *command)
{
    switch (command->field_c) {
    case 0x14a:
    case 0x14b:
    case 0x14c:
    case 0x14d:
    case 0x14e:
        if ((field_110 == 3 && (field_120 == 4 || field_120 == 5 || field_120 == 6))
            || (field_110 == 4 && (field_120 == 8 || field_120 == 9 || field_120 == 10)))
            hold(field_124, command);
        else
            FUN_00558cf0(command);
        return 1;
    case 0x14f:
        if (field_110 == 3 || field_110 == 4 || field_110 == 5) {
            if (field_150 < 5000) {
                int money = 5000 - field_150;
                if (FUN_00477690()->field_48 >= money)
                    money = 5000 - field_150;
                else
                    money = FUN_00477690()->field_48;
                if (money > 0) {
                    FUN_00477690()->FUN_004c91f0(money);
                    field_150 += money;
                }
            }
            FUN_004157b0();
        }
        return 1;
    case 0x150:
        if (field_110 == 3 || field_110 == 4 || field_110 == 5) {
            if (field_150 > 0) {
                FUN_00477690()->FUN_004c9220(field_150);
                field_150 = 0;
            }
            FUN_004157b0();
        }
        return 1;
    }
    return 0;
}

// Whether a vehicle stands on a tile's surface
static __forceinline int has_vehicle(int x, int y)
{
    DWORD what = DAT_008dc8a0[y][x] & 0x7000;
    return what == 0x2000 || what == 0x3000;
}

// Whether another transport is under one at a tile
static __forceinline int is_under(int y, int x, int bit)
{
    for (; bit >= 0; bit--)
        if (DAT_007e80a0[y][x] & (1 << bit))
            return 1;
    return 0;
}

int Class_007398f0::FUN_00557ac0(int a)
{
    if (++field_34[0] == field_14->frames(0))
        field_34[0] = 0;
    FUN_0040e6e0();
    switch (field_110) {
    case 1:
        FUN_005545e0(-1);
        if (FUN_0055a150())
            break;
        field_110 = 3;
        if (field_104 & 4) {
            set_frame(2, 0);
            field_120 = 0;
        } else {
            FUN_004157b0();
            if (field_12c.field_8 == (int)field_10[0x84 / 4])
                field_120 = 2;
            else
                field_120 = 3;
        }
        FUN_00477690()->FUN_004cb510(0x10, &field_24, 0);
        if (FUN_00477690()->field_24 == 2) {
            int level = level_index(FUN_00477690()->FUN_004c82b0());
            for (int i = 0; i < 16; i++) {
                if (DAT_00767a6c[i] && DAT_00767a6c[i]->FUN_0046ded0(level)
                    && DAT_00767a6c[i]->FUN_0046ded0(level)->field_24 == 1) {
                    DAT_00767a6c[i]->FUN_0046ded0(level)->FUN_004cb510(3, &field_24, 0);
                    return 1;
                }
            }
        }
        break;
    case 2:
        FUN_005545e0(1);
        if (!FUN_0055a2b0()) {
            FUN_00477690()->FUN_004cf5a0(this);
            FUN_00476a20(2);
            field_110 = 0;
            FUN_004157b0();
            field_114 = FUN_00477690()->FUN_004cf5c0(FUN_00477690(), field_128);
        }
        break;
    case 0:
        if (field_114-- > 0 || (field_128->field_24 != 2 && !field_128->FUN_004cf3d0()))
            return 0;
        break;
    case 3:
        FUN_005545e0(1);
        fade();
        switch (field_120) {
        case 0: {
            int frame = field_34[2] + 1;
            if (frame < field_14->frames(2)) {
                set_frame(2, frame);
            } else {
                FUN_004157b0();
                field_120 = field_12c.field_8 == (int)field_10[0x84 / 4] ? 2 : 3;
            }
            break;
        }
        case 1:
            if (field_34[2] > 0) {
                set_frame(2, field_34[2] - 1);
            } else {
                FUN_004157b0();
                field_110 = 2;
                if (field_128 && field_128->FUN_004cf3d0())
                    field_128->FUN_004cf3d0()->FUN_004157b0();
            }
            break;
        case 3:
            if (has_vehicle(field_24.tile_x(), field_24.tile_y())) {
                Class_0072b6fc *vehicle = static_cast<Class_0072b6fc *>(waiting_one());
                if (vehicle) {
                    if (is_under(field_24.tile_y(), field_24.tile_x(), field_108 - 1)) {
                        FUN_0055a720();
                        break;
                    }
                    take_tile();
                    hold(field_140, static_cast<Class_00730aec *>(vehicle));
                    Class_0072b6fc *held = static_cast<Class_0072b6fc *>(field_140);
                    held->FUN_005463a0_s342(FUN_00558a00() + 2);
                    FUN_004778a0(1);
                    run(0x8c / 4);
                    field_120 = 4;
                }
            }
            break;
        case 4:
            if (field_118 > 0)
                step();
            else
                field_120 = 5;
            break;
        case 5:
            if (has_vehicle(field_24.tile_x(), field_24.tile_y())) {
                Class_0073d150 *found = waiting_one();
                Class_0072b6fc *vehicle = static_cast<Class_0072b6fc *>(field_140);
                if (found && found == vehicle) {
                    int index = field_12c.field_8;
                    field_12c.FUN_0056cee0(index + 1, -1, 1);
                    hold(field_12c.field_4[index], static_cast<Class_0073d150 *>(vehicle));
                    if (vehicle->FUN_0040def0())
                        vehicle->FUN_0040df00(0, 1);
                    vehicle->FUN_00476a20(2);
                    take_off();
                    field_140->field_2a -= field_2a;
                    FUN_00630160_s34(field_140, field_140->field_10[0x50 / 4] == 2);
                    clear(field_140, DAT_007398ec);
                }
            }
            run(0x94 / 4);
            field_120 = 6;
            break;
        case 6:
            if (field_118 > 0) {
                step();
                break;
            }
            leave_tile();
            set_frame(3, 0);
            if (FUN_005463a0_s33(0)) {
                static_cast<Class_007372b8 *>(FUN_005463a0_s33(0))->field_60 = 0;
                FUN_005463a0_s35(0);
            }
            if (FUN_005463a0_s33(1)) {
                static_cast<Class_007372b8 *>(FUN_005463a0_s33(1))->field_60 = 0;
                FUN_005463a0_s35(1);
            }
            if (field_12c.field_8 == 1)
                FUN_004157b0();
            field_120 = field_12c.field_8 == (int)field_10[0x84 / 4] ? 2 : 3;
            if (field_124) {
                FUN_00558cf0(field_124);
                clear(field_124, DAT_007398ec);
            }
            break;
        }
        break;
    case 4:
        FUN_005545e0(1);
        fade();
        switch (field_120) {
        case 7: {
            int y = field_24.tile_y();
            int x = field_24.tile_x();
            if (DAT_008dc8a0[y][x] & 0x7000)
                break;
            if (is_under(y, x, field_108 - 1)) {
                FUN_0055a720();
                break;
            }
            DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~0x6000 | 0x1000;
            field_14c = 1;
            take_tile();
            FUN_004778a0(1);
            run(0x9c / 4);
            field_120 = 8;
            take_off();
            if (field_12c.field_8 > 0) {
                Class_00730aec *vehicle =
                    static_cast<Class_00730aec *>(field_12c.field_4[field_12c.field_8 - 1]);
                vehicle->field_2a = field_14->field_1e0[8].field_6;
                FUN_00630160_s34(vehicle, vehicle->field_10[0x50 / 4] == 2);
            }
            break;
        }
        case 8:
            if (field_118 > 0)
                step();
            else
                field_120 = 9;
            break;
        case 9:
            if (field_12c.field_8 > 0) {
                FUN_00558a20((Class_00732688 *)field_12c.field_4[field_12c.field_8 - 1]);
                List<Inline>::remove_at(&field_12c, field_12c.field_8 - 1);
            }
            take_off();
            run(0xa4 / 4);
            field_120 = 10;
            break;
        case 10:
            if (field_118 > 0) {
                step();
                break;
            }
            set_frame(3, 0);
            if (field_12c.field_8 == 0) {
                field_110 = 5;
                field_114 = 100;
                FUN_004157b0();
            } else {
                field_120 = 7;
            }
            if (field_124) {
                FUN_00558cf0(field_124);
                clear(field_124, DAT_007398ec);
            }
            break;
        }
        break;
    case 5:
        FUN_005545e0(1);
        fade();
        if (field_114-- <= 0) {
            field_110 = 3;
            field_120 = 3;
        }
        break;
    }
    return 1;
}

// A text that goes with its scope
struct LocalText : public LSType_00715ff0 {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { destroy(); }
};

// LS_0055cd60's statics
extern "C" BYTE LSDAT_007aaf9c;                 // bit 0: the first is made, bit 1: the second
STATIC_TEXT(LSDAT_007aaf98, LS_0055d150)      // "to a base's level", with its name
STATIC_TEXT(LSDAT_007aaf94, LS_0055d120)      // the command's name

// The command that sends it to a level, by what its player has there: the
// mission, its own base or one of the two others; the mission's where it has
// nothing
Type_0047ae00 Class_007398f0::LS_0055cd60(int level)
{
    Class_00733b90 *part = FUN_00477690()->field_8->FUN_0046ded0(level);
    if (part && DAT_00767aac[level]) {
        int command;
        const char *key;
        if (part->field_24 == 0) {
            command = 0x14b;
            key = "translateCommandMoveToMission";
        } else if (part->field_24 == 1) {
            command = 0x14c;
            key = "translateCommandMoveToBase";
        } else if (part->FUN_004c82c0() == 1
                   || (part->FUN_004c82c0() != 3
                       && part->field_8->FUN_00472a20()->FUN_004c82c0() == 1)) {
            command = 0x14d;
            key = "translateCommandMoveToBase1";
        } else {
            command = 0x14e;
            key = "translateCommandMoveToBase2";
        }
        START_STATIC(LSDAT_007aaf98, LSDAT_007aaf9c, 1, LS_0055d150)
        START_STATIC(LSDAT_007aaf94, LSDAT_007aaf9c, 2, LS_0055d120)
        if (!LSDAT_007aaf98.field_0->field_8)
            look_up_text(&LSDAT_007aaf98, "translateCommandMoveToBase_sDescription");
        LocalText description;
        LocalText name;
        look_up_text(&name, DAT_00767aac[level]->field_18.field_0->field_c);
        LS_00408f00(&description, LSDAT_007aaf98.field_0->field_c, name.field_0->field_c);
        look_up_text(&LSDAT_007aaf94, key);
        return Type_0047ae00(command, level, DAT_0075e91c[command], LSDAT_007aaf94.field_0->field_c,
                             0, description.field_0->field_c, 0, 1);
    }
    return Type_0047ae00(0x14b, "translateCommandMoveToMission",
                         "translateCommandMoveToMissionDescription",
                         level_index(FUN_00477690()->field_8->FUN_004729f0()->FUN_004c82b0()));
}

// Whether its player has a part in a level that it can go to: one with a
// place for transports, or another's base
#define CAN_GO_TO(level)                                                        \
    (DAT_00767aac[level] && FUN_00477690()->field_8->FUN_004729c0(level)        \
     && FUN_00477690()->field_8->FUN_0046ded0(level)                            \
     && (FUN_00477690()->field_8->FUN_0046ded0(level)->field_24 == 2            \
         || FUN_00477690()->field_8->FUN_0046ded0(level)->FUN_004cf3d0()))

void Class_007398f0::FUN_00558ef0(Class_00731024 *menu)
{
    int level;
    switch (field_110) {
    case 1:
    case 2:
        for (level = 0; level < 4; level++) {
            if (CAN_GO_TO(level)
                && (field_110 == 1
                        ? FUN_00477690()->field_8->FUN_0046ded0(level) != FUN_00477690()
                        : FUN_00477690()->field_8->FUN_0046ded0(level) != field_128))
                menu->FUN_00477e30(LS_0055cd60(level));
        }
        break;
    case 3:
    case 4:
    case 5:
        if (field_12c.field_8 > 0)
            menu->FUN_00477e30(Type_0047ae00(0x14a, "translateCommandUnloadTransporter",
                                             "translateCommandUnloadTransporterDescription", 0));
        for (level = 0; level < 4; level++) {
            if (CAN_GO_TO(level)
                && FUN_00477690()->field_8->FUN_0046ded0(level) != FUN_00477690())
                menu->FUN_00477e30(LS_0055cd60(level));
        }
        if (field_150 < 5000)
            menu->FUN_00477e30(Type_0047ae00(0x14f, "translateCommandGetMoneyToTransporter",
                                             "translateCommandGetMoneyToTransporterDescription", 0));
        if (field_150 > 0)
            menu->FUN_00477e30(Type_0047ae00(0x150, "translateCommandPutMoneyFromTransporter",
                                             "translateCommandPutMoneyFromTransporterDescription", 0));
        break;
    }
}

void Class_007398f0::FUN_005588d0(Type_004127b0 *position, int *heading)
{
    position->copy(field_24);
    *heading = field_2a;
}

// Above it, 0x1000 up but 0x1f00 at most, to come down to its entry's value
// 0x88 over the ground
void Class_007398f0::FUN_00558900(Class_0072c744 *building)
{
    Type_004127b0 below(0, 0, 0);
    Type_004127b0 above(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    int direction;
    building->FUN_00434600(&below, &direction);
    above.field_0 = below.field_0;
    above.field_2 = below.field_2;
    int z = below.field_4 + 0x1000;
    above.field_4 = 0x1f00;
    if (z < 0x1f00)
        above.field_4 = z;
    below.field_4 += (WORD)field_10[0x88 / 4];
    angles[0] = (BYTE)direction;
    FUN_005542b0(&below, angles);
    FUN_0054b6f0(building->FUN_00477df0());
    FUN_00554250(&above, angles);
    field_110 = 1;
    FUN_004157b0();
}

int Class_007398f0::FUN_005589d0()
{
    if (field_12c.field_8 < (int)field_10[0x84 / 4] && (field_110 == 3 || field_110 == 5))
        return 1;
    return 0;
}

int Class_007398f0::FUN_00558a00()
{
    int a = field_10[0x8c / 4];
    int b = field_10[0x90 / 4];
    if (b > a)
        return b - a;
    return a - b;
}

void Class_007398f0::FUN_00558a20(Class_00732688 *vehicle)
{
    BYTE angles[3] = {field_2a, field_2b, field_2c};
    int y = field_24.tile_y();
    int x = field_24.tile_x();
    DAT_008dc8a0[y][x] &= ~0x7000;
    field_14c = 0;
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = field_24.tile_y();
            int x = field_24.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_10c = -1;
    }
    field_10c = -1;
    angles[0] += field_14->field_1e0[8].field_6;
    angles[0] &= 0xe0;
    vehicle->FUN_004b32c0(&field_24, angles, FUN_00477690());
    vehicle->FUN_0054b6f0(FUN_00477df0());
    vehicle->FUN_00414ec0();
    Class_0072dd94 *command = make_command(7);
    command->field_10[0] = (BYTE)field_144.field_0;
    command->field_10[1] = (BYTE)field_144.field_2;
    command->field_10[2] = 0;
    vehicle->FUN_005463a0_s346(command);
    release(command);
}

int Class_007398f0::FUN_00558b70()
{
    Type_004127b0 below(0, 0, 0);
    Type_004127b0 above(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    FUN_0055a0a0(field_128);
    Class_0072c744 *building = field_128->FUN_004cf3d0();
    if (!building) {
        if (field_128->field_24 == 2)
            building = field_128->FUN_004cf5e0();
        if (!building)
            return 0;
    }
    field_128 = 0;
    int direction;
    building->FUN_00434600(&below, &direction);
    above.field_0 = below.field_0;
    above.field_2 = below.field_2;
    int z = below.field_4 + 0x1000;
    above.field_4 = 0x1f00;
    if (z < 0x1f00)
        above.field_4 = z;
    below.field_4 += (WORD)field_10[0x88 / 4];
    angles[0] = (BYTE)direction;
    FUN_005542b0(&below, angles);
    FUN_0054b6f0(building->FUN_00477df0());
    if (!(field_4 & 4) || field_24.field_0 != above.field_0 || field_24.field_2 != above.field_2) {
        ++field_8;
        if (field_4 & 4)
            FUN_00477700(&field_24, &field_2a, 2);
        FUN_00554250(&above, angles);
        if (--field_8 == 0) {
            if (field_4 & 1)
                FUN_006ffb80();
            if (this)
                FUN_006ef080(1);
        }
    }
    field_110 = 1;
    FUN_004157b0();
    return 1;
}

void Class_007398f0::FUN_00558cf0(Class_0072dd94 *command)
{
    switch (command->field_c) {
    case 0x14a:
        if (field_110 == 3 && field_12c.field_8 > 0) {
            field_110 = 4;
            FUN_004157b0();
            field_120 = 7;
            FUN_0055ac10();
        }
        break;
    case 0x14b:
    case 0x14c:
    case 0x14d:
    case 0x14e: {
        int level = command->field_10[0];
        Class_00733b90 *own = FUN_00477690();
        if (!own->field_8->FUN_004729c0(level) || !field_110)
            break;
        Class_00730a1c *player = FUN_00477690()->field_8;
        Class_00733b90 *part = player->FUN_0046ded0(level);
        if (!part)
            break;
        if (part == FUN_00477690()) {
            if (field_110 != 2 || !FUN_00477690()->FUN_004cf3d0())
                break;
            Type_004127b0 position(field_24.field_0, field_24.field_2, field_24.field_4);
            position.field_4 = DAT_0099c8b8[position.tile_y()][position.tile_x()]
                               + (WORD)field_10[0x88 / 4];
            FUN_005542b0(&position, &field_2a);
            field_110 = 1;
            FUN_004157b0();
            field_128 = 0;
            break;
        }
        field_128 = part;
        if (field_110 == 2) {
            FUN_004157b0();
            break;
        }
        FUN_005543b0();
        if ((field_104 & 4) && field_34[2] > 0) {
            field_110 = 3;
            field_120 = 1;
        } else {
            FUN_004157b0();
            field_110 = 2;
        }
        if (FUN_005463a0_s33(0))
            FUN_005463a0_s35(0);
        if (FUN_005463a0_s33(1))
            FUN_005463a0_s35(1);
        break;
    }
    }
}

void Class_007398f0::FUN_0055a0a0(Class_00733b90 *part)
{
    take_off();
    set_frame(3, 0);
    field_34[2] = 0;
    FUN_004776b0(part);
    field_128 = part;
    for (int i = 0; i < field_12c.field_8; i++)
        ((Class_00730aec *)field_12c.field_4[i])->FUN_004776b0(part);
}

int Class_007398f0::FUN_0055a150()
{
    fade();
    if (field_24.field_4 - field_100 <= field_f4.field_4) {
        if (!FUN_0055a380(field_f4.field_4)) {
            FUN_0055a720();
            return 1;
        }
        FUN_00477700(TEMPORARY(Type_004127b0(field_24.field_0, field_24.field_2, field_f4.field_4)), &field_2a, 3);
        return 0;
    }
    if (!FUN_0055a380(field_24.field_4 - field_100)) {
        FUN_0055a720();
        int over = field_24.field_4 -
                   (DAT_007c00a0[field_24.tile_y()][field_24.tile_x()] & 0xfff) * 2 - field_100;
        if (over / 64 < 15)
            return 1;
        FUN_00477700(TEMPORARY(Type_004127b0(field_24.field_0, field_24.field_2, field_24.field_4 - field_100)), &field_2a, 3);
        return 1;
    }
    FUN_00477700(TEMPORARY(Type_004127b0(field_24.field_0, field_24.field_2, field_24.field_4 - field_100)), &field_2a, 3);
    return 1;
}

int Class_007398f0::FUN_0055a2b0()
{
    fade();
    if (field_24.field_4 + field_100 < field_f4.field_4) {
        if (FUN_0055a380(field_24.field_4 + field_100))
            FUN_00477700(TEMPORARY(Type_004127b0(field_24.field_0, field_24.field_2, field_24.field_4 + field_100)), &field_2a, 3);
        return 1;
    }
    if (FUN_0055a380(field_f4.field_4)) {
        FUN_00477700(TEMPORARY(Type_004127b0(field_24.field_0, field_24.field_2, field_f4.field_4)), &field_2a, 3);
        return 0;
    }
    return 1;
}

int Class_007398f0::FUN_0055a380(int height)
{
    int y = field_24.tile_y();
    int x = field_24.tile_x();
    int level = (height - (DAT_007c00a0[y][x] & 0xfff) * 2) / 64;
    if (level < 0)
        level = 0;
    else if (level >= 15)
        level = 14;
    if (level == field_108 || level < 2)
        return 1;
    if (field_108 == -1) {
        if (DAT_007e80a0[y][x] & 1 << level)
            return 0;
    } else if (level < field_108) {
        if (DAT_007e80a0[y][x] & 1 << level)
            return 0;
    }
    int bit;
    if (field_108 != -1)
        for (bit = 14; bit >= field_108; bit--)
            DAT_007e80a0[y][x] &= ~(1 << bit);
    field_108 = level;
    for (bit = 14; bit >= field_108; bit--)
        DAT_007e80a0[y][x] |= 1 << bit;
    return 1;
}

// Whether a vehicle is down and still: it doesn't fly, or it has landed and
// folded its wings
static __forceinline int landed(Class_00732688 *vehicle)
{
    return !vehicle->flies() ||
           (vehicle->is_down() &&
            !((vehicle->field_10[38] & 7) == 2 && vehicle->field_178 / 6 != 0));
}

int Class_007398f0::FUN_0055a4a0(Class_0073d150 **object)
{
    int y = field_24.tile_y();
    int x = field_24.tile_x();
    int layer = field_24.field_4 >> 13;
    Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Class_00732688 *vehicle = (Class_00732688 *)cell->field_4[i];
        if ((vehicle->FUN_00404110() & 0xc00101) == 0xc00101 && vehicle->tile_x() == x &&
            vehicle->tile_y() == y && vehicle->layer() == layer && !vehicle->IsMoving() &&
            same_players(vehicle) && landed(vehicle)) {
            hold(*object, (Class_0073d150 *)vehicle);
            return 1;
        }
    }
    clear(*object, DAT_007398ec);
    return 0;
}

// How far a tile is from another, about: the longer way and half the shorter
static __forceinline int tiles_apart(const Type_004127b0 &to, int x, int y)
{
    int down = to.field_2 - y;
    if (down < 0)
        down = -down;
    int across = to.field_0 - x;
    if (across < 0)
        across = -across;
    return across < down ? across / 2 + down : down / 2 + across;
}

static __forceinline Class_0072dd94 *move_command(const Type_004127b0 &to)
{
    Class_0072dd94 *command = make_command(7);
    command->field_10[0] = (BYTE)to.field_0;
    command->field_10[1] = (BYTE)to.field_2;
    command->field_10[2] = 0;
    return command;
}

void Class_007398f0::FUN_0055a720()
{
    int y = field_24.tile_y();
    int x = field_24.tile_x();
    int layer = field_24.field_4 >> 13;
    Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Class_00732688 *vehicle = (Class_00732688 *)cell->field_4[i];
        if ((vehicle->FUN_00404110() & 0xc00101) != 0xc00101 || vehicle->tile_x() != x ||
            vehicle->tile_y() != y || vehicle->layer() != layer ||
            !same_players(vehicle))
            continue;
        if (!vehicle->flies() || vehicle->is_down())
            continue;
        int height = field_108;
        while (--height >= 0)
            if (vehicle->FUN_004b5210(height))
                break;
        if (height < 0)
            continue;
        if (tiles_apart(field_144, x, y) > 10)
            FUN_0055ac10();
        Type_004127b0 to;
        if (tiles_apart(field_144, x, y) > 10) {
            to.field_0 = x + 5;
            to.field_2 = y;
        } else {
            to.field_0 = field_144.field_0;
            to.field_2 = field_144.field_2;
        }
        Class_0072dd94 *given = (Class_0072dd94 *)vehicle->field_fc.field_0;
        if (!(vehicle->field_d8 & 3) && field_dc.field_8 < 10 && given &&
            given->field_c == 0x1d && given->field_24 == this) {
            Class_0072dd94 *first = move_command(to);
            vehicle->FUN_0040df70(first);
            Class_0072dd94 *second = make_command(0x11d);
            vehicle->FUN_0040df70(second);
            Class_0072dd94 *third = make_command(0x1d);
            hold(third->field_24, (Class_0073d150 *)this);
            vehicle->FUN_0040df70(third);
            Class_0072dd94 *fourth = make_command(0x11e);
            vehicle->FUN_0040df70(fourth);
            release(fourth);
            release(third);
            release(second);
            release(first);
        } else {
            if (given && given->field_c == 7 && given->field_10[0] == (BYTE)field_144.field_0 &&
                given->field_10[1] == (BYTE)field_144.field_2)
                continue;
            Class_0072dd94 *command = move_command(to);
            vehicle->FUN_005463a0_s346(command);
            release(command);
        }
    }
}

void Class_007398f0::FUN_0055ac10()
{
    Type_004127b0 place(0, 0, 0);
    int direction;
    Class_0072c744 *own = FUN_00477690()->FUN_004cf3d0();
    if (own) {
        own->FUN_00434600(&place, &direction);
        if (place.field_0 == field_24.field_0 && place.field_2 == field_24.field_2) {
            own->FUN_004346e0(&field_144);
            return;
        }
    }
    int left = field_24.tile_x() - 1;
    int top = field_24.tile_y() - 1;
    int done = 0;
    Class_0072c744 *building;
    start(building, 0);
    for (int y = top; y <= top + 2; y++) {
        if (done)
            break;
        for (int x = left; x <= left + 2; x++) {
            FUN_00549010(x, y, 0, (Class_0073d150 **)&building);
            if (building && building->FUN_00477690() &&
                same_part(building) &&
                (building->FUN_00404110() & 0x10101) == 0x10101 && building->field_fc == 0x1d) {
                building->FUN_00434600(&place, &direction);
                if (place.field_0 == field_24.field_0 && place.field_2 == field_24.field_2) {
                    building->FUN_004346e0(&field_144);
                    done = 1;
                    break;
                }
            }
        }
    }
    if (!done)
        FUN_00433cb0(field_24.tile_x(), field_24.tile_y(), field_24.field_4 >> 13, field_2a, 3, 0,
                     &FUN_00477690()->FUN_004c82b0()->field_8, &field_144);
    release(building);
}
