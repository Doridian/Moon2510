// What a level makes by steps at a place (Class_00732c88), each with its
// time, its direction and its distance, from an entry of the parameters.
#include <windows.h>
#include "effects.h"
#include "objects.h"
#include "player.h"
#include "params.h"
#include "serial.h"
#include "levels.h"
#include "position.h"

// By a direction, 0 to 255: its cosine and sine
extern "C" float DAT_00a69d00[256];
extern "C" float DAT_00a69900[256];

// The pools (src/pool.cpp)
extern "C" void *__stdcall FUN_0045ff50(unsigned size);
extern "C" void *__stdcall FUN_00460410(unsigned size);
extern "C" void *__stdcall FUN_00460670(unsigned size);
extern "C" void *__stdcall FUN_00460ff0(unsigned size);
extern "C" void __stdcall FUN_00461130(void *object);     // the last one's delete

static __forceinline float cosine(int angle) { return DAT_00a69d00[angle]; }
static __forceinline float sine(int angle) { return DAT_00a69900[angle]; }

// To the nearest whole number, as the FPU rounds
static __forceinline void round_to(float value, int *whole)
{
#ifdef PORT
    *whole = (int)lrintf(value);
#else
    __asm {
        fld value
        mov eax, whole
        fistp dword ptr [eax]
    }
#endif
}

__forceinline Class_00732c88 *Class_00732c88::construct()
{
    FUN_006ffbe0();
    field_16.clear();
    field_1c.field_0 = 0;
    field_1c.field_1 = 0;
    field_1c.field_2 = 0;
    set_vftable(this, &vftable);
    field_10 = 0;
    return this;
}

Class_00732c88 *Class_00732c88::FUN_004b7cd0()
{
    return construct();
}

Class_00732c88 *Class_00732c88::FUN_004b7d00(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0054f920();
    if (flags & 1)
        FUN_00461130(this);
    return this;
}

void Class_00732c88::FUN_004b7d30(int entry, Class_0073a940 *level, const Type_004127b0 *position,
                                  const Type_006ff9e0 *facing, WORD bits)
{
    if (!level && (level = DAT_00767abc) == 0)
        return;
    field_c = entry;
    field_10 = (Type_004b7d30 *)DAT_00767ac0.values_by_id(entry);
    if (!field_10)
        return;
    field_16.copy(*position);
    field_1c.field_0 = facing->field_0;
    field_1c.field_1 = facing->field_1;
    field_1c.field_2 = facing->field_2;
    field_14 = bits;
    field_20 = 0;
    if (field_10->field_48[0].field_0 != -1) {
        field_24 = field_10->field_48[0].field_4;
        field_28 = 0;
        level->FUN_005687b0(this);
    }
}

int Class_00732c88::FUN_004b7de0(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc00(stream))
        return 0;
    FUN_00476ea0(stream, (int *)&field_c);
    field_10 = (Type_004b7d30 *)DAT_00767ac0.values_by_id(field_c);
    if (!field_10)
        return 0;
    if (!field_16.FUN_006ff8e0(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_1c.FUN_006ff9e0(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_20);
    read_value(stream, field_24);
    read_value(stream, field_28);
    return 1;
}

int Class_00732c88::FUN_004b7ea0(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc40(stream))
        return 0;
    FUN_00476f40(stream, field_c);
    if (!field_16.FUN_006ff930(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_1c.FUN_006ffa30(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_20);
    write_value(stream, field_24);
    write_value(stream, field_28);
    return 1;
}

// A step's: made, then the next, if there's one, waited for
#define STEP(i)                                                                 \
    FUN_004b8190(level, field_10->field_48[i].field_0, field_10->field_48[i].field_8, \
                 field_10->field_48[i].field_c)

#define NEXT(i)                                                                 \
    if (field_10->field_48[i].field_0 == -1)                                    \
        return 0;                                                               \
    field_28 = i;                                                               \
    field_24 = field_10->field_48[i].field_4

int Class_00732c88::FUN_004b7f40(Class_0073a940 *level)
{
    if (field_20++ != field_24)
        return 1;
    int now = field_20 - 1;
    while (field_24 == now) {
        switch (field_28) {
        case 0:
            STEP(0);
            NEXT(1);
            break;
        case 1:
            STEP(1);
            NEXT(2);
            break;
        case 2:
            STEP(2);
            NEXT(3);
            break;
        case 3:
            STEP(3);
            NEXT(4);
            break;
        case 4:
            STEP(4);
            NEXT(5);
            break;
        case 5:
            STEP(5);
            NEXT(6);
            break;
        case 6:
            STEP(6);
            NEXT(7);
            break;
        case 7:
            STEP(7);
            return 0;
        default:
            return 0;
        }
    }
    return 1;
}

static __forceinline Class_00732c88 *new_steps()
{
    Class_00732c88 *steps = (Class_00732c88 *)FUN_00460ff0(sizeof(Class_00732c88));
    return steps ? steps->construct() : 0;
}

void Class_00732c88::FUN_004b8190(Class_0073a940 *level, int entry, int direction, int distance)
{
    DWORD kind = DAT_00767ac0.values_by_id(entry)->word;
    if ((kind & 0x20401) == 0x20401) {
        Type_004127b0 position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
        mark = mark ? mark->FUN_0045eaf0() : 0;
        mark->FUN_004768f0(entry);
        mark->FUN_0054b6f0(field_14);
        mark->FUN_00477700(&position, &field_1c.field_0, 1);
        mark->FUN_0045ebd0();
        release(mark);
    } else if ((kind & 0x80401) == 0x80401) {
        Type_004127b0 position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        Class_007367d0 *trail = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
        trail = trail ? trail->FUN_00544f50() : 0;
        trail->FUN_004768f0(entry);
        trail->FUN_0054b6f0(field_14);
        trail->FUN_00477700(&position, &field_1c.field_0, 1);
        release(trail);
    } else if ((kind & 0x40401) == 0x40401) {
        Type_004127b0 position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        Type_006ff9e0 facing;
        facing.field_0 = field_1c.field_0;
        facing.field_1 = field_1c.field_1;
        facing.field_2 = field_1c.field_2;
        facing.field_0 += direction;
        Class_00730438 *piece = (Class_00730438 *)FUN_00460410(sizeof(Class_00730438));
        piece = piece ? piece->FUN_004620e0() : 0;
        piece->FUN_004768f0(entry);
        piece->FUN_0054b6f0(field_14);
        piece->FUN_00462650(&position, &facing);
        release(piece);
    } else if ((kind & 0x10004) == 0x10004) {
        Type_004127b0 position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        Class_00732c88 *steps = new_steps();
        steps->FUN_004b7d30(entry, level, &position, &field_1c, field_14);
        release(steps);
    }
}

void Class_00732c88::FUN_004b8470(Class_0073a940 *level, BYTE direction, int distance,
                                  Type_004127b0 *position)
{
    if (distance > 0) {
        int angle = (BYTE)(field_1c.field_0 + direction);
        distance = distance * 0x100 / 4;
        float length = (float)distance;
        // To the right and down
        round_to(cosine(angle) * length, &distance);
        int down;
        round_to(sine(angle) * length, &down);
        position->field_0 = field_16.field_0 + distance;
        position->field_2 = field_16.field_2 - down;
        position->field_4 = field_16.field_4;
        int tile_x = position->tile_x(), tile_y = position->tile_y();
        if (tile_x < level->field_8.left || tile_x >= level->field_8.right
            || tile_y < level->field_8.top || tile_y >= level->field_8.bottom)
            position->copy(field_16);
    } else
        position->copy(field_16);
}
