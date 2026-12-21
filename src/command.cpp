// The commands (Class_0072dd94, src/command.h): made, copied, read, written
// and let go of; and what the game knows of each type of command, a sorted
// array (DAT_0075e3b0) that 0x456050 fills.
#include <windows.h>
#include <string.h>
#include "command.h"
#include "array.h"
#include "stream.h"
#include "save.h"
#include "collection.h"

// An entry of the parameters by its id: read by its name, and written
extern "C" void __stdcall FUN_00476ea0(Class_0073d078 *stream, int *id);
extern "C" void __stdcall FUN_00476f40(Class_0073d078 *stream, int id);

// A command's room given back to its pool (src/pool.cpp)
extern "C" void __stdcall FUN_004615e0(void *object);

// The null reference, in .rdata
extern "C" Class_0073d150 *const DAT_0072dd90;

// --- the commands -----------------------------------------------------------

Class_0072dd94 *Class_0072dd94::FUN_00455a60()
{
    FUN_006ffbe0();
    start(field_24, 0);
    set_vftable(this, &vftable);
    field_c = 2;
    field_10[2] = 0;
    field_10[1] = 0;
    field_10[0] = 0;
    field_10[5] = 0;
    field_10[4] = 0;
    field_10[3] = 0;
    field_18 = 0;
    field_1c = -1;
    field_20 = -1;
    clear(field_24, DAT_0072dd90);
    return this;
}

Class_0072dd94 *Class_0072dd94::FUN_00455af0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_24);
    FUN_0054f920();
    if (flags & 1)
        FUN_004615e0(this);
    return this;
}

Class_0072dd94 *Class_0072dd94::FUN_00455b50(WORD type)
{
    FUN_006ffbe0();
    start(field_24, 0);
    set_vftable(this, &vftable);
    field_c = type;
    field_10[2] = 0;
    field_10[1] = 0;
    field_10[0] = 0;
    field_10[5] = 0;
    field_10[4] = 0;
    field_10[3] = 0;
    field_18 = 0;
    field_1c = -1;
    field_20 = -1;
    clear(field_24, DAT_0072dd90);
    return this;
}

Class_0072dd94 *Class_0072dd94::FUN_00455be0(const Class_0072dd94 *from)
{
    FUN_006ffbe0();
    start(field_24, 0);
    set_vftable(this, &vftable);
    field_c = from->field_c;
    field_10[0] = from->field_10[0];
    field_10[1] = from->field_10[1];
    field_10[2] = from->field_10[2];
    field_10[3] = from->field_10[3];
    field_10[4] = from->field_10[4];
    field_10[5] = from->field_10[5];
    field_18 = from->field_18;
    field_1c = from->field_1c;
    field_20 = from->field_20;
    hold(field_24, from->field_24);
    return this;
}

// A command of type 0x123 is written with its parameters as they are, the
// others field by field
int Class_0072dd94::FUN_00455c80(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc00(stream))
        return 0;
    stream->FUN_006f4590(&field_c, 2);
    if (field_c == 0x123) {
        stream->FUN_006f4590(field_10, 0x10);
    } else {
        stream->FUN_006f4590(&field_10[0], 1);
        stream->FUN_006f4590(&field_10[1], 1);
        stream->FUN_006f4590(&field_10[2], 1);
        stream->FUN_006f4590(&field_10[3], 1);
        stream->FUN_006f4590(&field_10[4], 1);
        stream->FUN_006f4590(&field_10[5], 1);
        stream->FUN_006f4590(&field_18, 4);
        FUN_00476ea0(stream, &field_1c);
        FUN_00476ea0(stream, &field_20);
    }
    let_go(field_24);
    field_24 = 0;
    stream->FUN_006ef240(&field_24);
    return 1;
}

int Class_0072dd94::FUN_00455da0(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc40(stream))
        return 0;
    write(stream, field_c);
    if (field_c == 0x123) {
        stream->FUN_006f4990(field_10, 0x10);
    } else {
        write(stream, field_10[0]);
        write(stream, field_10[1]);
        write(stream, field_10[2]);
        write(stream, field_10[3]);
        write(stream, field_10[4]);
        write(stream, field_10[5]);
        write(stream, field_18);
        FUN_00476f40(stream, field_1c);
        FUN_00476f40(stream, field_20);
    }
    stream->FUN_006ef0b0(field_24);
    return 1;
}

// --- the types' table -------------------------------------------------------

// The table: by type, the element for each (0x456050 fills it)
extern "C" Class_0072ddb0 DAT_0075e3b0;
extern "C" BYTE DAT_0075e3a8;           // bit 0: it's been destroyed

// The C runtime's atexit
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());

extern "C" void __stdcall FUN_005f0340(Type_004589d0 *elements, int count); // DestructElements:
                                                                            // nothing
extern "C" void __stdcall FUN_00458f60(Class_0073d078 *stream, Class_0072ddb0 *array);
extern "C" Class_0073d078 *__stdcall FUN_00458f90(Class_0073d078 *stream, Type_004589d0 *element);
extern "C" void __stdcall FUN_00459000(Class_0073d078 *stream, Class_0072ddb0 *array, int index);
extern "C" Class_0073d078 *__stdcall FUN_00459020(Class_0073d078 *stream,
                                                  const Type_004589d0 *element);
extern "C" int __stdcall FUN_00458c40(const Type_004589d0 *a, const Type_004589d0 *b);

struct Class_0072ddc0 { static const Vftable vftable; };
struct Class_0072ddd0 { static const Vftable vftable; };
struct Class_0072dde0 { static const Vftable vftable; };
struct Class_0072ddf0 { static const Vftable vftable; };

int Class_0072ddb0::FUN_00455ec0(int type)
{
    int low = 0;
    int high = FUN_00536cf0();
    while (low < high) {
        int middle = (high + low) / 2;
        if (FUN_00458ea0(middle)->field_0 < type)
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= FUN_00536cf0())
        return -1;
    return type < FUN_00458ea0(low)->field_0 ? -1 : low;
}

extern "C" void __stdcall FUN_00455f50(Class_0072ddb0 *array, const Type_004589d0 *element)
{
    array->FUN_00458f00(element);
}

extern "C" void FUN_00455fa0()
{
    if (!(DAT_0075e3a8 & 1)) {
        DAT_0075e3a8 |= 1;
        DAT_0075e3b0.FUN_00455fc0();
    }
}

extern "C" void FUN_00455f90()
{
    FUN_0071e4c5(FUN_00455fa0);
}

Class_0072ddb0 *Class_0072ddb0::FUN_00455fd0()
{
    FUN_00458b00();
    set_vftable(this, &vftable);
    return this;
}

Class_0072ddb0 *Class_0072ddb0::FUN_00456000(unsigned flags)
{
    FUN_00455fc0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Type_004589d0 *Type_004589d0::FUN_004589d0()
{
    field_0 = 0;
    field_4 = 0;
    field_5 = 3;
    field_6 = 4;
    field_8 = 0;
    field_c = 0;
    return this;
}

int Type_004589d0::FUN_004589f0(const Type_004589d0 *other) const
{
    return field_0 < other->field_0;
}

Type_004589d0 *Type_004589d0::FUN_00458a10(const Type_004589d0 *from)
{
    field_0 = from->field_0;
    field_4 = from->field_4;
    field_5 = from->field_5;
    field_6 = from->field_6;
    field_8 = from->field_8;
    field_c = from->field_c;
    return this;
}

void Type_004589d0::FUN_00458a40()
{
    field_0 = 0;
    field_4 = 0;
    field_5 = 3;
    field_6 = 4;
    field_8 = 0;
    field_c = 0;
}

// What's known of a type, or 0
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type)
{
    int index = DAT_0075e3b0.FUN_00455ec0(type);
    if (index == -1)
        return 0;
    return DAT_0075e3b0.FUN_00458ea0(index);
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458b00()
{
    FUN_00458c60(FUN_00458c40);
    set_vftable(this, &Class_0072ddc0::vftable);
    return this;
}

int Class_0072ddb0::FUN_00458b20(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    stream->FUN_00458b80(count)->FUN_00458b80(grow);
    FUN_00458d30(0, grow, 1);
    for (int i = 0; i < count; i++)
        FUN_00458f60(stream, this);
    return 1;
}

int Class_0072ddb0::FUN_00458ba0(Class_0073d078 *stream)
{
    stream->FUN_00458bf0(FUN_00536cf0())->FUN_00458bf0(field_10);
    for (int i = 0; i < FUN_00536cf0(); i++)
        FUN_00459000(stream, this, i);
    return 1;
}

Class_0073d078 *Class_0073d078::FUN_00458b80(int &value)
{
    FUN_006f4590(&value, 4);
    return this;
}

Class_0073d078 *Class_0073d078::FUN_00458bf0(int value)
{
    FUN_006f4990(&value, 4);
    return this;
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458c10(unsigned flags)
{
    FUN_00455ff0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" int __stdcall FUN_00458c40(const Type_004589d0 *a, const Type_004589d0 *b)
{
    return a->FUN_004589f0(b);
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458c60(int (__stdcall *less)(const Type_004589d0 *a,
                                                                   const Type_004589d0 *b))
{
    FUN_00458cb0();
    set_vftable(this, &Class_0072ddd0::vftable);
    field_14 = less;
    return this;
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458c80(unsigned flags)
{
    FUN_00456030();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458cb0()
{
    FUN_00458d00();
    set_vftable(this, &Class_0072dde0::vftable);
    return this;
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458cd0(unsigned flags)
{
    FUN_00456040();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458d00()
{
    FUN_00458d20();
    set_vftable(this, &Class_0072ddf0::vftable);
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    return this;
}

Class_0072ddb0 *Class_0072ddb0::FUN_00458d20()
{
    set_vftable(this, &Class_0072b394::vftable);
    return this;
}

// The elements' construction (MFC's ConstructElements)
extern "C" Type_004589d0 *__stdcall FUN_00459210(unsigned size, Type_004589d0 *place)
{
    return place;
}

extern "C" void __stdcall FUN_004591c0(Type_004589d0 *elements, int count)
{
    memset(elements, 0, count * sizeof(Type_004589d0));
    for (; count--; elements++) {
        Type_004589d0 *element = FUN_00459210(sizeof(Type_004589d0), elements);
        if (element)
            element->FUN_004589d0();
    }
}

void Class_0072ddb0::FUN_00458d30(int size, int grow, int a)
{
    if (grow != -1)
        field_10 = grow;
    if (size == 0 && a) {
        if (field_4) {
            FUN_005f0340(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_8 = field_c = 0;
    } else if (!field_4) {
        field_4 = (Type_004589d0 *)FUN_006f32e0(size * sizeof(Type_004589d0));
        FUN_004591c0(field_4, size);
        field_8 = field_c = size;
    } else if (size <= field_c) {
        if (size > field_8)
            FUN_004591c0(&field_4[field_8], size - field_8);
        else if (field_8 > size)
            FUN_005f0340(&field_4[size], field_8 - size);
        field_8 = size;
    } else {
        int step = field_10;
        if (step == 0) {
            step = field_8 / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < field_c + step ? field_c + step : size;
        Type_004589d0 *data = (Type_004589d0 *)FUN_006f32e0(room * sizeof(Type_004589d0));
        memcpy(data, field_4, field_8 * sizeof(Type_004589d0));
        FUN_004591c0(&data[field_8], size - field_8);
        FUN_0071e2bc(field_4);
        field_4 = data;
        field_8 = size;
        field_c = room;
    }
}

void Class_0072ddb0::FUN_00458e90()
{
    FUN_00458d30(0, -1, 1);
}

Type_004589d0 *Class_0072ddb0::FUN_00458ea0(int index)
{
    return &field_4[index];
}

void Class_0072ddb0::FUN_00458ec0()
{
    set_vftable(this, &Class_0072ddf0::vftable);
    if (field_4) {
        FUN_005f0340(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    FUN_00431d00();
}

int Class_0072ddb0::FUN_00458f00(const Type_004589d0 *element)
{
    int low = 0;
    int high = FUN_00536cf0();
    while (low < high) {
        int middle = (high + low) / 2;
        if (field_14(FUN_00458ea0(middle), element))
            low = middle + 1;
        else
            high = middle;
    }
    FUN_00459110(low, element, 1);
    return low;
}

extern "C" void __stdcall FUN_00458f60(Class_0073d078 *stream, Class_0072ddb0 *array)
{
    Type_004589d0 element;
    element.FUN_004589d0();
    FUN_00458f90(stream, &element);
    array->FUN_004590f0(&element);
}

extern "C" Class_0073d078 *__stdcall FUN_00458f90(Class_0073d078 *stream, Type_004589d0 *element)
{
    stream->FUN_006f4590(&element->field_0, 4);
    stream->FUN_006f4590(&element->field_4, 1);
    stream->FUN_006f4590(&element->field_5, 1);
    stream->FUN_006f4590(&element->field_6, 1);
    stream->FUN_006f4590(&element->field_8, 4);
    stream->FUN_006f4590(&element->field_c, 1);
    return stream;
}

extern "C" void __stdcall FUN_00459000(Class_0073d078 *stream, Class_0072ddb0 *array, int index)
{
    FUN_00459020(stream, array->FUN_00458ea0(index));
}

extern "C" Class_0073d078 *__stdcall FUN_00459020(Class_0073d078 *stream,
                                                  const Type_004589d0 *element)
{
    write(stream, element->field_0);
    write(stream, element->field_4);
    write(stream, element->field_5);
    write(stream, element->field_6);
    write(stream, element->field_8);
    write(stream, element->field_c);
    return stream;
}

Class_0072ddb0 *Class_0072ddb0::FUN_004590c0(unsigned flags)
{
    FUN_00458ec0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072ddb0::FUN_004590f0(const Type_004589d0 *element)
{
    int index = field_8;
    FUN_00459220(index, element);
    return index;
}

void Class_0072ddb0::FUN_00459110(int index, const Type_004589d0 *element, int count)
{
    if (index >= field_8) {
        FUN_00458d30(index + count, -1, 1);
    } else {
        int old_size = field_8;
        FUN_00458d30(field_8 + count, -1, 1);
        FUN_005f0340(&field_4[old_size], count);
        FUN_0071eb10(&field_4[index + count], &field_4[index],
                     (old_size - index) * sizeof(Type_004589d0));
        FUN_004591c0(&field_4[index], count);
    }
    while (count--)
        field_4[index++].FUN_00458a10(element);
}

void Class_0072ddb0::FUN_00459220(int index, const Type_004589d0 *element)
{
    if (index >= field_8)
        FUN_00458d30(index + 1, -1, 1);
    field_4[index].FUN_00458a10(element);
}

// --- the keys ---------------------------------------------------------------

// The keys by their characters: DAT_00742054 has each scan code's character,
// 0x458a90 makes the other way round, 0xff where there's none
extern "C" const WORD DAT_00742054[0x127];
extern "C" WORD DAT_0075e91c[0x127];

extern "C" void FUN_00458a90()
{
    for (int i = 0; i < 0x127; i++)
        DAT_0075e91c[i] = 0xff;
    for (int code = 0; code < 0x127; code++)
        if (DAT_00742054[code])
            DAT_0075e91c[DAT_00742054[code]] = code;
}

// The commands a key can be given, and each one's place among them by its
// number
struct Type_007422a8 {
    int field_0;                        // its number
    DWORD field_4;                      // bits; 3: whatever else is held down
    const char *field_8;                // its name's key in the language table
    int field_c;                        // the keys it has at first
    int field_10;
};
extern "C" const Type_007422a8 DAT_007422a8[170];
extern "C" int DAT_0075e3c8[0x155];

extern "C" void FUN_00458ad0()
{
    for (int i = 0; i < 0x155; i++)
        DAT_0075e3c8[i] = -1;
    int place = 0;
    for (const Type_007422a8 *entry = DAT_007422a8; entry < &DAT_007422a8[170]; entry++, place++)
        DAT_0075e3c8[entry->field_0] = place;
}

// Whether a code is one of the 14 of DAT_00742ff0
extern "C" const int DAT_00742ff0[14];

extern "C" int __stdcall FUN_00459260(int code)
{
    for (const int *key = DAT_00742ff0; key < &DAT_00742ff0[14]; key++)
        if (*key == code)
            return 1;
    return 0;
}

// The first of the six keys of DAT_00743028 that's down, or 0
extern "C" const int DAT_00743028[6];
extern "C" BYTE DAT_00a3d420[];         // the keyboard's state (DirectInput's: 0x80 down)

extern "C" int FUN_00459290()
{
    int i = 0;
    for (const int *key = DAT_00743028; key < &DAT_00743028[6]; key++, i++)
        if (DAT_00a3d420[*key] & 0x80)
            return DAT_00743028[i];
    return 0;
}

// What a code has in DAT_00743040, sorted by it, or 0
struct Type_00743040 {
    int field_0;
    int field_4;
};
extern "C" const Type_00743040 DAT_00743040[120];

extern "C" int __stdcall FUN_004592c0(int code)
{
    int low = 0;
    int high = 120;
    while (low < high) {
        int middle = (high + low) / 2;
        if (DAT_00743040[middle].field_0 < code)
            low = middle + 1;
        else
            high = middle;
    }
    if ((unsigned)low >= 120)
        return 0;
    return code < DAT_00743040[low].field_0 ? 0 : DAT_00743040[low].field_4;
}

// The keys given now, by the commands' places: 0x459320 gives the second of a
// command's two, or -1 unless it has both
struct Type_0075eb6c {
    int field_0;
    int field_4;
    int field_8;
};
extern "C" Type_0075eb6c DAT_0075eb6c[170];

extern "C" int __stdcall FUN_00459320(int command)
{
    int index = DAT_0075e3c8[command];
    if (index == -1 || !DAT_0075eb6c[index].field_4 || !DAT_0075eb6c[index].field_8)
        return -1;
    return DAT_0075eb6c[index].field_8;
}

extern "C" WORD DAT_0075f368[3];        // a position (0x45bd60 reads it)

extern "C" void FUN_00459360()
{
    DAT_0075f368[0] = 0;
    DAT_0075f368[1] = 0;
    DAT_0075f368[2] = 0;
}
