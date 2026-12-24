// How a vehicle goes on (Vehicle, src/vehicle.h): the next step chosen
// once one is done, on the ground (0x4a96c0) and in the air (0x4ad420,
// 0x4b1b70). The steps are in src/vehiclemove.cpp.
#include <windows.h>
#include <stdlib.h>
#include "vehicle.h"
#include "level.h"
#include "mapview.h"
#include "player.h"
#include "unitbase.h"

// The ways back, by way
extern "C" const BYTE g_opposite_ways[8];

// Where in a tile, in 1/256ths, a step comes in or ends: by the way it goes
// back, and in the middle
struct Type_00745cf4 {
    BYTE field_0;
    BYTE field_1;
};
extern "C" const Type_00745cf4 DAT_00745cf4[9];

// By where a step begins (0 to 7), or 8 and more by the way it begins in the
// middle, and the way it goes on: its curve in the low four bits, with how
// it's turned (0x4a9330's follow_curve), 0xfe if it's straight, 0xff if there is none
extern "C" const BYTE DAT_00745d18[16][8];

// By kind of vehicle and what it does, its speed; and how long a step is:
// straight, aslant, and by curve
extern "C" const BYTE DAT_00745d98[3][7];
extern "C" const BYTE DAT_00745db0[2];
extern "C" const BYTE DAT_00745db2[14];

// By kind of vehicle and what it does, the frames of its mesh from one to
// another
struct Type_00745dc0 {
    BYTE field_0;
    BYTE field_1;
};
extern "C" const Type_00745dc0 DAT_00745dc0[3][7];

// The frames a flying vehicle's mesh goes to: by what it does next, as it
// rests (in the air, on the ground), and the kind 2's before it leaves the ground
extern "C" const BYTE DAT_00745df8[8];
extern "C" const BYTE DAT_00745e00[2];
extern "C" const BYTE DAT_00745e02;

// What a vehicle does next
enum {
    TURN = 0,                           // an eighth of a turn on the spot
    LEAVE = 1,                          // from the middle of a tile to its edge
    ENTER = 2,                          // from an edge to the middle
    START = 3,                          // the kind 1 only, by its frames
    END = 4,
    CROSS = 5,                          // from an edge to another
    WAIT = 6,
    STOP = 7
};

static __forceinline int occupied(DWORD cell, int layer)
{
    return (BYTE)(cell >> (layer * 3 + 12) & 7);
}

// The turn to the way it's to face at the end
static __forceinline int turn_ordered(Vehicle *vehicle)
{
    return (signed char)((BYTE)(vehicle->field_11e & 0xe0) - vehicle->heading);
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
        if ((position.x & 0xff) == DAT_00745cf4[from].field_0
            && (BYTE)position.y == DAT_00745cf4[from].field_1)
            break;
    int facing;
    for (facing = 0; facing < 8; facing++)
        if (heading == g_tile_ways[facing].angle)
            break;
    int now;
    if (from < 8)
        now = CROSS;
    else if ((entry_values[38] & 7) == 1 && field_16b == DAT_00745dc0[0][5].field_1)
        now = START;
    else if ((entry_values[38] & 7) == 1 && field_16b == DAT_00745dc0[1][4].field_1)
        now = ENTER;
    else if (!field_16c && !field_16e && field_172)
        now = TURN;
    else
        now = STOP;
    switch (now) {
    case TURN:
    case STOP:
        way = next_way(x, y, layer, 0);
        if (way >= 0) {
            turn = (signed char)(g_tile_ways[way].angle - heading);
            field_168 = -1;
            if (turn)
                next = TURN;
            else
                next = (BYTE)(entry_values[38] & 7) == 1 ? START : LEAVE;
        } else if (way == 0x80000001) {
            next = STOP;
        } else if (way == 0x80000000) {
            if (!(field_11e & 0x10)
                && (turn = turn_ordered(this)) != 0) {
                int i;
                for (i = 0; g_tile_ways[i].angle != (BYTE)(field_11e & 0xe0); i++)
                    ;
                this->way = i | (__int64)0x4000000 << 32;
                next = TURN;
            } else {
                if (!(field_11e & 0x100))
                    set_done(0);
                next = STOP;
            }
        } else if (flags & 0x400000 && !(flags & 0x3c000)
                   && !(this->way & (__int64)0xf8000000 << 32)
                   && (unsigned __int64)field_130 >> 59 >= 1 && (field_130 & 7) != facing) {
            turn = (signed char)(g_tile_ways[(int)field_130 & 7].angle - heading);
            next = TURN;
        } else if (!(flags & 0x400000) && !(flags & 0x3c000)
                   && !(this->way & (__int64)0xf8000000 << 32) && (this->way & 7) != facing) {
            turn = (signed char)(g_tile_ways[(int)this->way & 7].angle - heading);
            next = TURN;
        } else {
            next = WAIT;
        }
        break;
    case CROSS: {
        int last_x = x, last_y = y;
        step(last_x, last_y, g_opposite_ways[way]);
        DWORD *last = &g_tiles[last_y][last_x];
        if (occupied(*last, layer) == 1)
            FUN_00547380(0, last_x, last_y, layer, 1);
        if (!(flags & 0x20000) || occupied(*cell, layer) != 4)
            FUN_00547380(1, x, y, layer, 1);
        flags &= ~0x2000;
        if (FUN_0056aec0(last_x, last_y, x, y)) {
            FUN_00547ad0(0x10, last_x, last_y, layer, 0);
            FUN_00547ad0(0x10, x, y, layer, 1);
        }
        FUN_004b37c0(here, x, y, layer);
        int made;
        if (1 << here & DAT_0073a894 && (made = entry_values[44]) != -1) {
            if (!(1 << ground(*last, layer) & DAT_0073a894))
                FUN_004b34c0(field_184, made, 0x2a, 0x2b, 0, 1);
        } else if ((here == 1 || here == 3) && (made = entry_values[42]) != -1) {
            if (!(!layer && (*last & 15) == 1) && !(!layer && (*last & 15) == 3))
                FUN_004b34c0(field_184, made, 0x26, 0x27, 1, 1);
        } else {
            FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
        }
        last_x >>= 2;
        last_y >>= 2;
        if (x >> 2 != last_x || y >> 2 != last_y) {
            FUN_00561850(this, x >> 2, y >> 2);
            count_in(x >> 2, y >> 2, player_part()->player_number);
            FUN_00561ad0(this, last_x, last_y);
            count_out(last_x, last_y, player_part()->player_number);
        }
        way = next_way(x, y, layer, 1);
        if (way >= 0) {
            field_168 = DAT_00745d18[from][way];
            next = (BYTE)field_168 != 0xff ? CROSS : ENTER;
        } else {
            next = ENTER;
        }
        break;
    }
    case START:
        next = LEAVE;
        break;
    case ENTER:
        next = END;
        break;
    }
    switch (next) {
    case STOP:
        field_168 = -1;
        time = 0;
        if (flags & 0x1000) {
            flags &= ~0x1000;
            if (!(flags & 0x20000) || occupied(*cell, layer) != 4)
                *cell = *cell & ~(7 << (layer * 3 + 12))
                    | (((flags & 0x1800000) != 0) + 2) << (layer * 3 + 12);
            clear_flags(0x10);
            if (flags & 0x20)
                flags |= 0x10;
            FUN_004b34c0(field_17c, -1, 0x31, 0x31, 1, 1);
            if (entry_values[46] != -1 && 1 << here & DAT_0073a894)
                FUN_004b34c0(field_184, entry_values[46], 0x31, 0x31, 0, 1);
            else
                FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
        }
        if (!(flags & 0x20000)) {
            field_11c = field_154 = x;
            field_11d = field_155 = y;
            if (layer)
                field_11e |= 3;
            else
                field_11e &= ~3;
        }
        if (flags & 0x400000 && !(flags & 0x20000) && leader)
            leader->FUN_004c5af0(this);
        route_regions.FUN_0063b4f0(0, -1, 1);
        field_173 = 0;
        field_16a = 0;
        break;
    case WAIT:
        field_168 = -2;
        time = -way;
        field_173 = 0;
        field_16a = 0;
        break;
    case CROSS:
        if ((BYTE)field_168 != 0xfe) {
            if (!(field_168 & 0x80)) {
                field_16a = field_173 = 0x30;
            } else {
                field_16a = 0;
                field_173 = 0xd0;
            }
        }
        field_162 = (position.x & 0xff00) + (g_tile_ways[way].dx << 8)
            | DAT_00745cf4[g_opposite_ways[way]].field_0;
        field_164 = (position.y & 0xff00) + (g_tile_ways[way].dy << 8)
            | DAT_00745cf4[g_opposite_ways[way]].field_1;
        field_169 = g_tile_ways[way].angle;
        animation_frames[1] = DAT_00745dc0[entry_values[38] & 7][3].field_0;
        field_16b = DAT_00745dc0[entry_values[38] & 7][3].field_1;
        break;
    case LEAVE:
        field_162 = (position.x & 0xff00) + (g_tile_ways[way].dx << 8)
            | DAT_00745cf4[g_opposite_ways[way]].field_0;
        field_164 = (position.y & 0xff00) + (g_tile_ways[way].dy << 8)
            | DAT_00745cf4[g_opposite_ways[way]].field_1;
        field_169 = g_tile_ways[way].angle;
        field_16a = field_173 = 0x30;
        animation_frames[1] = DAT_00745dc0[entry_values[38] & 7][2].field_0;
        field_16b = DAT_00745dc0[entry_values[38] & 7][2].field_1;
        if ((BYTE)(entry_values[38] & 7) == 1)
            field_168 = -1;
        break;
    case ENTER:
        field_162 = position.x & 0xff80 | 0x80;
        field_164 = position.y & 0xff80 | 0x80;
        field_16a = 0;
        field_173 = 0xd0;
        field_168 = DAT_00745d18[8 + g_opposite_ways[facing]][g_opposite_ways[facing]] | 0x80;
        animation_frames[1] = DAT_00745dc0[entry_values[38] & 7][4].field_0;
        field_16b = DAT_00745dc0[entry_values[38] & 7][4].field_1;
        if ((BYTE)(entry_values[38] & 7) == 1)
            field_168 = -1;
        break;
    case START:
        animation_frames[1] = DAT_00745dc0[0][5].field_0;
        field_16b = DAT_00745dc0[0][5].field_1;
        field_168 = -1;
        break;
    case END:
        animation_frames[1] = DAT_00745dc0[0][6].field_0;
        field_16b = DAT_00745dc0[0][6].field_1;
        field_168 = -1;
        break;
    case TURN:
        field_168 = -1;
        if (turn > 0) {
            field_169 = heading + 0x20;
            animation_frames[1] = DAT_00745dc0[entry_values[38] & 7][0].field_0;
            field_16b = DAT_00745dc0[entry_values[38] & 7][0].field_1;
        } else {
            field_169 = heading - 0x20;
            animation_frames[1] = DAT_00745dc0[entry_values[38] & 7][1].field_0;
            field_16b = DAT_00745dc0[entry_values[38] & 7][1].field_1;
        }
        break;
    default:
        field_168 = -2;
        time = -way;
        field_173 = 0;
        field_16a = 0;
        break;
    }
    if (next != STOP && now == STOP) {
        flags |= 0x1000;
        if (!(flags & 0x20000) || occupied(*cell, layer) != 4)
            *cell = *cell & ~(7 << (layer * 3 + 12)) | 1 << (layer * 3 + 12);
        set_flags(0x10);
        flags &= ~0x10;
        if (entry_values[40] != -1)
            FUN_004b34c0(field_17c, entry_values[40], 0x28, 0x29, 1, 1);
        if (1 << ground(*cell, layer) & DAT_0073a894 && entry_values[44] != -1)
            FUN_004b34c0(field_184, entry_values[44], 0x2a, 0x2b, 0, 1);
        else if (entry_values[42] != -1 && (here == 1 || here == 3))
            FUN_004b34c0(field_184, entry_values[42], 0x26, 0x27, 1, 1);
        else
            FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
    }
    if (next <= CROSS) {
        BYTE kind = DAT_00745d08[ground(*cell, layer)];
        WORD speed = kind == 0xff ? 1 : FUN_004b50c0(kind, x, y, layer);
        time = DAT_00745d98[entry_values[38] & 7][next] * speed;
        if (field_60 > 0) {
            if (field_60 > 10)
                field_60 -= 10;
            else
                field_60 = 0;
        }
    } else {
        time *= 8;
    }
    if (next >= LEAVE && next <= CROSS) {
        if ((BYTE)field_168 < 0xfe)
            time *= DAT_00745db2[field_168 & 15];
        else if (way / 4)
            time *= DAT_00745db0[1];
        else
            time *= DAT_00745db0[0];
    } else {
        time *= 8;
    }
    field_16c = field_162 - position.x;
    field_16e = field_164 - position.y;
    field_172 = field_169 - heading;
    field_174 = field_16b - animation_frames[1];
    can_start = field_15e = time / 64;
    settle_on_ground(&position, &heading, 1, 0);
    return can_start != 0;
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
    UNFOLD = 10                         // the kind 2's frames before it leaves the ground
};

#define FOLDED (field_178 < DAT_00745e02 && (BYTE)(entry_values[38] & 7) == 2)

// It has come to a tile's middle: only the height it ends at is still taken
// there, or none if it stands on the ground. Leaving it, it's in the air again
static __forceinline void end_at_height(Vehicle *vehicle, int x, int y, int &now)
{
    if (!(vehicle->flags & 0x2000)) {
        if (vehicle->flags & 0x40000) {
            if (vehicle->flags & 0x100000) {
                vehicle->FUN_00547380(0, x, y, 0, 1);
                now = IN_AIR;
                vehicle->flags &= ~0x140000;
            } else {
                if (vehicle->route)
                    vehicle->FUN_004b22f0(0, x, y, ((int)vehicle->route & 15) - 1,
                                 ((int)(vehicle->route >> 4) & 15) - 1, 1);
                now = ON_GROUND;
                vehicle->route = 0;
            }
        } else {
            vehicle->FUN_004b22f0(0, x, y, ((int)vehicle->route & 15) - 1,
                ((int)(vehicle->route >> 4) & 15) - 1, 1);
            vehicle->route = vehicle->route & ~(unsigned __int64)15 | (int)(vehicle->route >> 4) & 15;
            vehicle->FUN_004b22f0(1, x, y, ((int)vehicle->route & 15) - 1,
                ((int)(vehicle->route >> 4) & 15) - 1, 1);
        }
    }
}

// Where the step ends that goes to the edge of the tile that way
static __forceinline void go_to_edge(Vehicle *vehicle, int way)
{
    vehicle->field_162 = (vehicle->position.x & 0xff00) + (g_tile_ways[way].dx << 8)
        | DAT_00745cf4[g_opposite_ways[way]].field_0;
    vehicle->field_164 = (vehicle->position.y & 0xff00) + (g_tile_ways[way].dy << 8)
        | DAT_00745cf4[g_opposite_ways[way]].field_1;
}

// Its mesh a twelfth of the way on to the frame of what it does next
static __forceinline void move_frame(Vehicle *vehicle, int next)
{
    BYTE frame = DAT_00745df8[next];
    if (vehicle->field_178 < frame)
        vehicle->field_16b = vehicle->field_178 + (frame - vehicle->field_178) / 12 + 1;
    else if (vehicle->field_178 > frame)
        vehicle->field_16b = vehicle->field_178 - (vehicle->field_178 - frame) / 12 - 1;
    else
        vehicle->field_16b = frame;
}

// field_60 ten less with every step, down to 0
static __forceinline void lower_field_60(Vehicle *vehicle)
{
    if (vehicle->field_60 > 0) {
        if (vehicle->field_60 > 10)
            vehicle->field_60 -= 10;
        else
            vehicle->field_60 = 0;
    }
}

// From where it is to where the step ends, for the ticks to go through
static __forceinline void keep_differences(Vehicle *vehicle)
{
    vehicle->field_16c = vehicle->field_162 - vehicle->position.x;
    vehicle->field_16e = vehicle->field_164 - vehicle->position.y;
    vehicle->field_172 = vehicle->field_169 - vehicle->heading;
    vehicle->field_177 = vehicle->field_176 - vehicle->field_2b;
    vehicle->field_170 = vehicle->field_166 - vehicle->position.z;
    vehicle->field_174 = vehicle->field_16b - vehicle->field_178;
}

// How the step's curve begins and ends, unless it's straight
static __forceinline void set_curve(Vehicle *vehicle)
{
    if ((BYTE)vehicle->field_168 != 0xfe) {
        if (!(vehicle->field_168 & 0x80)) {
            vehicle->field_16a = vehicle->field_173 = 0x30;
        } else {
            vehicle->field_16a = 0;
            vehicle->field_173 = 0xd0;
        }
    }
}

// Which of the ways it faces; the kind 3, that needn't turn, goes by the last step
static __forceinline int way_it_faces(Vehicle *vehicle, int kind, int from)
{
    int facing;
    if (kind != 3) {
        for (facing = 0; facing < 8; facing++)
            if (vehicle->heading == g_tile_ways[facing].angle)
                break;
    } else if (from != 8) {
        facing = g_opposite_ways[from];
    } else {
        int before;
        for (before = 0; before < 9; before++)
            if (((vehicle->position.x - vehicle->field_16c) & 0xff) == DAT_00745cf4[before].field_0
                && (BYTE)(vehicle->position.y - vehicle->field_16e) == DAT_00745cf4[before].field_1)
                break;
        facing = before != 8 ? g_opposite_ways[before] : 0;
    }
    return facing;
}

// The tile it came from given up; in a building, the ground's
static __forceinline void leave_last_tile(Vehicle *vehicle, int x, int y, int last_x, int last_y)
{
    if (!(vehicle->flags & 0x20000)) {
        vehicle->FUN_004b22f0(0, last_x, last_y, ((int)vehicle->route & 15) - 1,
                     ((int)(vehicle->route >> 4) & 15) - 1, 1);
    } else {
        if ((g_tiles[last_y][last_x] & 0x7000) != 0x4000)
            vehicle->FUN_00547380(0, last_x, last_y, 0, 1);
        if (!(g_tiles[y][x] & 0x7000))
            vehicle->FUN_00547380(1, x, y, 0, 1);
    }
}

int Vehicle::FUN_004ad420()
{
    int way = (int)this->way & 7;
    int time = 0x80000000;
    int x = high_byte(position.x);
    int y = high_byte(position.y);
    int layer = position.z >> 13;
    BYTE tilt[3] = { 0, 0, 0 };
    FUN_00547c50(x, y, layer);
    BYTE facing_there[3];
    facing_there[0] = heading;
    facing_there[1] = 0;
    facing_there[2] = 0;
    Position middle(x * 256 + 0x7f, y * 256 + 0x7f, 0);
    int ground_height = settle_on_ground(&middle, facing_there, 1, 0);
    int from;
    for (from = 0; from < 9; from++)
        if ((position.x & 0xff) == DAT_00745cf4[from].field_0
            && (BYTE)position.y == DAT_00745cf4[from].field_1)
            break;
    int kind = entry_values[38] & 7;
    int facing = way_it_faces(this, kind, from);
    int now;
    if ((unsigned __int64)route > 0 && (unsigned __int64)route <= 15)
        now = HOVERING;
    else if (from < 8)
        now = FLY_THROUGH;
    else if (flags & 0x80000)
        now = LANDING;
    else if (!field_16c && !field_16e && field_172 && kind != 3)
        now = TURN;
    else
        now = flags & 0x40000 ? ON_GROUND : IN_AIR;
    int height, height_after;
    int turn;
    int next;
    switch (now) {
    case TURN:
    case IN_AIR:
    case ON_GROUND:
        end_at_height(this, x, y, now);
        way = next_way_in_air(x, y, &height, &height_after, 0);
        if (way >= 0) {
            turn = (signed char)(g_tile_ways[way].angle - heading);
            if (((turn && now == TURN)
                 || ((BYTE)(field_168 = DAT_00745d18[8 + facing][way]) == 0xff
                     && now != ON_GROUND))
                && (BYTE)(entry_values[38] & 7) != 3)
                next = TURN;
            else if (abs(height - (position.z & 0x1fff)) > 32)
                next = FOLDED ? UNFOLD : CLIMB;
            else
                next = FLY_OUT;
        } else if (way == 0x80000001) {
            if (height >= 0 && abs(height - (position.z & 0x1fff)) > 32)
                next = FOLDED ? UNFOLD : CLIMB;
            else
                next = REST;
        } else if (way == 0x80000000) {
            int fixed;
            if (flags & 0x10000) {
                BYTE asked = field_15a & 15;
                if (asked >= 9 && asked <= 11) {
                    if (flags & 0x40000 && flags & 0x100000 && FOLDED) {
                        next = UNFOLD;
                    } else {
                        flags &= ~0x2000;
                        next = CLIMB;
                    }
                } else if (asked == 8) {
                    flags &= ~0x2000;
                    next = LAND;
                } else {
                    next = ground_height;   // the original leaves the two unset: this is what's
                                            // in next's slot. Lost Souls never wrote turn's, so
                    turn = from;            // from is ours; it's asked only if next is 0 (TURN)
                }
            } else if ((fixed = flags & 0x200000) != 0
                       && height != (position.z & 0x1fff)) {
                turn = field_11e & 0x10 ? 0 : turn_ordered(this);
                next = TURN;
            } else if (!(field_11e & 0x10)
                       && (turn = turn_ordered(this)) != 0
                       && (entry_values[38] & 7) != 3) {
                if (now != ON_GROUND) {
                    int i;
                    for (i = 0; g_tile_ways[i].angle != (BYTE)(field_11e & 0xe0); i++)
                        ;
                    this->way = i;
                    next = TURN;
                } else {
                    next = FOLDED ? UNFOLD : LIFT;
                }
            } else if (now == ON_GROUND && (BYTE)(field_11e & 3) >= 2) {
                int top = top_half(x, y);
                if (free_heights((WORD)((1 << top) - 1 | DAT_007e80a0[y][x] & 0x7fff)) & 1) {
                    if (FOLDED) {
                        next = UNFOLD;
                    } else {
                        FUN_004b22f0(1, x, y, 0, 0, 1);
                        route = 0x11;
                        next = CLIMB;
                        height = (DAT_007c00a0[y][x] & 0xfff) << 1;
                    }
                } else {
                    next = HOLD;
                    way = FUN_004b38f0(x, y, top, 9, 0, 0);
                }
            } else if (now != ON_GROUND && (BYTE)(field_11e & 3) == 1
                       && 1 << (g_tiles[y][x] & 15) & (WORD)DAT_0073a890 && !fixed) {
                if (now == LANDING) {
                    next = LAND;
                } else {
                    way = FUN_004b1b70(x, y, &height);
                    if (way == 0x80000001) {
                        next = REST;
                    } else if (way < 0) {
                        next = HOLD;
                    } else if (way == 8) {
                        next = LAND;
                    } else {
                        turn = field_11e & 0x10
                            ? 0 : turn_ordered(this);
                        next = TURN;
                    }
                }
            } else {
                next = REST;
                if (!(field_11e & 0x100))
                    set_done(0);
            }
        } else if (way == 11) {
            next = CLIMB;
        } else {
            next = HOLD;
        }
        if ((next == CLIMB || next == LIFT || next == UNFOLD) && now == ON_GROUND) {
            if (!(flags & 0x20000))
                set_occupant(x, y, layer, 1);
            set_flags(0x10);
            field_175 = field_2c;
        }
        if (next != 9 && next != REST && (now == IN_AIR || now == ON_GROUND)) {
            flags = flags & ~0x10 | 0x1000;
            if ((BYTE)(entry_values[38] & 7) == 4)
                animation_frames[1] = 0x20;
        }
        break;
    case LANDING:
        height = ground_height + 0x40;
        if (!(field_11e & 0x10)
            && (turn = turn_ordered(this)) != 0
            && (BYTE)(entry_values[38] & 7) != 3) {
            int i;
            for (i = 0; g_tile_ways[i].angle != (BYTE)(field_11e & 0xe0); i++)
                ;
            this->way = i;
            next = TURN;
        } else {
            next = LAND;
            flags &= ~0x80000;
        }
        break;
    case FLY_THROUGH: {
        int last_x = x, last_y = y;
        step(last_x, last_y, g_opposite_ways[way]);
        flags &= ~0x2000;
        leave_last_tile(this, x, y, last_x, last_y);
        if (FUN_0056aec0(last_x, last_y, x, y)) {
            FUN_00547ad0(0x20, last_x, last_y, layer, 0);
            FUN_00547ad0(0x20, x, y, layer, 1);
        }
        last_x >>= 2;
        last_y >>= 2;
        if (x >> 2 != last_x || y >> 2 != last_y) {
            FUN_00561850(this, x >> 2, y >> 2);
            count_in(x >> 2, y >> 2, player_part()->player_number);
            FUN_00561ad0(this, last_x, last_y);
            count_out(last_x, last_y, player_part()->player_number);
        }
        way = next_way_in_air(x, y, &height, &height_after, 1);
        if (way < 0 || (BYTE)(field_168 = DAT_00745d18[from][way]) == 0xff)
            next = FLY_IN;
        else
            next = (abs((position.z & 0x1fff) + (short)field_170 / 2 - height) < 32)
                + FLY_IN;
        break;
    }
    case HOVERING:
        way = next_way_in_air(x, y, &height, &height_after, 0);
        if (way == 0x80000000)
            next = REST;
        else if (way == 0x80000001)
            next = FOLDED ? UNFOLD : CLIMB;
        else
            next = HOLD;
        break;
    }
    field_16b = 0xff;
    switch (next) {
    case REST:
        field_168 = -1;
        time = 0;
        if (flags & 0x1000
            && (!(flags & 0x200000) || ((unsigned __int64)route > 0
                                        && (unsigned __int64)route < 15))) {
            flags &= ~0x1000;
            if (flags & 0x20)
                flags |= 0x10;
            if (now == ON_GROUND) {
                clear_flags(0x10);
                settle_on_ground(&position, &heading, 1, 0);
                if ((BYTE)(entry_values[38] & 7) == 4)
                    animation_frames[1] = 0;
                g_tiles[y][x] = g_tiles[y][x] & ~0x7000
                    | (((flags & 0x1800000) != 0) + 2) << 12;
            }
        }
        field_176 = field_2b;
        field_166 = position.z;
        field_16b = DAT_00745e00[now == ON_GROUND];
        field_16a = 0;
        field_173 = 0;
        break;
    case HOLD:
        if (now == ON_GROUND && occupied(g_tiles[y][x], layer) != 4)
            set_occupant(x, y, layer, 1);
        field_168 = -1;
        field_176 = field_2b;
        field_16b = field_178;
        field_16a = 0;
        field_173 = 0;
        time = -way;
        break;
    case FLY_THROUGH:
        set_curve(this);
        go_to_edge(this, way);
        field_169 = g_tile_ways[way].angle;
        field_166 = (height_after - (position.z & 0x1fff)) * 2 / 3
            + (position.z & 0x1fff);
        field_176 = (BYTE)(entry_values[38] & 7) == 3 ? 0 : 0xf0;
        break;
    case FLY_OUT:
        go_to_edge(this, way);
        field_166 = (height + height_after) / 2;
        field_169 = g_tile_ways[way].angle;
        field_176 = (BYTE)(entry_values[38] & 7) == 3 ? 0 : 0xf8;
        if ((BYTE)(entry_values[38] & 7) == 3)
            field_168 = -2;
        field_16a = field_173 = 0x30;
        break;
    case FLY_IN:
        field_162 = position.x & 0xff00 | 0x80;
        field_164 = position.y & 0xff00 | 0x80;
        field_166 += (short)field_170 / 2;
        if ((BYTE)(entry_values[38] & 7) == 3)
            field_168 = -2;
        else
            field_168 = DAT_00745d18[8 + g_opposite_ways[facing]][g_opposite_ways[facing]] | 0x80;
        field_16a = 0;
        field_176 = 0;
        field_173 = 0xd0;
        break;
    case CLIMB:
        if (now == ON_GROUND)
            flags |= 0x100000;
        flags |= 0x1000;
        field_166 = height;
        field_176 = 0;
        field_168 = -1;
        if ((BYTE)(entry_values[38] & 7) == 3)
            field_2c = 0;
        flags &= ~0x2000;
        break;
    case LAND: {
        tilt[0] = heading;
        tilt[1] = 0;
        tilt[2] = 0;
        Position corner(x << 8, y << 8, 0);
        field_166 = settle_on_ground(&corner, tilt, 1, 0);
        field_176 = tilt[1];
        field_168 = -1;
        flags = flags & ~0x100000 | 0x40000;
        break;
    }
    case LIFT:
        flags = flags & ~0x40000 | 0x81000;
        field_176 = 0;
        field_166 = ground_height + 0x40;
        field_168 = -1;
        if ((BYTE)(entry_values[38] & 7) == 3)
            field_2c = 0;
        break;
    case TURN:
        field_168 = -1;
        if (turn > 0) {
            field_169 = heading + 0x20;
        } else if (turn < 0) {
            field_169 = heading - 0x20;
        } else {
            next = LAND;
            field_169 = heading;
        }
        field_176 = 0;
        field_166 = height;
        break;
    case UNFOLD:
        field_16b = DAT_00745e02;
        field_175 = 0;
        field_168 = -1;
        time = (DAT_00745e02 - field_178) / 6 + 1;
        field_176 = field_2b;
        break;
    default:
        field_168 = -1;
        field_176 = field_2b;
        field_16b = field_178;
        field_16a = 0;
        field_173 = 0;
        time = -way;
        break;
    }
    if (field_16b == 0xff) {
        move_frame(this, next);
    }
    if (next < HOLD) {
        time = DAT_00745d98[2][next] * FUN_004b50c0(6, x, y, layer);
        lower_field_60(this);
    } else {
        time *= 8;
    }
    if (next >= FLY_OUT && next <= FLY_THROUGH) {
        int length;
        if ((BYTE)field_168 < 0xfe)
            length = DAT_00745db2[field_168 & 15];
        else
            length = way / 4 ? DAT_00745db0[1] : DAT_00745db0[0];
        time *= length * ((abs(field_166 - position.z) + 0x3f) / 128 + 1);
    } else {
        time *= (abs(field_166 - position.z) * 8 + 0x1f8) / 64 + 1;
    }
    keep_differences(this);
    can_start = field_15e = time / 64;
    return can_start != 0;
}

// Flying on the spot over a tile, its height kept in the route's low bits:
// up or down as there's room. 8 if it stays, 0x80000001 if it can't
int Vehicle::FUN_004b1b70(int x, int y, int *height)
{
    int lowest = top_half(x, y);
    if (lowest)
        lowest++;
    int at = (int)(route & 15) - 1;
    if (lowest == at && !(((int)(route >> 4) ^ (int)route) & 15)) {
        *height = ((DAT_007c00a0[y][x] & 0xfff) + ((int)route & 15) * 32) * 2 - 64;
        if (flags & 0x10000) {
            int angle = field_15a & ~15;
            if (angle < 0x80)
                flags |= 0x8000;
            if (angle == 0x80)
                flags |= 0x8000;
            flags &= ~0x12000;
            return 8;
        }
        DWORD what = g_tiles[y][x] & 0x7000;
        if (!what) {
            FUN_00547380(1, x, y, 0, 1);
            return 8;
        }
        if (what == 0x4000)
            return 0x80000001;
        return FUN_004b38f0(x, y, 0, 8, 0, 0);
    }
    FUN_004b22f0(0, x, y, at, at, 1);
    int now = (int)route & 15;
    BYTE flags;
    if (!(FUN_004b23e0(1 << (int)((route & 15) - 1),
                       (1 << top_half(x, y)) - 1 | DAT_007e80a0[y][x] & 0x7fff, &flags, 1)
          & (__int64)1 << (now - 2))) {
        FUN_004b22f0(1, x, y, now - 1, now - 1, 1);
        *height = ((DAT_007c00a0[y][x] & 0xfff) + ((int)route & 15) * 32) * 2 - 64;
        return -20;
    }
    route -= 17;
    FUN_004b22f0(1, x, y, ((int)route & 15) - 1, ((int)route & 15) - 1, 1);
    *height = ((DAT_007c00a0[y][x] & 0xfff) + ((int)route & 15) * 32) * 2 - 64;
    return 0;
}

// The same steps gone through without taking them, first the one it's in and
// then one for each of the ways given: the ticks till they're done
int Vehicle::FUN_004aa490(int count, int *ways)
{
    int turn = 0x80000000;
    int time = 0x80000000;
    int ticks = can_start;
    int curve = (BYTE)field_168;
    __int64 going = way;
    BYTE angle = field_169;
    WORD moved_x = field_16c;
    WORD moved_y = field_16e;
    BYTE frame = field_16b;
    BYTE turned = field_172;
    WORD to_x = field_162;
    WORD to_y = field_164;
    int next = 0xff;
    int on_way = flags & 0x2000;
    int moving = flags & 0x1000;
    int used = 0;
    for (;;) {
        int x = high_byte(to_x);
        int y = high_byte(to_y);
        WORD from_x = to_x;
        WORD from_y = to_y;
        BYTE from_angle = angle;
        int way = (int)going & 7;
        int from;
        for (from = 0; from < 9; from++)
            if ((to_x & 0xff) == DAT_00745cf4[from].field_0
                && (BYTE)to_y == DAT_00745cf4[from].field_1)
                break;
        int facing;
        for (facing = 0; facing < 8; facing++)
            if (angle == g_tile_ways[facing].angle)
                break;
        int now;
        if (from < 8)
            now = CROSS;
        else if ((entry_values[38] & 7) == 1 && frame == DAT_00745dc0[0][5].field_1)
            now = START;
        else if ((entry_values[38] & 7) == 1 && frame == DAT_00745dc0[1][4].field_1)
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
                    next = (BYTE)(entry_values[38] & 7) == 1 ? START : LEAVE;
            } else {
                next = way == 0x80000001 ? STOP : WAIT;
            }
            break;
        case CROSS:
            if (used >= count)
                return ticks + 1;
            on_way = 1;
            way = ways[used++];
            going = way;
            if (way >= 0) {
                curve = DAT_00745d18[from][way];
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
            to_x = (position.x & 0xff00) + (g_tile_ways[way].dx << 8)
                | DAT_00745cf4[g_opposite_ways[way]].field_0;
            to_y = (position.y & 0xff00) + (g_tile_ways[way].dy << 8)
                | DAT_00745cf4[g_opposite_ways[way]].field_1;
            angle = g_tile_ways[way].angle;
            frame = DAT_00745dc0[entry_values[38] & 7][3].field_1;
            break;
        case LEAVE:
            to_x = (position.x & 0xff00) + (g_tile_ways[way].dx << 8)
                | DAT_00745cf4[g_opposite_ways[way]].field_0;
            to_y = (position.y & 0xff00) + (g_tile_ways[way].dy << 8)
                | DAT_00745cf4[g_opposite_ways[way]].field_1;
            angle = g_tile_ways[way].angle;
            frame = DAT_00745dc0[entry_values[38] & 7][2].field_1;
            if ((entry_values[38] & 7) == 1)
                curve = 0xff;
            break;
        case ENTER:
            to_x = to_x & 0xff80 | 0x80;
            to_y = to_y & 0xff80 | 0x80;
            curve = DAT_00745d18[8 + g_opposite_ways[facing]][g_opposite_ways[facing]] | 0x80;
            frame = DAT_00745dc0[entry_values[38] & 7][4].field_1;
            if ((entry_values[38] & 7) == 1)
                curve = 0xff;
            break;
        case START:
            curve = 0xff;
            frame = DAT_00745dc0[0][5].field_1;
            break;
        case END:
            curve = 0xff;
            frame = DAT_00745dc0[0][6].field_1;
            break;
        case TURN:
            curve = 0xff;
            if (turn > 0) {
                angle += 0x20;
                frame = DAT_00745dc0[entry_values[38] & 7][0].field_1;
            } else {
                angle -= 0x20;
                frame = DAT_00745dc0[entry_values[38] & 7][1].field_1;
            }
            break;
        default:
            curve = 0xfe;
            time = -way;
            break;
        }
        if (next != STOP && now == STOP)
            moving = 1;
        if (next <= CROSS) {
            BYTE kind = DAT_00745d08[g_tiles[y][x] & 15];
            int speed = kind == 0xff ? 1 : FUN_004b50c0(kind, x, y, 0);
            time = DAT_00745d98[entry_values[38] & 7][next] * (WORD)speed;
        } else {
            time *= 8;
        }
        if (next >= LEAVE && next <= CROSS) {
            if (curve < 0xfe)
                time *= DAT_00745db2[curve & 15];
            else if (way / 4)
                time *= DAT_00745db0[1];
            else
                time *= DAT_00745db0[0];
        } else {
            time *= 8;
        }
        moved_x = to_x - from_x;
        moved_y = to_y - from_y;
        turned = angle - from_angle;
        ticks += (WORD)(time / 64);
    }
}
