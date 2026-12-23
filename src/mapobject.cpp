// The objects on the map (Class_00730aec, src/unit.h): made and destroyed,
// their parameter entry, mesh and place, what they're a part of, and the
// base's own functions in their slots. The units, the buildings and their
// parts derive from it.
#include <windows.h>
#include "address.h"
#include "unit.h"
#include "mesh.h"
#include "params.h"
#include "player.h"
#include "stream.h"
#include "serial.h"
#include "mission.h"
#include "levels.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static void *const DAT_00730ae8 = 0;

// How many objects there are: the constructor counts them, the destructor
// uncounts them
extern "C" int DAT_0076bf90;

// Slots 14 and 18 set as the game has it inline: what was there let go of
static __forceinline void set_mesh(Class_0073ae94 *&slot, Class_0073ae94 *mesh)
{
    if (slot)
        slot->FUN_005efa20();
    slot = mesh;
}

static __forceinline void set_18(Class_0073cc3c *&slot, Class_0073cc3c *made)
{
    if (slot)
        slot->FUN_00675910();
    slot = made;
}

Class_00730aec *Class_00730aec::FUN_004767c0()
{
    FUN_006ffbe0();
    field_14 = 0;
    field_18 = 0;
    field_24.clear();
    field_2a = 0;
    field_2b = 0;
    field_2c = 0;
    set_vftable(this, &vftable);
    DAT_0076bf90++;
    field_c = (unsigned)-1;
    field_24.clear();
    field_2a = 0;
    field_2b = 0;
    field_2c = 0;
    set_mesh(field_14, (Class_0073ae94 *)DAT_00730ae8);
    set_18(field_18, (Class_0073cc3c *)DAT_00730ae8);
    field_1c = 0;
    field_20 = 0;
    field_30 = 0;
    field_10 = 0;
    field_38 = 0xff;
    return this;
}

void Class_00730aec::FUN_004768b0()
{
    set_vftable(this, &vftable);
    DAT_0076bf90--;
    if (field_18)
        field_18->FUN_00675910();
    if (field_14)
        field_14->FUN_005efa20();
    FUN_0054f920();
}

// Slot 6
int Class_00730aec::FUN_004768f0(unsigned id)
{
    Class_0073d150::FUN_006ffb70();
    field_c = id;
    field_24.clear();
    field_2a = 0;
    field_2b = 0;
    field_2c = 0;
    field_30 = 0;
    field_34_all = 0;
    if (id < 0x80000000) {
        field_10 = (DWORD *)DAT_00767ac0.values_by_id(field_c);
        if (!field_10)
            return 0;
        Class_0073ae94 *mesh = FUN_005ef7a0(WORD_ADDRESS(const char *, field_10[1]));
        if (!mesh)
            return 0;
        set_mesh(field_14, mesh);
        if (field_10[7] != (DWORD)-1) {
            Class_0073cc3c *made = FUN_00675a30(field_10[7]);
            if (!made)
                return 0;
            set_18(field_18, made);
        }
    }
    field_4 |= 3;
    return 1;
}

int Class_00730aec::FUN_004769d0()
{
    return -1;
}

// Slot 5: off what it's a part of, its mesh let go of
void Class_00730aec::FUN_004769e0()
{
    if (field_30)
        field_30->FUN_00630160(this, -1);
    set_mesh(field_14, (Class_0073ae94 *)DAT_00730ae8);
    Class_0073d150::FUN_006ffb80();
    field_4 &= ~3;
}

void Class_00730aec::FUN_00476a20(int a)
{
    if (a != 1)
        FUN_004a7da0_s14();
    if (a == 0)
        field_4 &= ~2;
}

Class_0072b6fc *Class_00730aec::FUN_004775a0()
{
    if (!field_30)
        return 0;
    return field_30->FUN_004775a0();
}

Class_007372b8 *Class_00730aec::FUN_004775b0(int a)
{
    if (!field_30)
        return 0;
    return field_30->FUN_004775b0(a);
}

void Class_00730aec::FUN_004775d0(Type_004127b0 *position)
{
    if (!field_30) {
        position->copy(field_24);
        return;
    }
    Type_004127b0 on(0, 0, 0);
    field_30->FUN_004775d0(position);
    field_30->FUN_005e4480_s31(this, &on);
    position->add(on);
}

void Class_00730aec::FUN_00477650(BYTE *a)
{
    *a = field_2a;
    for (Class_00730aec *whole = field_30; whole; whole = whole->field_30)
        *a += whole->field_2a;
}

DWORD Class_00730aec::FUN_00477680()
{
    return field_10[2];
}

Class_00733b90 *Class_00730aec::FUN_00477690()
{
    if (!field_30)
        return 0;
    return field_30->FUN_00477690();
}

int Class_00730aec::FUN_004776b0(Class_00733b90 *part)
{
    if (field_30)
        field_30->FUN_004776b0(part);
    return 1;
}

// How many frames a mesh has, at least 1
static __forceinline unsigned frame_count(Class_0073ae94 *mesh)
{
    unsigned count = ((const BYTE *)&mesh->field_14)[3];
    return count ? count : 1;
}

// Slot 40, its tick: the next frame of its mesh
int Class_00730aec::FUN_004776d0(int a)
{
    field_34[0]++;
    if (field_34[0] == frame_count(field_14))
        field_34[0] = 0;
    return 1;
}

int Class_00730aec::FUN_00477700(const Type_004127b0 *position, const BYTE *a, int b)
{
    field_24.copy(*position);
    field_2a = a[0];
    field_2b = a[1];
    field_2c = a[2];
    return 1;
}

int Class_00730aec::FUN_00477740(WORD x, WORD y, BYTE a)
{
    field_24.field_0 += x;
    field_24.field_2 += y;
    field_2a += a;
    return 1;
}

void Class_00730aec::FUN_00477770(int a, Type_004127b0 *position)
{
    position->copy(field_24);
}

void Class_00730aec::FUN_004777a0(Type_004127b0 *position)
{
    position->copy(field_24);
}

int Class_00730aec::FUN_004777d0(const Type_004127b0 *from, Type_004127b0 *out)
{
    out->copy(field_24);
    return 0;
}

int Class_00730aec::FUN_00477800(const Type_004127b0 *from, Type_004127b0 *position)
{
    position->copy(field_24);
    return 0;
}

void Class_00730aec::FUN_00477830(BYTE bits)
{
    field_1c |= bits;
}

BYTE Class_00730aec::FUN_00477850()
{
    BYTE bits = field_1c;
    if ((field_1c & 0xf) && DAT_00767a50 > field_20 + 20)
        bits &= 0xf0;
    field_1c &= 0xf0;
    return bits;
}

void Class_00730aec::FUN_00477880(BYTE bits)
{
    field_1c &= ~bits;
}

void Class_00730aec::FUN_004778a0(BYTE bits)
{
    field_20 = DAT_00767a50;
    field_1c |= bits;
}

int Class_00730aec::FUN_004778c0(Class_00732114 *shot, const Type_004127b0 *position, int part,
                                 int amount, int kinds, int *held, int now)
{
    return 0;
}

void Class_00730aec::FUN_004778d0(int a, int b)
{
    FUN_004a7da0_s61();
    FUN_00477900(a, b);
}

// Slot 62: gone from the map, slots 63 and 64 told
void Class_00730aec::FUN_00477900(int a, int b)
{
    field_8++;
    FUN_00476a20(0);
    FUN_00477960();
    FUN_00477b80(a, b);
    if (--field_8 == 0) {
        if (field_4 & 1)
            FUN_006ffb80();
        Class_00730aec *self = this;
        if (self)
            self->FUN_006ef080(1);
    }
}

void Class_00730aec::FUN_00477de0(BYTE a)
{
    field_38 = a;
}

WORD Class_00730aec::FUN_00477df0()
{
    return 0xffff;
}

int Class_00730aec::FUN_004786b0()
{
    return field_24.field_0;
}

int Class_00730aec::FUN_004786c0()
{
    return field_24.field_2;
}

void Class_00730aec::FUN_004786d0(int a, int b, int c, int d)
{
}

int Class_00730aec::FUN_004786e0()
{
    return high_byte(field_24.field_0);
}

int Class_00730aec::FUN_004786f0()
{
    return high_byte(field_24.field_2);
}

int Class_00730aec::FUN_00478700()
{
    return field_24.field_4 >> 13;
}

int Class_00730aec::FUN_00478710()
{
    return field_2a;
}

int Class_00730aec::FUN_00478720(int a, int b, int c, int d)
{
    return 0;
}

int Class_00730aec::FUN_00478730(int a, int b, int c, int d, int e, int f)
{
    return 0;
}

// An object of the entry's kind made and given the entry, or 0
extern "C" Class_00730aec *__stdcall FUN_00475690(unsigned id)
{
    Class_00730aec *object = (Class_00730aec *)FUN_006fff30(
        DAT_00767ac0.values_by_id(id)->word);
    if (!object)
        return 0;
    if (!object->FUN_004768f0(id)) {
        release(object);
        return 0;
    }
    return object;
}

// 0x475690, inline
static __forceinline Class_00730aec *make_object(unsigned id)
{
    Class_00730aec *object =
        (Class_00730aec *)FUN_006fff30(DAT_00767ac0.values_by_id(id)->word);
    if (!object)
        return 0;
    if (!object->FUN_004768f0(id)) {
        release(object);
        return 0;
    }
    return object;
}

static __forceinline void hold_again(Class_00730aec *object)
{
    if (object)
        ++object->field_8;
}

// The same, in a reference of its own; the player's part it's of given
// (slot 38), slot 7 called if asked for, then slot 8. 0 if any refuses.
extern "C" Class_00730aec *__stdcall FUN_00475550(int id, Class_00733b90 *part, int a)
{
    Class_00730aec *object = (Class_00730aec *)DAT_00730ae8;
    Class_00730aec *made = make_object(id);
    if (!made) {
        release(object);
        return 0;
    }
    Class_00730aec *old = object;
    object = made;
    release(old);
    if (part && !object->FUN_004776b0(part)) {
        release(object);
        return 0;
    }
    if (a)
        object->FUN_00547ac0(-1);
    object->FUN_004a7da0();
    hold_again(object);
    release(object);
    return object;
}

// Whether it's a weapon of another kind than 2 and 9
static __forceinline bool is_weapon(Class_00730aec *part)
{
    return (part->FUN_00404110() & 0x102) == 0x102
        && part->field_10[26] != 2 && part->field_10[26] != 9;
}

// Whether the parts of a vehicle include a weapon other than kinds 2 and
// 9 (*weapon), and whether its value 38 (bits 3 to 5) is 3 to 5 (*b): its
// kind returned
extern "C" unsigned __stdcall FUN_00475870(Class_00730aec *object, int *weapon, int *b)
{
    *weapon = 0;
    *b = 0;
    unsigned kind = object->FUN_00404110();
    if (kind == 0xc00101) {
        DWORD chassis = object->field_10[38] >> 3 & 7;
        *b = chassis == 3 || chassis == 4 || chassis == 5;
        for (int i = 0; i < 4; i++) {
            Class_00730aec *part = object->FUN_005463a0(i);
            if (part) {
                if (is_weapon(part)) {
                    *weapon = 1;
                    return kind;
                }
                part = part->FUN_005463a0(0);
                if (part && is_weapon(part)) {
                    *weapon = 1;
                    return kind;
                }
            }
        }
        return kind;
    }
    return kind;
}

// Ids by the kind of vehicle, whether it has a weapon and its *b above:
// two sets of ten, alike but for their 14th byte
extern "C" const GUID DAT_00748d48[2][11];

extern "C" void __stdcall FUN_00475970(unsigned kind, int weapon, int b, GUID *id, int first)
{
    switch (kind) {
    case 0x4c00101:
        *id = first ? DAT_00748d48[0][4] : DAT_00748d48[1][4];
        break;
    case 0x40c00101:
        *id = first ? DAT_00748d48[0][10] : DAT_00748d48[1][10];
        break;
    case 0x20c00101:
        *id = first ? DAT_00748d48[0][5] : DAT_00748d48[1][5];
        break;
    case 0x10c00101:
        *id = first ? DAT_00748d48[0][2] : DAT_00748d48[1][2];
        break;
    case 0x8c00101:
        *id = first ? DAT_00748d48[0][6] : DAT_00748d48[1][6];
        break;
    case 0x1c00101:
        *id = first ? DAT_00748d48[0][7] : DAT_00748d48[1][7];
        break;
    case 0x2c00101:
        *id = first ? DAT_00748d48[0][3] : DAT_00748d48[1][3];
        break;
    case 0xc00101:
        if (weapon) {
            if (b)
                *id = first ? DAT_00748d48[0][8] : DAT_00748d48[1][8];
            else
                *id = first ? DAT_00748d48[0][0] : DAT_00748d48[1][0];
        } else
            *id = first ? DAT_00748d48[0][1] : DAT_00748d48[1][1];
        break;
    default:
        if (weapon) {
            if (b)
                *id = first ? DAT_00748d48[0][8] : DAT_00748d48[1][8];
            else
                *id = first ? DAT_00748d48[0][0] : DAT_00748d48[1][0];
        } else
            *id = first ? DAT_00748d48[0][1] : DAT_00748d48[1][1];
        break;
    }
}

// Whether an object is of a sort, by number: 2 armed, 9 armed with *b
// above, 10 unarmed; the others kinds of vehicle, and 11 kind 0x20101
extern "C" int __stdcall LS_004780f0(unsigned kind, int sort, int weapon, int b);

extern "C" int __stdcall FUN_00476690(Class_00730aec *object, int sort)
{
    if (!object)
        return 0;
    int weapon, b;
    unsigned kind = FUN_00475870(object, &weapon, &b);
    return LS_004780f0(kind, sort, weapon, b);
}

// The same by the object's kind, and whether it has a weapon
extern "C" int __stdcall LS_004780f0(unsigned kind, int sort, int weapon, int b)
{
    switch (kind) {
    case 0xc00101:
        if (weapon) {
            if (b)
                return sort == 9;
            return sort == 2;
        }
        return sort == 10;
    case 0x20101:
        return sort == 11;
    case 0x1c00101:
        return sort == 7;
    case 0x2c00101:
        return sort == 8;
    case 0x4c00101:
        return sort == 4;
    case 0x20c00101:
        return sort == 6;
    case 0x10c00101:
        return sort == 5;
    case 0x8c00101:
        return sort == 3;
    case 0x40c00101:
        return sort == 16;
    }
    return 0;
}

// --- saved and loaded -------------------------------------------------------

// An entry's id read as its name's length and name, -1 for none
extern "C" void __stdcall FUN_00476ea0(Class_0073d078 *stream, int *id)
{
    int length = 0;
    read_value(stream, length);
    if (length) {
        char *name = (char *)FUN_006f32e0(length + 1);
        if (!stream->FUN_006f4590(name, length)->good())
            FUN_0071e2bc(name);
        name[length] = 0;
        if (name) {
            *id = DAT_00767ac0.FUN_004ba660(name);
            FUN_0071e2bc(name);
            return;
        }
    }
    *id = -1;
}

// An entry's name by its id: the group's first if there's no such entry
static __forceinline const char *entry_name(int id)
{
    if ((id >> 16) < DAT_00767ac0.field_4.field_8
        && (id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c)
        return DAT_00767ac0.entry_by_id(id)->field_4;
    id &= 0xffff0000;
    if ((id >> 16) < DAT_00767ac0.field_4.field_8
        && (id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c)
        return DAT_00767ac0.entry_by_id(id)->field_4;
    return 0;
}

// And written
extern "C" void __stdcall FUN_00476f40(Class_0073d078 *stream, int id)
{
    const char *name;
    if (id != -1 && (name = entry_name(id)) != 0) {
        int length = strlen(name);
        write_value(stream, length);
        if (length)
            Class_0073d078 *volatile result = stream->FUN_006f4990(name, length);
    } else
        write_value(stream, 0);
}

// A player's part read: by the player's number while a level goes alone,
// else as an object
extern "C" int __stdcall FUN_00477350(Class_0073d078 *stream, Class_00733b90 **part)
{
    if (FUN_00468ec0()) {
        int number;
        read_value(stream, number);
        if (number != -1) {
            Class_00730a1c *player = DAT_00767a6c[number];
            if (player && player->FUN_0046ded0(FUN_00468ed0())) {
                player = DAT_00767a6c[number];
                *part = player->FUN_0046ded0(FUN_00468ed0());
            }
        }
        return 1;
    }
    stream->FUN_006ef240((Class_0073d150 **)part);
    return 1;
}

// And written
extern "C" int __stdcall FUN_004773e0(Class_0073d078 *stream, Class_00733b90 *part)
{
    if (FUN_00468ec0()) {
        if (part) {
            write_value(stream, part->field_1c);
            return 1;
        }
        write_value(stream, -1);
        return 0;
    }
    stream->FUN_006ef0b0((Class_0073d150 *)part);
    return 1;
}

// A position read: from the level's edges while a level goes alone
extern "C" int __stdcall FUN_00477450(Class_0073d078 *stream, Type_004127b0 *position)
{
    if (FUN_00468ec0()) {
        Class_0073a940 *level = DAT_00767aac[FUN_00468ed0()];
        if (!position->FUN_006ff8e0(stream))
            stream->field_8 = STATUS_MISUSE;
        if (!level)
            return 0;
        int x = level->field_8.left << 8;
        position->field_0 += x;
        int y = level->field_8.top << 8;
        position->field_2 += y;
        return 1;
    }
    if (!position->FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

// And written
extern "C" int __stdcall FUN_004774e0(Class_0073d078 *stream, const Type_004127b0 *position)
{
    if (FUN_00468ec0()) {
        Type_004127b0 from(position->field_0, position->field_2, position->field_4);
        Class_0073a940 *level = DAT_00767aac[FUN_00468ed0()];
        if (!level) {
            if (!from.FUN_006ff930(stream))
                stream->field_8 = STATUS_MISUSE;
            return 0;
        }
        from.field_0 -= (WORD)((BYTE)level->field_8.left << 8);
        from.field_2 -= (WORD)((BYTE)level->field_8.top << 8);
        if (!from.FUN_006ff930(stream))
            stream->field_8 = STATUS_MISUSE;
        return 1;
    }
    if (!((Type_004127b0 *)position)->FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

Class_00730aec *Class_00730aec::FUN_00476860(unsigned flags)
{
    set_vftable(this, &vftable);
    DAT_0076bf90--;
    if (field_18)
        field_18->FUN_00675910();
    if (field_14)
        field_14->FUN_005efa20();
    FUN_0054f920();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
