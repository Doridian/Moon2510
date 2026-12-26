// What a level makes by steps at a place (TimedSteps), each with its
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
extern "C" void *__stdcall allocate_ground_mark(unsigned size);
extern "C" void *__stdcall allocate_debris(unsigned size);
extern "C" void *__stdcall allocate_puff_source(unsigned size);
extern "C" void *__stdcall allocate_timed_steps(unsigned size);
extern "C" void __stdcall free_timed_steps(void *object);  // the last one's delete

static __forceinline float sine(int angle) { return g_sines[angle]; }
static __forceinline float cosine(int angle) { return g_cosines[angle]; }

// To the nearest whole number, as the FPU rounds
static __forceinline void round_to(float value, int *whole)
{
#ifdef PORT
    *whole = moon_fistp(value);
#else
    __asm {
        fld value
        mov eax, whole
        fistp dword ptr [eax]
    }
#endif
}

__forceinline TimedSteps *TimedSteps::construct()
{
    CountedObject::construct();
    place.clear();
    facing.heading = 0;
    facing.tilt = 0;
    facing.roll = 0;
    set_vftable(this, &vftable);
    entry_values = 0;
    return this;
}

TimedSteps *TimedSteps::construct_called()
{
    return construct();
}

TimedSteps *TimedSteps::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        free_timed_steps(this);
    return this;
}

void TimedSteps::begin(int entry, Level *level, const Position *position,
                       const Angles *facing, WORD bits)
{
    if (!level && (level = g_current_level) == 0)
        return;
    entry_id = entry;
    entry_values = (TimedStepsValues *)g_parameters.values_by_id(entry);
    if (!entry_values)
        return;
    place.copy(*position);
    this->facing.heading = facing->heading;
    this->facing.tilt = facing->tilt;
    this->facing.roll = facing->roll;
    player_bits = bits;
    ticks = 0;
    if (entry_values->steps[0].entry_id != -1) {
        next_step_tick = entry_values->steps[0].tick;
        step = 0;
        level->add_waiting_object(this);
    }
}

int TimedSteps::own_read(Stream *stream)
{
    if (!CountedObject::read(stream))
        return 0;
    read_entry_id(stream, (int *)&entry_id);
    entry_values = (TimedStepsValues *)g_parameters.values_by_id(entry_id);
    if (!entry_values)
        return 0;
    if (!place.read(stream))
        stream->status = STATUS_MISUSE;
    if (!facing.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, ticks);
    read_value(stream, next_step_tick);
    read_value(stream, step);
    return 1;
}

int TimedSteps::own_write(Stream *stream)
{
    if (!CountedObject::write(stream))
        return 0;
    write_entry_id(stream, entry_id);
    if (!place.write(stream))
        stream->status = STATUS_MISUSE;
    if (!facing.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, ticks);
    write_value(stream, next_step_tick);
    write_value(stream, step);
    return 1;
}

// A step's: made, then the next, if there's one, waited for
#define STEP(i)                                                                 \
    make_step_effect(level, entry_values->steps[i].entry_id, entry_values->steps[i].direction, \
                     entry_values->steps[i].distance)

#define NEXT(i)                                                                 \
    if (entry_values->steps[i].entry_id == -1)                                  \
        return 0;                                                               \
    step = i;                                                                   \
    next_step_tick = entry_values->steps[i].tick

int TimedSteps::tick(Level *level)
{
    if (ticks++ != next_step_tick)
        return 1;
    int now = ticks - 1;
    while (next_step_tick == now) {
        switch (step) {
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

static __forceinline TimedSteps *new_steps()
{
    TimedSteps *steps = (TimedSteps *)allocate_timed_steps(sizeof(TimedSteps));
    return steps ? steps->construct() : 0;
}

void TimedSteps::make_step_effect(Level *level, int entry, int direction, int distance)
{
    DWORD kind = g_parameters.values_by_id(entry)->word;
    if ((kind & 0x20401) == 0x20401) {
        Position position(0, 0, 0);
        step_position(level, direction, distance, &position);
        GroundMark *mark = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry(entry);
        mark->set_seen_by(player_bits);
        mark->place_at(&position, &facing.heading, 1);
        mark->mark_cell();
        release(mark);
    } else if ((kind & 0x80401) == 0x80401) {
        Position position(0, 0, 0);
        step_position(level, direction, distance, &position);
        PuffSource *trail = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
        trail = trail ? trail->construct() : 0;
        trail->make_from_entry(entry);
        trail->set_seen_by(player_bits);
        trail->place_at(&position, &facing.heading, 1);
        release(trail);
    } else if ((kind & 0x40401) == 0x40401) {
        Position position(0, 0, 0);
        step_position(level, direction, distance, &position);
        Angles facing;
        facing.heading = this->facing.heading;
        facing.tilt = this->facing.tilt;
        facing.roll = this->facing.roll;
        facing.heading += direction;
        Debris *piece = (Debris *)allocate_debris(sizeof(Debris));
        piece = piece ? piece->construct_called() : 0;
        piece->make_from_entry(entry);
        piece->set_seen_by(player_bits);
        piece->send_off(&position, &facing);
        release(piece);
    } else if ((kind & 0x10004) == 0x10004) {
        Position position(0, 0, 0);
        step_position(level, direction, distance, &position);
        TimedSteps *steps = new_steps();
        steps->begin(entry, level, &position, &facing, player_bits);
        release(steps);
    }
}

void TimedSteps::step_position(Level *level, BYTE direction, int distance,
                               Position *position)
{
    if (distance > 0) {
        int angle = (BYTE)(facing.heading + direction);
        distance = distance * 0x100 / 4;
        float length = (float)distance;
        // To the right and down
        round_to(sine(angle) * length, &distance);
        int down;
        round_to(cosine(angle) * length, &down);
        position->x = place.x + distance;
        position->y = place.y - down;
        position->z = place.z;
        int tile_x = position->tile_x(), tile_y = position->tile_y();
        if (tile_x < level->edges.left || tile_x >= level->edges.right
            || tile_y < level->edges.top || tile_y >= level->edges.bottom)
            position->copy(place);
    } else
        position->copy(place);
}
