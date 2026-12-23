// The game a session sets up (src/sessiongame.h), read and written; and the
// program's own id, which each stream starts with.
#include <windows.h>
#include "sessiongame.h"
#include "gamesetup.h"
#include "misheader.h"
#include "names.h"
#include "serial.h"

extern "C" GUID DAT_00a3d160;           // the program's id: another one is another version
extern "C" int DAT_00a3d158;            // sent with it
extern "C" const GUID DAT_0073ded8;      // the null id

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

static __forceinline int is_id(GUID id)
{
    return id != DAT_0073ded8;
}

static __forceinline Type_006fe590 *path_of(Type_006fe590 *out, GUID id)
{
    DAT_00759f58.FUN_006f7a70(out, &id);
    return out;
}

// Which of the game's files the index hasn't got here, and its id: 1, 2 or 4
// the first three, 8 one of the field_4 next, 0x10 another; 0 when it has
// them all. Which of the first three it has is said in the bits.
int Type_00644e90::FUN_0063ff70(const Type_0063b7f0 *game, unsigned *found, GUID *missing)
{
    Type_006fe590 unused;
    unused.init();
    Type_006fe590 path;
    path.init();
    *missing = DAT_0073ded8;
    if (is_id(game->field_10.field_4[0])) {
        Type_006fe590 name;
        path.ref(path_of(&name, game->field_10.field_4[0]));
        name.release();
        name.field_0 = 0;
        if (!path.field_0->field_8) {
            *missing = game->field_10.field_4[0];
            path.release();
            unused.release();
            return 1;
        }
        *found |= 0x10;
    }
    if (is_id(game->field_10.field_4[1])) {
        Type_006fe590 name;
        path.ref(path_of(&name, game->field_10.field_4[1]));
        name.release();
        name.field_0 = 0;
        if (!path.field_0->field_8) {
            *missing = game->field_10.field_4[1];
            path.release();
            unused.release();
            return 2;
        }
        *found |= 0x40;
    }
    if (is_id(game->field_10.field_4[2])) {
        Type_006fe590 name;
        path.ref(path_of(&name, game->field_10.field_4[2]));
        name.release();
        name.field_0 = 0;
        if (!path.field_0->field_8) {
            *missing = game->field_10.field_4[2];
            path.release();
            unused.release();
            return 4;
        }
        *found |= 0x20;
    }
    int i;
    for (i = 0; i < game->field_4; i++) {
        // The game asks for the id three before the one it looks up
        if (game->field_10.field_4[i] != DAT_0073ded8) {
            Type_006fe590 name;
            DAT_00759f58.FUN_006f7a70(&name, &game->field_10.field_4[i + 3]);
            path.ref(&name);
            name.release();
            name.field_0 = 0;
            if (!path.field_0->field_8) {
                *missing = game->field_10.field_4[i + 3];
                path.release();
                unused.release();
                return 8;
            }
        }
    }
    for (i += 3; i < game->field_10.field_8; i++) {
        if (game->field_10.field_4[i] != DAT_0073ded8) {
            Type_006fe590 name;
            DAT_00759f58.FUN_006f7a70(&name, &game->field_10.field_4[i]);
            path.ref(&name);
            name.release();
            name.field_0 = 0;
            if (!path.field_0->field_8) {
                *missing = game->field_10.field_4[i];
                path.release();
                unused.release();
                return 0x10;
            }
        }
    }
    path.release();
    unused.release();
    return 0;
}
