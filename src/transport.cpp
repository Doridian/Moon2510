// The transports (src/transport.h): their base, those between buildings,
// Class_00738d7c, and the one between a player's base and its mission.
#include <windows.h>
#include "transport.h"
#include "command.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"

// The null references, in .rdata: each class has its own
extern "C" Class_0073d150 *const DAT_00738d78;
extern "C" Class_0073d150 *const DAT_00739338;
extern "C" Class_0073d150 *const DAT_007398ec;

// The pools (src/pool.cpp)
extern "C" void *__stdcall FUN_00460670(unsigned size);

// The sines and cosines, by 256ths of a turn
extern "C" float DAT_00a69900[256];
extern "C" float DAT_00a69d00[256];

// What the values a thing is drawn with are at first (src/objects.cpp)
extern "C" const Class_0072eaac::Values DAT_0072e9e0;

// By tile, y first: the ground's height, and what is on it (bits 12 to 14 on
// the surface)
extern "C" WORD DAT_0099c8b8[256][256];
extern "C" DWORD DAT_008dc8a0[256][256];

// By tile, y first: bit 15 a transport's over it
extern "C" WORD DAT_007e80a0[256][256];

static __forceinline float sine(BYTE angle) { return DAT_00a69900[angle]; }
static __forceinline float cosine(BYTE angle) { return DAT_00a69d00[angle]; }

// The nearest whole number, by the FPU (the original's code has it inline)
static __forceinline void nearest(float value, int *at)
{
    __asm {
        fld value
        mov eax, at
        fistp dword ptr [eax]
    }
}

// Whether the program that saved the game was at least this version
// (src/setup.cpp)
extern "C" int __stdcall FUN_00464ae0(int major, int minor);

// The pool of the lights (src/pool.cpp)
extern "C" void *__stdcall FUN_00460b30(unsigned size);

// Whether a building can stand: with its entrance there, and one of kind 0x1b
extern "C" BYTE __stdcall FUN_00428600(const Type_004127b0 *position, int direction, int a);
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
        int y = field_28.tile_y();
        int x = field_28.tile_x();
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
        int y = field_28.tile_y();
        int x = field_28.tile_x();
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
    FUN_0054a1c0(&field_28, 0, 0x7fff, 3);
}

void Class_007387c8::FUN_005541d0(const Type_004127b0 *position, const BYTE *angles)
{
    int from_x = field_28.tile_x();
    int to_x = position->tile_x();
    int from_y = field_28.tile_y();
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
    if (field_28.field_4 - field_100 <= field_f4.field_4) {
        move(Type_004127b0(field_28.field_0, field_28.field_2, field_f4.field_4));
        return 0;
    }
    move(Type_004127b0(field_28.field_0, field_28.field_2, field_28.field_4 - field_100));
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
        if (field_28.field_4 + field_100 >= field_f4.field_4) {
            position.field_0 = field_28.field_0;
            position.field_2 = field_28.field_2;
            position.field_4 = field_f4.field_4;
            FUN_005541d0(&position, &field_2e);
            return 0;
        }
        position.field_0 = field_28.field_0;
        position.field_2 = field_28.field_2;
        position.field_4 = field_100 + field_28.field_4;
        FUN_005541d0(&position, &field_2e);
        return 1;
    }
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int x;
    int y;
    nearest(cosine(field_2e) * (field_100 / 2), &x);
    nearest(sine(field_2e) * -(field_100 / 2), &y);
    position.field_0 = x + field_28.field_0;
    position.field_2 = y + field_28.field_2;
    position.field_4 = field_100 + field_28.field_4;
    x = position.tile_x();
    y = position.tile_y();
    if (position.field_4 < field_f4.field_4 && x >= edges.left && x < edges.right
        && y >= edges.top && y < edges.bottom) {
        FUN_005541d0(&position, &field_2e);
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
            int frame = field_3c[2];
            if (frame < field_14->frames(2) - 1)
                set_frame(2, frame + 1);
        } else {
            int frame = field_3c[2];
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
    if (++field_3c[0] == field_14->frames(0))
        field_3c[0] = 0;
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
        int frame = field_3c[2] + 1;
        set_frame(2, frame);
        if (frame >= (int)field_10[0x88 / 4]) {
            field_10c = 100;
            field_108 = 7;
        }
        return 1;
    }
    case 10:
        if (field_3c[2] < field_14->frames(2) - 1) {
            set_frame(2, field_3c[2] + 1);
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
    case 0x1f:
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
        field_118->FUN_0054b6f0(FUN_00477df0());
        field_118->FUN_00477700(&field_28, &field_2e, 1);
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
                FUN_00477690()->FUN_004cc8e0(field_130, field_134, 0, field_138,
                                             field_124->field_c, (int)field_114);
            FUN_00477690()->FUN_004ce330(0, field_130, field_134, 0, field_138,
                                         field_124->field_c, field_114);
        }
        if (field_114)
            field_114->FUN_0041eae0(field_130, field_134);
        clear(field_114, DAT_00738d78);
        if (field_124 && (field_124->field_4 & 2)) {
            field_124->FUN_0041a7a0(field_12c);
            clear(field_124, DAT_00738d78);
        }
        if (field_118)
            field_118->drop_light(DAT_00738d78);
        if (field_11c)
            field_11c->drop_light(DAT_00738d78);
        if (field_118)
            field_118->leave(field_11c, field_12c);
        else if (field_11c)
            field_11c->leave(0, field_12c);
        clear(field_118, DAT_00738d78);
        clear(field_11c, DAT_00738d78);
    }
    FUN_0040d6e0();
}

static __forceinline int entrance_fits(const Type_004127b0 &position, int direction)
{
    return FUN_00428600(&position, direction, 0) != 0;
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
        return entrance_fits(Type_004127b0(field_130, field_134, 0), field_138 >> 6);
    return tile_fits(field_130, field_134, Type_004127b0(0, 0, 0),
                     &FUN_00477690()->FUN_004c82b0()->field_8);
}

void Class_00738d7c::FUN_005561f0(const Type_004127b0 *position, const BYTE *angles,
                                  Class_0072c744 *building)
{
    hold(field_124, building);
    FUN_00554250(position, angles);
    Class_0072c21c *light = (Class_0072c21c *)FUN_00460b30(sizeof(Class_0072c21c));
    light = light ? light->FUN_00416b80() : 0;
    let_go(field_120);
    field_120 = light;
    field_120->FUN_004768f0(field_10[0x88 / 4]);
    field_120->FUN_00416e90(this, field_124);
    field_108 = 4;
    field_10c = 0;
    field_110 = 0;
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
        for (int count = field_12c.field_8; count--; element++)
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
    if (FUN_00464ae0(0, 2)) {
        read_value(stream, field_10c);
        return 1;
    }
    field_10c = -1;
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
        int y = field_28.tile_y();
        int x = field_28.tile_x();
        DAT_008dc8a0[y][x] &= ~0x6000;
        DAT_008dc8a0[y][x] |= 0x1000;
    }
    if (field_108 != -1) {
        for (int bit = 14; bit >= field_108; bit--) {
            int y = field_28.tile_y();
            int x = field_28.tile_x();
            DAT_007e80a0[y][x] |= 1 << bit;
        }
    }
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = field_28.tile_y();
            int x = field_28.tile_x();
            DAT_007e80a0[y][x] |= 1 << bit;
        }
    }
}

void Class_007398f0::FUN_00557420(int a)
{
    if (field_108 != -1) {
        for (int bit = 14; bit >= field_108; bit--) {
            int y = field_28.tile_y();
            int x = field_28.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_108 = -1;
    }
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = field_28.tile_y();
            int x = field_28.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_10c = -1;
    }
    field_10c = -1;
    if (field_14c) {
        int y = field_28.tile_y();
        int x = field_28.tile_x();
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

void Class_007398f0::FUN_00557840()
{
    FUN_00477690()->FUN_004ce260(this);
    if (FUN_00477690()->field_8->FUN_0062f630()) {
        int count = field_12c.field_8;
        for (int i = 0; i < count; i++) {
            FUN_00477690();
            int cost = FUN_004cba20(static_cast<Class_0072b6fc *>(field_12c.field_4[i]));
            if (cost > 0) {
                Class_00733b90 *part = FUN_00477690();
                part->field_8->FUN_004734f0(cost);
            }
        }
    }
    field_12c.FUN_0056cee0(0, -1, 1);
    if (field_14c) {
        int y = field_28.tile_y();
        int x = field_28.tile_x();
        DAT_008dc8a0[y][x] &= ~0x7000;
        field_14c = 0;
    }
    FUN_0040d6e0();
}

int Class_007398f0::FUN_00557920(Class_0072dd94 *command)
{
    switch (command->field_c) {
    case 0x111:
    case 0x112:
        if ((field_110 == 3 && (field_120 == 4 || field_120 == 5 || field_120 == 6))
            || (field_110 == 4 && (field_120 == 8 || field_120 == 9 || field_120 == 10)))
            hold(field_124, command);
        else
            FUN_00558cf0(command);
        return 1;
    case 0x113:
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
    case 0x114:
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

void Class_007398f0::FUN_005588d0(Type_004127b0 *position, int *heading)
{
    position->copy(field_28);
    *heading = field_2e;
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

int Class_007398f0::FUN_00558b70()
{
    Type_004127b0 below(0, 0, 0);
    Type_004127b0 above(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    FUN_0055a0a0(field_128);
    Class_0072c744 *building = field_128->FUN_004cf3d0();
    if (!building) {
        if (field_128->field_26 == 2)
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
    if (!(field_4 & 4) || field_28.field_0 != above.field_0 || field_28.field_2 != above.field_2) {
        ++field_8;
        if (field_4 & 4)
            FUN_00477700(&field_28, &field_2e, 2);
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
    case 0x111:
        if (field_110 == 3 && field_12c.field_8 > 0) {
            field_110 = 4;
            FUN_004157b0();
            field_120 = 7;
            FUN_0055ac10();
        }
        break;
    case 0x112: {
        int level = command->field_10[0];
        if (level >= 10)
            level -= 10;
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
            Type_004127b0 position(field_28.field_0, field_28.field_2, field_28.field_4);
            position.field_4 = DAT_0099c8b8[position.tile_y()][position.tile_x()]
                               + (WORD)field_10[0x88 / 4];
            FUN_005542b0(&position, &field_2e);
            field_110 = 1;
            FUN_004157b0();
            field_128 = 0;
            break;
        }
        field_128 = part;
        if (field_110 == 2)
            break;
        FUN_005543b0();
        if ((field_104 & 4) && field_3c[2] > 0) {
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
