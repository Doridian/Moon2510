// The game a session sets up (src/sessiongame.h), read and written; and the
// program's own id, which each stream starts with.
#include <windows.h>
#include "sessiongame.h"
#include "misheader.h"
#include "names.h"
#include "serial.h"

extern "C" GUID DAT_00a3d160;           // the program's id: another one is another version
extern "C" int DAT_00a3d158;            // sent with it

extern "C" void FUN_0063b700()
{
    DAT_00a3d160 = file_id("LostSouls.exe", false);
}

static __forceinline void write_int(Class_0073d078 *stream, int value)
{
    stream->FUN_006f4990(&value, sizeof value);
}

int Type_0063b7f0::FUN_0063b7f0(Class_0073d078 *stream)
{
    stream->FUN_006f4990(&DAT_00a3d160, sizeof DAT_00a3d160);
    write_int(stream, DAT_00a3d158);
    write_int(stream, field_0);
    int i;
    for (i = 0; i < 15; i++)
        write_int(stream, field_24[i]);
    for (i = 0; i < 15; i++) {
        BYTE value = field_60[i];
        stream->FUN_006f4990(&value, sizeof value);
    }
    write_int(stream, field_8);
    if (field_8 && field_c)
        stream->FUN_006f4990(field_c, field_8);
    write_int(stream, field_4);
    write_int(stream, field_10.field_8);
    for (i = 0; i < field_10.field_8; i++) {
        GUID id = field_10.field_4[i];
        stream->FUN_006f4990(&id, sizeof id);
    }
    return stream->good();
}

int Type_0063b7f0::FUN_0063b960(Class_0073d078 *stream)
{
    stream->FUN_006f4590(&DAT_00a3d160, sizeof DAT_00a3d160);
    stream->FUN_006f4590(&DAT_00a3d158, sizeof DAT_00a3d158);
    stream->FUN_006f4590(&field_0, sizeof field_0);
    int count;
    for (count = 0; count < 15; count++)
        stream->FUN_006f4590(&field_24[count], sizeof field_24[count]);
    for (count = 0; count < 15; count++)
        stream->FUN_006f4590(&field_60[count], sizeof field_60[count]);
    stream->FUN_006f4590(&field_8, sizeof field_8);
    if (field_8) {
        if (field_c)
            FUN_0071e2bc(field_c);
        field_c = (BYTE *)FUN_006f32e0(field_8);
        stream->FUN_006f4590(field_c, field_8);
    }
    stream->FUN_006f4590(&field_4, sizeof field_4);
    stream->FUN_006f4590(&count, sizeof count);
    array_set_size(&field_10, count);
    if (count)
        for (int i = 0; i < count; i++)
            stream->FUN_006f4590(&field_10.field_4[i], sizeof(GUID));
    return stream->good();
}

Type_00568a30 *Type_00568a30::FUN_0063f860(const Type_00568a30 *other)
{
    field_0.copy(&other->field_0);
    field_4 = other->field_4;
    field_14 = other->field_14;
    field_18 = other->field_18;
    field_1c = other->field_1c;
    field_1e = other->field_1e;
    field_20 = other->field_20;
    memcpy(field_24, other->field_24, sizeof field_24);
    return this;
}
