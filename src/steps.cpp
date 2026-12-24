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
extern "C" float g_sines[256];
extern "C" float g_cosines[256];

// The pools (src/pool.cpp)
extern "C" void *__stdcall FUN_0045ff50(unsigned size);
extern "C" void *__stdcall FUN_00460410(unsigned size);
extern "C" void *__stdcall allocate_effect(unsigned size);
extern "C" void *__stdcall FUN_00460ff0(unsigned size);
extern "C" void __stdcall FUN_00461130(void *object);     // the last one's delete

static __forceinline float sine(int angle) { return g_sines[angle]; }
static __forceinline float cosine(int angle) { return g_cosines[angle]; }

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
    CountedObject::construct();
    field_16.clear();
    field_1c.heading = 0;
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
    destruct();
    if (flags & 1)
        FUN_00461130(this);
    return this;
}

void Class_00732c88::FUN_004b7d30(int entry, Level *level, const Position *position,
                                  const Angles *facing, WORD bits)
{
    if (!level && (level = g_current_level) == 0)
        return;
    field_c = entry;
    field_10 = (Type_004b7d30 *)g_parameters.values_by_id(entry);
    if (!field_10)
        return;
    field_16.copy(*position);
    field_1c.heading = facing->heading;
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

int Class_00732c88::FUN_004b7de0(Stream *stream)
{
    if (!CountedObject::read(stream))
        return 0;
    read_entry_id(stream, (int *)&field_c);
    field_10 = (Type_004b7d30 *)g_parameters.values_by_id(field_c);
    if (!field_10)
        return 0;
    if (!field_16.read(stream))
        stream->status = STATUS_MISUSE;
    if (!field_1c.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, field_20);
    read_value(stream, field_24);
    read_value(stream, field_28);
    return 1;
}

int Class_00732c88::FUN_004b7ea0(Stream *stream)
{
    if (!CountedObject::write(stream))
        return 0;
    write_entry_id(stream, field_c);
    if (!field_16.write(stream))
        stream->status = STATUS_MISUSE;
    if (!field_1c.write(stream))
        stream->status = STATUS_MISUSE;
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

int Class_00732c88::FUN_004b7f40(Level *level)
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

void Class_00732c88::FUN_004b8190(Level *level, int entry, int direction, int distance)
{
    DWORD kind = g_parameters.values_by_id(entry)->word;
    if ((kind & 0x20401) == 0x20401) {
        Position position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        GroundMark *mark = (GroundMark *)FUN_0045ff50(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry(entry);
        mark->set_seen_by(field_14);
        mark->place_at(&position, &field_1c.heading, 1);
        mark->FUN_0045ebd0();
        release(mark);
    } else if ((kind & 0x80401) == 0x80401) {
        Position position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        PuffSource *trail = (PuffSource *)allocate_effect(sizeof(PuffSource));
        trail = trail ? trail->construct() : 0;
        trail->make_from_entry(entry);
        trail->set_seen_by(field_14);
        trail->place_at(&position, &field_1c.heading, 1);
        release(trail);
    } else if ((kind & 0x40401) == 0x40401) {
        Position position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        Angles facing;
        facing.heading = field_1c.heading;
        facing.field_1 = field_1c.field_1;
        facing.field_2 = field_1c.field_2;
        facing.heading += direction;
        Class_00730438 *piece = (Class_00730438 *)FUN_00460410(sizeof(Class_00730438));
        piece = piece ? piece->FUN_004620e0() : 0;
        piece->make_from_entry(entry);
        piece->set_seen_by(field_14);
        piece->FUN_00462650(&position, &facing);
        release(piece);
    } else if ((kind & 0x10004) == 0x10004) {
        Position position(0, 0, 0);
        FUN_004b8470(level, direction, distance, &position);
        Class_00732c88 *steps = new_steps();
        steps->FUN_004b7d30(entry, level, &position, &field_1c, field_14);
        release(steps);
    }
}

void Class_00732c88::FUN_004b8470(Level *level, BYTE direction, int distance,
                                  Position *position)
{
    if (distance > 0) {
        int angle = (BYTE)(field_1c.heading + direction);
        distance = distance * 0x100 / 4;
        float length = (float)distance;
        // To the right and down
        round_to(sine(angle) * length, &distance);
        int down;
        round_to(cosine(angle) * length, &down);
        position->x = field_16.x + distance;
        position->y = field_16.y - down;
        position->z = field_16.z;
        int tile_x = position->tile_x(), tile_y = position->tile_y();
        if (tile_x < level->edges.left || tile_x >= level->edges.right
            || tile_y < level->edges.top || tile_y >= level->edges.bottom)
            position->copy(field_16);
    } else
        position->copy(field_16);
}
