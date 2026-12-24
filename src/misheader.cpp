// A .mis file's header read and written (src/misheader.h).
#include <windows.h>
#include "misheader.h"
#include "names.h"
#include "serial.h"
#include "window.h"

void HeldReference::FUN_006cde90()
{
    if (held)
        held->less();
}

HeldReference *HeldReference::deleting_destructor(unsigned flags)
{
    if (held)
        held->less();
    if (flags & 1)
        deallocate(this);
    return this;
}

MissionHeader *MissionHeader::FUN_00568a30()
{
    construct();
    return this;
}

void MissionHeader::FUN_00568b00(int number, int x, int y)
{
    if (x != -1 && y != -1)
        starting_points[number].field_4 |= 1;
    else
        starting_points[number].field_4 &= ~1;
    starting_points[number].field_0 = x;
    starting_points[number].field_1 = y;
}

int MissionHeader::FUN_00568b50()
{
    int count = 0;
    for (int i = 0; i < 16; i++)
        if (starting_points[i].field_4 & 1)
            count++;
    return count;
}

int MissionHeader::ReadMisHeader(Stream *stream, unsigned version)
{
    ByteText name;
    name.init();
    int i;
    switch (version & 0xffff0000) {
    case 0x7000000: {
        Stream *s = read_string(stream, &field_0);
        read_value(s, field_4);
        read_value(s, field_14);
        read_value(s, field_18);
        read_value(s, field_1c);
        read_value(s, field_1e);
        read_value(s, field_20);
        for (i = 0; i < 16; i++) {
            read_value(stream, starting_points[i].field_4);
            read_value(stream, starting_points[i].field_0);
            read_value(stream, starting_points[i].field_1);
        }
        break;
    }
    case 0x6000000: {
        Stream *s = read_string(read_string(stream, &field_0), &name);
        read_value(s, field_14);
        read_value(s, field_18);
        read_value(s, field_1c);
        read_value(s, field_1e);
        read_value(s, field_20);
        for (i = 0; i < 16; i++) {
            read_value(stream, starting_points[i].field_4);
            read_value(stream, starting_points[i].field_0);
            read_value(stream, starting_points[i].field_1);
        }
        ByteText file;
        field_4 = file_id(resource_name(&file, 0x1301, g_empty_text, name.buffer->text)
                              ->buffer->text, true);
        file.release();
        break;
    }
    }
    int done = stream->mode & 3 && !stream->status;
    name.release();
    return done;
}

// A text written: its length, then its characters
static __forceinline void write_name(Stream *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

int MissionHeader::WriteMisHeader(Stream *stream, unsigned)
{
    write_name(stream, field_0.buffer->text);
    write_bytes(stream, &field_4, sizeof field_4);
    write_value(stream, field_14);
    write_value(stream, field_18);
    write_value(stream, field_1c);
    write_value(stream, field_1e);
    write_value(stream, field_20);
    for (int i = 0; i < 16; i++) {
        write_value(stream, starting_points[i].field_4);
        write_value(stream, starting_points[i].field_0);
        write_value(stream, starting_points[i].field_1);
    }
    return stream->mode & 3 && !stream->status;
}

Type_00568f70 *Type_00568f70::construct()
{
    header.construct();
    field_a4.buffer = 0;
    field_a4.init();
    field_b8.buffer = 0;
    field_b8.init();
    return this;
}
