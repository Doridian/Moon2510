// The paths of the player's own files (src/saved.cpp, src/update.cpp)
#ifndef E2150_PLAYERDIR_H
#define E2150_PLAYERDIR_H

#include "string.h"

extern "C" Type_006fe590 DAT_00789dac;  // the player's directory

// Text of a known length copied into a string, and a character added to one,
// inline
static __forceinline void assign(Type_006fe590 &string, const char *text, unsigned length)
{
    if (!string.field_0)
        string.FUN_006fe590(length);
    else if (string.field_0->field_0 > 1 || string.field_0->field_4 < length)
        string.FUN_006fe660(string.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = string.field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

static __forceinline void append(Type_006fe590 &string, char c)
{
    if (!string.field_0)
        string.FUN_006fe5c0(1);
    else if (string.field_0->field_0 > 1 || string.field_0->field_4 < string.field_0->field_8 + 1)
        string.FUN_006fe5c0(string.field_0->field_8 + 1);
    Type_006fe590::Buffer *buffer = string.field_0;
    unsigned &length = buffer->field_8;
    buffer->field_c[length] = c;
    buffer->field_c[length + 1] = 0;
    length++;
}

// The player's directory, with a backslash at its end
static __forceinline void in_players(Type_006fe590 &directory)
{
    directory.assign(DAT_00789dac.field_0->field_c);
    unsigned length = directory.field_0->field_8;
    if (length > 0 && directory.own()[length - 1] != '\\')
        append(directory, '\\');
}

#endif
