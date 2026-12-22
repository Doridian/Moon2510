// The marks left on the ground (Class_0072f9b0 and Class_0072fed8,
// src/objects.h) that src/objects.cpp doesn't have: their ticks, and the one
// that stays with an object
#include <windows.h>
#include "objects.h"
#include "angles.h"
#include "effects.h"
#include "mesh.h"
#include "params.h"
#include "serial.h"

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_0072fed4 = 0;

// The marks, by cell: a bit for each layer (0 to 1), and bit 2
extern "C" BYTE DAT_008080a0[256][256];

// The random numbers of the simulation's second generator
extern "C" int DAT_00757138;

// Whether a cell has a mark (src/objects.cpp)
extern "C" int __stdcall FUN_0045f550(const Type_004127b0 *position);

// Sines and cosines, by 256ths of a turn
extern "C" const float DAT_00a69900[256];
extern "C" const float DAT_00a69d00[256];

static __forceinline BYTE &cell(const Type_004127b0 &position)
{
    return DAT_008080a0[high_byte(position.field_2)][high_byte(position.field_0)];
}

static __forceinline void mark(Class_00730aec *object)
{
    DWORD flags = object->field_10[22];
    if (flags & 0x10)
        cell(object->field_24) |= (BYTE)(1 << (object->field_24.field_4 >> 13));
    else if (flags & 0x20)
        cell(object->field_24) |= 4;
}

static __forceinline void unmark(Class_00730aec *object)
{
    DWORD flags = object->field_10[22];
    if (flags & 0x10)
        cell(object->field_24) &= ~(BYTE)(1 << (object->field_24.field_4 >> 13));
    else if (flags & 0x20)
        cell(object->field_24) &= ~4;
}

// An entry, or by chance another of its group if its flags have bit 4, which
// is returned: a cell has one of those at most
static __forceinline int choose(int &entry)
{
    Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[entry >> 16];
    int once = group->field_10[entry & 0xffff].field_18[22].word & 0x10;
    if (once) {
        DAT_00757138 = DAT_00757138 * 0x343fd + 0x269ec3;
        entry = ((DAT_00757138 >> 16) & 0x7fff) % group->field_c + (entry & 0xffff0000);
    }
    return once;
}

// A mark made where another object is, seen by the same players
static __forceinline void leave(Class_0072f9b0 *from, int entry)
{
    Class_0072f9b0 *made = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
    if (made) {
        made->FUN_0045c2d0();
        set_vftable(made, &Class_0072f9b0::vftable);
        made->field_70 = 0;
    } else {
        made = 0;
    }
    made->FUN_004768f0(entry);
    made->FUN_0054b6f0(from->FUN_00477df0());
    made->FUN_00477700(&from->field_24, &from->field_2a, 1);
    mark(made);
    made->give_up();
}

// Its time up: the next mark in its place, if there's one, and it's gone
__forceinline int Class_0072f9b0::end()
{
    unmark(this);
    int entry = field_10[0x2c / 4];
    if (entry != -1 && field_10[0x58 / 4] & 0x10) {
        int once = choose(entry);
        if (!(cell(field_24) & (BYTE)(1 << (field_24.field_4 >> 13))) || !once)
            leave(this, entry);
    }
    FUN_00476a20(0);
    return 0;
}

int Class_0072f9b0::FUN_0045ed20(int a)
{
    if (field_68 > 0) {
        if (field_68 == field_6c) {
            FUN_004778a0(1);
            if (field_10[0x24 / 4] != -1) {
                Class_007367d0 *effect = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
                effect = effect ? effect->FUN_00544f50() : 0;
                effect->FUN_004768f0(field_10[0x24 / 4]);
                effect->FUN_0054b6f0(FUN_00477df0());
                effect->FUN_00477700(&field_24, &field_2a, 1);
                effect->give_up();
            }
            if (field_10[0x34 / 4] != -1) {
                Class_00730aec *left = FUN_00475550(field_10[0x34 / 4], FUN_00477690(), 1);
                ((Class_007372b8 *)left)->FUN_0054b6f0(FUN_00477df0());
                if ((left->FUN_00404110() & 0x40401) == 0x40401)
                    ((Class_00730438 *)left)->FUN_00462650(&field_24, (Type_006ff9e0 *)&field_2a);
                else if ((left->FUN_00404110() & 0x201) == 0x201)
                    left->FUN_0049bd80(high_byte(field_24.field_0), high_byte(field_24.field_2),
                                       field_24.field_4 >> 13, field_2a, 1);
                else
                    left->FUN_00477700(&field_24, &field_2a, 1);
                left->give_up();
            }
            int entry = field_10[0x2c / 4];
            if (entry != -1 && !(field_10[0x58 / 4] & 0x10)) {
                int once = choose(entry);
                if (!FUN_0045f550(&field_24) || !once)
                    leave(this, entry);
            }
        }
        if (--field_68) {
            if (field_70 >= 0 && field_68 <= field_6c) {
                if (field_70 >= field_14->frames(2)) {
                    field_70 = -1;
                    return 1;
                }
                if (field_70 < field_14->frames(2))
                    field_34[2] = (BYTE)field_70;
                ++field_70;
            }
            return 1;
        }
        return end();
    }
    return end();
}

// --- on an object -------------------------------------------------------------

int Class_0072fed8::FUN_0045f630(Class_0073d078 *stream)
{
    if (!FUN_0045ec30(stream))
        return 0;
    read_object(stream, field_74);
    read_position(stream, field_78);
    read_value(stream, field_80);
    read_value(stream, field_84);
    read_value(stream, field_85);
    read_value(stream, field_86);
    read_value(stream, field_88);
    return 1;
}

int Class_0072fed8::FUN_0045f710(Class_0073d078 *stream)
{
    if (!FUN_0045ec70(stream))
        return 0;
    stream->FUN_006ef0b0(field_74);
    write_position(stream, field_78);
    write_value(stream, field_80);
    write_value(stream, field_84);
    write_value(stream, field_85);
    write_value(stream, field_86);
    write_value(stream, field_88);
    return 1;
}

void Class_0072fed8::FUN_0045f830(Class_00730aec *object, int a)
{
    hold(field_74, object);
    field_78.copy(field_74->field_24);
    field_80 = a;
    if (a) {
        field_84 = field_74->field_2a;
        field_85 = angle_of(field_24.field_0 - field_78.field_0, field_24.field_2 - field_78.field_2)
                   - field_84;
        int y = abs(field_78.field_2 - field_24.field_2);
        int x = abs(field_78.field_0 - field_24.field_0);
        field_86 = x >= y ? y / 2 + x : x / 2 + y;
        field_88 = field_24.field_4 - field_78.field_4;
    }
}

int Class_0072fed8::FUN_0045fa60(int a)
{
    if (!FUN_0045ed20(a))
        return 0;
    if (!(field_74->field_4 & 2)) {
        FUN_00476a20(0);
        return 0;
    }
    Type_004127b0 now(&field_74->field_24);
    if (field_80) {
        BYTE heading = field_74->field_2a;
        if (now.field_0 != field_78.field_0 || now.field_2 != field_78.field_2
            || now.field_4 != field_78.field_4 || heading != field_84) {
            BYTE angle = heading + field_85;
            int x;
            int y;
            part_of(DAT_00a69d00[angle], field_86, &x);
            part_of(DAT_00a69900[angle], field_86, &y);
            Type_004127b0 position(now.field_0 + x, now.field_2 - y, now.field_4 + field_88);
            Type_006ff9e0 facing;
            facing.field_0 = heading;
            facing.field_1 = field_2b;
            facing.field_2 = 0;
            FUN_00477700(&position, &facing.field_0, 3);
            field_84 = heading;
            field_78.copy(now);
        }
    } else if (now.field_0 != field_78.field_0 || now.field_2 != field_78.field_2
               || now.field_4 != field_78.field_4) {
        Type_004127b0 position(field_24.field_0 - field_78.field_0 + now.field_0,
                               field_24.field_2 - field_78.field_2 + now.field_2,
                               field_24.field_4 - field_78.field_4 + now.field_4);
        FUN_00477700(&position, &field_2a, 3);
        field_78.copy(now);
    }
    return 1;
}
