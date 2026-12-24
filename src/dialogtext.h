// What the dialogs' code has inline over and over for its texts: a
// function's own static strings (src/interface.h's STATIC_STRING) looked up
// in the language table the first time through, and strings shared.
#ifndef E2150_DIALOGTEXT_H
#define E2150_DIALOGTEXT_H

#include "globals.h"
#include "interface.h"
#include "string.h"

// The text of a key, looked up unless the string has it already
static __forceinline void look_up(WideText &string, const char *key)
{
    if (!string.buffer->length)
        look_up_text(&string, key);
}

// A string let go of, its count read again after it's written
static __forceinline void drop_text(WideText &text)
{
    WideText::Buffer *buffer = text.buffer;
    if (buffer) {
        buffer->references--;
        if (!*(volatile unsigned *)&buffer->references)
            deallocate(buffer);
    }
}

// A string shared with another
static __forceinline void share_text(WideText &to, const WideText &from)
{
    drop_text(to);
    to.buffer = from.buffer;
    to.buffer->references++;
}

// A text added at the end (WideText's append), its length kept by
// its address
static __forceinline void append_text(WideText &to, const WCHAR *text)
{
    unsigned length = lstrlenW(text);
    if (!to.buffer)
        to.reserve(length);
    else if (to.buffer->references > 1 || to.buffer->room < to.buffer->length + length)
        to.reserve(to.buffer->length + length);
    WideText::Buffer *buffer = to.buffer;
    unsigned *used = &buffer->length;
    memcpy(buffer->text + *used, text, length * sizeof(WCHAR));
    buffer->text[*used + length] = 0;
    *used += length;
}

// A length of the interface's, by its scale
static __forceinline int scaled(float size) { return (int)(g_screen_scale * size); }

#endif
