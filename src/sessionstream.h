// What a session's machines are sent: the game that's set up, made on the
// stack, and a stream over bytes in memory.
#ifndef E2150_SESSIONSTREAM_H
#define E2150_SESSIONSTREAM_H

#include <string.h>
#include "sessiongame.h"
#include "gamesetup.h"
#include "stream.h"

// The game, empty
struct SessionGame : public SessionSettings {
    __forceinline SessionGame()
    {
        set_vftable(&file_ids, &IdArray::vftable);
        file_ids.elements = 0;
        file_ids.grow_by = 0;
        file_ids.room = 0;
        file_ids.count = 0;
        choices = 0;
        choices_size = 0;
        session_state = 0;
        memset(players_values, 0, sizeof players_values);
        memset(chosen_races, 0, sizeof chosen_races);
        file_ids.set_size(0, -1, 1);
    }
    __forceinline ~SessionGame()
    {
        if (choices) {
            deallocate(choices);
            choices = 0;
        }
        file_ids.set_size(0, -1, 1);
        destruct_ids(&file_ids);
    }
};

// A stream over bytes in memory: read from them, or written to bytes of its own
struct __declspec(novtable) MemoryStream : public ObjectStream {
    __forceinline MemoryStream(unsigned char **bytes, int *size, unsigned mode)
    {
        BufferStream *memory = (BufferStream *)allocate_cleared(sizeof(BufferStream));
        if (memory)
            memory = memory->construct_opened(bytes, size, mode, -1, 0);
        construct_on(memory);
    }
    __forceinline ~MemoryStream() { destruct_called(); }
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
