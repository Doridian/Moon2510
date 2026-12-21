// A value written to a stream: a copy of it, as the game's inline operators
// for it take one by value (0x458bf0 is one out of line).
#ifndef E2150_SAVE_H
#define E2150_SAVE_H

#include "stream.h"

static __forceinline void write(Class_0073d078 *stream, BYTE value)
{
    stream->FUN_006f4990(&value, 1);
}

static __forceinline void write(Class_0073d078 *stream, WORD value)
{
    stream->FUN_006f4990(&value, 2);
}

static __forceinline void write(Class_0073d078 *stream, DWORD value)
{
    stream->FUN_006f4990(&value, 4);
}

static __forceinline void write(Class_0073d078 *stream, int value)
{
    stream->FUN_006f4990(&value, 4);
}

#endif
