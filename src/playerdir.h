// The paths of the player's own files (src/saved.cpp, src/update.cpp)
#ifndef E2150_PLAYERDIR_H
#define E2150_PLAYERDIR_H

#include "string.h"

extern "C" ByteText g_player_directory;  // the player's directory

// Text of a known length copied into a string, and a character added to one,
// inline
static __forceinline void assign(ByteText &string, const char *text, unsigned length)
{
    if (!string.buffer)
        string.make_buffer(length);
    else if (string.buffer->references > 1 || string.buffer->room < length)
        string.reserve_empty(string.buffer->length + length);
    ByteText::Buffer *buffer = string.buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

static __forceinline void append(ByteText &string, char c)
{
    if (!string.buffer)
        string.reserve(1);
    else if (string.buffer->references > 1 || string.buffer->room < string.buffer->length + 1)
        string.reserve(string.buffer->length + 1);
    ByteText::Buffer *buffer = string.buffer;
    unsigned &length = buffer->length;
    buffer->text[length] = c;
    buffer->text[length + 1] = 0;
    length++;
}

// The player's directory, with a backslash at its end
static __forceinline void in_players(ByteText &directory)
{
    directory.assign(g_player_directory.buffer->text);
    unsigned length = directory.buffer->length;
    if (length > 0 && directory.own()[length - 1] != '\\')
        append(directory, '\\');
}

#endif
