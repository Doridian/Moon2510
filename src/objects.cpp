// The small map objects (src/objects.h): made, read, written and let go of,
// put on one another, turned, and timed.
#include <windows.h>
#include "objects.h"
#include "mesh.h"
#include "params.h"
#include "stream.h"
#include "serial.h"

// The null references, in .rdata: each class has its own
extern "C" Class_0073d150 *const DAT_0072f508;
extern "C" Class_0073d150 *const DAT_00730434;
extern "C" Class_0073d150 *const DAT_0072fed4;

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

// An array of references let go of, from the last
static __forceinline void let_go_all(Class_00730aec **slots, int count)
{
    slots += count;
    do {
        let_go(*--slots);
    } while (--count);
}

// --- 0x72f50c: on another object --------------------------------------------

Class_0072f50c *Class_0072f50c::FUN_0045dac0()
{
    FUN_004767c0();
    field_44 = 0;
    for (int i = 0; i < 4; i++)
        field_48[i] = 0;
    field_6a = 0;
    field_6c = 0;
    field_6e = 0;
    field_58 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0072f50c *Class_0072f50c::FUN_0045db00(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(field_48, 4);
    let_go(field_44);
    FUN_004768b0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0072f50c::FUN_0045dba0()
{
    set_vftable(this, &vftable);
    let_go_all(field_48, 4);
    let_go(field_44);
    FUN_004768b0();
}

int Class_0072f50c::FUN_0045dc30(int entry)
{
    if (!Class_00730aec::FUN_004768f0(entry))
        return 0;
    for (int i = 0; i < 4; i++)
        clear(field_48[i], DAT_0072f508);
    field_5c = (BYTE)field_10[17];
    field_5d = (BYTE)field_10[18];
    field_5d = (BYTE)field_10[18];
    return 1;
}

void Class_0072f50c::FUN_0045dcc0(int a)
{
    for (Class_00730aec *object = field_38; object; object = object->field_38)
        if ((object->FUN_00404110() & 0x101) == 0x101) {
            field_58 = object;
            break;
        }
    if (!field_58)
        field_58 = field_38;
    FUN_0045dd10();
    field_68 = 0;
    field_2e = field_5f;
    field_69 = 0;
}

Class_00730aec *Class_0072f50c::FUN_0045e1a0(int a)
{
    return field_44;
}

int Class_0072f50c::FUN_0045e1b0(Class_00730aec *object, int a, int b)
{
    hold(field_44, object);
    if (!this || !object->field_38)
        object->field_38 = this;
    return 1;
}

void Class_0072f50c::FUN_0045e210(int a, int b)
{
    FUN_005463a0_s29(-1);
}

int Class_0072f50c::FUN_0045e220(int a)
{
    if (field_44) {
        field_44->field_38 = 0;
        clear(field_44, DAT_0072f508);
        return 1;
    }
    return 0;
}

Class_00730aec *Class_0072f50c::FUN_0045e280(int place)
{
    return field_48[place];
}

int Class_0072f50c::FUN_0045e290(Class_00730aec *object, int place)
{
    if (place == -1) {
        for (place = 0; place < 4; place++)
            if (!field_48[place])
                goto found;
        return 0;
    }
found:
    if (place >= 4 || field_48[place])
        return 0;
    hold(field_48[place], object);
    Class_00730aec *put = field_48[place];
    if (!this || !put->field_38)
        put->field_38 = this;
    return 1;
}

// With -1 it looks for the object's place, but doesn't use what it finds:
// the place stays -1, field_44's
int Class_0072f50c::FUN_0045e320(Class_00730aec *object, int place)
{
    if (place == -1) {
        for (int i = 0; i < 4; i++)
            if (field_48[i] == object)
                break;
    } else if (place >= 4) {
        goto none;
    }
    if (field_48[place] == object) {
        field_48[place]->field_38 = 0;
        clear(field_48[place], DAT_0072f508);
        return 1;
    }
none:
    return 0;
}

int Class_0072f50c::FUN_0045e3b0(int place)
{
    if (place != -1) {
        field_48[place]->field_38 = 0;
        clear(field_48[place], DAT_0072f508);
        return 1;
    }
    for (int i = 0; i < 4; i++)
        if (field_48[i]) {
            field_48[i]->field_38 = 0;
            clear(field_48[i], DAT_0072f508);
        }
    return 1;
}

void Class_0072f50c::FUN_0045e480()
{
    if (field_44)
        field_44->FUN_004a7da0_s61();
    Class_00730aec::FUN_004a7da0();
}

void Class_0072f50c::FUN_0045e4a0()
{
    Class_00730aec::FUN_00477960();
    if (field_44)
        field_44->FUN_00477960();
}

Class_00733b90 *Class_0072f50c::FUN_0045e630()
{
    return field_58->FUN_00477690();
}

BYTE Class_0072f50c::FUN_0045e640()
{
    BYTE heading = field_2e;
    for (Class_00730aec *object = field_38; object; object = object->field_38)
        heading += object->field_2e;
    return heading;
}

BYTE Class_0072f50c::FUN_0045e660()
{
    BYTE heading = 0;
    for (Class_00730aec *object = field_38; object; object = object->field_38)
        heading += object->field_2e;
    return heading;
}

BYTE Class_0072f50c::FUN_0045e680(BYTE last)
{
    BYTE heading = 0;
    for (Class_00730aec *object = field_38; object; object = object->field_38)
        if (object->field_38)
            heading += object->field_2e;
        else
            heading += last;
    return heading;
}

int Class_0072f50c::FUN_0045e770()
{
    int own = field_10[14];
    if (field_44) {
        int other = field_44->FUN_0049bd90();
        if (other > own)
            return other;
    }
    return own;
}

void Class_0072f50c::FUN_0045e790(int a)
{
    if (field_44)
        field_44->FUN_00547ac0_s17(a);
}

void Class_0072f50c::FUN_0045e7b0()
{
    if (field_44)
        field_44->FUN_004a7da0_s19();
    FUN_0045dd10();
}

int Class_0072f50c::FUN_0045e7d0(int a)
{
    if (!Class_00730aec::FUN_004776d0(a))
        return 0;
    if (field_44)
        field_44->FUN_004776d0(a);
    return 1;
}

void Class_00730aec::FUN_0045ea60(BYTE direction)
{
    field_2e = direction;
}

WORD Class_0072f50c::FUN_0045ea70()
{
    if (field_44)
        return field_44->GetAmmo();
    return 0;
}

WORD Class_0072f50c::FUN_0045ea90()
{
    if (field_44)
        return field_44->FUN_005463b0_s59();
    return 0;
}

void Class_0072f50c::FUN_0045eab0(int a)
{
    if (field_44)
        field_44->FUN_00477de0(a);
    field_40 = (BYTE)a;
}

WORD Class_0072f50c::FUN_0045eae0()
{
    return field_58->FUN_00477df0();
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
    read_value(stream, field_70);
    return 1;
}

int Class_0072e3d8::FUN_0045bf80(Class_0073d078 *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_70);
    return 1;
}

// A frame, unless the mesh hasn't that many
static __forceinline void show_frame(Class_0072e3d8 *object, int frame)
{
    int count = frames(object->field_14);
    if (count == 0)
        count = 1;
    if (frame < count)
        object->field_3c[2] = (BYTE)frame;
}

void Class_0072e3d8::FUN_0045bfc0()
{
    int first = field_10[19];
    show_frame(this, first);
    field_70 = field_10[20] - field_10[19];
    FUN_004778a0(1);
}

void Class_0072e3d8::FUN_0045c000()
{
    field_70 = field_10[22] - field_10[21];
    show_frame(this, field_10[21]);
}

int Class_0072e3d8::FUN_0045c030()
{
    if (field_70 > 0) {
        field_70--;
        show_frame(this, field_3c[2] + 1);
        return 1;
    }
    return 0;
}

void Class_0072e3d8::FUN_0045c070()
{
    field_70 = field_10[22] - field_10[21];
    show_frame(this, field_10[22]);
    FUN_004778a0(1);
}

void Class_0072e3d8::FUN_0045c0b0()
{
    field_70 = field_10[20] - field_10[19];
    show_frame(this, field_10[20]);
}

int Class_0072e3d8::FUN_0045c0e0()
{
    if (field_70 > 0) {
        field_70--;
        show_frame(this, field_3c[2] - 1);
        return 1;
    }
    return 0;
}

int Class_0072e3d8::FUN_0045c120()
{
    return FUN_005463a0_s33(0) != 0;
}

// --- 0x72eaac: 51 numbers ---------------------------------------------------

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
    for (int i = 0; i < 51; i++)
        read_value(stream, field_4.field_0[i]);
    return 1;
}

int Class_0072eaac::FUN_0045c230(Class_0073d078 *stream)
{
    for (int i = 0; i < 51; i++) {
        write_value(stream, field_4.field_0[i]);
    }
    return 1;
}

void Class_0072eaac::FUN_0045c270(const Class_0072eaac *other)
{
    for (int i = 0; i < 51; i++)
        if (DAT_007452d0[field_4.field_0[i]] < DAT_007452d0[other->field_4.field_0[i]])
            field_4.field_0[i] = other->field_4.field_0[i];
}

void Class_0072eaac::FUN_0045c2b0(int value)
{
    for (int i = 0; i < 51; i++)
        field_4.field_0[i] = value;
}

// --- 0x72eabc: for a number of ticks ----------------------------------------

Class_0072eabc *Class_0072eabc::FUN_0045c2d0()
{
    FUN_00546520();
    set_vftable(this, &vftable);
    field_70 = 0;
    field_74 = 0;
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
    read_value(stream, field_70);
    read_value(stream, field_74);
    return 1;
}

int Class_0072eabc::FUN_0045c3a0(Class_0073d078 *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    write_value(stream, field_70);
    write_value(stream, field_74);
    return 1;
}

int Class_0072eabc::FUN_0045c400(int a)
{
    if (field_70 > 0 && --field_70 == 0) {
        FUN_00476a20(0);
        return 0;
    }
    return 1;
}

int Class_0072eabc::FUN_0045c430(int ticks)
{
    field_70 = ticks;
    field_74 = ticks;
    return 1;
}

// --- 0x72efe0 ---------------------------------------------------------------

Class_0072efe0 *Class_0072efe0::FUN_0045c450()
{
    FUN_0045c2d0();
    clear(field_78);
    set_vftable(this, &vftable);
    field_74 = 2;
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
    if (!field_78.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

int Class_0072efe0::FUN_0045c500(Class_0073d078 *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    if (!field_78.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

void Class_0072efe0::FUN_0045c540(Type_004127b0 *position)
{
    position->field_0 = field_78.field_0;
    position->field_2 = field_78.field_2;
    position->field_4 = field_78.field_4;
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
    field_78 = 0;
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
        field_78 = -1;
    return 1;
}

static __forceinline BYTE *marks(unsigned x, unsigned y)
{
    return &DAT_008080a0[y][x];
}

static __forceinline void mark(Class_00730aec *object)
{
    DWORD flags = object->field_10[22];
    if (flags & 0x10) {
        BYTE *cell = marks(object->field_28.field_0 >> 8, object->field_28.field_2 >> 8);
        *cell |= (BYTE)(1 << (object->field_28.field_4 >> 13));
    } else if (flags & 0x20) {
        BYTE *cell = marks(object->field_28.field_0 >> 8, object->field_28.field_2 >> 8);
        *cell |= 4;
    }
}

void Class_0072f9b0::FUN_0045ebd0()
{
    mark(this);
}

int Class_0072f9b0::FUN_0045ec30(Class_0073d078 *stream)
{
    if (!FUN_0045c350(stream))
        return 0;
    read_value(stream, field_78);
    return 1;
}

int Class_0072f9b0::FUN_0045ec70(Class_0073d078 *stream)
{
    if (!FUN_0045c3a0(stream))
        return 0;
    write_value(stream, field_78);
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
    if ((DAT_008080a0[position->field_2 >> 8][position->field_0 >> 8]
         & (1 << (position->field_4 >> 13)))
        && once)
        return 0;
    return 1;
}

extern "C" int __stdcall FUN_0045f550(const Type_004127b0 *position)
{
    return DAT_008080a0[position->field_2 >> 8][position->field_0 >> 8]
           & (1 << (position->field_4 >> 13));
}

// --- 0x72fed8 ---------------------------------------------------------------

Class_0072fed8 *Class_0072fed8::FUN_0045f5a0()
{
    FUN_0045eaf0();
    field_7c = 0;
    clear(field_80);
    set_vftable(this, &vftable);
    return this;
}

Class_0072fed8 *Class_0072fed8::FUN_0045f5d0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_7c);
    FUN_0045eb40();
    if (flags & 1)
        FUN_004602f0(this);
    return this;
}

void Class_0072fed8::FUN_0045f7e0()
{
    clear(field_7c, DAT_0072fed4);
    Class_00730aec::FUN_004a7da0();
}

// --- 0x730438 ---------------------------------------------------------------

Class_00730438 *Class_00730438::FUN_004620e0()
{
    FUN_0045c2d0();
    field_90 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_00730438 *Class_00730438::FUN_00462100(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_90);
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
    read_value(stream, field_78);
    read_value(stream, field_7c);
    read_value(stream, field_80);
    read_value(stream, field_84);
    read_value(stream, field_88);
    read_value(stream, field_8c);
    let_go(field_90);
    field_90 = 0;
    stream->FUN_006ef240(&field_90);
    return 1;
}

void Class_00730438::FUN_004623b0()
{
    clear(field_90, DAT_00730434);
    Class_00730aec::FUN_004a7da0();
}

// --- 0x73a350: between two others ------------------------------------------

Class_0073a350 *Class_0073a350::FUN_0055b000()
{
    FUN_0045c450();
    field_80 = 0;
    field_84 = 0;
    field_70 = field_74 = 10;
    set_vftable(this, &vftable);
    return this;
}

Class_0073a350 *Class_0073a350::FUN_0055b030(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_84);
    let_go(field_80);
    FUN_0045c4b0();
    if (flags & 1)
        FUN_00460ed0(this);
    return this;
}

int Class_0073a350::FUN_0055b0c0(Class_0073d078 *stream)
{
    if (!FUN_0045c4c0(stream))
        return 0;
    clear(field_80, 0);
    stream->FUN_006ef240((Class_0073d150 **)&field_80);
    clear(field_84, 0);
    stream->FUN_006ef240((Class_0073d150 **)&field_84);
    return 1;
}

int Class_0073a350::FUN_0055b170(Class_0073d078 *stream)
{
    if (!FUN_0045c500(stream))
        return 0;
    stream->FUN_006ef0b0(field_80);
    stream->FUN_006ef0b0(field_84);
    return 1;
}

int Class_0073a350::FUN_0055b1c0(int)
{
    if (field_70-- <= 0)
        field_70 = field_74;
    return 1;
}

void Class_0073a350::FUN_0055b3f0()
{
    if (field_4 & 2)
        FUN_00476a20(0);
}

int Class_0073a350::FUN_0055b400(WORD bits)
{
    return field_80->FUN_0054b6c0(bits) && field_84->FUN_0054b6c0(bits);
}
