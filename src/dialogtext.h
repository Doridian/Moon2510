// What the dialogs' code has inline over and over for its texts: a
// function's own static strings (src/interface.h's STATIC_STRING) looked up
// in the language table the first time through, and strings shared.
#ifndef E2150_DIALOGTEXT_H
#define E2150_DIALOGTEXT_H

#include "globals.h"
#include "interface.h"
#include "string.h"

// The text of a key, looked up unless the string has it already
static __forceinline void look_up(LSType_00715ff0 &string, const char *key)
{
    if (!string.field_0->field_8)
        look_up_text(&string, key);
}

// A string let go of, its count read again after it's written
static __forceinline void drop_text(LSType_00715ff0 &text)
{
    LSType_00715ff0::Buffer *buffer = text.field_0;
    if (buffer) {
        buffer->field_0--;
        if (!*(volatile unsigned *)&buffer->field_0)
            FUN_0071e2bc(buffer);
    }
}

// A string shared with another
static __forceinline void share_text(LSType_00715ff0 &to, const LSType_00715ff0 &from)
{
    drop_text(to);
    to.field_0 = from.field_0;
    to.field_0->field_0++;
}

// A text added at the end (LSType_00715ff0's append), its length kept by
// its address
static __forceinline void append_text(LSType_00715ff0 &to, const WCHAR *text)
{
    unsigned length = lstrlenW(text);
    if (!to.field_0)
        to.FUN_006fe5c0(length);
    else if (to.field_0->field_0 > 1 || to.field_0->field_4 < to.field_0->field_8 + length)
        to.FUN_006fe5c0(to.field_0->field_8 + length);
    LSType_00715ff0::Buffer *buffer = to.field_0;
    unsigned *used = &buffer->field_8;
    memcpy(buffer->field_c + *used, text, length * sizeof(WCHAR));
    buffer->field_c[*used + length] = 0;
    *used += length;
}

// A length of the interface's, by its scale
static __forceinline int scaled(float size) { return (int)(DAT_00a3d2e0 * size); }

#endif
