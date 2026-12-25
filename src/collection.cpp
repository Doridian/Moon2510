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

extern "C" void __stdcall copy_strings_called(ByteText *to, const ByteText *from, int count)
{
    for (; count; count--)
        (to++)->ref(from++);
}

extern "C" BOOL __stdcall is_same_text(const ByteText *element, const char *const *key)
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
    block->next = *chain;
    *chain = block;
    return block;
}

void BlockLink::free_chain()
{
    BlockLink *block = this;
    while (block) {
        BlockLink *next = block->next;
        deallocate(block);
        block = next;
    }
}

extern "C" unsigned __stdcall hash_guid(GUID key)
{
    unsigned hash = 0;
    for (unsigned i = 0; i < sizeof key; i++)
        hash = hash * 33 + ((BYTE *)&key)[i];
    return hash;
}

// --- the array of strings ---------------------------------------------------

ByteTextArray *ByteTextArray::construct_called()
{
    construct();
    return this;
}

ByteTextArray *ByteTextArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &ByteTextList::vftable);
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
WideTextArray *WideTextArray::construct_empty()
{
    elements = 0;
    count = room = grow_by = 0;
    set_vftable(this, &LSClass_0075ac44::vftable);
    return this;
}

WideTextArray *WideTextArray::construct_split(WideText text, WCHAR separator)
{
    elements = 0;
    count = room = grow_by = 0;
    set_vftable(this, &LSClass_0075ac44::vftable);
    set_size(0, -1, 1);
    insert_split(0, text.buffer->text, separator);
    text.release();
    return this;
}

int WideTextArray::insert_split(int index, const WCHAR *text, WCHAR separator)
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

int ByteTextArray::insert_parts(int index, const char *text, char separator)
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
extern "C" int __cdecl compare_texts(const void *a, const void *b)
{
    return strcmp(((const ByteText *)a)->buffer->text,
                  ((const ByteText *)b)->buffer->text) > 0;
}

extern "C" int __cdecl compare_texts_ignoring_case(const void *a, const void *b)
{
    const char *right = ((const ByteText *)b)->buffer->text;
    return _stricmp(((const ByteText *)a)->buffer->text, right) > 0;
}

void ByteTextArray::sort(int exact)
{
    qsort(elements, count, sizeof *elements, exact ? compare_texts : compare_texts_ignoring_case);
}

ByteTextArray *ByteTextArray::assign(const ByteTextArray *other)
{
    set_size(0, -1, 1);
    for (int i = 0; i < other->count; i++) {
        ByteText text;
        text.copy(&other->elements[i]);
        add(text.buffer->text);
        text.release();
    }
    return this;
}
