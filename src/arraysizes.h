// An array's size as it's saved, ahead of its elements. Not in src/serial.h:
// other files' compiled code changes with what's declared there.
#ifndef E2150_ARRAYSIZES_H
#define E2150_ARRAYSIZES_H

#include "serial.h"

// The array's size and the step it grows by
template <class A>
static __forceinline void write_sizes(Stream *stream, A *array)
{
    int size = array->count;
    stream->write(&size, sizeof size);
    write_value(stream, array->grow_by);
}

#endif
