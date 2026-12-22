// A .mis file's header read and written (src/misheader.h).
#include <windows.h>
#include "misheader.h"
#include "names.h"
#include "serial.h"
#include "window.h"

void Type_006cde90::FUN_006cde90()
{
    if (field_0)
        field_0->less();
}

__forceinline void Type_00568a30::construct()
{
    field_0.field_0 = 0;
    field_0.init();
    field_20 = 0;
    field_4 = DAT_0073ded8;
    field_0.assign(DAT_00759e7c);
    for (int i = 0; i < 16; i++)
        field_24[i].field_4 = 0;
}

Type_00568a30 *Type_00568a30::FUN_00568a30()
{
    construct();
    return this;
}

void Type_00568a30::FUN_00568b00(int number, int x, int y)
{
    if (x != -1 && y != -1)
        field_24[number].field_4 |= 1;
    else
        field_24[number].field_4 &= ~1;
    field_24[number].field_0 = x;
    field_24[number].field_1 = y;
}

int Type_00568a30::FUN_00568b50()
{
    int count = 0;
    for (int i = 0; i < 16; i++)
        if (field_24[i].field_4 & 1)
            count++;
    return count;
}

int Type_00568a30::ReadMisHeader(Class_0073d078 *stream, unsigned version)
{
    Type_006fe590 name;
    name.init();
    int i;
    switch (version & 0xffff0000) {
    case 0x7000000: {
        Class_0073d078 *s = FUN_006ff0e0(stream, &field_0);
        read_value(s, field_4);
        read_value(s, field_14);
        read_value(s, field_18);
        read_value(s, field_1c);
        read_value(s, field_1e);
        read_value(s, field_20);
        for (i = 0; i < 16; i++) {
            read_value(stream, field_24[i].field_4);
            read_value(stream, field_24[i].field_0);
            read_value(stream, field_24[i].field_1);
        }
        break;
    }
    case 0x6000000: {
        Class_0073d078 *s = FUN_006ff0e0(FUN_006ff0e0(stream, &field_0), &name);
        read_value(s, field_14);
        read_value(s, field_18);
        read_value(s, field_1c);
        read_value(s, field_1e);
        read_value(s, field_20);
        for (i = 0; i < 16; i++) {
            read_value(stream, field_24[i].field_4);
            read_value(stream, field_24[i].field_0);
            read_value(stream, field_24[i].field_1);
        }
        Type_006fe590 file;
        field_4 = file_id(FUN_00462c40(&file, 0x1301, DAT_00759e7c, name.field_0->field_c)
                              ->field_0->field_c, true);
        file.release();
        break;
    }
    }
    int done = stream->field_4 & 3 && !stream->field_8;
    name.release();
    return done;
}

// A text written: its length, then its characters
static __forceinline void write_name(Class_0073d078 *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

int Type_00568a30::WriteMisHeader(Class_0073d078 *stream, unsigned)
{
    write_name(stream, field_0.field_0->field_c);
    write_bytes(stream, &field_4, sizeof field_4);
    write_value(stream, field_14);
    write_value(stream, field_18);
    write_value(stream, field_1c);
    write_value(stream, field_1e);
    write_value(stream, field_20);
    for (int i = 0; i < 16; i++) {
        write_value(stream, field_24[i].field_4);
        write_value(stream, field_24[i].field_0);
        write_value(stream, field_24[i].field_1);
    }
    return stream->field_4 & 3 && !stream->field_8;
}

Type_00568f70 *Type_00568f70::FUN_00568f70()
{
    field_0.construct();
    field_a4.field_0 = 0;
    field_a4.init();
    field_b8.field_0 = 0;
    field_b8.init();
    return this;
}
