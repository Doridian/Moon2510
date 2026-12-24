// How a vehicle goes on (Class_00732688, src/vehicle.h): the next step chosen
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
extern "C" const BYTE DAT_0073a888[8];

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
extern "C" const BYTE DAT_00745d98[][7];
extern "C" const BYTE DAT_00745db0[2];
extern "C" const BYTE DAT_00745db2[14];

// By kind of vehicle and what it does, the frames of its mesh from one to
// another
struct Type_00745dc0 {
    BYTE field_0;
    BYTE field_1;
};
extern "C" const Type_00745dc0 DAT_00745dc0[][7];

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

int Class_00732688::FUN_004a96c0()
{
    int turn = 0x80000000;
    int time = 0x80000000;
    int next = 0xff;
    int x = high_byte(field_24.field_0);
    int y = high_byte(field_24.field_2);
    int layer = field_24.field_4 >> 13;
    DWORD *cell = &DAT_008dc8a0[y][x];
    int here = ground(*cell, layer);
    int way = (int)field_128 & 7;
    int from;
    for (from = 0; from < 9; from++)
        if ((field_24.field_0 & 0xff) == DAT_00745cf4[from].field_0
            && (BYTE)field_24.field_2 == DAT_00745cf4[from].field_1)
            break;
    int facing;
    for (facing = 0; facing < 8; facing++)
        if (field_2a == DAT_0073a8b8[facing].field_2)
            break;
    int now;
    if (from < 8)
        now = CROSS;
    else if ((field_10[38] & 7) == 1 && field_16b == DAT_00745dc0[0][5].field_1)
        now = START;
    else if ((field_10[38] & 7) == 1 && field_16b == DAT_00745dc0[1][4].field_1)
        now = ENTER;
    else if (!field_16c && !field_16e && field_172)
        now = TURN;
    else
        now = STOP;
    switch (now) {
    case TURN:
    case STOP:
        way = FUN_004aab10(x, y, layer, 0);
        if (way >= 0) {
            turn = (signed char)(DAT_0073a8b8[way].field_2 - field_2a);
            field_168 = -1;
            if (turn)
                next = TURN;
            else
                next = (BYTE)(field_10[38] & 7) == 1 ? START : LEAVE;
        } else if (way == 0x80000001) {
            next = STOP;
        } else if (way == 0x80000000) {
            if (!(field_11e & 0x10)
                && (turn = (signed char)((BYTE)(field_11e & 0xe0) - field_2a)) != 0) {
                int i;
                for (i = 0; DAT_0073a8b8[i].field_2 != (BYTE)(field_11e & 0xe0); i++)
                    ;
                field_128 = i | (__int64)0x4000000 << 32;
                next = TURN;
            } else {
                if (!(field_11e & 0x100))
                    FUN_00536610(0);
                next = STOP;
            }
        } else if (field_4 & 0x400000 && !(field_4 & 0x3c000)
                   && !(field_128 & (__int64)0xf8000000 << 32)
                   && (unsigned __int64)field_130 >> 59 >= 1 && (field_130 & 7) != facing) {
            turn = (signed char)(DAT_0073a8b8[(int)field_130 & 7].field_2 - field_2a);
            next = TURN;
        } else if (!(field_4 & 0x400000) && !(field_4 & 0x3c000)
                   && !(field_128 & (__int64)0xf8000000 << 32) && (field_128 & 7) != facing) {
            turn = (signed char)(DAT_0073a8b8[(int)field_128 & 7].field_2 - field_2a);
            next = TURN;
        } else {
            next = WAIT;
        }
        break;
    case CROSS: {
        int last_x = x, last_y = y;
        step(last_x, last_y, DAT_0073a888[way]);
        DWORD *last = &DAT_008dc8a0[last_y][last_x];
        if (occupied(*last, layer) == 1)
            FUN_00547380(0, last_x, last_y, layer, 1);
        if (!(field_4 & 0x20000) || occupied(*cell, layer) != 4)
            FUN_00547380(1, x, y, layer, 1);
        field_4 &= ~0x2000;
        if (FUN_0056aec0(last_x, last_y, x, y)) {
            FUN_00547ad0(0x10, last_x, last_y, layer, 0);
            FUN_00547ad0(0x10, x, y, layer, 1);
        }
        FUN_004b37c0(here, x, y, layer);
        int made;
        if (1 << here & DAT_0073a894 && (made = field_10[44]) != -1) {
            if (!(1 << ground(*last, layer) & DAT_0073a894))
                FUN_004b34c0(field_184, made, 0x2a, 0x2b, 0, 1);
        } else if ((here == 1 || here == 3) && (made = field_10[42]) != -1) {
            if (!(!layer && (*last & 15) == 1) && !(!layer && (*last & 15) == 3))
                FUN_004b34c0(field_184, made, 0x26, 0x27, 1, 1);
        } else {
            FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
        }
        last_x >>= 2;
        last_y >>= 2;
        if (x >> 2 != last_x || y >> 2 != last_y) {
            FUN_00561850(this, x >> 2, y >> 2);
            count_in(x >> 2, y >> 2, FUN_00477690()->field_1c);
            FUN_00561ad0(this, last_x, last_y);
            count_out(last_x, last_y, FUN_00477690()->field_1c);
        }
        way = FUN_004aab10(x, y, layer, 1);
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
        if (field_4 & 0x1000) {
            field_4 &= ~0x1000;
            if (!(field_4 & 0x20000) || occupied(*cell, layer) != 4)
                *cell = *cell & ~(7 << (layer * 3 + 12))
                    | (((field_4 & 0x1800000) != 0) + 2) << (layer * 3 + 12);
            FUN_00477880(0x10);
            if (field_4 & 0x20)
                field_4 |= 0x10;
            FUN_004b34c0(field_17c, -1, 0x31, 0x31, 1, 1);
            if (field_10[46] != -1 && 1 << here & DAT_0073a894)
                FUN_004b34c0(field_184, field_10[46], 0x31, 0x31, 0, 1);
            else
                FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
        }
        if (!(field_4 & 0x20000)) {
            field_11c = field_154 = x;
            field_11d = field_155 = y;
            if (layer)
                field_11e |= 3;
            else
                field_11e &= ~3;
        }
        if (field_4 & 0x400000 && !(field_4 & 0x20000) && field_6c)
            field_6c->FUN_004c5af0(this);
        field_140.FUN_0063b4f0(0, -1, 1);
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
        field_162 = (field_24.field_0 & 0xff00) + (DAT_0073a8b8[way].field_0 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_0;
        field_164 = (field_24.field_2 & 0xff00) + (DAT_0073a8b8[way].field_1 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_1;
        field_169 = DAT_0073a8b8[way].field_2;
        field_34[1] = DAT_00745dc0[field_10[38] & 7][3].field_0;
        field_16b = DAT_00745dc0[field_10[38] & 7][3].field_1;
        break;
    case LEAVE:
        field_162 = (field_24.field_0 & 0xff00) + (DAT_0073a8b8[way].field_0 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_0;
        field_164 = (field_24.field_2 & 0xff00) + (DAT_0073a8b8[way].field_1 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_1;
        field_169 = DAT_0073a8b8[way].field_2;
        field_16a = field_173 = 0x30;
        field_34[1] = DAT_00745dc0[field_10[38] & 7][2].field_0;
        field_16b = DAT_00745dc0[field_10[38] & 7][2].field_1;
        if ((BYTE)(field_10[38] & 7) == 1)
            field_168 = -1;
        break;
    case ENTER:
        field_162 = field_24.field_0 & 0xff80 | 0x80;
        field_164 = field_24.field_2 & 0xff80 | 0x80;
        field_16a = 0;
        field_173 = 0xd0;
        field_168 = DAT_00745d18[8 + DAT_0073a888[facing]][DAT_0073a888[facing]] | 0x80;
        field_34[1] = DAT_00745dc0[field_10[38] & 7][4].field_0;
        field_16b = DAT_00745dc0[field_10[38] & 7][4].field_1;
        if ((BYTE)(field_10[38] & 7) == 1)
            field_168 = -1;
        break;
    case START:
        field_34[1] = DAT_00745dc0[0][5].field_0;
        field_16b = DAT_00745dc0[0][5].field_1;
        field_168 = -1;
        break;
    case END:
        field_34[1] = DAT_00745dc0[0][6].field_0;
        field_16b = DAT_00745dc0[0][6].field_1;
        field_168 = -1;
        break;
    case TURN:
        field_168 = -1;
        if (turn > 0) {
            field_169 = field_2a + 0x20;
            field_34[1] = DAT_00745dc0[field_10[38] & 7][0].field_0;
            field_16b = DAT_00745dc0[field_10[38] & 7][0].field_1;
        } else {
            field_169 = field_2a - 0x20;
            field_34[1] = DAT_00745dc0[field_10[38] & 7][1].field_0;
            field_16b = DAT_00745dc0[field_10[38] & 7][1].field_1;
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
        field_4 |= 0x1000;
        if (!(field_4 & 0x20000) || occupied(*cell, layer) != 4)
            *cell = *cell & ~(7 << (layer * 3 + 12)) | 1 << (layer * 3 + 12);
        FUN_00477830(0x10);
        field_4 &= ~0x10;
        if (field_10[40] != -1)
            FUN_004b34c0(field_17c, field_10[40], 0x28, 0x29, 1, 1);
        if (1 << ground(*cell, layer) & DAT_0073a894 && field_10[44] != -1)
            FUN_004b34c0(field_184, field_10[44], 0x2a, 0x2b, 0, 1);
        else if (field_10[42] != -1 && (here == 1 || here == 3))
            FUN_004b34c0(field_184, field_10[42], 0x26, 0x27, 1, 1);
        else
            FUN_004b34c0(field_184, -1, 0x31, 0x31, 1, 1);
    }
    if (next <= CROSS) {
        BYTE kind = DAT_00745d08[ground(*cell, layer)];
        WORD speed = kind == 0xff ? 1 : FUN_004b50c0(kind, x, y, layer);
        time = DAT_00745d98[field_10[38] & 7][next] * speed;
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
    field_16c = field_162 - field_24.field_0;
    field_16e = field_164 - field_24.field_2;
    field_172 = field_169 - field_2a;
    field_174 = field_16b - field_34[1];
    field_160 = field_15e = time / 64;
    FUN_00547e30(&field_24, &field_2a, 1, 0);
    return field_160 != 0;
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

#define FOLDED (field_178 < DAT_00745e02 && (BYTE)(field_10[38] & 7) == 2)

int Class_00732688::FUN_004ad420()
{
    int way = (int)field_128 & 7;
    int time = 0x80000000;
    int x = high_byte(field_24.field_0);
    int y = high_byte(field_24.field_2);
    int layer = field_24.field_4 >> 13;
    BYTE tilt[3] = { 0, 0, 0 };
    FUN_00547c50(x, y, layer);
    BYTE facing_there[3];
    facing_there[0] = field_2a;
    facing_there[1] = 0;
    facing_there[2] = 0;
    Type_004127b0 middle(x * 256 + 0x7f, y * 256 + 0x7f, 0);
    int ground_height = FUN_00547e30(&middle, facing_there, 1, 0);
    int from;
    for (from = 0; from < 9; from++)
        if ((field_24.field_0 & 0xff) == DAT_00745cf4[from].field_0
            && (BYTE)field_24.field_2 == DAT_00745cf4[from].field_1)
            break;
    int kind = field_10[38] & 7;
    int facing;
    if (kind != 3) {
        for (facing = 0; facing < 8; facing++)
            if (field_2a == DAT_0073a8b8[facing].field_2)
                break;
    } else if (from != 8) {
        facing = DAT_0073a888[from];
    } else {
        int before;
        for (before = 0; before < 9; before++)
            if (((field_24.field_0 - field_16c) & 0xff) == DAT_00745cf4[before].field_0
                && (BYTE)(field_24.field_2 - field_16e) == DAT_00745cf4[before].field_1)
                break;
        facing = before != 8 ? DAT_0073a888[before] : 0;
    }
    int now;
    if ((unsigned __int64)field_138 > 0 && (unsigned __int64)field_138 <= 15)
        now = HOVERING;
    else if (from < 8)
        now = FLY_THROUGH;
    else if (field_4 & 0x80000)
        now = LANDING;
    else if (!field_16c && !field_16e && field_172 && kind != 3)
        now = TURN;
    else
        now = field_4 & 0x40000 ? ON_GROUND : IN_AIR;
    int height, height_after;
    int turn;
    int next;
    switch (now) {
    case TURN:
    case IN_AIR:
    case ON_GROUND:
        if (!(field_4 & 0x2000)) {
            if (field_4 & 0x40000) {
                if (field_4 & 0x100000) {
                    FUN_00547380(0, x, y, 0, 1);
                    now = IN_AIR;
                    field_4 &= ~0x140000;
                } else {
                    if (field_138)
                        FUN_004b22f0(0, x, y, ((int)field_138 & 15) - 1,
                                     ((int)(field_138 >> 4) & 15) - 1, 1);
                    now = ON_GROUND;
                    field_138 = 0;
                }
            } else {
                FUN_004b22f0(0, x, y, ((int)field_138 & 15) - 1, ((int)(field_138 >> 4) & 15) - 1,
                             1);
                field_138 = field_138 & ~(unsigned __int64)15 | (int)(field_138 >> 4) & 15;
                FUN_004b22f0(1, x, y, ((int)field_138 & 15) - 1, ((int)(field_138 >> 4) & 15) - 1,
                             1);
            }
        }
        way = FUN_004ae810(x, y, &height, &height_after, 0);
        if (way >= 0) {
            turn = (signed char)(DAT_0073a8b8[way].field_2 - field_2a);
            if (((turn && now == TURN)
                 || ((BYTE)(field_168 = DAT_00745d18[8 + facing][way]) == 0xff
                     && now != ON_GROUND))
                && (BYTE)(field_10[38] & 7) != 3)
                next = TURN;
            else if (abs(height - (field_24.field_4 & 0x1fff)) > 32)
                next = FOLDED ? UNFOLD : CLIMB;
            else
                next = FLY_OUT;
        } else if (way == 0x80000001) {
            if (height >= 0 && abs(height - (field_24.field_4 & 0x1fff)) > 32)
                next = FOLDED ? UNFOLD : CLIMB;
            else
                next = REST;
        } else if (way == 0x80000000) {
            int fixed;
            if (field_4 & 0x10000) {
                BYTE asked = field_15a & 15;
                if (asked >= 9 && asked <= 11) {
                    if (field_4 & 0x40000 && field_4 & 0x100000 && FOLDED) {
                        next = UNFOLD;
                    } else {
                        field_4 &= ~0x2000;
                        next = CLIMB;
                    }
                } else if (asked == 8) {
                    field_4 &= ~0x2000;
                    next = LAND;
                } else {
                    next = ground_height;   // the original leaves the two unset: this is what's
                                            // in next's slot. Lost Souls never wrote turn's, so
                    turn = from;            // from is ours; it's asked only if next is 0 (TURN)
                }
            } else if ((fixed = field_4 & 0x200000) != 0
                       && height != (field_24.field_4 & 0x1fff)) {
                turn = field_11e & 0x10 ? 0 : (signed char)((BYTE)(field_11e & 0xe0) - field_2a);
                next = TURN;
            } else if (!(field_11e & 0x10)
                       && (turn = (signed char)((BYTE)(field_11e & 0xe0) - field_2a)) != 0
                       && (field_10[38] & 7) != 3) {
                if (now != ON_GROUND) {
                    int i;
                    for (i = 0; DAT_0073a8b8[i].field_2 != (BYTE)(field_11e & 0xe0); i++)
                        ;
                    field_128 = i;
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
                        field_138 = 0x11;
                        next = CLIMB;
                        height = (DAT_007c00a0[y][x] & 0xfff) << 1;
                    }
                } else {
                    next = HOLD;
                    way = FUN_004b38f0(x, y, top, 9, 0, 0);
                }
            } else if (now != ON_GROUND && (BYTE)(field_11e & 3) == 1
                       && 1 << (DAT_008dc8a0[y][x] & 15) & (WORD)DAT_0073a890 && !fixed) {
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
                            ? 0 : (signed char)((BYTE)(field_11e & 0xe0) - field_2a);
                        next = TURN;
                    }
                }
            } else {
                next = REST;
                if (!(field_11e & 0x100))
                    FUN_00536610(0);
            }
        } else if (way == 11) {
            next = CLIMB;
        } else {
            next = HOLD;
        }
        if ((next == CLIMB || next == LIFT || next == UNFOLD) && now == ON_GROUND) {
            if (!(field_4 & 0x20000))
                set_occupant(x, y, layer, 1);
            FUN_00477830(0x10);
            field_175 = field_2c;
        }
        if (next != 9 && next != REST && (now == IN_AIR || now == ON_GROUND)) {
            field_4 = field_4 & ~0x10 | 0x1000;
            if ((BYTE)(field_10[38] & 7) == 4)
                field_34[1] = 0x20;
        }
        break;
    case LANDING:
        height = ground_height + 0x40;
        if (!(field_11e & 0x10)
            && (turn = (signed char)((BYTE)(field_11e & 0xe0) - field_2a)) != 0
            && (BYTE)(field_10[38] & 7) != 3) {
            int i;
            for (i = 0; DAT_0073a8b8[i].field_2 != (BYTE)(field_11e & 0xe0); i++)
                ;
            field_128 = i;
            next = TURN;
        } else {
            next = LAND;
            field_4 &= ~0x80000;
        }
        break;
    case FLY_THROUGH: {
        int last_x = x, last_y = y;
        step(last_x, last_y, DAT_0073a888[way]);
        field_4 &= ~0x2000;
        if (!(field_4 & 0x20000)) {
            FUN_004b22f0(0, last_x, last_y, ((int)field_138 & 15) - 1,
                         ((int)(field_138 >> 4) & 15) - 1, 1);
        } else {
            if ((DAT_008dc8a0[last_y][last_x] & 0x7000) != 0x4000)
                FUN_00547380(0, last_x, last_y, 0, 1);
            if (!(DAT_008dc8a0[y][x] & 0x7000))
                FUN_00547380(1, x, y, 0, 1);
        }
        if (FUN_0056aec0(last_x, last_y, x, y)) {
            FUN_00547ad0(0x20, last_x, last_y, layer, 0);
            FUN_00547ad0(0x20, x, y, layer, 1);
        }
        last_x >>= 2;
        last_y >>= 2;
        if (x >> 2 != last_x || y >> 2 != last_y) {
            FUN_00561850(this, x >> 2, y >> 2);
            count_in(x >> 2, y >> 2, FUN_00477690()->field_1c);
            FUN_00561ad0(this, last_x, last_y);
            count_out(last_x, last_y, FUN_00477690()->field_1c);
        }
        way = FUN_004ae810(x, y, &height, &height_after, 1);
        if (way < 0 || (BYTE)(field_168 = DAT_00745d18[from][way]) == 0xff)
            next = FLY_IN;
        else
            next = (abs((field_24.field_4 & 0x1fff) + (short)field_170 / 2 - height) < 32)
                + FLY_IN;
        break;
    }
    case HOVERING:
        way = FUN_004ae810(x, y, &height, &height_after, 0);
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
        if (field_4 & 0x1000
            && (!(field_4 & 0x200000) || ((unsigned __int64)field_138 > 0
                                          && (unsigned __int64)field_138 < 15))) {
            field_4 &= ~0x1000;
            if (field_4 & 0x20)
                field_4 |= 0x10;
            if (now == ON_GROUND) {
                FUN_00477880(0x10);
                FUN_00547e30(&field_24, &field_2a, 1, 0);
                if ((BYTE)(field_10[38] & 7) == 4)
                    field_34[1] = 0;
                DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~0x7000
                    | (((field_4 & 0x1800000) != 0) + 2) << 12;
            }
        }
        field_176 = field_2b;
        field_166 = field_24.field_4;
        field_16b = DAT_00745e00[now == ON_GROUND];
        field_16a = 0;
        field_173 = 0;
        break;
    case HOLD:
        if (now == ON_GROUND && occupied(DAT_008dc8a0[y][x], layer) != 4)
            set_occupant(x, y, layer, 1);
        field_168 = -1;
        field_176 = field_2b;
        field_16b = field_178;
        field_16a = 0;
        field_173 = 0;
        time = -way;
        break;
    case FLY_THROUGH:
        if ((BYTE)field_168 != 0xfe) {
            if (!(field_168 & 0x80)) {
                field_16a = field_173 = 0x30;
            } else {
                field_16a = 0;
                field_173 = 0xd0;
            }
        }
        field_162 = (field_24.field_0 & 0xff00) + (DAT_0073a8b8[way].field_0 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_0;
        field_164 = (field_24.field_2 & 0xff00) + (DAT_0073a8b8[way].field_1 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_1;
        field_169 = DAT_0073a8b8[way].field_2;
        field_166 = (height_after - (field_24.field_4 & 0x1fff)) * 2 / 3
            + (field_24.field_4 & 0x1fff);
        field_176 = (BYTE)(field_10[38] & 7) == 3 ? 0 : 0xf0;
        break;
    case FLY_OUT:
        field_162 = (field_24.field_0 & 0xff00) + (DAT_0073a8b8[way].field_0 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_0;
        field_164 = (field_24.field_2 & 0xff00) + (DAT_0073a8b8[way].field_1 << 8)
            | DAT_00745cf4[DAT_0073a888[way]].field_1;
        field_166 = (height + height_after) / 2;
        field_169 = DAT_0073a8b8[way].field_2;
        field_176 = (BYTE)(field_10[38] & 7) == 3 ? 0 : 0xf8;
        if ((BYTE)(field_10[38] & 7) == 3)
            field_168 = -2;
        field_16a = field_173 = 0x30;
        break;
    case FLY_IN:
        field_162 = field_24.field_0 & 0xff00 | 0x80;
        field_164 = field_24.field_2 & 0xff00 | 0x80;
        field_166 += (short)field_170 / 2;
        if ((BYTE)(field_10[38] & 7) == 3)
            field_168 = -2;
        else
            field_168 = DAT_00745d18[8 + DAT_0073a888[facing]][DAT_0073a888[facing]] | 0x80;
        field_16a = 0;
        field_176 = 0;
        field_173 = 0xd0;
        break;
    case CLIMB:
        if (now == ON_GROUND)
            field_4 |= 0x100000;
        field_4 |= 0x1000;
        field_166 = height;
        field_176 = 0;
        field_168 = -1;
        if ((BYTE)(field_10[38] & 7) == 3)
            field_2c = 0;
        field_4 &= ~0x2000;
        break;
    case LAND: {
        tilt[0] = field_2a;
        tilt[1] = 0;
        tilt[2] = 0;
        Type_004127b0 corner(x << 8, y << 8, 0);
        field_166 = FUN_00547e30(&corner, tilt, 1, 0);
        field_176 = tilt[1];
        field_168 = -1;
        field_4 = field_4 & ~0x100000 | 0x40000;
        break;
    }
    case LIFT:
        field_4 = field_4 & ~0x40000 | 0x81000;
        field_176 = 0;
        field_166 = ground_height + 0x40;
        field_168 = -1;
        if ((BYTE)(field_10[38] & 7) == 3)
            field_2c = 0;
        break;
    case TURN:
        field_168 = -1;
        if (turn > 0) {
            field_169 = field_2a + 0x20;
        } else if (turn < 0) {
            field_169 = field_2a - 0x20;
        } else {
            next = LAND;
            field_169 = field_2a;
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
        BYTE frame = DAT_00745df8[next];
        if (field_178 < frame)
            field_16b = field_178 + (frame - field_178) / 12 + 1;
        else if (field_178 > frame)
            field_16b = field_178 - (field_178 - frame) / 12 - 1;
        else
            field_16b = frame;
    }
    if (next < HOLD) {
        time = DAT_00745d98[2][next] * FUN_004b50c0(6, x, y, layer);
        if (field_60 > 0) {
            if (field_60 > 10)
                field_60 -= 10;
            else
                field_60 = 0;
        }
    } else {
        time *= 8;
    }
    if (next >= FLY_OUT && next <= FLY_THROUGH) {
        int length;
        if ((BYTE)field_168 < 0xfe)
            length = DAT_00745db2[field_168 & 15];
        else
            length = way / 4 ? DAT_00745db0[1] : DAT_00745db0[0];
        time *= length * ((abs(field_166 - field_24.field_4) + 0x3f) / 128 + 1);
    } else {
        time *= (abs(field_166 - field_24.field_4) * 8 + 0x1f8) / 64 + 1;
    }
    field_16c = field_162 - field_24.field_0;
    field_16e = field_164 - field_24.field_2;
    field_172 = field_169 - field_2a;
    field_177 = field_176 - field_2b;
    field_170 = field_166 - field_24.field_4;
    field_174 = field_16b - field_178;
    field_160 = field_15e = time / 64;
    return field_160 != 0;
}

// Flying on the spot over a tile, its height kept in the route's low bits:
// up or down as there's room. 8 if it stays, 0x80000001 if it can't
int Class_00732688::FUN_004b1b70(int x, int y, int *height)
{
    int lowest = top_half(x, y);
    if (lowest)
        lowest++;
    int at = (int)(field_138 & 15) - 1;
    if (lowest == at && !(((int)(field_138 >> 4) ^ (int)field_138) & 15)) {
        *height = ((DAT_007c00a0[y][x] & 0xfff) + ((int)field_138 & 15) * 32) * 2 - 64;
        if (field_4 & 0x10000) {
            int angle = field_15a & ~15;
            if (angle < 0x80)
                field_4 |= 0x8000;
            if (angle == 0x80)
                field_4 |= 0x8000;
            field_4 &= ~0x12000;
            return 8;
        }
        DWORD what = DAT_008dc8a0[y][x] & 0x7000;
        if (!what) {
            FUN_00547380(1, x, y, 0, 1);
            return 8;
        }
        if (what == 0x4000)
            return 0x80000001;
        return FUN_004b38f0(x, y, 0, 8, 0, 0);
    }
    FUN_004b22f0(0, x, y, at, at, 1);
    int now = (int)field_138 & 15;
    BYTE flags;
    if (!(FUN_004b23e0(1 << (int)((field_138 & 15) - 1),
                       (1 << top_half(x, y)) - 1 | DAT_007e80a0[y][x] & 0x7fff, &flags, 1)
          & (__int64)1 << (now - 2))) {
        FUN_004b22f0(1, x, y, now - 1, now - 1, 1);
        *height = ((DAT_007c00a0[y][x] & 0xfff) + ((int)field_138 & 15) * 32) * 2 - 64;
        return -20;
    }
    field_138 -= 17;
    FUN_004b22f0(1, x, y, ((int)field_138 & 15) - 1, ((int)field_138 & 15) - 1, 1);
    *height = ((DAT_007c00a0[y][x] & 0xfff) + ((int)field_138 & 15) * 32) * 2 - 64;
    return 0;
}

// The same steps gone through without taking them, first the one it's in and
// then one for each of the ways given: the ticks till they're done
int Class_00732688::FUN_004aa490(int count, int *ways)
{
    int turn = 0x80000000;
    int time = 0x80000000;
    int ticks = field_160;
    int curve = (BYTE)field_168;
    __int64 going = field_128;
    BYTE angle = field_169;
    WORD moved_x = field_16c;
    WORD moved_y = field_16e;
    BYTE frame = field_16b;
    BYTE turned = field_172;
    WORD to_x = field_162;
    WORD to_y = field_164;
    int next = 0xff;
    int on_way = field_4 & 0x2000;
    int moving = field_4 & 0x1000;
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
            if (angle == DAT_0073a8b8[facing].field_2)
                break;
        int now;
        if (from < 8)
            now = CROSS;
        else if ((field_10[38] & 7) == 1 && frame == DAT_00745dc0[0][5].field_1)
            now = START;
        else if ((field_10[38] & 7) == 1 && frame == DAT_00745dc0[1][4].field_1)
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
                turn = (signed char)(DAT_0073a8b8[way].field_2 - angle);
                curve = 0xff;
                if (turn)
                    next = TURN;
                else
                    next = (BYTE)(field_10[38] & 7) == 1 ? START : LEAVE;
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
            to_x = (field_24.field_0 & 0xff00) + (DAT_0073a8b8[way].field_0 << 8)
                | DAT_00745cf4[DAT_0073a888[way]].field_0;
            to_y = (field_24.field_2 & 0xff00) + (DAT_0073a8b8[way].field_1 << 8)
                | DAT_00745cf4[DAT_0073a888[way]].field_1;
            angle = DAT_0073a8b8[way].field_2;
            frame = DAT_00745dc0[field_10[38] & 7][3].field_1;
            break;
        case LEAVE:
            to_x = (field_24.field_0 & 0xff00) + (DAT_0073a8b8[way].field_0 << 8)
                | DAT_00745cf4[DAT_0073a888[way]].field_0;
            to_y = (field_24.field_2 & 0xff00) + (DAT_0073a8b8[way].field_1 << 8)
                | DAT_00745cf4[DAT_0073a888[way]].field_1;
            angle = DAT_0073a8b8[way].field_2;
            frame = DAT_00745dc0[field_10[38] & 7][2].field_1;
            if ((field_10[38] & 7) == 1)
                curve = 0xff;
            break;
        case ENTER:
            to_x = to_x & 0xff80 | 0x80;
            to_y = to_y & 0xff80 | 0x80;
            curve = DAT_00745d18[8 + DAT_0073a888[facing]][DAT_0073a888[facing]] | 0x80;
            frame = DAT_00745dc0[field_10[38] & 7][4].field_1;
            if ((field_10[38] & 7) == 1)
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
                frame = DAT_00745dc0[field_10[38] & 7][0].field_1;
            } else {
                angle -= 0x20;
                frame = DAT_00745dc0[field_10[38] & 7][1].field_1;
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
            BYTE kind = DAT_00745d08[DAT_008dc8a0[y][x] & 15];
            int speed = kind == 0xff ? 1 : FUN_004b50c0(kind, x, y, 0);
            time = DAT_00745d98[field_10[38] & 7][next] * (WORD)speed;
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
