// What the dialogs' code has inline over and over for its texts: a
// function's own static strings (src/interface.h's STATIC_STRING) looked up
// in the language table the first time through, and strings shared.
#ifndef E2150_DIALOGTEXT_H
#define E2150_DIALOGTEXT_H

#include "interface.h"
#include "string.h"

// The text of a key, looked up unless the string has it already
static __forceinline void look_up(Type_006fe590 &string, const char *key)
{
    if (!string.field_0->field_8)
        DAT_00757544(&string, key);
}

// A string let go of, its count read again after it's written
static __forceinline void drop_text(Type_006fe590 &text)
{
    Type_006fe590::Buffer *buffer = text.field_0;
    if (buffer) {
        buffer->field_0--;
        if (!*(volatile unsigned *)&buffer->field_0)
            FUN_0071e2bc(buffer);
    }
}

// A string shared with another
static __forceinline void share_text(Type_006fe590 &to, const Type_006fe590 &from)
{
    drop_text(to);
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}

// A text added at the end (Type_006fe590's append), its length kept by
// its address
static __forceinline void append_text(Type_006fe590 &to, const char *text)
{
    unsigned length = strlen(text);
    if (!to.field_0)
        to.FUN_006fe5c0(length);
    else if (to.field_0->field_0 > 1 || to.field_0->field_4 < to.field_0->field_8 + length)
        to.FUN_006fe5c0(to.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = to.field_0;
    unsigned *used = &buffer->field_8;
    memcpy(buffer->field_c + *used, text, length);
    buffer->field_c[*used + length] = 0;
    *used += length;
}

// A string formatted (__cdecl)
extern "C" void __cdecl FUN_00408c50(Type_006fe590 *out, const char *format, ...);

// Two strings joined, and a string and a text, into out (operator +)
extern "C" Type_006fe590 *__stdcall FUN_006ff5c0(Type_006fe590 *out, const Type_006fe590 *a,
                                                 const Type_006fe590 *b);
extern "C" Type_006fe590 *__stdcall FUN_006ff6a0(Type_006fe590 *out, const Type_006fe590 *a,
                                                 const char *b);

#endif
