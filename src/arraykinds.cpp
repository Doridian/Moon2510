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
    if (array->elements) {
        destruct_elements((T *)array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

static __forceinline void destruct_elements(Mesh **elements, int count)
{
    destruct_meshes(elements, count);
}

static __forceinline void destruct_elements(ControlTip **elements, int count)
{
    destruct_elements((Counted **)elements, count);
}

static __forceinline void destruct_elements(Class_00734964 *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(Type_00780ee4 *elements, int count)
{
    for (; count; count--, elements++) {
        end_array(&elements->field_8, &Class_0072b6b0::vftable, elements->field_8.elements);
        let_go(elements->field_0);
    }
}

static __forceinline void destruct_numbers(NumberArray &numbers)
{
    end_array(&numbers, &Class_0072b6b0::vftable, numbers.elements);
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
static __forceinline void destruct_elements(ByteText *elements, int count)
{
    destruct_strings(elements, count);
}

static __forceinline void destruct_elements(WideText *elements, int count)
{
    destruct_strings((ByteText *)elements, count);
}

// MFC's CArray's deleting destructor
#define ARRAY_DELETED(name, base, destructor)                                   \
    name *name::destructor(unsigned flags)                                      \
    {                                                                           \
        end_array(this, &base::vftable, elements);                         \
        if (flags & 1)                                                          \
            deallocate(this);                                                   \
        return this;                                                            \
    }

ARRAY_DELETED(Class_00733ec0, Class_00733ec0, deleting_destructor)
ARRAY_DELETED(Class_00733eb0, Class_00733eb0, deleting_destructor)
ARRAY_DELETED(Class_00733d90, Class_00733d90, deleting_destructor)
ARRAY_DELETED(Class_00733d80, Class_00733d80, deleting_destructor)
ARRAY_DELETED(Class_00734390, Class_007343a0, deleting_destructor)
ARRAY_DELETED(Class_0073494c, Class_0073494c, deleting_destructor)
ARRAY_DELETED(ResearchNodeArray, ResearchNodeArray, deleting_destructor)
ARRAY_DELETED(Class_00734f00, Class_00734f00, deleting_destructor)
ARRAY_DELETED(LSClass_0074facc, LSClass_0074faa4, deleting_destructor)
ARRAY_DELETED(WideTextArray, LSClass_0074fc38, deleting_destructor)

void Class_00733ec0::destruct()
{
    end_array(this, &vftable, elements);
}

void WordArray::destruct()
{
    end_array(this, &vftable, elements);
}

void Class_00733eb0::destruct()
{
    end_array(this, &vftable, elements);
}

void Class_00733d90::destruct()
{
    end_array(this, &vftable, elements);
}

void LSClass_0074fc38::destruct()
{
    end_array(this, &vftable, elements);
}

// The maps, whose entries hold nothing

static __forceinline void let_go_of(Class_00734a9c::Entry *) {}
static __forceinline void let_go_of(Class_00734aac::Entry *) {}

Class_00734a9c *Class_00734a9c::deleting_destructor(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00734aac *Class_00734aac::deleting_destructor(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        deallocate(this);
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

static __forceinline void construct_numbers(NumberArray &numbers)
{
    set_vftable(&numbers, &Class_0072b6b0::vftable);
    numbers.elements = 0;
    numbers.count = numbers.room = numbers.grow_by = 0;
}

static __forceinline void construct_elements(Type_00734f00 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->field_0.buffer = 0;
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
        resize(this, elements, size, grow, release);                            \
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
            elements->field_0.buffer = 0;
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
    resize(this, elements, size, grow, release);
}

// --- saved --------------------------------------------------------------------

extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *string);

// Strings read one by one, each added at the end: its text copied, or its
// buffer shared
int Class_00734fac::FUN_005246a0(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        ByteText text;
        text.init();
        read_string(stream, &text);
        const char *chars = text.chars();
        int index = this->count;
        FUN_004095a0(index + 1, -1, 1);
        elements[index].assign(chars);
        text.release();
    }
    return 1;
}

int WideTextArray::LS_00525ff0(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        WideText text;
        text.init();
        read_wide_string(stream, &text);
        const WCHAR *chars = text.chars();
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index].assign(chars);
        text.release();
    }
    return 1;
}

// The goals, one by one
int Class_0073ac34::FUN_005b55f0(Stream *stream)
{
    int count = 0, grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        Element *goal = elements;
        for (int i = this->count; i; i--, goal++)
            ((ByteText *)&goal->field_0)->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        Element goal;
        goal.field_0.init();
        read_wide_string(stream, &goal.field_0);
        read_value(stream, goal.field_4);
        read_value(stream, goal.field_8);
        int index = this->count;
        FUN_005b5870(index + 1, -1, 1);
        Element *added = &elements[index];
        added->field_0.ref(&goal.field_0);
        added->field_4 = goal.field_4;
        added->field_8 = goal.field_8;
        goal.field_0.release();
    }
    return 1;
}

int Class_0073ac34::FUN_005b5750(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const Element &goal = elements[i];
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

int LSClass_0074facc::LS_005264a0(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        WideText text;
        text.init();
        read_wide_string(stream, &text);
        int index = this->count;
        FUN_004095a0(index + 1, -1, 1);
        elements[index].ref(&text);
        text.release();
    }
    return 1;
}

// Each one's length and characters, without the 0 after them
int LSClass_0074facc::LS_00526130(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const WCHAR *text = elements[i].chars();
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
    if (!((NumberArray *)&part)->slot(stream))                                                  \
        stream->status = STATUS_MISUSE

int Class_00734390::FUN_00524800(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_00780ee4 place;
        place.field_0 = 0;
        place.field_8.construct();
        place.field_4 = 0;
        read_object(stream, place.field_0);
        read_value(stream, place.field_4);
        NUMBERS_PART(place.field_8, FUN_00409470);
        int index = this->count;
        FUN_00524d20(index + 1, -1, 1);
        Type_00780ee4 *added = &elements[index];
        hold(added->field_0, place.field_0);
        added->field_4 = place.field_4;
        ((WordArray *)&added->field_8)->FUN_00496090(place.field_8.count, -1, 1);
        const int *from = place.field_8.elements;
        int *to = added->field_8.elements;
        for (int n = place.field_8.count; n; n--)
            *to++ = *from++;
        end_array(&place.field_8, &Class_0072b6b0::vftable, place.field_8.elements);
        let_go(place.field_0);
    }
    return 1;
}

int Class_00734390::FUN_005249e0(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        Type_00780ee4 *place = &elements[i];
        stream->write_object(place->field_0);
        write_value(stream, place->field_4);
        NUMBERS_PART(place->field_8, FUN_00409530);
    }
    return 1;
}

// --- the players' records, sorted -----------------------------------------------

// The order of the statistics: the higher score first
extern "C" int __stdcall FUN_00524b20(const PartStatistics *a, const PartStatistics *b)
{
    return a->field_110 > b->field_110;
}

SortedStatistics *SortedStatistics::construct(Compare compare)
{
    elements = 0;
    count = room = grow_by = 0;
    set_vftable(this, &Class_007350ec::vftable);
    field_14 = compare;
    return this;
}

// A record of the function's own, which holds the name too
struct Record_004c93a0 : public PartStatistics {
    __forceinline Record_004c93a0(const PartStatistics &from) : PartStatistics(from)
    {
        field_11c.buffer->references++;
    }
    __forceinline ~Record_004c93a0() { field_11c.release(); }
};

// Quicksort about the one in the middle
void SortedStatistics::sort_range(int first, int last)
{
    if (last == -1) {
        last = count - 1;
        if (count == 0)
            return;
    }
    int low = first, high = last;
    Record_004c93a0 middle(elements[(first + last) / 2]);
    while (low < high) {
        while (field_14(&elements[low], &middle))
            low++;
        while (field_14(&middle, &elements[high]))
            high--;
        if (low <= high) {
            Record_004c93a0 kept(elements[low]);
            elements[low].FUN_0046b270(&elements[high]);
            elements[high].FUN_0046b270(&kept);
            low++;
            high--;
        }
    }
    if (first < high)
        sort_range(first, high);
    if (low < last)
        sort_range(low, last);
}
