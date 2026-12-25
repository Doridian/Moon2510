// A .mis file's header read and written (src/misheader.h).
#include <windows.h>
#include "misheader.h"
#include "names.h"
#include "serial.h"
#include "window.h"

void HeldReference::let_go_called()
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

MissionHeader *MissionHeader::construct_called()
{
    construct();
    return this;
}

void MissionHeader::set_start(int number, int x, int y)
{
    if (x != -1 && y != -1)
        starting_points[number].start_flags |= 1;
    else
        starting_points[number].start_flags &= ~1;
    starting_points[number].x = x;
    starting_points[number].y = y;
}

int MissionHeader::count_starts()
{
    int count = 0;
    for (int i = 0; i < 16; i++)
        if (starting_points[i].start_flags & 1)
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
        Stream *s = read_string(stream, &mission_name);
        read_value(s, land_id);
        read_value(s, liquid);
        read_value(s, resources_left);
        read_value(s, land_width);
        read_value(s, land_height);
        read_value(s, header_flags);
        for (i = 0; i < 16; i++) {
            read_value(stream, starting_points[i].start_flags);
            read_value(stream, starting_points[i].x);
            read_value(stream, starting_points[i].y);
        }
        break;
    }
    case 0x6000000: {
        Stream *s = read_string(read_string(stream, &mission_name), &name);
        read_value(s, liquid);
        read_value(s, resources_left);
        read_value(s, land_width);
        read_value(s, land_height);
        read_value(s, header_flags);
        for (i = 0; i < 16; i++) {
            read_value(stream, starting_points[i].start_flags);
            read_value(stream, starting_points[i].x);
            read_value(stream, starting_points[i].y);
        }
        ByteText file;
        land_id = file_id(resource_name(&file, 0x1301, g_empty_text, name.buffer->text)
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
    write_name(stream, mission_name.buffer->text);
    write_bytes(stream, &land_id, sizeof land_id);
    write_value(stream, liquid);
    write_value(stream, resources_left);
    write_value(stream, land_width);
    write_value(stream, land_height);
    write_value(stream, header_flags);
    for (int i = 0; i < 16; i++) {
        write_value(stream, starting_points[i].start_flags);
        write_value(stream, starting_points[i].x);
        write_value(stream, starting_points[i].y);
    }
    return stream->mode & 3 && !stream->status;
}

FullMissionHeader *FullMissionHeader::construct()
{
    header.construct();
    land_name.buffer = 0;
    land_name.init();
    tile_set_file.buffer = 0;
    tile_set_file.init();
    return this;
}
