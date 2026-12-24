// What a session's machines are sent: the game that's set up, made on the
// stack, and a stream over bytes in memory.
#ifndef E2150_SESSIONSTREAM_H
#define E2150_SESSIONSTREAM_H

#include <string.h>
#include "sessiongame.h"
#include "gamesetup.h"
#include "stream.h"

// The game, empty
struct SessionGame : public Type_0063b7f0 {
    __forceinline SessionGame()
    {
        set_vftable(&file_ids, &IdArray::vftable);
        file_ids.elements = 0;
        file_ids.grow_by = 0;
        file_ids.room = 0;
        file_ids.count = 0;
        field_c = 0;
        field_8 = 0;
        field_0 = 0;
        memset(field_24, 0, sizeof field_24);
        memset(field_60, 0, sizeof field_60);
        file_ids.FUN_004741c0(0, -1, 1);
    }
    __forceinline ~SessionGame()
    {
        if (field_c) {
            deallocate(field_c);
            field_c = 0;
        }
        file_ids.FUN_004741c0(0, -1, 1);
        destruct_ids(&file_ids);
    }
};

// A stream over bytes in memory: read from them, or written to bytes of its own
struct __declspec(novtable) MemoryStream : public ObjectStream {
    __forceinline MemoryStream(unsigned char **bytes, int *size, unsigned mode)
    {
        Class_0073d0a0 *memory = (Class_0073d0a0 *)allocate_cleared(sizeof(Class_0073d0a0));
        if (memory)
            memory = memory->FUN_006f5250(bytes, size, mode, -1, 0);
        FUN_006eee00(memory);
    }
    __forceinline ~MemoryStream() { FUN_006eeed0(); }
};

enum { READ_BYTES = 0x6001, WRITE_BYTES = 0x6002 };

static __forceinline void write_number(ObjectStream *stream, int value)
{
    stream->write(&value, 4);
}

static __forceinline void write_text(ObjectStream *stream, const char *text)
{
    if (!text) {
        write_number(stream, 0);
        return;
    }
    int length = strlen(text);
    write_number(stream, length);
    if (length)
        stream->write(text, length);
}

#endif
