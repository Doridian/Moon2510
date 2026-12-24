// The names of the game's parameters' entries (src/params.h) in the player's
// language. For src/production.cpp and src/editorlist.cpp.
#ifndef E2150_ENTRYNAME_H
#define E2150_ENTRYNAME_H

#include "params.h"
#include "string.h"

// A text shared with a new empty one
static __forceinline void empty_text(WideText &text)
{
    WideText empty;
    empty.init();
    text.release();
    text.copy(&empty);
    empty.release();
}

// An entry's name in the player's language, by its id, or its group's short
// one: an empty text where there's none
static __forceinline void entry_name(WideText &name, int id, const char *start, int first)
{
    if ((id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
        ByteText key;
        key.make(start);
        key.append(g_parameters.groups.elements[id >> 16].entries[first ? 0 : id & 0xffff].field_4);
        if (!look_up_text(&name, key.buffer->text))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

#endif
