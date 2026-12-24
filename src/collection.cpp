// The out-of-line pieces of the game's collections (src/collection.h): MFC's
// helpers for elements that are strings, the maps' blocks, a GUID's hash,
// and the array of strings that splits a text.
#include <windows.h>
#include "array.h"
#include "collection.h"
#include "index.h"
#include "mission.h"
#include <stdlib.h>

// --- elements that are strings ----------------------------------------------

extern "C" void __stdcall construct_strings(ByteText *elements, int count)
{
    for (; count; count--, elements++)
        elements->buffer = 0;
}

extern "C" void __stdcall destruct_strings(ByteText *elements, int count)
{
    for (; count; count--, elements++) {
        elements->release();
        elements->buffer = 0;
    }
}

extern "C" void __stdcall FUN_006ffd50(ByteText *to, const ByteText *from, int count)
{
    for (; count; count--)
        (to++)->ref(from++);
}

extern "C" BOOL __stdcall FUN_006ffdb0(const ByteText *element, const char *const *key)
{
    return _stricmp(element->buffer->text, *key) == 0;
}

// --- the maps' blocks -------------------------------------------------------

extern "C" BlockLink *__stdcall add_pool_block(BlockLink **chain, unsigned count,
                                               unsigned size)
{
    // The original's link takes eight bytes: a pointer and what aligns the
    // entries (MFC's CPlex has the same)
    BlockLink *block = (BlockLink *)allocate_cleared(count * size + sizeof(BlockLink));
    block->field_0 = *chain;
    *chain = block;
    return block;
}

void BlockLink::free_chain()
{
    BlockLink *block = this;
    while (block) {
        BlockLink *next = block->field_0;
        deallocate(block);
        block = next;
    }
}

extern "C" unsigned __stdcall FUN_00700500(GUID key)
{
    unsigned hash = 0;
    for (unsigned i = 0; i < sizeof key; i++)
        hash = hash * 33 + ((BYTE *)&key)[i];
    return hash;
}

// --- the array of strings ---------------------------------------------------

ByteTextArray *ByteTextArray::FUN_006fff60()
{
    construct();
    return this;
}

ByteTextArray *ByteTextArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_0072b690::vftable);
    if (elements) {
        destruct_strings(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// The array of UTF-16 strings: empty, and of a text's parts
WideTextArray *WideTextArray::LS_00718670()
{
    elements = 0;
    count = room = grow_by = 0;
    set_vftable(this, &LSClass_0075ac44::vftable);
    return this;
}

WideTextArray *WideTextArray::LS_00718690(WideText text, WCHAR separator)
{
    elements = 0;
    count = room = grow_by = 0;
    set_vftable(this, &LSClass_0075ac44::vftable);
    set_size(0, -1, 1);
    LS_00718370(0, text.buffer->text, separator);
    text.release();
    return this;
}

int WideTextArray::LS_00718370(int index, const WCHAR *text, WCHAR separator)
{
    int size = count;
    if (!text || !*text)
        return 0;
    const WCHAR *end;
    while ((end = wcschr(text, separator)) != 0) {
        WideText rest;
        rest.make(text);
        WideText part;
        insert_at(index++, rest.left(&part, end - text)->buffer->text, 1);
        part.release();
        part.buffer = 0;
        rest.release();
        rest.buffer = 0;
        text = end + 1;
    }
    {
        WideText last;
        last.make(text);
        insert_at(index, last.buffer->text, 1);
        last.release();
        last.buffer = 0;
    }
    return count - size;
}

int ByteTextArray::FUN_00700030(int index, const char *text, char separator)
{
    int size = count;
    if (!text || !*text)
        return 0;
    const char *end;
    while ((end = strchr(text, separator)) != 0) {
        ByteText rest;
        rest.make(text);
        ByteText part;
        insert_at(index++, rest.left(&part, end - text)->buffer->text, 1);
        part.release();
        part.buffer = 0;
        rest.release();
        rest.buffer = 0;
        text = end + 1;
    }
    {
        ByteText last;
        last.make(text);
        insert_at(index, last.buffer->text, 1);
        last.release();
        last.buffer = 0;
    }
    return count - size;
}

// Whether a string is after another, for qsort: it never says before
extern "C" int __cdecl FUN_00700530(const void *a, const void *b)
{
    return strcmp(((const ByteText *)a)->buffer->text,
                  ((const ByteText *)b)->buffer->text) > 0;
}

extern "C" int __cdecl FUN_00700590(const void *a, const void *b)
{
    const char *right = ((const ByteText *)b)->buffer->text;
    return _stricmp(((const ByteText *)a)->buffer->text, right) > 0;
}

void ByteTextArray::FUN_007003d0(int exact)
{
    qsort(elements, count, sizeof *elements, exact ? FUN_00700530 : FUN_00700590);
}

ByteTextArray *ByteTextArray::FUN_00700400(const ByteTextArray *other)
{
    FUN_004095a0(0, -1, 1);
    for (int i = 0; i < other->count; i++) {
        ByteText text;
        text.copy(&other->elements[i]);
        add(text.buffer->text);
        text.release();
    }
    return this;
}
