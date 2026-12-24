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

extern "C" void __stdcall FUN_006ffcf0(Type_006fe590 *elements, int count)
{
    for (; count; count--, elements++)
        elements->field_0 = 0;
}

extern "C" void __stdcall FUN_006ffd10(Type_006fe590 *elements, int count)
{
    for (; count; count--, elements++) {
        elements->release();
        elements->field_0 = 0;
    }
}

extern "C" void __stdcall FUN_006ffd50(Type_006fe590 *to, const Type_006fe590 *from, int count)
{
    for (; count; count--)
        (to++)->ref(from++);
}

extern "C" BOOL __stdcall FUN_006ffdb0(const Type_006fe590 *element, const char *const *key)
{
    return _stricmp(element->field_0->field_c, *key) == 0;
}

// --- the maps' blocks -------------------------------------------------------

extern "C" Type_006ffe20 *__stdcall FUN_006ffe20(Type_006ffe20 **chain, unsigned count,
                                                 unsigned size)
{
    // The original's link takes eight bytes: a pointer and what aligns the
    // entries (MFC's CPlex has the same)
    Type_006ffe20 *block = (Type_006ffe20 *)FUN_006f32e0(count * size + sizeof(Type_006ffe20));
    block->field_0 = *chain;
    *chain = block;
    return block;
}

void Type_006ffe20::FUN_006ffe50()
{
    Type_006ffe20 *block = this;
    while (block) {
        Type_006ffe20 *next = block->field_0;
        FUN_0071e2bc(block);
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

Class_0073d17c *Class_0073d17c::FUN_006fff60()
{
    construct();
    return this;
}

Class_0073d17c *Class_0073d17c::FUN_006fff80(unsigned flags)
{
    set_vftable(this, &Class_0072b690::vftable);
    if (field_4) {
        FUN_006ffd10(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The array of UTF-16 strings: empty, and of a text's parts
LSClass_00751158 *LSClass_00751158::LS_00718670()
{
    field_4 = 0;
    field_8 = field_c = field_10 = 0;
    set_vftable(this, &LSClass_0075ac44::vftable);
    return this;
}

LSClass_00751158 *LSClass_00751158::LS_00718690(LSType_00715ff0 text, WCHAR separator)
{
    field_4 = 0;
    field_8 = field_c = field_10 = 0;
    set_vftable(this, &LSClass_0075ac44::vftable);
    FUN_004095a0(0, -1, 1);
    LS_00718370(0, text.field_0->field_c, separator);
    text.release();
    return this;
}

int LSClass_00751158::LS_00718370(int index, const WCHAR *text, WCHAR separator)
{
    int size = field_8;
    if (!text || !*text)
        return 0;
    const WCHAR *end;
    while ((end = wcschr(text, separator)) != 0) {
        LSType_00715ff0 rest;
        rest.make(text);
        LSType_00715ff0 part;
        insert_at(index++, rest.LS_00716ca0(&part, end - text)->field_0->field_c, 1);
        part.release();
        part.field_0 = 0;
        rest.release();
        rest.field_0 = 0;
        text = end + 1;
    }
    {
        LSType_00715ff0 last;
        last.make(text);
        insert_at(index, last.field_0->field_c, 1);
        last.release();
        last.field_0 = 0;
    }
    return field_8 - size;
}

int Class_0073d17c::FUN_00700030(int index, const char *text, char separator)
{
    int size = field_8;
    if (!text || !*text)
        return 0;
    const char *end;
    while ((end = strchr(text, separator)) != 0) {
        Type_006fe590 rest;
        rest.make(text);
        Type_006fe590 part;
        insert_at(index++, rest.FUN_006ff440(&part, end - text)->field_0->field_c, 1);
        part.release();
        part.field_0 = 0;
        rest.release();
        rest.field_0 = 0;
        text = end + 1;
    }
    {
        Type_006fe590 last;
        last.make(text);
        insert_at(index, last.field_0->field_c, 1);
        last.release();
        last.field_0 = 0;
    }
    return field_8 - size;
}

// Whether a string is after another, for qsort: it never says before
extern "C" int __cdecl FUN_00700530(const void *a, const void *b)
{
    return strcmp(((const Type_006fe590 *)a)->field_0->field_c,
                  ((const Type_006fe590 *)b)->field_0->field_c) > 0;
}

extern "C" int __cdecl FUN_00700590(const void *a, const void *b)
{
    const char *right = ((const Type_006fe590 *)b)->field_0->field_c;
    return _stricmp(((const Type_006fe590 *)a)->field_0->field_c, right) > 0;
}

void Class_0073d17c::FUN_007003d0(int exact)
{
    qsort(field_4, field_8, sizeof *field_4, exact ? FUN_00700530 : FUN_00700590);
}

Class_0073d17c *Class_0073d17c::FUN_00700400(const Class_0073d17c *other)
{
    FUN_004095a0(0, -1, 1);
    for (int i = 0; i < other->field_8; i++) {
        Type_006fe590 text;
        text.copy(&other->field_4[i]);
        add(text.field_0->field_c);
        text.release();
    }
    return this;
}
