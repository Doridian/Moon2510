// More of the game's arrays and maps (src/resize.h): the pages', the
// research tree's, the statistics' and those of strings: how they're let go
// of, resized, and saved.
#include <windows.h>
#include <string.h>
#include "dialog.h"
#include "pages.h"
#include "mission.h"
#include "part.h"
#include "resize.h"

#pragma inline_depth(255)

// An array's destructor: both src/resize.h and src/arrays.h have it as
// destruct_array, and the headers above need both
template <class A, class T>
static __forceinline void end_array(A *array, const Vftable *base, T *)
{
    set_vftable(array, base);
    if (array->field_4) {
        destruct_elements((T *)array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

static __forceinline void destruct_elements(Class_0073ae94 **elements, int count)
{
    destruct_meshes(elements, count);
}

static __forceinline void destruct_elements(Class_0073c668 **elements, int count)
{
    destruct_elements((Class_0073d168 **)elements, count);
}

static __forceinline void destruct_elements(Class_00734964 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0050ec40(0);
}

static __forceinline void destruct_elements(Type_00780ee4 *elements, int count)
{
    for (; count; count--, elements++) {
        end_array(&elements->field_8, &Class_0072b6b0::vftable, elements->field_8.field_4);
        let_go(elements->field_0);
    }
}

static __forceinline void destruct_numbers(Class_0072b6a0 &numbers)
{
    end_array(&numbers, &Class_0072b6b0::vftable, numbers.field_4);
}

static __forceinline void destruct_elements(Type_00734f00 *elements, int count)
{
    for (; count; count--, elements++) {
        destruct_numbers(elements->field_44);
        destruct_numbers(elements->field_30);
        destruct_numbers(elements->field_1c);
        elements->field_0.destroy();
    }
}

// Strings of either kind: 0x6ffd10 lets go of both
static __forceinline void destruct_elements(Type_006fe590 *elements, int count)
{
    FUN_006ffd10(elements, count);
}

static __forceinline void destruct_elements(LSType_00715ff0 *elements, int count)
{
    FUN_006ffd10((Type_006fe590 *)elements, count);
}

// MFC's CArray's deleting destructor
#define ARRAY_DELETED(name, base, destructor)                                   \
    name *name::destructor(unsigned flags)                                      \
    {                                                                           \
        end_array(this, &base::vftable, field_4);                          \
        if (flags & 1)                                                          \
            FUN_0071e2bc(this);                                                 \
        return this;                                                            \
    }

ARRAY_DELETED(Class_00733ec0, Class_00733ec0, FUN_005254a0)
ARRAY_DELETED(Class_00733eb0, Class_00733eb0, FUN_005255d0)
ARRAY_DELETED(Class_00733d90, Class_00733d90, FUN_00525550)
ARRAY_DELETED(Class_00733d80, Class_00733d80, FUN_00525510)
ARRAY_DELETED(Class_00734390, Class_007343a0, FUN_00525610)
ARRAY_DELETED(Class_0073494c, Class_0073494c, FUN_005256e0)
ARRAY_DELETED(Class_00734968, Class_00734968, FUN_00525750)
ARRAY_DELETED(Class_00734f00, Class_00734f00, FUN_00525810)
ARRAY_DELETED(LSClass_0074facc, LSClass_0074faa4, LS_00527000)
ARRAY_DELETED(LSClass_00751158, LSClass_0074fc38, LS_00526e90)

void Class_00733ec0::FUN_00524c30()
{
    end_array(this, &vftable, field_4);
}

void Class_00731084::FUN_00524c00()
{
    end_array(this, &vftable, field_4);
}

void Class_00733eb0::FUN_00524cf0()
{
    end_array(this, &vftable, field_4);
}

void Class_00733d90::FUN_00524c80()
{
    end_array(this, &vftable, field_4);
}

void LSClass_0074fc38::LS_005265f0()
{
    end_array(this, &vftable, field_4);
}

// The maps, whose entries hold nothing

static __forceinline void let_go_of(Class_00734a9c::Entry *) {}
static __forceinline void let_go_of(Class_00734aac::Entry *) {}

Class_00734a9c *Class_00734a9c::FUN_00525790(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00734aac *Class_00734aac::FUN_00525920(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- resized ------------------------------------------------------------------

static __forceinline void construct_elements(Type_00780ee4 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->field_0 = 0;
            elements->field_8.construct();
            elements->field_4 = 0;
        }
}

static __forceinline void construct_numbers(Class_0072b6a0 &numbers)
{
    set_vftable(&numbers, &Class_0072b6b0::vftable);
    numbers.field_4 = 0;
    numbers.field_8 = numbers.field_c = numbers.field_10 = 0;
}

static __forceinline void construct_elements(Type_00734f00 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->field_0.field_0 = 0;
            elements->field_0.init();
            construct_numbers(elements->field_1c);
            construct_numbers(elements->field_30);
            construct_numbers(elements->field_44);
            elements->field_4 = -1;
            elements->field_8 = 0;
            elements->field_c = -1;
            elements->field_10 = 0;
            elements->field_14 = -1;
            elements->field_18 = -1;
        }
}

#define ARRAY_RESIZED(name, set_size)                                           \
    void name::set_size(int size, int grow, int release)                        \
    {                                                                           \
        resize(this, field_4, size, grow, release);                             \
    }

ARRAY_RESIZED(Class_00734390, FUN_00524d20)
ARRAY_RESIZED(Class_00733ec0, FUN_005259a0)
ARRAY_RESIZED(Class_0073a9b8, FUN_00525b90)
ARRAY_RESIZED(Class_0073494c, FUN_00525ce0)
ARRAY_RESIZED(Class_00734f00, FUN_00525f80)

// A goal made: 0s, and no text
static __forceinline void construct_elements(Class_0073ac34::Element *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->field_0.field_0 = 0;
            elements->field_0.init();
        }
}

static __forceinline void destruct_elements(Class_0073ac34::Element *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_0.destroy();
}

void Class_0073ac34::FUN_005b5870(int size, int grow, int release)
{
    resize(this, field_4, size, grow, release);
}

// --- saved --------------------------------------------------------------------

extern "C" Class_0073d078 *__stdcall LS_00716a40(Class_0073d078 *stream, LSType_00715ff0 *string);

// Strings read one by one, each added at the end: its text copied, or its
// buffer shared
int Class_00734fac::FUN_005246a0(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read_size(this, field_4, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_006fe590 text;
        text.init();
        FUN_006ff0e0(stream, &text);
        const char *chars = text.chars();
        int index = field_8;
        FUN_004095a0(index + 1, -1, 1);
        field_4[index].assign(chars);
        text.release();
    }
    return 1;
}

int LSClass_00751158::LS_00525ff0(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read_size(this, field_4, stream, count, grow);
    for (int i = 0; i < count; i++) {
        LSType_00715ff0 text;
        text.init();
        LS_00716a40(stream, &text);
        const WCHAR *chars = text.chars();
        int index = field_8;
        FUN_004095a0(index + 1, -1, 1);
        field_4[index].assign(chars);
        text.release();
    }
    return 1;
}

// The goals, one by one
int Class_0073ac34::FUN_005b55f0(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        Element *goal = field_4;
        for (int i = field_8; i; i--, goal++)
            ((Type_006fe590 *)&goal->field_0)->FUN_006fe1f0(0);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        Element goal;
        goal.field_0.init();
        LS_00716a40(stream, &goal.field_0);
        read_value(stream, goal.field_4);
        read_value(stream, goal.field_8);
        int index = field_8;
        FUN_005b5870(index + 1, -1, 1);
        Element *added = &field_4[index];
        added->field_0.ref(&goal.field_0);
        added->field_4 = goal.field_4;
        added->field_8 = goal.field_8;
        goal.field_0.release();
    }
    return 1;
}

int Class_0073ac34::FUN_005b5750(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++) {
        const Element &goal = field_4[i];
        const WCHAR *text = goal.field_0.chars();
        if (text) {
            int length = wcslen(text);
            write_value(stream, length);
            if (length)
                write_bytes(stream, text, length * sizeof *text);
        } else {
            write_value(stream, 0);
        }
        write_value(stream, goal.field_4);
        write_value(stream, goal.field_8);
    }
    return 1;
}

int LSClass_0074facc::LS_005264a0(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read_size(this, field_4, stream, count, grow);
    for (int i = 0; i < count; i++) {
        LSType_00715ff0 text;
        text.init();
        LS_00716a40(stream, &text);
        int index = field_8;
        FUN_004095a0(index + 1, -1, 1);
        field_4[index].ref(&text);
        text.release();
    }
    return 1;
}

// Each one's length and characters, without the 0 after them
int LSClass_0074facc::LS_00526130(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++) {
        const WCHAR *text = field_4[i].chars();
        if (text) {
            int length = wcslen(text);
            write_value(stream, length);
            if (length)
                write_bytes(stream, text, length * sizeof *text);
        } else {
            write_value(stream, 0);
        }
    }
    return 1;
}

#define NUMBERS_PART(part, slot)                                                \
    if (!((Class_0072b6a0 *)&part)->slot(stream))                                               \
        stream->field_8 = STATUS_MISUSE

int Class_00734390::FUN_00524800(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read_size(this, field_4, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_00780ee4 place;
        place.field_0 = 0;
        place.field_8.construct();
        place.field_4 = 0;
        read_object(stream, place.field_0);
        read_value(stream, place.field_4);
        NUMBERS_PART(place.field_8, FUN_00409470);
        int index = field_8;
        FUN_00524d20(index + 1, -1, 1);
        Type_00780ee4 *added = &field_4[index];
        hold(added->field_0, place.field_0);
        added->field_4 = place.field_4;
        ((Class_00731084 *)&added->field_8)->FUN_00496090(place.field_8.field_8, -1, 1);
        const int *from = place.field_8.field_4;
        int *to = added->field_8.field_4;
        for (int n = place.field_8.field_8; n; n--)
            *to++ = *from++;
        end_array(&place.field_8, &Class_0072b6b0::vftable, place.field_8.field_4);
        let_go(place.field_0);
    }
    return 1;
}

int Class_00734390::FUN_005249e0(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++) {
        Type_00780ee4 *place = &field_4[i];
        stream->FUN_006ef0b0(place->field_0);
        write_value(stream, place->field_4);
        NUMBERS_PART(place->field_8, FUN_00409530);
    }
    return 1;
}

// --- the players' records, sorted -----------------------------------------------

// The order of the statistics: the higher score first
extern "C" int __stdcall FUN_00524b20(const Type_004c93a0 *a, const Type_004c93a0 *b)
{
    return a->field_110 > b->field_110;
}

Class_00734e4c *Class_00734e4c::FUN_00524b50(Compare compare)
{
    field_4 = 0;
    field_8 = field_c = field_10 = 0;
    set_vftable(this, &Class_007350ec::vftable);
    field_14 = compare;
    return this;
}

// A record of the function's own, which holds the name too
struct Record_004c93a0 : public Type_004c93a0 {
    __forceinline Record_004c93a0(const Type_004c93a0 &from) : Type_004c93a0(from)
    {
        field_11c.field_0->field_0++;
    }
    __forceinline ~Record_004c93a0() { field_11c.release(); }
};

// Quicksort about the one in the middle
void Class_00734e4c::FUN_00525070(int first, int last)
{
    if (last == -1) {
        last = field_8 - 1;
        if (field_8 == 0)
            return;
    }
    int low = first, high = last;
    Record_004c93a0 middle(field_4[(first + last) / 2]);
    while (low < high) {
        while (field_14(&field_4[low], &middle))
            low++;
        while (field_14(&middle, &field_4[high]))
            high--;
        if (low <= high) {
            Record_004c93a0 kept(field_4[low]);
            field_4[low].FUN_0046b270(&field_4[high]);
            field_4[high].FUN_0046b270(&kept);
            low++;
            high--;
        }
    }
    if (first < high)
        FUN_00525070(first, high);
    if (low < last)
        FUN_00525070(low, last);
}
