// The parameter database read from its .par file and written back
// (docs/FORMATS.md, "Parameters"; src/params.h): the entries, the groups
// and the items, their arrays, the map of the entries' names, and the
// static objects that register the schema.
#include <windows.h>
#include <string.h>
#include "production.h"
#include "params.h"
#include "player.h"
#include "setsize.h"
#include "names.h"
#include "window.h"

// The arrays while they're given back: only the vtables their destructors
// store
class Class_00732d14 {
public:
    static const Vftable vftable;
};
class Class_00732d24 {
public:
    static const Vftable vftable;
};

// What an item's cost and time are divided by
extern "C" int DAT_00748e98;
extern "C" int DAT_00748e9c;

const int PAR_MAGIC = 0x524150;         // "PAR"
const int PAR_VERSION = 0x99;

// A text read, into memory of its own: its length, then its characters.
// None for an empty one.
static __forceinline void read_text(Class_0073d078 *stream, char *&text)
{
    int length = 0;
    read(stream, length);
    if (length) {
        text = (char *)FUN_006f32e0(length + 1);
        if (!stream->FUN_006f4590(text, length)->good())
            FUN_0071e2bc(text);         // and yet the 0 is written below
        text[length] = 0;
    }
}

// The same into an entry's value
#ifdef ADDRESS_HANDLES
static void read_value_text(Class_0073d078 *stream, Type_00550230 &value)
{
    char *text = 0;
    read_text(stream, text);
    value.text = text;
}
#else
#define read_value_text(stream, value) read_text(stream, (char *&)(value).text)
#endif

// A text copied into memory of its own
static __forceinline void copy_text(char *&to, const char *const &from)
{
    if (to)
        FUN_0071e2bc(to);
    to = 0;
    if (from) {
        to = (char *)FUN_006f32e0(strlen(from) + 1);
        strcpy(to, from);
    }
}

// --- an entry ---------------------------------------------------------------

Class_00738318 *Class_00738318::FUN_00550180()
{
    set_vftable(this, &vftable);
    field_10 = 0;
    field_14 = 0;
    field_18 = 0;
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    return this;
}

void Class_00738318::FUN_005501a0()
{
    set_vftable(this, &vftable);
    if (field_4)
        FUN_0071e2bc(field_4);
    if (field_c)
        FUN_0071e2bc(field_c);
    for (int i = 0; i < field_10; i++)
        if (field_14[i] != 0xff && field_14[i] && field_18[i].text)
            FUN_0071e2bc((char *)field_18[i].text);
    if (field_14)
        FUN_0071e2bc(field_14);
    if (field_18)
        FUN_0071e2bc(field_18);
    set_vftable(this, &Class_0072b394::vftable);
}

int Class_00738318::FUN_00550230(Class_0073d078 *stream)
{
    int i;
    read_text(stream, field_4);
    read(stream, field_8);
    if (field_8 > 0) {
        field_c = (unsigned *)FUN_006f32e0(field_8 * sizeof *field_c);
        for (i = 0; i < field_8; i++)
            read(stream, field_c[i]);
    }
    read(stream, field_10);
    field_14 = (BYTE *)FUN_006f32e0(field_10);
    for (i = 0; i < field_10; i++)
        read(stream, field_14[i]);
    field_18 = (Type_00550230 *)FUN_006f32e0(field_10 * sizeof *field_18);
    for (i = 0; i < field_10; i++) {
        if (field_14[i]) {
            field_18[i].word = 0;
            read_value_text(stream, field_18[i]);
        } else
            read(stream, field_18[i].word);
    }
    return 1;
}

int Class_00738318::FUN_00550400(Class_0073d078 *stream)
{
    int i;
    write_text(stream, field_4);
    write(stream, field_8);
    if (field_8 > 0)
        for (i = 0; i < field_8; i++)
            write(stream, field_c[i]);
    write(stream, field_10);
    for (i = 0; i < field_10; i++) {
        BYTE kind = field_14[i];
        stream->FUN_006f4990(&kind, sizeof kind);
    }
    for (i = 0; i < field_10; i++) {
        if (field_14[i])
            write_text(stream, field_18[i].text);
        else
            write(stream, field_18[i].word);
    }
    return 1;
}

Class_00738318 *Class_00738318::FUN_00550590(const Class_00738318 *other)
{
    int i;
    copy_text(field_4, other->field_4);
    field_8 = other->field_8;
    if (field_c)
        FUN_0071e2bc(field_c);
    field_c = 0;
    if (field_8 > 0) {
        field_c = (unsigned *)FUN_006f32e0(field_8 * sizeof *field_c);
        for (i = 0; i < field_8; i++)
            field_c[i] = other->field_c[i];
    }
    if (field_18 && field_14)
        for (i = 0; i < field_10; i++)
            if (field_14[i] && field_18[i].text)
                FUN_0071e2bc((char *)field_18[i].text);
    field_10 = other->field_10;
    if (field_14)
        FUN_0071e2bc(field_14);
    field_14 = 0;
    if (field_10 > 0) {
        field_14 = (BYTE *)FUN_006f32e0(field_10);
        for (i = 0; i < field_10; i++)
            field_14[i] = other->field_14[i];
    }
    if (field_18)
        FUN_0071e2bc(field_18);
    field_18 = 0;
    if (field_10 > 0) {
        field_18 = (Type_00550230 *)FUN_006f32e0(field_10 * sizeof *field_18);
        for (i = 0; i < field_10; i++) {
            if (field_14[i] && other->field_18[i].text) {
                field_18[i].text = (char *)FUN_006f32e0(strlen(other->field_18[i].text) + 1);
                strcpy((char *)field_18[i].text, other->field_18[i].text);
            } else
                field_18[i] = other->field_18[i];
        }
    }
    return this;
}

// --- a group ----------------------------------------------------------------

// Entries made, count of them, as the compiler's new[] does: their number
// goes ahead of them, for the deleting destructor (its flag 2)
static __forceinline Class_00738318 *new_entries(int count)
{
    int *block = (int *)FUN_006f32e0(count * sizeof(Class_00738318) + sizeof(int));
    if (!block)
        return 0;
    *block = count;
    Class_00738318 *entries = (Class_00738318 *)(block + 1);
    Class_00738318 *entry = entries;
    for (int i = count - 1; i >= 0; i--)
        (entry++)->FUN_00550180();
    return entries;
}

Class_00730f78 *Class_00730f78::FUN_0047ae80()
{
    set_vftable(this, &vftable);
    field_c = 0;
    field_10 = 0;
    return this;
}

void Class_00730f78::FUN_0047aee0()
{
    set_vftable(this, &vftable);
    if (field_10)
        field_10->FUN_0047afe0(3);
    set_vftable(this, &Class_0072b394::vftable);
}

int Class_00730f78::FUN_0047af00(Class_0073d078 *stream)
{
    read(stream, field_4);
    read(stream, field_8);
    read(stream, field_c);
    field_10 = new_entries(field_c);
    for (int i = 0; i < field_c; i++)
        if (!field_10[i].FUN_00550230(stream))
            stream->field_8 = STATUS_MISUSE;
    return 1;
}

int Class_00730f78::FUN_0047b050(Class_0073d078 *stream)
{
    write(stream, field_4);
    write(stream, field_8);
    write(stream, field_c);
    for (int i = 0; i < field_c; i++) {
        Class_00738318 *entry = &field_10[i];
        if (!entry->FUN_00550400(stream))
            stream->field_8 = STATUS_MISUSE;
    }
    return 1;
}

Class_00730f78 *Class_00730f78::FUN_0047b0f0(const Class_00730f78 *other)
{
    field_4 = other->field_4;
    field_8 = other->field_8;
    field_c = other->field_c;
    if (field_10)
        field_10->FUN_0047afe0(3);
    field_10 = 0;
    if (field_c > 0) {
        field_10 = new_entries(field_c);
        for (int i = 0; i < field_c; i++)
            field_10[i].FUN_00550590(&other->field_10[i]);
    }
    return this;
}

int Class_00730f78::FUN_0047b1b0(int id)
{
    const Type_00550230 *values = field_10[id & 0xffff].field_18;
    if ((values[0].word & 0xc00101) == 0xc00101) {
        switch (values[38].word >> 3 & 7) {
        case 0:
        case 1:
            return 1;
        case 2:
            return 2;
        case 3:
        case 4:
        case 5:
            return 3;
        }
    }
    return 1;
}

// --- an item ----------------------------------------------------------------

Class_00735bb0 *Class_00735bb0::FUN_00531820()
{
    set_vftable(this, &vftable);
    field_1c = 0;
    field_20 = 0;
    field_28 = 0;
    field_30 = 0;
    field_34 = 0;
    return this;
}

void Class_00735bb0::FUN_005318b0()
{
    set_vftable(this, &vftable);
    if (field_1c)
        FUN_0071e2bc(field_1c);
    if (field_20)
        FUN_0071e2bc(field_20);
    if (field_28)
        FUN_0071e2bc(field_28);
    if (field_34)
        FUN_0071e2bc(field_34);
    set_vftable(this, &Class_0072b394::vftable);
}

Class_00735bb0 *Class_00735bb0::FUN_00531840(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_1c)
        FUN_0071e2bc(field_1c);
    if (field_20)
        FUN_0071e2bc(field_20);
    if (field_28)
        FUN_0071e2bc(field_28);
    if (field_34)
        FUN_0071e2bc(field_34);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00735bb0::FUN_00531910(Class_0073d078 *stream)
{
    read(stream, field_4);
    read(stream, field_8);
    read(stream, field_c);
    read(stream, field_10);
    read(stream, field_14);
    read(stream, field_18);
    read_text(stream, field_1c);
    read_text(stream, field_20);
    read(stream, field_24);
    read_text(stream, field_28);
    read(stream, field_2c);
    read(stream, field_30);
    if (field_30 > 0) {
        field_34 = (int *)FUN_006f32e0(field_30 * sizeof *field_34);
        for (int i = 0; i < field_30; i++)
            read(stream, field_34[i]);
    }
    return 1;
}

int Class_00735bb0::FUN_00531b00(Class_0073d078 *stream)
{
    write(stream, field_4);
    write(stream, field_8);
    write(stream, field_c);
    write(stream, field_10);
    write(stream, field_14);
    write(stream, field_18);
    write_text(stream, field_1c);
    write_text(stream, field_20);
    write(stream, field_24);
    write_text(stream, field_28);
    write(stream, field_2c);
    write(stream, field_30);
    if (field_30 > 0)
        for (int i = 0; i < field_30; i++)
            write(stream, field_34[i]);
    return 1;
}

// copy_text of a member, which VC6 knows the other members aren't
#define COPY_TEXT(field) \
    if (field) \
        FUN_0071e2bc(field); \
    field = 0; \
    if (other->field) { \
        field = (char *)FUN_006f32e0(strlen(other->field) + 1); \
        strcpy(field, other->field); \
    }

Class_00735bb0 *Class_00735bb0::FUN_00531d10(const Class_00735bb0 *other)
{
    field_4 = other->field_4;
    field_8 = other->field_8;
    field_c = other->field_c;
    field_10 = other->field_10;
    field_14 = other->field_14;
    field_18 = other->field_18;
    COPY_TEXT(field_1c);
    COPY_TEXT(field_20);
    field_24 = other->field_24;
    COPY_TEXT(field_28);
    field_2c = other->field_2c;
    field_30 = other->field_30;
    if (field_34)
        FUN_0071e2bc(field_34);
    field_34 = 0;
    if (field_30 > 0) {
        field_34 = (int *)FUN_006f32e0(field_30 * sizeof *field_34);
        for (int i = 0; i < field_30; i++)
            field_34[i] = other->field_34[i];
    }
    return this;
}

// How many levels are loaded
static __forceinline int levels()
{
    int count = 0;
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            count++;
    return count;
}

int Class_00735bb0::FUN_00531eb0()
{
    if (levels() > 1)
        return field_c / DAT_00748e9c;
    return field_10 / DAT_00748e9c;
}

int Class_00735bb0::FUN_00531ef0()
{
    if (levels() > 1)
        return field_14;
    return field_18;
}

int Class_00735bb0::FUN_00531f20()
{
    if (levels() > 1)
        return field_14 * 1200 / DAT_00748e98;
    return field_18 * 1200 / DAT_00748e98;
}

// --- the arrays -------------------------------------------------------------

// The groups' and the items' elements made and given back
static __forceinline void construct_elements(Class_00730f78 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_0047ae80();
}
static __forceinline void destruct_elements(Class_00730f78 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0047aea0(0);
}
static __forceinline void construct_elements(Class_00735bb0 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_00531820();
}
static __forceinline void destruct_elements(Class_00735bb0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00531840(0);
}

// The schema's, plain words: MFC's loop of constructors is there, empty
template <class T>
static __forceinline void construct_words(T *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count--; elements++)
        ;
}
static __forceinline void construct_elements(Type_004bcda0 *elements, int count)
{
    construct_words(elements, count);
}
static __forceinline void destruct_elements(Type_004bcda0 *, int)
{
}
static __forceinline void construct_elements(Type_004bd150 *elements, int count)
{
    construct_words(elements, count);
}
static __forceinline void destruct_elements(Type_004bd150 *, int)
{
}

// An array's elements given back, and their memory
template <class A>
static __forceinline void remove_all(A *array)
{
    if (array->field_4) {
        destruct_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
}

__forceinline void Class_00732d04::destruct()
{
    set_vftable(this, &Class_00732d14::vftable);
    remove_all(this);
    set_vftable(this, &Class_0072b394::vftable);
}

__forceinline void Class_00732cf4::destruct()
{
    set_vftable(this, &Class_00732d24::vftable);
    remove_all(this);
    set_vftable(this, &Class_0072b394::vftable);
}

int Class_00732d04::FUN_004ba7d0(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read(stream, count);
    read(stream, grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this);
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        Class_00730f78 group;
        Class_00730f78 *it = &group;
        group.FUN_0047ae80();
        if (!it->FUN_0047af00(stream))
            stream->field_8 = STATUS_MISUSE;
        int n = field_8;
        FUN_004baab0(n + 1, -1, 1);
        field_4[n].FUN_0047b0f0(&group);
        group.FUN_0047aee0();
    }
    return 1;
}

int Class_00732d04::FUN_004ba8c0(Class_0073d078 *stream)
{
    write(stream, field_8);
    write(stream, field_10);
    for (int i = 0; i < field_8; i++)
        if (!field_4[i].FUN_0047b050(stream))
            stream->field_8 = STATUS_MISUSE;
    return 1;
}

void Class_00732d04::FUN_004baab0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00732d04::FUN_004bacf0()
{
    destruct();
}

Class_00732d04 *Class_00732d04::FUN_004b9b20(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00732cf4::FUN_004ba940(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read(stream, count);
    read(stream, grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this);
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        Class_00735bb0 item;
        Class_00735bb0 *it = &item;
        item.FUN_00531820();
        if (!it->FUN_00531910(stream))
            stream->field_8 = STATUS_MISUSE;
        int n = field_8;
        FUN_004bad40(n + 1, -1, 1);
        field_4[n].FUN_00531d10(&item);
        item.FUN_005318b0();
    }
    return 1;
}

int Class_00732cf4::FUN_004baa30(Class_0073d078 *stream)
{
    write(stream, field_8);
    write(stream, field_10);
    for (int i = 0; i < field_8; i++)
        if (!field_4[i].FUN_00531b00(stream))
            stream->field_8 = STATUS_MISUSE;
    return 1;
}

void Class_00732cf4::FUN_004bad40(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00732cf4::FUN_004bafb0()
{
    destruct();
}

Class_00732cf4 *Class_00732cf4::FUN_004b9b90(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00732d38 *Class_00732d38::FUN_004bcd20(unsigned flags)
{
    set_vftable(this, &Class_00732d38::vftable);
    remove_all(this);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00732d48 *Class_00732d48::FUN_004bcd60(unsigned flags)
{
    set_vftable(this, &Class_00732d48::vftable);
    remove_all(this);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00732d38::FUN_004bd970(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// --- the database -----------------------------------------------------------

// An array's constructor, inline
template <class A>
static __forceinline void empty_array(A *array)
{
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
    set_vftable(array, &A::vftable);
}

__forceinline void Class_00732ce4::destruct()
{
    set_vftable(this, &vftable);
    if (field_4) {
        for (unsigned bucket = 0; bucket < field_8; bucket++)
            for (Type_004ba660 *entry = field_4[bucket]; entry; entry = entry->field_0)
                FUN_006ffd10(&entry->field_8, 1);
    }
    if (field_4)
        FUN_0071e2bc(field_4);
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14->FUN_006ffe50();
    field_14 = 0;
    set_vftable(this, &Class_0072b394::vftable);
}

Class_00732ce4 *Class_00732ce4::FUN_004bb000(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00732cd4 *Class_00732cd4::FUN_004b9930()
{
    empty_array(&field_4);
    empty_array(&field_18);
    field_2c.construct();
    set_vftable(&field_40, &Class_00732ce4::vftable);
    field_40.field_4 = 0;
    field_40.field_8 = 17;
    field_40.field_c = 0;
    field_40.field_10 = 0;
    field_40.field_14 = 0;
    field_40.field_18 = 10;
    set_vftable(this, &vftable);
    field_40.init_buckets(199);
    return this;
}

__forceinline void Class_00732cd4::destruct()
{
    set_vftable(this, &vftable);
    field_40.destruct();
    set_vftable(&field_2c, &Class_0072b690::vftable);
    if (field_2c.field_4) {
        FUN_006ffd10(field_2c.field_4, field_2c.field_8);
        FUN_0071e2bc(field_2c.field_4);
        field_2c.field_4 = 0;
    }
    set_vftable(&field_2c, &Class_0072b394::vftable);
    field_18.destruct();
    field_4.destruct();
    set_vftable(this, &Class_0072b394::vftable);
}

void Class_00732cd4::FUN_004b9c00()
{
    destruct();
}

Class_00732cd4 *Class_00732cd4::FUN_004b99d0(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" HINSTANCE DAT_00a6a104;      // the program's module, for its resources

extern "C" BOOL __stdcall FUN_004bd4e0(Class_00732cd4 *database);  // checked (src/params.cpp)

// The .par file, whose name is a resource string, read in the place of what's
// here and checked. Then where the special updates' group is, and the two
// groups its next two entries name.
int Class_00732cd4::FUN_004b9d40()
{
    Class_0073cfb0 stream;
    Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof *file);
    stream.FUN_006eee00(file ? file->FUN_006f55b0(0x1403) : 0);
    if (!stream.good()) {
        stream.FUN_006eeed0();
        return 0;
    }
    field_2c.FUN_004095a0(0, -1, 1);
    field_18.FUN_004bad40(0, -1, 1);
    field_4.FUN_004baab0(0, -1, 1);
    if (!this->FUN_004ba160(&stream)) {
        stream.FUN_006eeed0();
        return 0;
    }
    char text[256];
    unsigned length = LoadStringA(DAT_00a6a104, 0x1403, text, 255);
    Type_006fe590 name;
    name.make(text, length);
    field_2c.add(name.field_0->field_c);
    name.release();
    FUN_004ba3d0();
    FUN_004bd4e0(this);
    Type_004ba660 *entry = field_40.find("__SPECIAL_UPDATES_FIRST__");
    field_5c = entry ? entry->field_c : -1;
    field_60 = values((field_5c & 0xffff0000) + 1)[1].word;
    field_64 = values((field_5c & 0xffff0000) + 2)[1].word;
    stream.FUN_006eeed0();
    return 1;
}

// What the index holds for a file: its value and its id, or 0 and the null
// one
static __forceinline int value_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        if (entry.field_14)
            entry.field_14->FUN_00462c20();
        entry.field_c.release();
        return 0;
    }
    int value = entry.field_10;
    ((Type_006cde90 &)entry.field_14).FUN_006cde90();
    entry.field_c.release();
    return value;
}

static __forceinline const GUID &id_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        if (entry.field_14)
            entry.field_14->FUN_00462c20();
        entry.field_c.release();
        entry.field_c.field_0 = 0;
        return DAT_00730960;
    }
    const GUID &id = entry.field_14 ? entry.field_14->field_8 : DAT_00730960;
    if (entry.field_14)
        entry.field_14->less();
    entry.field_c.release();
    entry.field_c.field_0 = 0;
    return id;
}

// The two of a .par file loaded, for a saved game (0x466e10); whether it has
// a value
extern "C" int __stdcall FUN_004b9f90(const Type_006fe590 *file, GUID *id, int *value)
{
    Type_006fe590 name;
    *value = value_of(FUN_00462c40(&name, 0x1401, DAT_00759e7c, file->field_0->field_c)
                          ->field_0->field_c);
    name.release();
    *id = id_of(FUN_00462c40(&name, 0x1401, DAT_00759e7c, file->field_0->field_c)
                    ->field_0->field_c);
    name.release();
    return *value != 0;
}

// A file after the first is read into arrays of its own, whose elements
// are added
int Class_00732cd4::FUN_004ba160(Class_0073d078 *stream)
{
    int magic, version;
    Class_00732d04 groups;
    Class_00732cf4 items;
    Class_00732d04 *new_groups = &groups;
    Class_00732cf4 *new_items = &items;
    int i;
    empty_array(&groups);
    empty_array(&items);
    read(stream, magic);
    if (magic != PAR_MAGIC) {
        items.FUN_004bafb0();
        groups.FUN_004bacf0();
        return 0;
    }
    read(stream, version);
    if (field_4.field_8 == 0) {
        Class_00732d04 *own = &field_4;
        if (!own->FUN_004ba7d0(stream))
            stream->field_8 = STATUS_MISUSE;
    } else {
        if (!new_groups->FUN_004ba7d0(stream))
            stream->field_8 = STATUS_MISUSE;
        int old = field_4.field_8;
        field_4.FUN_004baab0(old + groups.field_8, -1, 1);
        Class_00730f78 *to = &field_4.field_4[old];
        const Class_00730f78 *from = groups.field_4;
        for (i = groups.field_8; i; i--)
            (to++)->FUN_0047b0f0(from++);
    }
    if (field_18.field_8 == 0) {
        Class_00732cf4 *own = &field_18;
        if (!own->FUN_004ba940(stream))
            stream->field_8 = STATUS_MISUSE;
    } else {
        if (!new_items->FUN_004ba940(stream))
            stream->field_8 = STATUS_MISUSE;
        int old = field_18.field_8;
        field_18.FUN_004bad40(old + items.field_8, -1, 1);
        Class_00735bb0 *to = &field_18.field_4[old];
        const Class_00735bb0 *from = items.field_4;
        for (i = items.field_8; i; i--)
            (to++)->FUN_00531d10(from++);
    }
    items.destruct();
    groups.destruct();
    return 1;
}

int Class_00732cd4::FUN_004ba360(Class_0073d078 *stream)
{
    write(stream, PAR_MAGIC);
    write(stream, PAR_VERSION);
    Class_00732d04 *groups = &field_4;
    if (!groups->FUN_004ba8c0(stream))
        stream->field_8 = STATUS_MISUSE;
    Class_00732cf4 *items = &field_18;
    if (!items->FUN_004baa30(stream))
        stream->field_8 = STATUS_MISUSE;
    return 1;
}

// Every entry's name, with its id
int Class_00732cd4::FUN_004ba3d0()
{
    Type_006fe590 name;
    name.init();
    int groups = field_4.field_8;
    for (int i = 0; i < groups; i++) {
        Class_00730f78 *group = &field_4.field_4[i];
        int entries = group->field_c;
        for (int j = 0; j < entries; j++) {
            Class_00738318 *entry = group->entry((WORD)j);
            if (field_40.find(entry->field_4)) {
                name.release();
                return 0;
            }
            int id = (i << 16) + j;
            field_40.at(entry->field_4) = id;
        }
    }
    name.release();
    return 1;
}

int Class_00732cd4::FUN_004ba710(int index)
{
    return values((field_5c & 0xffff0000) + index)[1].word;
}

Type_00550230 *Class_00732cd4::FUN_004ba750(int index)
{
    return values((field_60 & 0xffff0000) + index);
}

unsigned Class_00732cd4::FUN_004ba790(int index)
{
    return values((field_64 & 0xffff0000) + index)->word;
}

// --- the schema's static objects --------------------------------------------

// MFC's SetAtGrow, inline
template <class A, class T>
static __forceinline void set_at_grow(A *array, int index, const T &element)
{
    if (index >= array->field_8)
        array_set_size(array, index + 1, -1, 1);
    array->field_4[index] = element;
}

Class_00732d58 *Class_00732d58::FUN_004bcda0(unsigned kind, unsigned size)
{
    Type_004bcda0 element;
    set_vftable(this, &vftable);
    element.field_0 = 0;
    element.field_4 = kind;
    element.field_8 = size;
    set_at_grow(&DAT_0076cec8, DAT_0076cec8.field_8, element);
    return this;
}

Class_00732d58 *Class_00732d58::FUN_004bcf90(const char *name, unsigned type, unsigned size)
{
    Type_004bcda0 element;
    set_vftable(this, &vftable);
    element.field_0 = 1;
    element.field_4 = type;
    element.field_8 = size;
    set_at_grow(&DAT_0076cec8, DAT_0076cec8.field_8, element);
    return this;
}

Class_00732d58 *Class_00732d58::FUN_004bd150(unsigned kind, unsigned name, unsigned id)
{
    Type_004bd150 element;
    set_vftable(this, &vftable);
    element.field_0 = 0;
    element.field_4 = kind;
    element.field_8 = name;
    element.field_c = id;
    set_at_grow(&DAT_0076ceb0, DAT_0076ceb0.field_8, element);
    return this;
}

Class_00732d58 *Class_00732d58::FUN_004bd310(const char *of, unsigned type, unsigned name, unsigned id)
{
    Type_004bd150 element;
    set_vftable(this, &vftable);
    element.field_0 = 1;
    element.field_4 = type;
    element.field_8 = name;
    element.field_c = id;
    set_at_grow(&DAT_0076ceb0, DAT_0076ceb0.field_8, element);
    return this;
}

void Class_00732d58::FUN_004bd4d0()
{
    set_vftable(this, &vftable);
}

Class_00732d58 *Class_00732d58::FUN_004bcf60(unsigned flags)
{
    set_vftable(this, &vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The deleting destructors, a group's and its entries', one or a whole array
Class_00730f78 *Class_00730f78::FUN_0047aea0(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_10)
        field_10->FUN_0047afe0(3);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00738318 *Class_00738318::FUN_0047afe0(unsigned flags)
{
    if (flags & 2) {
        int *start = (int *)this - 1;
        int count = *start;
        Class_00738318 *entry = this + count;
        while (--count >= 0)
            (--entry)->FUN_005501a0();
        if (flags & 1)
            FUN_0071e2bc(start);
        return (Class_00738318 *)start;
    }
    FUN_005501a0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00730f78::FUN_0047b230(unsigned id)
{
    const Type_00550230 *values = field_10[id & 0xffff].field_18;
    if ((values[0].word & 0xc00101) == 0xc00101)
        return values[38].word >> 3 & 7;
    return 0;
}
