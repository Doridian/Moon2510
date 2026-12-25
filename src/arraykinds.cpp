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

static __forceinline void destruct_elements(LabLine *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(PagePlace *elements, int count)
{
    for (; count; count--, elements++) {
        end_array(&elements->first_items, &NumberArrayBase::vftable, elements->first_items.elements);
        let_go(elements->object);
    }
}

static __forceinline void destruct_numbers(NumberArray &numbers)
{
    end_array(&numbers, &NumberArrayBase::vftable, numbers.elements);
}

static __forceinline void destruct_elements(GraphLine *elements, int count)
{
    for (; count; count--, elements++) {
        destruct_numbers(elements->grown_shares);
        destruct_numbers(elements->grown_numbers);
        destruct_numbers(elements->numbers);
        elements->text.destroy();
    }
}

// Strings of either kind: destruct_strings lets go of both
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
ARRAY_DELETED(TipArray, TipArray, deleting_destructor)
ARRAY_DELETED(NumberWordArray, NumberWordArray, deleting_destructor)
ARRAY_DELETED(PagePlaceArray, Class_007343a0, deleting_destructor)
ARRAY_DELETED(LabLineArray, LabLineArray, deleting_destructor)
ARRAY_DELETED(ResearchNodeArray, ResearchNodeArray, deleting_destructor)
ARRAY_DELETED(GraphLineArray, GraphLineArray, deleting_destructor)
ARRAY_DELETED(WideTextArrayInUse, WideTextList, deleting_destructor)
ARRAY_DELETED(WideTextArray, WideTextArrayBase, deleting_destructor)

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

void TipArray::destruct()
{
    end_array(this, &vftable, elements);
}

void WideTextArrayBase::destruct()
{
    end_array(this, &vftable, elements);
}

// The maps, whose entries hold nothing

static __forceinline void let_go_of(ItemPlaceTable::Entry *) {}
static __forceinline void let_go_of(PlaceTable::Entry *) {}

ItemPlaceTable *ItemPlaceTable::deleting_destructor(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

PlaceTable *PlaceTable::deleting_destructor(unsigned flags)
{
    destruct_map(this, &vftable, (Entry *)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- resized ------------------------------------------------------------------

static __forceinline void construct_elements(PagePlace *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->object = 0;
            elements->first_items.construct();
            elements->page = 0;
        }
}

static __forceinline void construct_numbers(NumberArray &numbers)
{
    set_vftable(&numbers, &NumberArrayBase::vftable);
    numbers.elements = 0;
    numbers.count = numbers.room = numbers.grow_by = 0;
}

static __forceinline void construct_elements(GraphLine *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->text.buffer = 0;
            elements->text.init();
            construct_numbers(elements->numbers);
            construct_numbers(elements->grown_numbers);
            construct_numbers(elements->grown_shares);
            elements->is_shown = -1;
            elements->line_bits = 0;
            elements->number_kind = -1;
            elements->field_10 = 0;
            elements->whole_line = -1;
            elements->statistics_index = -1;
        }
}

#define ARRAY_RESIZED(name, set_size)                                           \
    void name::set_size(int size, int grow, int release)                        \
    {                                                                           \
        resize(this, elements, size, grow, release);                            \
    }

ARRAY_RESIZED(PagePlaceArray, set_size)
ARRAY_RESIZED(Class_00733ec0, set_size)
ARRAY_RESIZED(ShortArray, set_size)
ARRAY_RESIZED(LabLineArray, set_size)
ARRAY_RESIZED(GraphLineArray, set_size)

// A goal made: 0s, and no text
static __forceinline void construct_elements(GoalArray::Element *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->goal_text.buffer = 0;
            elements->goal_text.init();
        }
}

static __forceinline void destruct_elements(GoalArray::Element *elements, int count)
{
    for (; count; count--, elements++)
        elements->goal_text.destroy();
}

void GoalArray::FUN_005b5870(int size, int grow, int release)
{
    resize(this, elements, size, grow, release);
}

// --- saved --------------------------------------------------------------------

extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *string);

// Strings read one by one, each added at the end: its text copied, or its
// buffer shared
int FileNameArray::FUN_005246a0(Stream *stream)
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
int GoalArray::FUN_005b55f0(Stream *stream)
{
    int count = 0, grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        Element *goal = elements;
        for (int i = this->count; i; i--, goal++)
            ((ByteText *)&goal->goal_text)->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        Element goal;
        goal.goal_text.init();
        read_wide_string(stream, &goal.goal_text);
        read_value(stream, goal.state);
        read_value(stream, goal.is_enabled);
        int index = this->count;
        FUN_005b5870(index + 1, -1, 1);
        Element *added = &elements[index];
        added->goal_text.ref(&goal.goal_text);
        added->state = goal.state;
        added->is_enabled = goal.is_enabled;
        goal.goal_text.release();
    }
    return 1;
}

int GoalArray::FUN_005b5750(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const Element &goal = elements[i];
        const WCHAR *text = goal.goal_text.chars();
        if (text) {
            int length = wcslen(text);
            write_value(stream, length);
            if (length)
                write_bytes(stream, text, length * sizeof *text);
        } else {
            write_value(stream, 0);
        }
        write_value(stream, goal.state);
        write_value(stream, goal.is_enabled);
    }
    return 1;
}

int WideTextArrayInUse::LS_005264a0(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        WideText text;
        text.init();
        read_wide_string(stream, &text);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index].ref(&text);
        text.release();
    }
    return 1;
}

// Each one's length and characters, without the 0 after them
int WideTextArrayInUse::LS_00526130(Stream *stream)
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

int PagePlaceArray::read(Stream *stream)
{
    int count = 0, grow = 0;
    read_size(this, elements, stream, count, grow);
    for (int i = 0; i < count; i++) {
        PagePlace place;
        place.object = 0;
        place.first_items.construct();
        place.page = 0;
        read_object(stream, place.object);
        read_value(stream, place.page);
        NUMBERS_PART(place.first_items, read);
        int index = this->count;
        set_size(index + 1, -1, 1);
        PagePlace *added = &elements[index];
        hold(added->object, place.object);
        added->page = place.page;
        ((WordArray *)&added->first_items)->set_size(place.first_items.count, -1, 1);
        const int *from = place.first_items.elements;
        int *to = added->first_items.elements;
        for (int n = place.first_items.count; n; n--)
            *to++ = *from++;
        end_array(&place.first_items, &NumberArrayBase::vftable, place.first_items.elements);
        let_go(place.object);
    }
    return 1;
}

int PagePlaceArray::write(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        PagePlace *place = &elements[i];
        stream->write_object(place->object);
        write_value(stream, place->page);
        NUMBERS_PART(place->first_items, write);
    }
    return 1;
}

// --- the players' records, sorted -----------------------------------------------

// The order of the statistics: the higher score first
extern "C" int __stdcall FUN_00524b20(const PartStatistics *a, const PartStatistics *b)
{
    return a->score > b->score;
}

SortedStatistics *SortedStatistics::construct(Compare compare)
{
    elements = 0;
    count = room = grow_by = 0;
    set_vftable(this, &Class_007350ec::vftable);
    this->compare = compare;
    return this;
}

// A record of the function's own, which holds the name too
struct Record_004c93a0 : public PartStatistics {
    __forceinline Record_004c93a0(const PartStatistics &from) : PartStatistics(from)
    {
        player_name.buffer->references++;
    }
    __forceinline ~Record_004c93a0() { player_name.release(); }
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
        while (compare(&elements[low], &middle))
            low++;
        while (compare(&middle, &elements[high]))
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
