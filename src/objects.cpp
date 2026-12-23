// The small map objects (src/objects.h): made, read, written and let go of,
// put on one another, turned, and timed.
#include <windows.h>
#include "objects.h"
#include "effects.h"
#include "building.h"
#include "levels.h"
#include "angles.h"
#include "mesh.h"
#include "params.h"
#include "stream.h"
#include "serial.h"

// The null references, in .rdata: each class has its own
static Class_0073d150 *const DAT_0072f508 = 0;
static Class_0073d150 *const DAT_00730434 = 0;
static Class_0073d150 *const DAT_0072fed4 = 0;

// The frames of a mesh's third animation
static __forceinline BYTE frames(const Class_0073ae94 *mesh)
{
    return ((const BYTE *)&mesh->field_14)[1];
}

// The pools' operator delete (src/pool.cpp)
extern "C" void __stdcall FUN_00460090(void *object);
extern "C" void __stdcall FUN_004602f0(void *object);
extern "C" void __stdcall FUN_00460550(void *object);
extern "C" void __stdcall FUN_00460ed0(void *object);

// A position's constructor, inline
static __forceinline void clear(Type_004127b0 &position)
{
    position.field_0 = 0;
    position.field_2 = 0;
    position.field_4 = 0;
}

// --- 0x72f50c: on another object --------------------------------------------

Class_0072f50c *Class_0072f50c::FUN_0045dac0()
{
    FUN_004767c0();
    field_3c = 0;
    for (int i = 0; i < 4; i++)
        field_40[i] = 0;
    field_62 = 0;
    field_64 = 0;
    field_66 = 0;
    field_50 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0072f50c *Class_0072f50c::FUN_0045db00(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(field_40, 4);
    let_go(field_3c);
    FUN_004768b0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0072f50c::FUN_0045dba0()
{
    set_vftable(this, &vftable);
    let_go_all(field_40, 4);
    let_go(field_3c);
    FUN_004768b0();
}

int Class_0072f50c::FUN_0045dc30(int entry)
{
    if (!Class_00730aec::FUN_004768f0(entry))
        return 0;
    for (int i = 0; i < 4; i++)
        clear(field_40[i], DAT_0072f508);
    field_54 = (BYTE)field_10[17];
    field_55 = (BYTE)field_10[18];
    field_55 = (BYTE)field_10[18];
    return 1;
}

void Class_0072f50c::FUN_0045dcc0(int a)
{
    for (Class_00730aec *object = field_30; object; object = object->field_30)
        if ((object->FUN_00404110() & 0x101) == 0x101) {
            field_50 = object;
            break;
        }
    if (!field_50)
        field_50 = field_30;
    FUN_0045dd10();
    field_60 = 0;
    field_2a = field_57;
    field_61 = 0;
}

Class_00730aec *Class_0072f50c::FUN_0045e1a0(int a)
{
    return field_3c;
}

int Class_0072f50c::FUN_0045e1b0(Class_00730aec *object, int a, int b)
{
    hold(field_3c, object);
    if (!this || !object->field_30)
        object->field_30 = this;
    return 1;
}

void Class_0072f50c::FUN_0045e210(Class_00730aec *part, int b)
{
    FUN_005463a0_s29(-1);
}

int Class_0072f50c::FUN_0045e220(int a)
{
    if (field_3c) {
        field_3c->field_30 = 0;
        clear(field_3c, DAT_0072f508);
        return 1;
    }
    return 0;
}

Class_00730aec *Class_0072f50c::FUN_0045e280(int place)
{
    return field_40[place];
}

int Class_0072f50c::FUN_0045e290(Class_00730aec *object, int place)
{
    if (place == -1) {
        for (place = 0; place < 4; place++)
            if (!field_40[place])
                goto found;
        return 0;
    }
found:
    if (place >= 4 || field_40[place])
        return 0;
    hold(field_40[place], object);
    Class_00730aec *put = field_40[place];
    if (!this || !put->field_30)
        put->field_30 = this;
    return 1;
}

// With -1 it looks for the object's place, but doesn't use what it finds:
// the place stays -1, field_44's
int Class_0072f50c::FUN_0045e320(Class_00730aec *object, int place)
{
    if (place == -1) {
        for (int i = 0; i < 4; i++)
            if (field_40[i] == object)
                break;
    } else if (place >= 4) {
        goto none;
    }
    if (field_40[place] == object) {
        field_40[place]->field_30 = 0;
        clear(field_40[place], DAT_0072f508);
        return 1;
    }
none:
    return 0;
}

int Class_0072f50c::FUN_0045e3b0(int place)
{
    if (place != -1) {
        field_40[place]->field_30 = 0;
        clear(field_40[place], DAT_0072f508);
        return 1;
    }
    for (int i = 0; i < 4; i++)
        if (field_40[i]) {
            field_40[i]->field_30 = 0;
            clear(field_40[i], DAT_0072f508);
        }
    return 1;
}

void Class_0072f50c::FUN_0045e480()
{
    if (field_3c)
        field_3c->FUN_004a7da0_s61();
    Class_00730aec::FUN_004a7da0();
}

void Class_0072f50c::FUN_0045e4a0()
{
    Class_00730aec::FUN_00477960();
    if (field_3c)
        field_3c->FUN_00477960();
}

Class_00733b90 *Class_0072f50c::FUN_0045e630()
{
    return field_50->FUN_00477690();
}

BYTE Class_0072f50c::FUN_0045e640()
{
    BYTE heading = field_2a;
    for (Class_00730aec *object = field_30; object; object = object->field_30)
        heading += object->field_2a;
    return heading;
}

BYTE Class_0072f50c::FUN_0045e660()
{
    BYTE heading = 0;
    for (Class_00730aec *object = field_30; object; object = object->field_30)
        heading += object->field_2a;
    return heading;
}

BYTE Class_0072f50c::FUN_0045e680(BYTE last)
{
    BYTE heading = 0;
    for (Class_00730aec *object = field_30; object; object = object->field_30)
        if (object->field_30)
            heading += object->field_2a;
        else
            heading += last;
    return heading;
}

int Class_0072f50c::FUN_0045e770()
{
    int own = field_10[14];
    if (field_3c) {
        int other = field_3c->FUN_0049bd90();
        if (other > own)
            return other;
    }
    return own;
}

BYTE Class_0072f50c::FUN_0045e790(Class_0073d150 *object)
{
    if (field_3c)
        return field_3c->FUN_00547ac0_s17(object);
    return 0;
}

void Class_0072f50c::FUN_0045e7b0()
{
    if (field_3c)
        field_3c->FUN_004a7da0_s19();
    FUN_0045dd10();
}

int Class_0072f50c::FUN_0045e7d0(int a)
{
    if (!Class_00730aec::FUN_004776d0(a))
        return 0;
    if (field_3c)
        field_3c->FUN_004776d0(a);
    return 1;
}

static __forceinline int magnitude_of(int x)
{
    if (x < 0)
        x = -x;
    return x;
}
int Class_0072f50c::FUN_0045e980()
{
    if (field_5c) {
        BYTE at = field_2a;
        char turn = at - field_57;
        BYTE size = magnitude_of(turn);
        BYTE step = field_54;
        if (size < step) {
            field_2a = field_57;
            return 1;
        }
        if (turn > 0) {
            field_2a = at - step;
            return 0;
        }
        field_2a = at + step;
        return 0;
    }
    BYTE at = field_2a;
    BYTE to = field_57;
    char turn = at - to;
    BYTE size = magnitude_of(turn);
    BYTE step = field_54;
    if (size <= step) {
        field_2a = to;
        return 1;
    }
    BYTE middle = field_56;
    char left = to - middle;
    if ((char)(at - middle) >= 0) {
        if (left < 0) {
            field_2a = at - step;
            return 0;
        }
        if (turn > 0) {
            field_2a = at - step;
            return 0;
        }
    } else if (left < 0 && turn > 0) {
        field_2a = at - step;
        return 0;
    }
    field_2a = at + step;
    return 0;
}

void Class_00730aec::FUN_0045ea60(BYTE direction)
{
    field_2a = direction;
}

WORD Class_0072f50c::FUN_0045ea70()
{
    if (field_3c)
        return field_3c->GetAmmo();
    return 0;
}

WORD Class_0072f50c::FUN_0045ea90()
{
    if (field_3c)
        return field_3c->FUN_005463b0_s59();
    return 0;
}

void Class_0072f50c::FUN_0045eab0(int a)
{
    if (field_3c)
        field_3c->FUN_00477de0(a);
    field_38 = (BYTE)a;
}

WORD Class_0072f50c::FUN_0045eae0()
{
    return field_50->FUN_00477df0();
}

// --- 0x72e3d8 ---------------------------------------------------------------

Class_0072e3d8 *Class_0072e3d8::FUN_0045bef0()
{
    FUN_0045dac0();
    set_vftable(this, &vftable);
    return this;
}

Class_0072e3d8 *Class_0072e3d8::FUN_0045bf10(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0045dba0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072e3d8::FUN_0045bf40(Class_0073d078 *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_68);
    return 1;
}

int Class_0072e3d8::FUN_0045bf80(Class_0073d078 *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_68);
    return 1;
}

// A frame, unless the mesh hasn't that many
static __forceinline void show_frame(Class_0072e3d8 *object, int frame)
{
    int count = frames(object->field_14);
    if (count == 0)
        count = 1;
    if (frame < count)
        object->field_34[2] = (BYTE)frame;
}

void Class_0072e3d8::FUN_0045bfc0()
{
    int first = field_10[19];
    show_frame(this, first);
    field_68 = field_10[20] - field_10[19];
    FUN_004778a0(1);
}

void Class_0072e3d8::FUN_0045c000()
{
    field_68 = field_10[22] - field_10[21];
    show_frame(this, field_10[21]);
}

int Class_0072e3d8::FUN_0045c030()
{
    if (field_68 > 0) {
        field_68--;
        show_frame(this, field_34[2] + 1);
        return 1;
    }
    return 0;
}

void Class_0072e3d8::FUN_0045c070()
{
    field_68 = field_10[22] - field_10[21];
    show_frame(this, field_10[22]);
    FUN_004778a0(1);
}

void Class_0072e3d8::FUN_0045c0b0()
{
    field_68 = field_10[20] - field_10[19];
    show_frame(this, field_10[20]);
}

int Class_0072e3d8::FUN_0045c0e0()
{
    if (field_68 > 0) {
        field_68--;
        show_frame(this, field_34[2] - 1);
        return 1;
    }
    return 0;
}

int Class_0072e3d8::FUN_0045c120()
{
    return FUN_005463a0_s33(0) != 0;
}

// --- 0x72eaac: 63 numbers ---------------------------------------------------

extern "C" const Class_0072eaac::Values DAT_0072e9e0;
extern "C" const int DAT_007452d0[];

Class_0072eaac *Class_0072eaac::FUN_0045c1e0()
{
    set_vftable(this, &vftable);
    field_4 = DAT_0072e9e0;
    return this;
}

int Class_0072eaac::FUN_0045c200(Class_0073d078 *stream)
{
    for (int i = 0; i < 63; i++)
        read_value(stream, field_4.field_0[i]);
    return 1;
}

int Class_0072eaac::FUN_0045c230(Class_0073d078 *stream)
{
    for (int i = 0; i < 63; i++) {
        write_value(stream, field_4.field_0[i]);
    }
    return 1;
}

void Class_0072eaac::FUN_0045c270(const Class_0072eaac *other)
{
    for (int i = 0; i < 63; i++)
        if (DAT_007452d0[field_4.field_0[i]] < DAT_007452d0[other->field_4.field_0[i]])
            field_4.field_0[i] = other->field_4.field_0[i];
}

void Class_0072eaac::FUN_0045c2b0(int value)
{
    for (int i = 0; i < 63; i++)
        field_4.field_0[i] = value;
}

// --- 0x72eabc: for a number of ticks ----------------------------------------

Class_0072eabc *Class_0072eabc::FUN_0045c2d0()
{
    FUN_00546520();
    set_vftable(this, &vftable);
    field_68 = 0;
    field_6c = 0;
    return this;
}

Class_0072eabc *Class_0072eabc::FUN_0045c2f0(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_005465c0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0072eabc::FUN_0045c320()
{
    set_vftable(this, &vftable);
    FUN_005465c0();
}

int Class_0072eabc::FUN_0045c330(unsigned entry)
{
    return FUN_00546620(entry) != 0;
}

int Class_0072eabc::FUN_0045c350(Class_0073d078 *stream)
{
    if (!FUN_005469b0(stream))
        return 0;
    read_field(stream, &field_68);
    read_field(stream, &field_6c);
    return 1;
}

int Class_0072eabc::FUN_0045c3a0(Class_0073d078 *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    write_word(stream, field_68);
    write_word(stream, field_6c);
    return 1;
}

int Class_0072eabc::FUN_0045c400(int a)
{
    if (field_68 > 0 && --field_68 == 0) {
        FUN_00476a20(0);
        return 0;
    }
    return 1;
}

int Class_0072eabc::FUN_0045c430(int ticks)
{
    field_68 = ticks;
    field_6c = ticks;
    return 1;
}

// --- 0x72efe0 ---------------------------------------------------------------

Class_0072efe0 *Class_0072efe0::FUN_0045c450()
{
    FUN_0045c2d0();
    clear(field_70);
    set_vftable(this, &vftable);
    field_6c = 2;
    return this;
}

Class_0072efe0 *Class_0072efe0::FUN_0045c480(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0045c320();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0072efe0::FUN_0045c4b0()
{
    set_vftable(this, &vftable);
    FUN_0045c320();
}

// The base's own read and write (0x5469b0), not Class_0072eabc's: the ticks
// aren't kept
int Class_0072efe0::FUN_0045c4c0(Class_0073d078 *stream)
{
    if (!FUN_005469b0(stream))
        return 0;
    if (!field_70.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

int Class_0072efe0::FUN_0045c500(Class_0073d078 *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    if (!field_70.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

void Class_0072efe0::FUN_0045c540(Type_004127b0 *position)
{
    position->field_0 = field_70.field_0;
    position->field_2 = field_70.field_2;
    position->field_4 = field_70.field_4;
}

// --- 0x72c21c: the light between two objects --------------------------------

static Class_0073d150 *const DAT_0072c218 = 0;

// The pool's operator delete (src/pool.cpp)
extern "C" void __stdcall FUN_00460c70(void *object);

Class_0072c21c *Class_0072c21c::FUN_00416b80()
{
    FUN_0045c450();
    field_78 = 0;
    clear(field_7c);
    field_84 = 0;
    clear(field_88);
    set_vftable(this, &vftable);
    return this;
}

Class_0072c21c *Class_0072c21c::FUN_00416bd0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_84);
    let_go(field_78);
    FUN_0045c4b0();
    if (flags & 1)
        FUN_00460c70(this);
    return this;
}

void Class_0072c21c::FUN_00416c60()
{
    clear(field_78, DAT_0072c218);
    clear(field_84, DAT_0072c218);
    Class_00730aec::FUN_004a7da0();     // its slot 14's: the same empty function
}

int Class_0072c21c::FUN_00416cf0(Class_0073d078 *stream)
{
    int result = FUN_0045c4c0(stream);
    if (!result)
        return result;
    read_object(stream, field_78);
    if (!field_7c.FUN_006ff990(stream))
        stream->field_8 = STATUS_MISUSE;
    read_object(stream, field_84);
    if (!field_88.FUN_006ff990(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

int Class_0072c21c::FUN_00416dd0(Class_0073d078 *stream)
{
    int result = FUN_0045c500(stream);
    if (!result)
        return result;
    stream->FUN_006ef0b0(field_78);
    if (!field_7c.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006ef0b0(field_84);
    if (!field_88.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

int Class_0072c21c::FUN_00416e40(WORD players)
{
    return ((Class_007372b8 *)field_78)->FUN_0054b6c0(players)
        && ((Class_007372b8 *)field_84)->FUN_0054b6c0(players);
}

// The angles whose tangent is 0 to 256 256ths
extern "C" const int DAT_00757140[];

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

// From one object to another: where on each its mesh's slot 0x2d is, turned
// as the object is, or its own place if the mesh has none; and turned from
// the one to the other
void Class_0072c21c::FUN_00416e90(Class_00730aec *from, Class_00730aec *to)
{
    BYTE angles[3];
    angles[2] = angles[1] = angles[0] = 0;
    Type_004127b0 position(0, 0, 0);
    hold(field_78, from);
    hold(field_84, to);
    angles[0] = field_78->field_2a;
    angles[1] = field_78->field_2b;
    angles[2] = field_78->field_2c;
    field_78->field_14->FUN_005f0030(0x2d, angles[0], &field_7c);
    if (field_7c.field_0 == 0x8000)
        field_7c.field_0 = field_7c.field_2 = field_7c.field_4 = 0;
    angles[0] = field_84->field_2a;
    angles[1] = field_84->field_2b;
    angles[2] = field_84->field_2c;
    field_84->field_14->FUN_005f0030(0x2d, angles[0], &field_88);
    if (field_88.field_0 == 0x8000)
        field_88.field_0 = field_88.field_2 = field_88.field_4 = 0;
    position.copy(field_78->field_24);
    position.add(field_7c);
    field_70.copy(field_84->field_24);
    field_70.add(field_88);
    angles[0] = (BYTE)angle_to(position.field_0, position.field_2,
                               field_70.field_0, field_70.field_2);
    angles[2] = 0;
    angles[1] = 0;
    FUN_00477700(&position, angles, 1);
}

void Class_0072c21c::FUN_004171a0()
{
    Type_004127b0 position(0, 0, 0);
    position.copy(field_78->field_24);
    position.add(field_7c);
    field_70.copy(field_84->field_24);
    field_70.add(field_88);
    FUN_00477700(&position, &field_2a, 3);
}

void Class_0072c21c::FUN_00417250()
{
    clear(field_78, DAT_0072c218);
    clear(field_84, DAT_0072c218);
    FUN_00476a20(0);
}

// --- 0x72f9b0: a mark on the ground -----------------------------------------

// The marks, by cell: a bit for each layer (0 to 1), and bit 2
extern "C" BYTE DAT_008080a0[256][256];

// The random numbers of the simulation's second generator
extern "C" int DAT_00757138;

Class_0072f9b0 *Class_0072f9b0::FUN_0045eaf0()
{
    FUN_0045c2d0();
    set_vftable(this, &vftable);
    field_70 = 0;
    return this;
}

Class_0072f9b0 *Class_0072f9b0::FUN_0045eb10(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0045c320();
    if (flags & 1)
        FUN_00460090(this);
    return this;
}

void Class_0072f9b0::FUN_0045eb40()
{
    set_vftable(this, &vftable);
    FUN_0045c320();
}

// An entry past its group's last is the group's first
int Class_0072f9b0::FUN_0045eb50(unsigned entry)
{
    if ((entry & 0xffff) >= (unsigned)DAT_00767ac0.field_4.field_4[(int)entry >> 16].field_c)
        entry &= 0xffff0000;
    if (!Class_0072eabc::FUN_0045c330(entry))
        return 0;
    FUN_0045c430(field_10[21]);
    int count = frames(field_14);
    if (count == 0 || count == 1)
        field_70 = -1;
    return 1;
}

static __forceinline void put(unsigned x, unsigned y, BYTE bits) { DAT_008080a0[y][x] |= bits; }
static __forceinline void mark(Class_00730aec *object)
{
    DWORD flags = object->field_10[22];
    if (flags & 0x10)
        put(high_byte(object->field_24.field_0), high_byte(object->field_24.field_2), (BYTE)(1 << (object->field_24.field_4 >> 13)));
    else if (flags & 0x20)
        put(high_byte(object->field_24.field_0), high_byte(object->field_24.field_2), 4);
}

void Class_0072f9b0::FUN_0045ebd0()
{
    mark(this);
}

void Class_0072f9b0::FUN_0045ecb0()
{
    Class_0072eabc::FUN_00546bc0();
    mark(this);
}

int Class_0072f9b0::FUN_0045ec30(Class_0073d078 *stream)
{
    if (!FUN_0045c350(stream))
        return 0;
    read_value(stream, field_70);
    return 1;
}

int Class_0072f9b0::FUN_0045ec70(Class_0073d078 *stream)
{
    if (!FUN_0045c3a0(stream))
        return 0;
    write_value(stream, field_70);
    return 1;
}

unsigned Class_0072f9b0::FUN_0045f590()
{
    return field_10[22] & 0xf;
}

// An entry for a mark at a point, one of its group's by chance if its flags
// say so (bit 4): 0 if the cell already has one of those
extern "C" int __stdcall FUN_0045f480(unsigned entry, const Type_004127b0 *position,
                                      unsigned *chosen)
{
    Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[(int)entry >> 16];
    int once = group->field_10[entry & 0xffff].field_18[22].word & 0x10;
    if (once) {
        DAT_00757138 = DAT_00757138 * 0x343fd + 0x269ec3;
        *chosen = ((DAT_00757138 >> 16) & 0x7fff) % group->field_c + (entry & 0xffff0000);
    } else {
        *chosen = entry;
    }
    if ((DAT_008080a0[high_byte(position->field_2)][high_byte(position->field_0)]
         & (1 << (position->field_4 >> 13)))
        && once)
        return 0;
    return 1;
}

extern "C" int __stdcall FUN_0045f550(const Type_004127b0 *position)
{
    return DAT_008080a0[high_byte(position->field_2)][high_byte(position->field_0)]
           & (1 << (position->field_4 >> 13));
}

// --- 0x72fed8 ---------------------------------------------------------------

Class_0072fed8 *Class_0072fed8::FUN_0045f5a0()
{
    FUN_0045eaf0();
    field_74 = 0;
    clear(field_78);
    set_vftable(this, &vftable);
    return this;
}

Class_0072fed8 *Class_0072fed8::FUN_0045f5d0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_74);
    FUN_0045eb40();
    if (flags & 1)
        FUN_004602f0(this);
    return this;
}

void Class_0072fed8::FUN_0045f7e0()
{
    clear(field_74, DAT_0072fed4);
    Class_00730aec::FUN_004a7da0();
}

// --- 0x730438 ---------------------------------------------------------------

__forceinline Class_00730438 *Class_00730438::construct()
{
    FUN_0045c2d0();
    field_88 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_00730438 *Class_00730438::FUN_004620e0()
{
    return construct();
}

Class_00730438 *Class_00730438::FUN_00462100(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_88);
    FUN_0045c320();
    if (flags & 1)
        FUN_00460550(this);
    return this;
}

int Class_00730438::FUN_00462160(unsigned entry)
{
    if (!FUN_0045c330(entry))
        return 0;
    FUN_0045c430(field_10[34]);
    return 1;
}

int Class_00730438::FUN_004621a0(Class_0073d078 *stream)
{
    if (!FUN_0045c350(stream))
        return 0;
    read_field(stream, &field_70);
    read_field(stream, &field_74);
    read_field(stream, &field_78);
    read_field(stream, &field_7c);
    read_field(stream, &field_80);
    read_field(stream, &field_84);
    let_go(field_88);
    field_88 = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_88);
    return 1;
}

int Class_00730438::FUN_00462270(Class_0073d078 *stream)
{
    if (!FUN_0045c3a0(stream))
        return 0;
    write_word(stream, field_70);
    write_word(stream, field_74);
    write_word(stream, field_78);
    write_word(stream, field_7c);
    write_word(stream, field_80);
    write_word(stream, field_84);
    stream->FUN_006ef0b0(field_88);
    return 1;
}

// Taken away: what it leaves behind it is over with its last puff
void Class_00730438::FUN_00462340(int a)
{
    if (field_88) {
        field_88->FUN_005461a0();
        clear(field_88, DAT_00730434);
    }
    Class_007372b8::FUN_005467b0(a);
}

void Class_00730438::FUN_004623b0()
{
    clear(field_88, DAT_00730434);
    Class_00730aec::FUN_004a7da0();
}

// The sines, the cosines and the tangents of 256ths of a turn
extern "C" float DAT_00a69900[256];
extern "C" float DAT_00a69d00[256];
extern "C" float DAT_00a69500[256];

extern "C" WORD DAT_0099c8b8[256][256];         // the ground's height, and
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it

// Room for what it leaves, from their pools
extern "C" void *__stdcall FUN_00460410(unsigned size);

// Moved by a tick: down in a curve, until it's over, out of its level or in
// the ground. For its first ticks (field_8c) what's on the ground doesn't
// stop it.
int Class_00730438::FUN_00462400(int a)
{
    if (!Class_00730aec::FUN_004776d0(a))
        return 0;
    if (--field_68 <= 0) {
        FUN_004628d0();
        FUN_004629a0();
        FUN_00476a20(0);
        return 0;
    }
    Type_004127b0 position(0, 0, 0);
    BYTE facing[3];
    facing[0] = field_2a;
    facing[2] = 0;
    field_7c -= field_80;
    facing[1] = (BYTE)(field_7c >> 16);
    if ((signed char)field_2b >= 0 && (signed char)facing[1] < 0)
        field_80 += field_80 / 2;
    if ((signed char)facing[1] < -0x3c) {
        facing[1] = 0xc4;
        field_80 = 0;
    }
    position.field_0 = field_24.field_0 + (WORD)field_70;
    position.field_2 = field_24.field_2 + (WORD)field_74;
    int up;
    part_of(DAT_00a69500[facing[1]], field_78, &up);
    position.field_4 = field_24.field_4 + (WORD)up;
    if ((short)position.field_4 < 0)
        position.field_4 = 0;
    int height = position.field_4;
    int x = position.tile_x();
    int y = position.tile_y();
    int layer = height >> 13;
    if (x != field_24.tile_x() || y != field_24.tile_y()) {
        RECT edges = DAT_00767abc->field_8;
        if (x < edges.left || y < edges.top || x >= edges.right || y >= edges.bottom) {
            FUN_00476a20(0);
            return 0;
        }
    }
    if (field_84 > 0) {
        field_84--;
        if ((height & 0x1fff) < (layer == 0 ? DAT_0099c8b8[y][x] : 0x800)) {
            FUN_004628d0();
            FUN_004629a0();
            FUN_00476a20(0);
            return 0;
        }
    } else if ((height & 0x1fff) < DAT_0095c8b8[layer][y][x]) {
        FUN_004628d0();
        FUN_004629a0();
        FUN_00476a20(0);
        return 0;
    }
    FUN_00477700(&position, facing, 3);
    if (field_88)
        field_88->FUN_00545fb0(&position, 0);
    return 1;
}

// Three quarters of a value and up to half of it more, by chance
static __forceinline int about(int value, int chance)
{
    return chance % value / 2 + value * 3 / 4;
}

// Put on the map and sent off: its entry's values 35, 36 and 37 are how fast
// it goes, how far and how steeply up, and 9 what it leaves behind it
void Class_00730438::FUN_00462650(const Type_004127b0 *position, const Type_006ff9e0 *facing)
{
    FUN_00477700(position, &facing->field_0, 1);
    DAT_00757138 = DAT_00757138 * 0x343fd + 0x269ec3;
    int chance = DAT_00757138 >> 16 & 0x7fff;
    int speed = field_10[35];
    int distance = (field_10[36] & 0xffffff) << 6;
    int slope = field_10[37];
    if (speed == 0)
        speed = 1;
    if (distance == 0)
        distance = 1;
    if (slope == 0)
        slope = 1;
    else if (slope >= 0x3f)
        slope = 0x3e;
    speed = about(speed, chance);
    distance = about(distance, chance);
    slope = about(slope, chance);
    if (slope > 0x3f)
        field_2b = 0x3f;
    else
        field_2b = (BYTE)slope;
    field_2a += (chance & 0x20) - 0x10;
    if (speed <= 0)
        speed = 1;
    int ticks = distance / speed;
    if (ticks == 0)
        ticks = 1;
    field_7c = field_2b << 16;
    field_80 = field_7c * 2 / ticks;
    field_78 = distance / ticks;
    part_of(DAT_00a69d00[field_2a], field_78, &field_70);
    part_of(DAT_00a69900[field_2a], field_78, &field_74);
    field_74 = -field_74;
    if (field_10[9] != 0xffffffff) {
        Class_007367d0 *trail = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
        clear(field_88, trail ? trail->FUN_00544f50() : 0);
        field_88->FUN_004768f0(field_10[9]);
        trail = field_88;
        trail->FUN_0054b6f0(FUN_00477df0());
        field_88->FUN_00477700(&field_24, &field_2a, 1);
        field_88->FUN_005460f0();
    }
    field_84 = 0x180 / speed + 1;
}

// The mark its entry names left where it came down
void Class_00730438::FUN_004628d0()
{
    unsigned entry = field_10[11];
    if (entry != 0xffffffff && FUN_0045f480(entry, &field_24, &entry)) {
        BYTE facing[3];
        facing[1] = 0;
        facing[2] = 0;
        facing[0] = field_2a;
        Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
        mark = mark ? mark->FUN_0045eaf0() : 0;
        mark->FUN_004768f0(entry);
        mark->FUN_0054b6f0(FUN_00477df0());
        mark->FUN_00477700(&field_24, facing, 1);
        mark->FUN_0045ebd0();
        release(mark);
    }
}

// Up to four pieces more, each with its own direction
void Class_00730438::FUN_004629a0()
{
    WORD players = FUN_00477df0();
    Type_006ff9e0 facing;
    facing.field_0 = 0;
    facing.field_1 = 0;
    facing.field_2 = 0;
#define PIECE(index)                                                            \
    if (field_10[index] != 0xffffffff) {                                        \
        Class_00730438 *piece = (Class_00730438 *)FUN_00460410(sizeof(Class_00730438)); \
        piece = piece ? piece->construct() : 0;                                 \
        piece->FUN_004768f0(field_10[index]);                                   \
        piece->FUN_0054b6f0(players);                                           \
        facing.field_0 = (BYTE)field_10[index + 1] + field_2a;                       \
        piece->FUN_00462650(&field_24, &facing);                                \
        release(piece);                                                         \
    }
    PIECE(23)
    PIECE(26)
    PIECE(29)
    PIECE(32)
#undef PIECE
}

// --- 0x73a350: between two others ------------------------------------------

Class_0073a350 *Class_0073a350::FUN_0055b000()
{
    FUN_0045c450();
    field_78 = 0;
    field_7c = 0;
    field_68 = field_6c = 10;
    set_vftable(this, &vftable);
    return this;
}

Class_0073a350 *Class_0073a350::FUN_0055b030(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_7c);
    let_go(field_78);
    FUN_0045c4b0();
    if (flags & 1)
        FUN_00460ed0(this);
    return this;
}

int Class_0073a350::FUN_0055b0c0(Class_0073d078 *stream)
{
    if (!FUN_0045c4c0(stream))
        return 0;
    clear(field_78, 0);
    stream->FUN_006ef240((Class_0073d150 **)&field_78);
    clear(field_7c, 0);
    stream->FUN_006ef240((Class_0073d150 **)&field_7c);
    return 1;
}

int Class_0073a350::FUN_0055b170(Class_0073d078 *stream)
{
    if (!FUN_0045c500(stream))
        return 0;
    stream->FUN_006ef0b0(field_78);
    stream->FUN_006ef0b0(field_7c);
    return 1;
}

int Class_0073a350::FUN_0055b1c0(int)
{
    if (field_68-- <= 0)
        field_68 = field_6c;
    return 1;
}

void Class_0073a350::FUN_0055b3f0()
{
    if (field_4 & 2)
        FUN_00476a20(0);
}

int Class_0073a350::FUN_0055b400(WORD bits)
{
    return field_78->FUN_0054b6c0(bits) && field_7c->FUN_0054b6c0(bits);
}

void Class_0073a350::FUN_0055b1e0(Class_0072c744 *to, Class_0072c744 *from, int slot)
{
    hold(field_78, (Class_007372b8 *)to);
    hold(field_7c, (Class_007372b8 *)from);
    to->FUN_0042d630(&field_24, slot);
    to->FUN_0042be60(this, from);
    from->FUN_0042d630(&field_70, slot);
    from->FUN_0042be60(this, to);
    field_2a = angle_of(field_70.field_0 - field_24.field_0, field_70.field_2 - field_24.field_2);
    FUN_00477700(&field_24, &field_2a, 1);
}
