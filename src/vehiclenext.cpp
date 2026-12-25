// How a vehicle goes on once a step is done: which step is next, and where it
// ends (Vehicle, src/vehicle.h). src/vehiclemove.cpp then takes it there, tick
// by tick.
//
// On the ground (begin_next_step) a step is a turn on the spot, half a tile
// (from the middle to an edge or back) or a whole one (from edge to edge, along
// a curve if it turns on the way). In the air (begin_next_step_in_air, hover_over_tile)
// there's also up, down, and landing. ticks_of_steps goes through the ground's
// steps without taking them, to say how long they'd last.
//
// What each step does is written into the step_... fields: where it ends
// (step_end_x), how far that is (step_x) and how many ticks it takes.
#include <windows.h>
#include <stdlib.h>
#include "vehicle.h"
#include "level.h"
#include "mapview.h"
#include "player.h"
#include "unitbase.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "unitactions.h"
#include "vehiclebits.h"

// Where in a tile, in 1/256ths, a step comes in or ends: by the way it goes
// back, and in the middle
struct StepEdge {
    BYTE x;
    BYTE y;
};
extern "C" const StepEdge g_step_edges[9];

// The curve of a step: by where it begins (0 to 7 the edges, 8 and more in the
// middle, by the way it faces) and the way it goes on. The curve's number in the
// low four bits, above them how it's turned or mirrored (Vehicle::follow_curve);
// 0xfe if it's straight, 0xff if there is none
extern "C" const BYTE g_step_curves[16][8];

// By how it moves (MOVES_...) and what it does, its speed; and how long a step
// is: straight and aslant, and by curve
extern "C" const BYTE g_moving_speeds[3][7];
extern "C" const BYTE g_straight_lengths[2];
extern "C" const BYTE g_curve_lengths[14];

// By how it moves and what it does (FRAMES_...), the frames of its mesh from
// one to another
struct MovingFrames {
    BYTE first_frame;
    BYTE last_frame;
};
extern "C" const MovingFrames g_moving_frames[3][7];

enum {
    FRAMES_TURN_ON = 0,                 // its angle grows
    FRAMES_TURN_BACK = 1,               // or gets less
    FRAMES_LEAVE = 2,                   // as the steps below
    FRAMES_CROSS = 3,
    FRAMES_ENTER = 4,
    FRAMES_START = 5,
    FRAMES_END = 6
};

// How fast a flying vehicle's rotor is to turn (wheel_frame): by what it does
// next, as it rests (in the air, on the ground), and before it can leave the ground
extern "C" const BYTE g_rotor_speeds_by_step[8];
extern "C" const BYTE g_rotor_speeds_at_rest[2];
extern "C" const BYTE g_rotor_speed_to_lift;

// What a vehicle does next
enum {
    TURN = 0,                           // an eighth of a turn on the spot
    LEAVE = 1,                          // from the middle of a tile to its edge
    ENTER = 2,                          // from an edge to the middle
    START = 3,                          // MOVES_BY_FRAMES only: the frames before it leaves,
    END = 4,                            // and those once it's in the middle again
    CROSS = 5,                          // from an edge to another
    WAIT = 6,                           // some ticks, and then it looks again
    STOP = 7
};

static __forceinline int occupied(DWORD cell, int layer)
{
    return (BYTE)(cell >> (layer * 3 + 12) & 7);
}

// How it moves: MOVES_...
static __forceinline int moves_how(Vehicle *vehicle)
{
    return vehicle->entry_values[VALUE_MOVES] & MOVES_MASK;
}

// The frames its mesh goes through in the step that begins
static __forceinline void show_moving_frames(Vehicle *vehicle, int which)
{
    vehicle->animation_frames[1] = g_moving_frames[moves_how(vehicle)][which].first_frame;
    vehicle->step_end_frame = g_moving_frames[moves_how(vehicle)][which].last_frame;
}

// The turn to the way it's to face at the end
static __forceinline int turn_ordered(Vehicle *vehicle)
{
    return (signed char)((BYTE)(vehicle->destination_flags & DESTINATION_ANGLE) - vehicle->heading);
}

// From where it stands: the way its route goes, after a turn if it isn't faced; the
// turn it was told to make once it's there; or to wait
static __forceinline void choose_from_standing(Vehicle *vehicle, int &turn, int &next, int x,
                                               int y, int layer, int &way, int facing)
{
    way = vehicle->next_way(x, y, layer, 0);
    if (way >= 0) {
        turn = (signed char)(g_tile_ways[way].angle - vehicle->heading);
        vehicle->step_curve = -1;
        if (turn)
            next = TURN;
        else
            next = (BYTE)moves_how(vehicle) == MOVES_BY_FRAMES ? START : LEAVE;
    } else if (way == LOOK_AGAIN) {
        next = STOP;
    } else if (way == IS_THERE) {
        if (!(vehicle->destination_flags & DESTINATION_NO_ANGLE)
            && (turn = turn_ordered(vehicle)) != 0) {
            int i;
            for (i = 0; g_tile_ways[i].angle !=
                (BYTE)(vehicle->destination_flags & DESTINATION_ANGLE); i++)
                ;
            vehicle->way = i | (__int64)0x4000000 << 32;
            next = TURN;
        } else {
            if (!(vehicle->destination_flags & DESTINATION_GIVES_WAY))
                vehicle->set_gives_way(0);
            next = STOP;
        }
    } else if (vehicle->flags & FLAG_IN_GROUP && !(vehicle->flags & (FLAGS_ROOM | FLAG_THROUGH_BUILDING))
        && !(vehicle->way & (__int64)0xf8000000 << 32)
        && (unsigned __int64)vehicle->kept_way >> 59 >= 1 && (vehicle->kept_way & 7) != facing) {
        turn = (signed char)(g_tile_ways[(int)vehicle->kept_way & 7].angle - vehicle->heading);
        next = TURN;
    } else if (!(vehicle->flags & FLAG_IN_GROUP) && !(vehicle->flags & (FLAGS_ROOM | FLAG_THROUGH_BUILDING))
               && !(vehicle->way & (__int64)0xf8000000 << 32) && (vehicle->way & 7) != facing) {
        turn = (signed char)(g_tile_ways[(int)vehicle->way & 7].angle - vehicle->heading);
        next = TURN;
    } else {
        next = WAIT;
    }
}

// On a new tile: the last one let go of, what it throws up changed with the ground,
// its place in the level's lists; and then across, or to the middle
static __forceinline void come_to_tile(Vehicle *vehicle, int &next, int x, int y, int layer,
                                       DWORD *cell, int here, int &way, int from)
{
    int last_x = x, last_y = y;
    step(last_x, last_y, g_opposite_ways[way]);
    DWORD *last = &g_tiles[last_y][last_x];
    if (occupied(*last, layer) == OCCUPANT_MOVES)
        vehicle->set_footprint_tiles(0, last_x, last_y, layer, 1);
    if (!(vehicle->flags & FLAG_THROUGH_BUILDING) || occupied(*cell, layer) != OCCUPANT_BUILDING)
        vehicle->set_footprint_tiles(1, x, y, layer, 1);
    vehicle->flags &= ~FLAG_NEXT_TILE_TAKEN;
    if (differ_on_map(last_x, last_y, x, y)) {
        vehicle->show_on_tile(0x10, last_x, last_y, layer, 0);
        vehicle->show_on_tile(0x10, x, y, layer, 1);
    }
    vehicle->leave_track_on(here, x, y, layer);
    int made;
    if (1 << here & g_water_kinds && (made = vehicle->entry_values[VALUE_WAKE_EFFECT]) != -1) {
        if (!(1 << ground(*last, layer) & g_water_kinds))
            vehicle->replace_effects(vehicle->ground_effects, made, WAKE_PLACE, WAKE_PLACE + 1, 0,
                1);
    } else if ((here == 1 || here == 3) && (made = vehicle->entry_values[VALUE_DUST_EFFECT]) !=
        -1) {
        if (!(!layer && (*last & 15) == 1) && !(!layer && (*last & 15) == 3))
            vehicle->replace_effects(vehicle->ground_effects, made, DUST_PLACE, DUST_PLACE + 1, 1,
                1);
    } else {
        vehicle->replace_effects(vehicle->ground_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
    }
    last_x >>= 2;
    last_y >>= 2;
    if (x >> 2 != last_x || y >> 2 != last_y) {
        put_in_grid(vehicle, x >> 2, y >> 2);
        count_in(x >> 2, y >> 2, vehicle->player_part()->player_number);
        take_from_grid(vehicle, last_x, last_y);
        count_out(last_x, last_y, vehicle->player_part()->player_number);
    }
    way = vehicle->next_way(x, y, layer, 1);
    if (way >= 0) {
        vehicle->step_curve = g_step_curves[from][way];
        next = (BYTE)vehicle->step_curve != 0xff ? CROSS : ENTER;
    } else {
        next = ENTER;
    }
}

// It stops: its tile taken by one that stands, its sounds ended, its route forgotten
static __forceinline void stand_still(Vehicle *vehicle, int &time, int x, int y, int layer,
                                      DWORD *&cell, int here)
{
    vehicle->step_curve = -1;
    time = 0;
    if (vehicle->flags & FLAG_MOVING) {
        vehicle->flags &= ~FLAG_MOVING;
        if (!(vehicle->flags & FLAG_THROUGH_BUILDING)
            || occupied(*cell, layer) != OCCUPANT_BUILDING)
            *cell = *cell & ~(7 << (layer * 3 + 12))
                | (((vehicle->flags & FLAGS_STAYS) != 0) + 2) << (layer * 3 + 12);
        vehicle->end_sounds(SOUND_RUNS);
        if (vehicle->flags & FLAG_REPAIRS_ITSELF)
            vehicle->flags |= FLAG_REPAIRING;
        vehicle->replace_effects(vehicle->moving_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
        if (vehicle->entry_values[VALUE_AFLOAT_EFFECT] != -1 && 1 << here & g_water_kinds)
            vehicle->replace_effects(vehicle->ground_effects,
                vehicle->entry_values[VALUE_AFLOAT_EFFECT], NO_PLACE, NO_PLACE, 0, 1);
        else
            vehicle->replace_effects(vehicle->ground_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
    }
    if (!(vehicle->flags & FLAG_THROUGH_BUILDING)) {
        vehicle->destination_x = vehicle->routed_x = x;
        vehicle->destination_y = vehicle->routed_y = y;
        if (layer)
            vehicle->destination_flags |= 3;
        else
            vehicle->destination_flags &= ~3;
    }
    if (vehicle->flags & FLAG_IN_GROUP && !(vehicle->flags & FLAG_THROUGH_BUILDING) && vehicle->leader)
        vehicle->leader->unit_arrived(vehicle);
    vehicle->route_regions.set_size(0, -1, 1);
    vehicle->curve_points = 0;
    vehicle->curve_end_point = 0;
}

// From the middle of a tile to its edge, the way it goes
static __forceinline void leave_middle(Vehicle *vehicle, int way)
{
    vehicle->step_end_x = (vehicle->position.x & 0xff00) + (g_tile_ways[way].dx << 8)
        | g_step_edges[g_opposite_ways[way]].x;
    vehicle->step_end_y = (vehicle->position.y & 0xff00) + (g_tile_ways[way].dy << 8)
        | g_step_edges[g_opposite_ways[way]].y;
    vehicle->step_end_heading = g_tile_ways[way].angle;
    vehicle->curve_end_point = vehicle->curve_points = 0x30;
    show_moving_frames(vehicle, FRAMES_LEAVE);
    if ((BYTE)moves_how(vehicle) == MOVES_BY_FRAMES)
        vehicle->step_curve = -1;
}

// From the edge to the middle
static __forceinline void go_to_middle(Vehicle *vehicle, int facing)
{
    vehicle->step_end_x = vehicle->position.x & 0xff80 | 0x80;
    vehicle->step_end_y = vehicle->position.y & 0xff80 | 0x80;
    vehicle->curve_end_point = 0;
    vehicle->curve_points = 0xd0;
    vehicle->step_curve = g_step_curves[8 + g_opposite_ways[facing]][g_opposite_ways[facing]] | 0x80;
    show_moving_frames(vehicle, FRAMES_ENTER);
    if ((BYTE)moves_how(vehicle) == MOVES_BY_FRAMES)
        vehicle->step_curve = -1;
}

// An eighth of a turn
static __forceinline void begin_turn(Vehicle *vehicle, int turn)
{
    vehicle->step_curve = -1;
    if (turn > 0) {
        vehicle->step_end_heading = vehicle->heading + 0x20;
        show_moving_frames(vehicle, FRAMES_TURN_ON);
    } else {
        vehicle->step_end_heading = vehicle->heading - 0x20;
        show_moving_frames(vehicle, FRAMES_TURN_BACK);
    }
}

// It moves from now on: its tile taken by one that does, its sounds and its dust
static __forceinline void set_off(Vehicle *vehicle, int layer, DWORD *&cell, int here)
{
    vehicle->flags |= FLAG_MOVING;
    if (!(vehicle->flags & FLAG_THROUGH_BUILDING) || occupied(*cell, layer) != OCCUPANT_BUILDING)
        *cell = *cell & ~(7 << (layer * 3 + 12)) | 1 << (layer * 3 + 12);
    vehicle->MapObject::begin_sounds(SOUND_RUNS);
    vehicle->flags &= ~FLAG_REPAIRING;
    if (vehicle->entry_values[VALUE_MOVING_EFFECT] != -1)
        vehicle->replace_effects(vehicle->moving_effects,
            vehicle->entry_values[VALUE_MOVING_EFFECT], SMOKE_PLACE, SMOKE_PLACE + 1, 1, 1);
    if (1 << ground(*cell, layer) & g_water_kinds && vehicle->entry_values[VALUE_WAKE_EFFECT] != -1)
        vehicle->replace_effects(vehicle->ground_effects, vehicle->entry_values[VALUE_WAKE_EFFECT],
            WAKE_PLACE, WAKE_PLACE + 1, 0, 1);
    else if (vehicle->entry_values[VALUE_DUST_EFFECT] != -1 && (here == 1 || here == 3))
        vehicle->replace_effects(vehicle->ground_effects, vehicle->entry_values[VALUE_DUST_EFFECT],
            DUST_PLACE, DUST_PLACE + 1, 1, 1);
    else
        vehicle->replace_effects(vehicle->ground_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
}

// How long it takes, by the ground, and longer aslant; and how much changes on the way
static __forceinline void set_time(Vehicle *vehicle, int &time, int next, int x, int y,
                                   int layer, DWORD *cell, int way)
{
    if (next <= CROSS) {
        BYTE kind = g_speed_by_ground[ground(*cell, layer)];
        WORD speed = kind == 0xff ? 1 : vehicle->speed_on_ground(kind, x, y, layer);
        time = g_moving_speeds[moves_how(vehicle)][next] * speed;
        if (vehicle->cover > 0) {
            if (vehicle->cover > 10)
                vehicle->cover -= 10;
            else
                vehicle->cover = 0;
        }
    } else {
        time *= 8;
    }
    if (next >= LEAVE && next <= CROSS) {
        if ((BYTE)vehicle->step_curve < 0xfe)
            time *= g_curve_lengths[vehicle->step_curve & 15];
        else if (way / 4)
            time *= g_straight_lengths[1];
        else
            time *= g_straight_lengths[0];
    } else {
        time *= 8;
    }
    vehicle->step_x = vehicle->step_end_x - vehicle->position.x;
    vehicle->step_y = vehicle->step_end_y - vehicle->position.y;
    vehicle->step_turn = vehicle->step_end_heading - vehicle->heading;
    vehicle->step_frames = vehicle->step_end_frame - vehicle->animation_frames[1];
}

int Vehicle::begin_next_step()
{
    int turn = 0x80000000;
    int time = 0x80000000;
    int next = 0xff;
    int x = high_byte(position.x);
    int y = high_byte(position.y);
    int layer = position.z >> 13;
    DWORD *cell = &g_tiles[y][x];
    int here = ground(*cell, layer);
    int way = (int)this->way & 7;
    int from;
    for (from = 0; from < 9; from++)
        if ((position.x & 0xff) == g_step_edges[from].x
            && (BYTE)position.y == g_step_edges[from].y)
            break;
    int facing;
    for (facing = 0; facing < 8; facing++)
        if (heading == g_tile_ways[facing].angle)
            break;
    int now;
    if (from < 8)
        now = CROSS;
    else if (moves_how(this) == MOVES_BY_FRAMES
        && step_end_frame == g_moving_frames[0][FRAMES_START].last_frame)
        now = START;
    else if (moves_how(this) == MOVES_BY_FRAMES
        && step_end_frame == g_moving_frames[1][FRAMES_ENTER].last_frame)
        now = ENTER;
    else if (!step_x && !step_y && step_turn)
        now = TURN;
    else
        now = STOP;
    switch (now) {
    case TURN:
    case STOP:
        choose_from_standing(this, turn, next, x, y, layer, way, facing);
        break;
    case CROSS:
        come_to_tile(this, next, x, y, layer, cell, here, way, from);
        break;
    case START:
        next = LEAVE;
        break;
    case ENTER:
        next = END;
        break;
    }
    switch (next) {
    case STOP:
        stand_still(this, time, x, y, layer, cell, here);
        break;
    case WAIT:
        step_curve = -2;
        time = -way;
        curve_points = 0;
        curve_end_point = 0;
        break;
    case CROSS:
        if ((BYTE)step_curve != 0xfe) {
            if (!(step_curve & 0x80)) {
                curve_end_point = curve_points = 0x30;
            } else {
                curve_end_point = 0;
                curve_points = 0xd0;
            }
        }
        step_end_x = (position.x & 0xff00) + (g_tile_ways[way].dx << 8)
            | g_step_edges[g_opposite_ways[way]].x;
        step_end_y = (position.y & 0xff00) + (g_tile_ways[way].dy << 8)
            | g_step_edges[g_opposite_ways[way]].y;
        step_end_heading = g_tile_ways[way].angle;
        show_moving_frames(this, FRAMES_CROSS);
        break;
    case LEAVE:
        leave_middle(this, way);
        break;
    case ENTER:
        go_to_middle(this, facing);
        break;
    case START:
        animation_frames[1] = g_moving_frames[0][FRAMES_START].first_frame;
        step_end_frame = g_moving_frames[0][FRAMES_START].last_frame;
        step_curve = -1;
        break;
    case END:
        animation_frames[1] = g_moving_frames[0][FRAMES_END].first_frame;
        step_end_frame = g_moving_frames[0][FRAMES_END].last_frame;
        step_curve = -1;
        break;
    case TURN:
        begin_turn(this, turn);
        break;
    default:
        step_curve = -2;
        time = -way;
        curve_points = 0;
        curve_end_point = 0;
        break;
    }
    if (next != STOP && now == STOP)
        set_off(this, layer, cell, here);
    set_time(this, time, next, x, y, layer, cell, way);
    step_ticks_left = step_ticks = time / 64;
    settle_on_ground(&position, &heading, 1, 0);
    return step_ticks_left != 0;
}

// The heights free above the ground over a tile, up to the first taken one,
// each given by the one below it
static __forceinline int free_heights(int taken)
{
    int free = 0;
    int height;
    for (height = 0; height < 15; height++) {
        if (taken & 1 << height)
            break;
        if (height >= 1)
            free |= 1 << (height - 1);
    }
    if (height == 15)
        free |= 0x4000;
    return free;
}

// What a flying vehicle does as a step ends
enum {
    LANDING = 1,
    IN_AIR = 8,
    ON_GROUND = 9,
    HOVERING = 11                       // its route is only its height
};

// What it does next
enum {
    LIFT = 1,                           // off the ground, to turn
    CLIMB = 2,                          // up or down to a height
    LAND = 3,
    FLY_OUT = 4,                        // from the middle of a tile to its edge
    FLY_IN = 5,
    FLY_THROUGH = 6,
    HOLD = 7,                           // some ticks
    REST = 8,
    SPIN_UP = 10                        // on the ground, till its rotor is fast enough
};

// It has come to a tile's middle: only the height it ends at is still taken
// there, or none if it stands on the ground. Leaving it, it's in the air again
static __forceinline void end_at_height(Vehicle *vehicle, int x, int y, int &now)
{
    if (!(vehicle->flags & FLAG_NEXT_TILE_TAKEN)) {
        if (vehicle->flags & FLAG_ON_GROUND) {
            if (vehicle->flags & FLAG_TAKES_OFF) {
                vehicle->set_footprint_tiles(0, x, y, 0, 1);
                now = IN_AIR;
                vehicle->flags &= ~(FLAG_ON_GROUND | FLAG_TAKES_OFF);
            } else {
                if (vehicle->route)
                    vehicle->occupy_heights(0, x, y, ((int)vehicle->route & 15) - 1,
                                 ((int)(vehicle->route >> 4) & 15) - 1, 1);
                now = ON_GROUND;
                vehicle->route = 0;
            }
        } else {
            vehicle->occupy_heights(0, x, y, ((int)vehicle->route & 15) - 1,
                ((int)(vehicle->route >> 4) & 15) - 1, 1);
            vehicle->route = vehicle->route & ~(unsigned __int64)15 | (int)(vehicle->route >> 4) & 15;
            vehicle->occupy_heights(1, x, y, ((int)vehicle->route & 15) - 1,
                ((int)(vehicle->route >> 4) & 15) - 1, 1);
        }
    }
}

// Where the step ends that goes to the edge of the tile that way
static __forceinline void go_to_edge(Vehicle *vehicle, int way)
{
    vehicle->step_end_x = (vehicle->position.x & 0xff00) + (g_tile_ways[way].dx << 8)
        | g_step_edges[g_opposite_ways[way]].x;
    vehicle->step_end_y = (vehicle->position.y & 0xff00) + (g_tile_ways[way].dy << 8)
        | g_step_edges[g_opposite_ways[way]].y;
}

// Its rotor a twelfth of the way on to the speed of what it does next
static __forceinline void move_frame(Vehicle *vehicle, int next)
{
    BYTE frame = g_rotor_speeds_by_step[next];
    if (vehicle->rotor_speed < frame)
        vehicle->step_end_frame = vehicle->rotor_speed + (frame - vehicle->rotor_speed) / 12 + 1;
    else if (vehicle->rotor_speed > frame)
        vehicle->step_end_frame = vehicle->rotor_speed - (vehicle->rotor_speed - frame) / 12 - 1;
    else
        vehicle->step_end_frame = frame;
}

// cover ten less with every step, down to 0
static __forceinline void lower_cover(Vehicle *vehicle)
{
    if (vehicle->cover > 0) {
        if (vehicle->cover > 10)
            vehicle->cover -= 10;
        else
            vehicle->cover = 0;
    }
}

// From where it is to where the step ends, for the ticks to go through
static __forceinline void keep_differences(Vehicle *vehicle)
{
    vehicle->step_x = vehicle->step_end_x - vehicle->position.x;
    vehicle->step_y = vehicle->step_end_y - vehicle->position.y;
    vehicle->step_turn = vehicle->step_end_heading - vehicle->heading;
    vehicle->step_tilt = vehicle->step_end_tilt - vehicle->tilt;
    vehicle->step_z = vehicle->step_end_z - vehicle->position.z;
    vehicle->step_frames = vehicle->step_end_frame - vehicle->rotor_speed;
}

// How the step's curve begins and ends, unless it's straight
static __forceinline void set_curve(Vehicle *vehicle)
{
    if ((BYTE)vehicle->step_curve != 0xfe) {
        if (!(vehicle->step_curve & 0x80)) {
            vehicle->curve_end_point = vehicle->curve_points = 0x30;
        } else {
            vehicle->curve_end_point = 0;
            vehicle->curve_points = 0xd0;
        }
    }
}

// Which of the ways it faces; with MOVES_ANY_WAY, the way of its last step
static __forceinline int way_it_faces(Vehicle *vehicle, int kind, int from)
{
    int facing;
    if (kind != MOVES_ANY_WAY) {
        for (facing = 0; facing < 8; facing++)
            if (vehicle->heading == g_tile_ways[facing].angle)
                break;
    } else if (from != 8) {
        facing = g_opposite_ways[from];
    } else {
        int before;
        for (before = 0; before < 9; before++)
            if (((vehicle->position.x - vehicle->step_x) & 0xff) == g_step_edges[before].x
                && (BYTE)(vehicle->position.y - vehicle->step_y) == g_step_edges[before].y)
                break;
        facing = before != 8 ? g_opposite_ways[before] : 0;
    }
    return facing;
}

// The tile it came from given up; in a building, the ground's
static __forceinline void leave_last_tile(Vehicle *vehicle, int x, int y, int last_x, int last_y)
{
    if (!(vehicle->flags & FLAG_THROUGH_BUILDING)) {
        vehicle->occupy_heights(0, last_x, last_y, ((int)vehicle->route & 15) - 1,
                     ((int)(vehicle->route >> 4) & 15) - 1, 1);
    } else {
        if ((g_tiles[last_y][last_x] & OCCUPANT_MASK) != OCCUPANT_BUILDING << OCCUPANT_SHIFT)
            vehicle->set_footprint_tiles(0, last_x, last_y, 0, 1);
        if (!(g_tiles[y][x] & OCCUPANT_MASK))
            vehicle->set_footprint_tiles(1, x, y, 0, 1);
    }
}

// A flying vehicle's step as it's chosen
struct AirStep {
    int x, y, layer;                    // the tile it's in
    int ground_height;                  // in the middle of that tile
    int from;                           // where in the tile it is: g_step_edges's index
    int facing;                         // the way it faces
    int now;                            // what it did until now, and does next
    int next;
    int way;                            // the way it goes, or next_way_in_air's other answers:
                                        // ticks to wait, negative, IS_THERE or LOOK_AGAIN
    int turn;                           // how far it has to turn, by sign
    int height, height_after;           // for the end of the step and the one after it
    int time;
};

// Whether its rotor has to turn faster before it can leave the ground
static __forceinline int rotor_is_slow(Vehicle *vehicle)
{
    return vehicle->rotor_speed < g_rotor_speed_to_lift && moves_how(vehicle) == MOVES_WITH_ROTOR;
}

static __forceinline int spin_up_or(Vehicle *vehicle, int next)
{
    return rotor_is_slow(vehicle) ? SPIN_UP : next;
}

static __forceinline int is_at_height(Vehicle *vehicle, int height)
{
    return abs(height - (vehicle->position.z & 0x1fff)) <= 32;
}

// The way the vehicle is to face at the end, as the one it goes
static __forceinline void turn_to_ordered(Vehicle *vehicle, AirStep &step)
{
    int i;
    for (i = 0; g_tile_ways[i].angle != (BYTE)(vehicle->destination_flags & DESTINATION_ANGLE); i++)
        ;
    vehicle->way = i;
    step.next = TURN;
}

static __forceinline void find_where_it_is(Vehicle *vehicle, AirStep &step)
{
    step.way = (int)vehicle->way & 7;
    step.time = 0x80000000;
    step.x = high_byte(vehicle->position.x);
    step.y = high_byte(vehicle->position.y);
    step.layer = vehicle->position.z >> 13;
    vehicle->height_on_tile(step.x, step.y, step.layer);
    BYTE angles[3];
    angles[0] = vehicle->heading;
    angles[1] = 0;
    angles[2] = 0;
    Position middle(step.x * 256 + 0x7f, step.y * 256 + 0x7f, 0);
    step.ground_height = vehicle->settle_on_ground(&middle, angles, 1, 0);
    for (step.from = 0; step.from < 9; step.from++)
        if ((vehicle->position.x & 0xff) == g_step_edges[step.from].x
            && (BYTE)vehicle->position.y == g_step_edges[step.from].y)
            break;
    step.facing = way_it_faces(vehicle, moves_how(vehicle), step.from);
}

static __forceinline int what_it_did(Vehicle *vehicle, int from)
{
    if ((unsigned __int64)vehicle->route > 0 && (unsigned __int64)vehicle->route <= 15)
        return HOVERING;
    if (from < 8)
        return FLY_THROUGH;
    if (vehicle->flags & FLAG_JUST_ABOVE_GROUND)
        return LANDING;
    if (!vehicle->step_x && !vehicle->step_y && vehicle->step_turn
        && moves_how(vehicle) != MOVES_ANY_WAY)
        return TURN;
    return vehicle->flags & FLAG_ON_GROUND ? ON_GROUND : IN_AIR;
}

// There's a way: it turns to it, goes to its height, or sets out
static __forceinline void follow_way(Vehicle *vehicle, AirStep &step)
{
    step.turn = (signed char)(g_tile_ways[step.way].angle - vehicle->heading);
    if (((step.turn && step.now == TURN)
         || ((BYTE)(vehicle->step_curve = g_step_curves[8 + step.facing][step.way]) == 0xff
             && step.now != ON_GROUND))
        && moves_how(vehicle) != MOVES_ANY_WAY)
        step.next = TURN;
    else if (!is_at_height(vehicle, step.height))
        step.next = spin_up_or(vehicle, CLIMB);
    else
        step.next = FLY_OUT;
}

// What waited_way asks for: 9 to 11 up, 8 down
static __forceinline void do_asked(Vehicle *vehicle, AirStep &step)
{
    BYTE asked = vehicle->waited_way & 15;
    if (asked >= 9 && asked <= 11) {
        if (vehicle->flags & FLAG_ON_GROUND && vehicle->flags & FLAG_TAKES_OFF
            && rotor_is_slow(vehicle)) {
            step.next = SPIN_UP;
        } else {
            vehicle->flags &= ~FLAG_NEXT_TILE_TAKEN;
            step.next = CLIMB;
        }
    } else if (asked == 8) {
        vehicle->flags &= ~FLAG_NEXT_TILE_TAKEN;
        step.next = LAND;
    } else {
        step.next = step.ground_height; // the original leaves the two unset: this is what's
                                        // in next's slot. Lost Souls never wrote turn's, so
        step.turn = step.from;          // from is ours; it's asked only if next is 0 (TURN)
    }
}

// Off the ground, if the lowest height over it is free
static __forceinline void rise_from_ground(Vehicle *vehicle, AirStep &step)
{
    int top = top_half(step.x, step.y);
    if (!(free_heights((WORD)((1 << top) - 1 | g_heights_taken[step.y][step.x] & 0x7fff)) & 1)) {
        step.next = HOLD;
        step.way = vehicle->ask_for_room(step.x, step.y, top, 9, 0, 0);
    } else if (rotor_is_slow(vehicle)) {
        step.next = SPIN_UP;
    } else {
        vehicle->occupy_heights(1, step.x, step.y, 0, 0, 1);
        vehicle->route = 0x11;
        step.next = CLIMB;
        step.height = (g_height_halves[step.y][step.x] & 0xfff) << 1;
    }
}

static __forceinline void look_for_landing(Vehicle *vehicle, AirStep &step)
{
    if (step.now == LANDING) {
        step.next = LAND;
        return;
    }
    step.way = vehicle->hover_over_tile(step.x, step.y, &step.height);
    if (step.way == LOOK_AGAIN) {
        step.next = REST;
    } else if (step.way < 0) {
        step.next = HOLD;
    } else if (step.way == 8) {
        step.next = LAND;
    } else {
        step.turn = vehicle->destination_flags & DESTINATION_NO_ANGLE ? 0 : turn_ordered(vehicle);
        step.next = TURN;
    }
}

// It's where it was to go: up or down as it's asked, the turn it's to end
// with, off the ground or down on it as destination_flags says, or its rest
static __forceinline void end_the_way(Vehicle *vehicle, AirStep &step)
{
    int fixed;
    if (vehicle->flags & FLAG_MAKES_ROOM) {
        do_asked(vehicle, step);
    } else if ((fixed = vehicle->flags & FLAG_KEEPS_HEIGHT) != 0
               && step.height != (vehicle->position.z & 0x1fff)) {
        step.turn = vehicle->destination_flags & DESTINATION_NO_ANGLE ? 0 : turn_ordered(vehicle);
        step.next = TURN;
    } else if (!(vehicle->destination_flags & DESTINATION_NO_ANGLE)
               && (step.turn = turn_ordered(vehicle)) != 0
               && moves_how(vehicle) != MOVES_ANY_WAY) {
        if (step.now != ON_GROUND)
            turn_to_ordered(vehicle, step);
        else
            step.next = spin_up_or(vehicle, LIFT);
    } else if (step.now == ON_GROUND && (BYTE)(vehicle->destination_flags & DESTINATION_HEIGHT) >=
        2) {
        rise_from_ground(vehicle, step);
    } else if (step.now != ON_GROUND && (BYTE)(vehicle->destination_flags & DESTINATION_HEIGHT) == 1
               && 1 << (g_tiles[step.y][step.x] & 15) & (WORD)g_ground_kinds_to_stand && !fixed) {
        look_for_landing(vehicle, step);
    } else {
        step.next = REST;
        if (!(vehicle->destination_flags & DESTINATION_GIVES_WAY))
            vehicle->set_gives_way(0);
    }
}

// In the middle of a tile, everything is open to it
static __forceinline void choose_in_middle(Vehicle *vehicle, AirStep &step)
{
    end_at_height(vehicle, step.x, step.y, step.now);
    step.way = vehicle->next_way_in_air(step.x, step.y, &step.height, &step.height_after, 0);
    if (step.way >= 0)
        follow_way(vehicle, step);
    else if (step.way == LOOK_AGAIN)
        step.next = step.height >= 0 && !is_at_height(vehicle, step.height)
            ? spin_up_or(vehicle, CLIMB) : REST;
    else if (step.way == IS_THERE)
        end_the_way(vehicle, step);
    else
        step.next = HOLD;
    if ((step.next == CLIMB || step.next == LIFT || step.next == SPIN_UP)
        && step.now == ON_GROUND) {
        if (!(vehicle->flags & FLAG_THROUGH_BUILDING))
            set_occupant(step.x, step.y, step.layer, OCCUPANT_MOVES);
        vehicle->MapObject::begin_sounds(SOUND_RUNS);
        vehicle->step_roll = vehicle->roll;
    }
    if (step.next != 9 && step.next != REST && (step.now == IN_AIR || step.now == ON_GROUND)) {
        vehicle->flags = vehicle->flags & ~FLAG_REPAIRING | FLAG_MOVING;
        if (moves_how(vehicle) == MOVES_KIND_4)
            vehicle->animation_frames[1] = 0x20;
    }
}

static __forceinline void choose_while_landing(Vehicle *vehicle, AirStep &step)
{
    step.height = step.ground_height + 0x40;
    if (!(vehicle->destination_flags & DESTINATION_NO_ANGLE)
        && (step.turn = turn_ordered(vehicle)) != 0
        && moves_how(vehicle) != MOVES_ANY_WAY) {
        turn_to_ordered(vehicle, step);
    } else {
        step.next = LAND;
        vehicle->flags &= ~FLAG_JUST_ABOVE_GROUND;
    }
}

// It has crossed an edge: the tile behind it given up, the grid and the counts
// of who's where kept, and on through this one or to its middle
static __forceinline void choose_at_edge(Vehicle *vehicle, AirStep &step)
{
    int x = step.x, y = step.y;
    int last_x = x, last_y = y;
    ::step(last_x, last_y, g_opposite_ways[step.way]);
    vehicle->flags &= ~FLAG_NEXT_TILE_TAKEN;
    leave_last_tile(vehicle, x, y, last_x, last_y);
    if (differ_on_map(last_x, last_y, x, y)) {
        vehicle->show_on_tile(0x20, last_x, last_y, step.layer, 0);
        vehicle->show_on_tile(0x20, x, y, step.layer, 1);
    }
    last_x >>= 2;
    last_y >>= 2;
    if (x >> 2 != last_x || y >> 2 != last_y) {
        put_in_grid(vehicle, x >> 2, y >> 2);
        count_in(x >> 2, y >> 2, vehicle->player_part()->player_number);
        take_from_grid(vehicle, last_x, last_y);
        count_out(last_x, last_y, vehicle->player_part()->player_number);
    }
    step.way = vehicle->next_way_in_air(x, y, &step.height, &step.height_after, 1);
    if (step.way < 0 || (BYTE)(vehicle->step_curve = g_step_curves[step.from][step.way]) == 0xff)
        step.next = FLY_IN;
    else
        step.next = abs((vehicle->position.z & 0x1fff) + (short)vehicle->step_z / 2 - step.height) < 32
            ? FLY_THROUGH : FLY_IN;
}

static __forceinline void choose_while_hovering(Vehicle *vehicle, AirStep &step)
{
    step.way = vehicle->next_way_in_air(step.x, step.y, &step.height, &step.height_after, 0);
    if (step.way == IS_THERE)
        step.next = REST;
    else if (step.way == LOOK_AGAIN)
        step.next = spin_up_or(vehicle, CLIMB);
    else
        step.next = HOLD;
}

// At rest: once, it no longer counts as moving; on the ground it's settled and
// its tile marked as taken by one that stands
static __forceinline void begin_rest(Vehicle *vehicle, AirStep &step)
{
    vehicle->step_curve = -1;
    step.time = 0;
    if (vehicle->flags & FLAG_MOVING
        && (!(vehicle->flags & FLAG_KEEPS_HEIGHT) || ((unsigned __int64)vehicle->route > 0
                                             && (unsigned __int64)vehicle->route < 15))) {
        vehicle->flags &= ~FLAG_MOVING;
        if (vehicle->flags & FLAG_REPAIRS_ITSELF)
            vehicle->flags |= FLAG_REPAIRING;
        if (step.now == ON_GROUND) {
            vehicle->end_sounds(SOUND_RUNS);
            vehicle->settle_on_ground(&vehicle->position, &vehicle->heading, 1, 0);
            if (moves_how(vehicle) == MOVES_KIND_4)
                vehicle->animation_frames[1] = 0;
            g_tiles[step.y][step.x] = g_tiles[step.y][step.x] & ~OCCUPANT_MASK
                | (((vehicle->flags & FLAGS_STAYS) != 0) + 2) << 12;
        }
    }
    vehicle->step_end_tilt = vehicle->tilt;
    vehicle->step_end_z = vehicle->position.z;
    vehicle->step_end_frame = g_rotor_speeds_at_rest[step.now == ON_GROUND];
    vehicle->curve_end_point = 0;
    vehicle->curve_points = 0;
}

static __forceinline void begin_hold(Vehicle *vehicle, AirStep &step)
{
    vehicle->step_curve = -1;
    vehicle->step_end_tilt = vehicle->tilt;
    vehicle->step_end_frame = vehicle->rotor_speed;
    vehicle->curve_end_point = 0;
    vehicle->curve_points = 0;
    step.time = -step.way;
}

static __forceinline void begin_through(Vehicle *vehicle, AirStep &step)
{
    set_curve(vehicle);
    go_to_edge(vehicle, step.way);
    vehicle->step_end_heading = g_tile_ways[step.way].angle;
    vehicle->step_end_z = (step.height_after - (vehicle->position.z & 0x1fff)) * 2 / 3
        + (vehicle->position.z & 0x1fff);
    vehicle->step_end_tilt = moves_how(vehicle) == MOVES_ANY_WAY ? 0 : 0xf0;
}

static __forceinline void begin_out(Vehicle *vehicle, AirStep &step)
{
    go_to_edge(vehicle, step.way);
    vehicle->step_end_z = (step.height + step.height_after) / 2;
    vehicle->step_end_heading = g_tile_ways[step.way].angle;
    vehicle->step_end_tilt = moves_how(vehicle) == MOVES_ANY_WAY ? 0 : 0xf8;
    if (moves_how(vehicle) == MOVES_ANY_WAY)
        vehicle->step_curve = -2;
    vehicle->curve_end_point = vehicle->curve_points = 0x30;
}

static __forceinline void begin_in(Vehicle *vehicle, AirStep &step)
{
    vehicle->step_end_x = vehicle->position.x & 0xff00 | 0x80;
    vehicle->step_end_y = vehicle->position.y & 0xff00 | 0x80;
    vehicle->step_end_z += (short)vehicle->step_z / 2;
    if (moves_how(vehicle) == MOVES_ANY_WAY)
        vehicle->step_curve = -2;
    else
        vehicle->step_curve = g_step_curves[8 + g_opposite_ways[step.facing]][g_opposite_ways[step.facing]] | 0x80;
    vehicle->curve_end_point = 0;
    vehicle->step_end_tilt = 0;
    vehicle->curve_points = 0xd0;
}

static __forceinline void begin_climb(Vehicle *vehicle, AirStep &step)
{
    if (step.now == ON_GROUND)
        vehicle->flags |= FLAG_TAKES_OFF;
    vehicle->flags |= FLAG_MOVING;
    vehicle->step_end_z = step.height;
    vehicle->step_end_tilt = 0;
    vehicle->step_curve = -1;
    if (moves_how(vehicle) == MOVES_ANY_WAY)
        vehicle->roll = 0;
    vehicle->flags &= ~FLAG_NEXT_TILE_TAKEN;
}

static __forceinline void begin_landing(Vehicle *vehicle, AirStep &step)
{
    BYTE tilt[3];
    tilt[0] = vehicle->heading;
    tilt[1] = 0;
    tilt[2] = 0;
    Position corner(step.x << 8, step.y << 8, 0);
    vehicle->step_end_z = vehicle->settle_on_ground(&corner, tilt, 1, 0);
    vehicle->step_end_tilt = tilt[1];
    vehicle->step_curve = -1;
    vehicle->flags = vehicle->flags & ~FLAG_TAKES_OFF | FLAG_ON_GROUND;
}

static __forceinline void begin_lift(Vehicle *vehicle, AirStep &step)
{
    vehicle->flags = vehicle->flags & ~FLAG_ON_GROUND | FLAG_MOVING | FLAG_JUST_ABOVE_GROUND;
    vehicle->step_end_tilt = 0;
    vehicle->step_end_z = step.ground_height + 0x40;
    vehicle->step_curve = -1;
    if (moves_how(vehicle) == MOVES_ANY_WAY)
        vehicle->roll = 0;
}

// An eighth of a turn; with none left it lands
static __forceinline void begin_turn(Vehicle *vehicle, AirStep &step)
{
    vehicle->step_curve = -1;
    if (step.turn > 0) {
        vehicle->step_end_heading = vehicle->heading + 0x20;
    } else if (step.turn < 0) {
        vehicle->step_end_heading = vehicle->heading - 0x20;
    } else {
        step.next = LAND;
        vehicle->step_end_heading = vehicle->heading;
    }
    vehicle->step_end_tilt = 0;
    vehicle->step_end_z = step.height;
}

static __forceinline void begin_spinning_up(Vehicle *vehicle, AirStep &step)
{
    vehicle->step_end_frame = g_rotor_speed_to_lift;
    vehicle->step_roll = 0;
    vehicle->step_curve = -1;
    step.time = (g_rotor_speed_to_lift - vehicle->rotor_speed) / 6 + 1;
    vehicle->step_end_tilt = vehicle->tilt;
}

// How long the step takes, in 64ths of a tick: by what it is, the terrain's
// speed, how long its way through the tile is and how far it goes up or down
static __forceinline int time_of(Vehicle *vehicle, AirStep &step)
{
    int time;
    if (step.next < HOLD) {
        time = g_moving_speeds[2][step.next] * vehicle->speed_on_ground(6, step.x, step.y, step.layer);
        lower_cover(vehicle);
    } else {
        time = step.time * 8;
    }
    int climb = abs(vehicle->step_end_z - vehicle->position.z);
    if (step.next < FLY_OUT || step.next > FLY_THROUGH)
        return time * ((climb * 8 + 0x1f8) / 64 + 1);
    int length;
    if ((BYTE)vehicle->step_curve < 0xfe)
        length = g_curve_lengths[vehicle->step_curve & 15];
    else
        length = step.way / 4 ? g_straight_lengths[1] : g_straight_lengths[0];
    return time * (length * ((climb + 0x3f) / 128 + 1));
}

// The next step of a flying vehicle, chosen and begun: whether it takes any time
int Vehicle::begin_next_step_in_air()
{
    AirStep step;
    find_where_it_is(this, step);
    step.now = what_it_did(this, step.from);
    switch (step.now) {
    case TURN:
    case IN_AIR:
    case ON_GROUND:
        choose_in_middle(this, step);
        break;
    case LANDING:
        choose_while_landing(this, step);
        break;
    case FLY_THROUGH:
        choose_at_edge(this, step);
        break;
    case HOVERING:
        choose_while_hovering(this, step);
        break;
    }

    step_end_frame = 0xff;              // its frame isn't chosen yet
    switch (step.next) {
    case REST:
        begin_rest(this, step);
        break;
    case HOLD:
        if (step.now == ON_GROUND && occupied(g_tiles[step.y][step.x], step.layer) !=
            OCCUPANT_BUILDING)
            set_occupant(step.x, step.y, step.layer, OCCUPANT_MOVES);
        begin_hold(this, step);
        break;
    case FLY_THROUGH:
        begin_through(this, step);
        break;
    case FLY_OUT:
        begin_out(this, step);
        break;
    case FLY_IN:
        begin_in(this, step);
        break;
    case CLIMB:
        begin_climb(this, step);
        break;
    case LAND:
        begin_landing(this, step);
        break;
    case LIFT:
        begin_lift(this, step);
        break;
    case TURN:
        begin_turn(this, step);
        break;
    case SPIN_UP:
        begin_spinning_up(this, step);
        break;
    default:
        begin_hold(this, step);
        break;
    }
    if (step_end_frame == 0xff)
        move_frame(this, step.next);

    int time = time_of(this, step);
    keep_differences(this);
    step_ticks_left = step_ticks = time / 64;
    return step_ticks_left != 0;
}

// Flying on the spot over a tile, its height kept in the route's low bits:
// up or down as there's room. The way 8 if it lands or goes on down, LOOK_AGAIN if it can't,
// or the ticks to wait, negative
int Vehicle::hover_over_tile(int x, int y, int *height)
{
    int lowest = top_half(x, y);
    if (lowest)
        lowest++;
    int at = (int)(route & 15) - 1;
    if (lowest == at && !(((int)(route >> 4) ^ (int)route) & 15)) {
        *height = ((g_height_halves[y][x] & 0xfff) + ((int)route & 15) * 32) * 2 - 64;
        if (flags & FLAG_MAKES_ROOM) {
            int angle = waited_way & ~15;
            if (angle < 0x80)
                flags |= FLAG_LETS_ANOTHER_GO;
            if (angle == 0x80)
                flags |= FLAG_LETS_ANOTHER_GO;
            flags &= ~(FLAG_NEXT_TILE_TAKEN | FLAG_MAKES_ROOM);
            return 8;
        }
        DWORD what = g_tiles[y][x] & OCCUPANT_MASK;
        if (!what) {
            set_footprint_tiles(1, x, y, 0, 1);
            return 8;
        }
        if (what == OCCUPANT_BUILDING << OCCUPANT_SHIFT)
            return LOOK_AGAIN;
        return ask_for_room(x, y, 0, 8, 0, 0);
    }
    occupy_heights(0, x, y, at, at, 1);
    int now = (int)route & 15;
    BYTE flags;
    if (!(add_next_heights(1 << (int)((route & 15) - 1),
                           (1 << top_half(x, y)) - 1 | g_heights_taken[y][x] & 0x7fff, &flags, 1)
          & (__int64)1 << (now - 2))) {
        occupy_heights(1, x, y, now - 1, now - 1, 1);
        *height = ((g_height_halves[y][x] & 0xfff) + ((int)route & 15) * 32) * 2 - 64;
        return -20;
    }
    route -= 17;
    occupy_heights(1, x, y, ((int)route & 15) - 1, ((int)route & 15) - 1, 1);
    *height = ((g_height_halves[y][x] & 0xfff) + ((int)route & 15) * 32) * 2 - 64;
    return 0;
}

// How long the step would take: by the ground, and longer aslant
static __forceinline void time_ahead(Vehicle *vehicle, int &time, int curve, int next, int x,
                                     int y, int way)
{
    if (next <= CROSS) {
        BYTE kind = g_speed_by_ground[g_tiles[y][x] & 15];
        int speed = kind == 0xff ? 1 : vehicle->speed_on_ground(kind, x, y, 0);
        time = g_moving_speeds[moves_how(vehicle)][next] * (WORD)speed;
    } else {
        time *= 8;
    }
    if (next >= LEAVE && next <= CROSS) {
        if (curve < 0xfe)
            time *= g_curve_lengths[curve & 15];
        else if (way / 4)
            time *= g_straight_lengths[1];
        else
            time *= g_straight_lengths[0];
    } else {
        time *= 8;
    }
}

// To the edge of the next tile, the way it goes
static __forceinline void over_edge_ahead(Vehicle *vehicle, BYTE &angle, WORD &to_x, WORD &to_y,
                                          int way)
{
    to_x = (vehicle->position.x & 0xff00) + (g_tile_ways[way].dx << 8)
        | g_step_edges[g_opposite_ways[way]].x;
    to_y = (vehicle->position.y & 0xff00) + (g_tile_ways[way].dy << 8)
        | g_step_edges[g_opposite_ways[way]].y;
    angle = g_tile_ways[way].angle;
}

// An eighth of a turn
static __forceinline void turn_ahead(Vehicle *vehicle, int turn, int &curve, BYTE &angle,
                                     BYTE &frame)
{
    curve = 0xff;
    if (turn > 0) {
        angle += 0x20;
        frame = g_moving_frames[moves_how(vehicle)][FRAMES_TURN_ON].last_frame;
    } else {
        angle -= 0x20;
        frame = g_moving_frames[moves_how(vehicle)][FRAMES_TURN_BACK].last_frame;
    }
}

// Where on the tile it would be: 8 the middle, else the edge it came over
static __forceinline int from_ahead(WORD to_x, WORD to_y)
{
    int from;
    for (from = 0; from < 9; from++)
        if ((to_x & 0xff) == g_step_edges[from].x
            && (BYTE)to_y == g_step_edges[from].y)
            break;
    return from;
}

// The way it would face; 8 if none
static __forceinline int facing_ahead(BYTE angle)
{
    int facing;
    for (facing = 0; facing < 8; facing++)
        if (angle == g_tile_ways[facing].angle)
            break;
    return facing;
}

// The same steps gone through without taking them, first the one it's in and
// then one for each of the ways given: the ticks till they're done
int Vehicle::ticks_of_steps(int count, int *ways)
{
    int turn = 0x80000000;
    int time = 0x80000000;
    int ticks = step_ticks_left;
    int curve = (BYTE)step_curve;
    __int64 going = way;
    BYTE angle = step_end_heading;
    WORD moved_x = step_x;
    WORD moved_y = step_y;
    BYTE frame = step_end_frame;
    BYTE turned = step_turn;
    WORD to_x = step_end_x;
    WORD to_y = step_end_y;
    int next = 0xff;
    int on_way = flags & FLAG_NEXT_TILE_TAKEN;
    int moving = flags & FLAG_MOVING;
    int used = 0;
    for (;;) {
        int x = high_byte(to_x);
        int y = high_byte(to_y);
        WORD from_x = to_x;
        WORD from_y = to_y;
        BYTE from_angle = angle;
        int way = (int)going & 7;
        int from = from_ahead(to_x, to_y);
        int facing = facing_ahead(angle);
        int now;
        if (from < 8)
            now = CROSS;
        else if (moves_how(this) == MOVES_BY_FRAMES
            && frame == g_moving_frames[0][FRAMES_START].last_frame)
            now = START;
        else if (moves_how(this) == MOVES_BY_FRAMES
            && frame == g_moving_frames[1][FRAMES_ENTER].last_frame)
            now = ENTER;
        else if (!moved_x && !moved_y && turned)
            now = TURN;
        else
            now = STOP;
        switch (now) {
        case TURN:
        case STOP:
            if (!on_way) {
                if (used >= count)
                    return ticks + 1;
                on_way = 1;
                way = ways[used++];
                going = way;
            }
            if (way >= 0) {
                turn = (signed char)(g_tile_ways[way].angle - angle);
                curve = 0xff;
                if (turn)
                    next = TURN;
                else
                    next = (BYTE)moves_how(this) == MOVES_BY_FRAMES ? START : LEAVE;
            } else {
                next = way == LOOK_AGAIN ? STOP : WAIT;
            }
            break;
        case CROSS:
            if (used >= count)
                return ticks + 1;
            on_way = 1;
            way = ways[used++];
            going = way;
            if (way >= 0) {
                curve = g_step_curves[from][way];
                next = curve != 0xff ? CROSS : ENTER;
            } else {
                next = ENTER;
            }
            break;
        case START:
            next = LEAVE;
            break;
        case ENTER:
            next = END;
            break;
        }
        switch (next) {
        case STOP:
            if (moving) {
                time = 0;
                moving = 0;
            }
            break;
        case WAIT:
            curve = 0xfe;
            time = -way;
            break;
        case CROSS:
            over_edge_ahead(this, angle, to_x, to_y, way);
            frame = g_moving_frames[moves_how(this)][FRAMES_CROSS].last_frame;
            break;
        case LEAVE:
            over_edge_ahead(this, angle, to_x, to_y, way);
            frame = g_moving_frames[moves_how(this)][FRAMES_LEAVE].last_frame;
            if (moves_how(this) == MOVES_BY_FRAMES)
                curve = 0xff;
            break;
        case ENTER:
            to_x = to_x & 0xff80 | 0x80;
            to_y = to_y & 0xff80 | 0x80;
            curve = g_step_curves[8 + g_opposite_ways[facing]][g_opposite_ways[facing]] | 0x80;
            frame = g_moving_frames[moves_how(this)][FRAMES_ENTER].last_frame;
            if (moves_how(this) == MOVES_BY_FRAMES)
                curve = 0xff;
            break;
        case START:
            curve = 0xff;
            frame = g_moving_frames[0][FRAMES_START].last_frame;
            break;
        case END:
            curve = 0xff;
            frame = g_moving_frames[0][FRAMES_END].last_frame;
            break;
        case TURN:
            turn_ahead(this, turn, curve, angle, frame);
            break;
        default:
            curve = 0xfe;
            time = -way;
            break;
        }
        if (next != STOP && now == STOP)
            moving = 1;
        time_ahead(this, time, curve, next, x, y, way);
        moved_x = to_x - from_x;
        moved_y = to_y - from_y;
        turned = angle - from_angle;
        ticks += (WORD)(time / 64);
    }
}
