// The way a flying vehicle goes on from a tile (Class_00732688's 0x4ae810,
// src/vehicle.h): its route's next step, with the heights to fly at chosen for
// the steps after it, and the route looked for again where there are none.
// A height is 0 to 14 above the ground, 1 more in +0x138, whose bytes are the
// route's tiles: from (the low half) and to. The heights a tile has are a word
// of bits.
#include <windows.h>
#include "vehicleway.h"
#include "player.h"

extern "C" WORD __stdcall FUN_00567990(int to_x, int to_y, int x, int y);
extern "C" unsigned __int64 __stdcall FUN_00567d00(int x, int y, int layer);
extern "C" unsigned __int64 __stdcall FUN_005655c0(int x, int y, int to_x, int to_y, int facing);
extern "C" unsigned __int64 __stdcall FUN_00565950(unsigned __int64 first, unsigned __int64 second);

// The route's tiles from where it is: where, how each is flown over (bit 0:
// up or down, bit 1: up), and the heights it can be flown over at
struct Tile {
    BYTE x;
    BYTE y;
};
extern "C" Tile DAT_0076cbe8[20];
extern "C" BYTE DAT_0076cc10[20];
extern "C" WORD DAT_0076cc24[20];

enum { TILE_CHANGES = 1, TILE_UP = 2 };

#define GROUND(x, y) (DAT_007c00a0[y][x] & 0xfff)
#define AT(x, y, height) ((GROUND(x, y) + (height) * 32) * 2 - 64)
#define KIND() (field_10[38] & 7)

// The heights of a tile that are taken, by what stands there and what flies
#define TAKEN(x, y) ((1 << top_half(x, y)) - 1 | DAT_007e80a0[y][x] & 0x7fff)

// The heights from one to another, both in; and how it changes there
static __forceinline int heights_between(int from, int to, BYTE &flags)
{
    int heights = 0;
    if (from == to) {
        flags &= ~TILE_CHANGES;
    } else {
        if (from < to)
            flags |= TILE_UP;
        else
            flags &= ~TILE_UP;
        flags |= TILE_CHANGES;
    }
    if (from > to) {
        do {
            heights |= 1 << from;
            from--;
        } while (from >= to);
    } else {
        do {
            heights |= 1 << from;
            from++;
        } while (from <= to);
    }
    return heights;
}

// The one of these heights that's nearest, -1 if there's none
static __forceinline int nearest(int heights, int wanted)
{
    int up = wanted;
    int down = wanted;
    for (int away = 0; away < 15; away++, up++, down--) {
        if (up < 15 && heights & 1 << up)
            return wanted + away;
        if (down >= 0 && heights & 1 << down)
            return wanted - away;
    }
    return -1;
}

static __forceinline int in_heights(int height)
{
    if (height < 0)
        return 0;
    return height < 15 ? height : 14;
}

// Its height on a tile where it stands
__forceinline int Class_00732688::stands_at(int x, int y)
{
    Type_004127b0 position(x << 8, y << 8, 0);
    BYTE facing[3];                     // with how it leans, which is put there
    facing[0] = field_2a;
    facing[1] = 0;
    facing[2] = 0;
    return (WORD)FUN_00547e30(&position, facing, 1, 0);
}

// MFC's RemoveAll, the regions' destructor called
static __forceinline void drop_all(Class_00732c54 &regions)
{
    if (regions.field_4) {
        Type_006cde90 *gone = (Type_006cde90 *)regions.field_4;
        for (int count = regions.field_8; count; count--, gone++)
            gone->FUN_006cde90();
        FUN_0071e2bc(regions.field_4);
        regions.field_4 = 0;
    }
    regions.field_8 = regions.field_c = 0;
}

int Class_00732688::FUN_004ae810(int x, int y, int *height, int *after, int next)
{
    Held<Class_0072c744> building((Class_0073d150 *)0, 0);
    Held<Class_00732688> found((Class_0073d150 *)0, 0);
    int ended = 0;
    // The original doesn't set it: its slot still has the ground's height at a corner of the
    // vehicle, that its caller has just asked for, never 0 on the game's maps; or 0, where
    // the rest of a route was given up on arriving. With 1 it waits 40, not 20
    int searched = 1;
    if (field_4 & 0x2000) {
        int to_x = x, to_y = y;
        step(to_x, to_y, (int)field_128 & 7);
        if (!field_138) {
            *height = field_24.field_4 & 0x1fff;
            *after = stands_at(to_x, to_y);
        } else {
            *height = AT(x, y, (int)(field_138 >> 4) & 15);
            if (!(field_138 & 0xff00)) {
                *after = stands_at(x, y);
                return IS_THERE;
            }
            *after = AT(to_x, to_y, (int)(field_138 >> 8) & 15);
        }
        return (int)field_128 & 7;
    }
    if (field_4 & 0x10000) {
        if (field_138) {
            int waits = field_15a >> 4;
            if (waits >= 9 && waits <= 11) {
                // The one that waits below it to come up
                if (((int)field_138 & 15) - 1 < 4) {
                    found.field_0 = 0;
                    FUN_005499b0(x, y, 0, (Class_0073d150 **)&found.field_0);
                    if (!found.field_0) {
                        found.field_0 = 0;
                        FUN_00549c30(x, y, top_half(x, y), (Class_0073d150 **)&found.field_0);
                    }
                } else {
                    int from = ((int)field_138 & 15) - waits + 3;
                    if (from < 0)
                        from = 0;
                    found.field_0 = 0;
                    FUN_00549c30(x, y, from, (Class_0073d150 **)&found.field_0);
                }
                if (!found.field_0 || !found.field_0->is_free_in_air())
                    return -20;
                found.field_0->field_160 = 1;
                found.field_0->field_4 &= ~0x4000;
                found.field_0->field_4 |= 0x2000;
                found.field_0->field_4 |= 0x10000;
                if (found.field_0->field_4 & 0x40000) {
                    DAT_007e80a0[y][x] |= 3;
                    found.field_0->field_138 = 0x11;
                    found.field_0->field_4 |= 0x100000;
                } else if (found.field_0->field_138 > 15) {
                    for (int i = 0; i <= (found.field_0->field_15a & 15) - 9; i++) {
                        DAT_007e80a0[y][x] |= 1 << (((int)found.field_0->field_138 & 15) + 1 + i);
                        found.field_0->field_138 += 0x10;
                    }
                }
            } else if (waits < 8 && (field_15a & 15) > 8 && (field_15a & 15) < 12
                       && field_138 == 0x11) {
                // It has just left the ground: the one that waits to come there
                set_occupant(x, y, 0, 1);
                int to_x = x, to_y = y;
                step(to_x, to_y, DAT_0073a888[field_15a >> 4]);
                found.field_0 = 0;
                FUN_005499b0(to_x, to_y, 0, (Class_0073d150 **)&found.field_0);
                if (!found.field_0 || !found.field_0->is_free_in_air())
                    return -20;
                found.field_0->field_160 = 1;
                found.field_0->field_4 |= 0x2000;
                found.field_0->field_4 &= ~0x4000;
                found.field_0->field_4 |= 0x10000;
            }
        }
        field_4 &= ~0x10000;
    }
    if (field_4 & 0x4000)
        return -0x7fff;
    if (field_4 & 0x200000) {
        // To the height it's to end at
        if (field_138 <= 15) {
            *after = field_120;
            *height = field_120;
        } else {
            int lowest = top_half(x, y);
            if (lowest)
                lowest++;
            if (lowest != ((int)field_138 & 15) - 1
                || ((int)field_138 & 15) != ((int)(field_138 >> 4) & 15)) {
                int down = FUN_004b1b70(x, y, height);
                *after = *height;
                return down >= 0 ? IS_THERE : down;
            }
            int to;
            if (!(field_11e & 0x10) && (BYTE)(field_11e & 0xe0) != field_2a && KIND() != 3) {
                to = AT(x, y, (int)field_138 & 15);
            } else {
                to = field_120;
                field_138 &= 15;
            }
            *after = to;
            *height = to;
        }
        return IS_THERE;
    }
    if (field_138 && field_138 <= 15) {
        // It has left the ground
        if (!IsMoving())
            field_4 |= 0x1000;
        field_138 |= field_138 << 4;
        int at = AT(x, y, (int)field_138 & 15);
        *after = at;
        *height = at;
        return LOOK_AGAIN;
    }
    if (field_4 & 0x20000) {
        // In a building, that says how it's to go through it
        int to_x = x, to_y = y;
        if (occupant(x, y, 0) != 4)
            step(to_x, to_y,
                 field_128 & ROUTE_ENDS ? (int)field_128 & 7 : DAT_0073a888[(int)field_128 & 7]);
        FUN_00549010(to_x, to_y, 0, (Class_0073d150 **)&building.field_0);
        int from_x = x, from_y = y;
        step(from_x, from_y, DAT_0073a888[(int)field_128 & 7]);
        if (is_building(building.field_0)) {
            int way = building.field_0->FUN_00437920(this, from_x, from_y);
            if (way != BY_ITSELF) {
                if (way < 0 || way > 7) {
                    *height = *after = field_24.field_4 & 0x1fff;
                    return way == NO_WAY_IN ? -1 : way;
                }
                to_x = x, to_y = y;
                step(to_x, to_y, way);
                DWORD *cell = &DAT_008dc8a0[to_y][to_x];
                if (DAT_00745d08[*cell & 15] == 0xff
                    || !field_10[0x7c / 4 + DAT_00745d08[*cell & 15]]) {
                    *height = *after = field_24.field_4 & 0x1fff;
                    return -200;
                }
                int what = *cell >> 12 & 7;
                if (what == 4) {
                    FUN_00549010(to_x, to_y, 0, (Class_0073d150 **)&found.field_0);
                    if ((Class_0073d150 *)found.field_0 != building.field_0)
                        return -2000;
                }
                if (occupant(x, y, 0) == 4 && (what == 2 || what == 3 || what == 1)) {
                    clear(found.field_0, 0);
                    FUN_005499b0(to_x, to_y, 0, (Class_0073d150 **)&found.field_0);
                    *height = *after = field_24.field_4 & 0x1fff;
                    if (next)
                        return -20;
                    return FUN_004b38f0(to_x, to_y, 0, way, 1, (__int64)way);
                }
                if (what == 0)
                    *cell = *cell & ~0x7000 | 0x1000;
                field_4 |= 0x2000;
                field_128 = field_128 & ROUTE_ENDS | way;
                *height = field_24.field_4 & 0x1fff;
                *after = stands_at(to_x, to_y);
                return way;
            }
        }
        field_4 &= ~0x820000;
    }
    if (!field_138 && FUN_00477690()->FUN_004c82b0()->field_f8 >= 12)
        return -200;
    int i = field_140.field_8;
    while (--i >= 0)
        if (!(field_140.field_4[i].field_0->field_10 & 0x80))
            break;
    if (i >= 0)
        ended = 1;
    if (next) {
        unsigned __int64 steps = STEPS(field_128);
        if (steps) {
            unsigned __int64 ends = field_128 & ROUTE_ENDS ? ROUTE_ENDS : 0;
            field_128 = (steps - 1) << 59
                | (unsigned __int64)field_128 >> 3 & (((unsigned __int64)1 << 54) - 1) | ends;
            field_138 >>= 8;
        }
    }
    if (!ended && (field_154 != field_11c || field_155 != field_11d)) {
        if (field_140.field_8 < 4) {
            ended = 1;
        } else {
            Class_0073a9c8 *before = region_at(field_154, field_155, 0, field_10[38] >> 3 & 1);
            Class_0073a9c8 *now = region_at(field_11c, field_11d, 0, field_10[38] >> 3 & 1);
            if (before != now) {
                for (i = field_140.field_8 - 1; i >= 0; i--)
                    if (field_140.field_4[i].field_0 == now)
                        break;
                if (i < 0)
                    remove_from(field_140, i + 1, field_140.field_8 - i - 1);
                if (field_140.field_8 < 4)
                    ended = 1;
                if (before && before->find(now) < 0)
                    ended = 1;
            }
        }
    }
    if (x == field_11c && y == field_11d) {
        int near_x = x, near_y = y;
        if (field_138 >> 8)
            searched = 0;
        leave_route(x, y, 1);
        int moved = 0;
        if (field_138 && !next && (field_16c || field_16e)) {
            // Not there yet: another tile, if this one is taken
            FUN_004b22f0(0, x, y, ((int)field_138 & 15) - 1, ((int)(field_138 >> 4) & 15) - 1, 1);
            int found_one = FUN_004b4c30(1, field_128, &near_x, &near_y, field_11e & 4);
            FUN_004b22f0(1, x, y, ((int)field_138 & 15) - 1, ((int)(field_138 >> 4) & 15) - 1, 1);
            if (found_one && (near_x != x || near_y != y)) {
                field_11c = near_x;
                field_11d = near_y;
                field_11e = 0xffff;
                ended = 1;
                moved = 1;
            }
        }
        if (!moved) {
            if (!field_138)
                *height = stands_at(x, y);
            else
                *height = AT(x, y, (int)(field_138 >> 4) & 15);
            return IS_THERE;
        }
    }
    int tries = 0;
    if (ended)
        tries = 1;
    for (;;) {
        if (!ended) {
            int steps = (int)STEPS(field_128);
            if (STEPS(field_128) > 9 || field_128 & ROUTE_ENDS) {
                int planned_steps = steps < 4 ? steps : 4;
                if (!(field_138 & (unsigned __int64)0xff << planned_steps * 8)) {
                    int fresh = field_138 == 0;
                    int reached = -1;
                    int at_x, at_y;
                    int before, now;
                    int planned;
                    int count;
                    for (;;) {
                        // Its tiles, and the heights they can be flown over at from
                        // the one before: up to where there are none
                        memset(DAT_0076cc24, 0, sizeof DAT_0076cc24);
                        memset(DAT_0076cc10, 0, sizeof DAT_0076cc10);
                        at_x = x;
                        at_y = y;
                        DAT_0076cbe8[0].x = x;
                        DAT_0076cbe8[0].y = y;
                        if (!fresh) {
                            DAT_0076cc24[0] = heights_between(((int)field_138 & 15) - 1,
                                                              ((int)(field_138 >> 4) & 15) - 1,
                                                              DAT_0076cc10[0]);
                        } else if (!field_138) {
                            int heights = 0;
                            int up;
                            for (up = 0; up < 15; up++) {
                                if (TAKEN(x, y) & 1 << up)
                                    break;
                                if (up > 0) {
                                    heights |= 1 << (up - 1);
                                    DAT_0076cc10[0] |= TILE_CHANGES;
                                }
                            }
                            if (up == 15)
                                heights |= 0x4000;
                            DAT_0076cc24[0] = heights;
                        } else {
                            int at = ((int)field_138 & 15) - 1;
                            FUN_004b22f0(0, x, y, at, at, 1);
                            int heights = heights_between(((int)field_138 & 15) - 1,
                                                          ((int)(field_138 >> 4) & 15) - 1,
                                                          DAT_0076cc10[0]);
                            DAT_0076cc24[0] = FUN_004b23e0(heights, TAKEN(x, y),
                                                           &DAT_0076cc10[0], 1);
                            at = ((int)field_138 & 15) - 1;
                            FUN_004b22f0(1, x, y, at, at, 1);
                        }
                        count = 1;
                        int bits = 8;
                        int ways = 0;
                        while (field_138 >> bits) {
                            step(at_x, at_y, (int)((unsigned __int64)field_128 >> ways) & 7);
                            DAT_0076cbe8[count].x = at_x;
                            DAT_0076cbe8[count].y = at_y;
                            DAT_0076cc24[count] =
                                heights_between(((int)(field_138 >> bits) & 15) - 1,
                                                ((int)(field_138 >> (bits + 4)) & 15) - 1,
                                                DAT_0076cc10[count]);
                            ways += 3;
                            count++;
                            bits += 8;
                        }
                        before = GROUND(at_x, at_y) * 2;
                        planned = count;
                        while (count >= 0 && (unsigned __int64)count <= STEPS(field_128)) {
                            if (reached >= 0 && count > reached)
                                break;
                            step(at_x, at_y,
                                 (int)((unsigned __int64)field_128 >> (count - 1) * 3) & 7);
                            now = GROUND(at_x, at_y) * 2;
                            WORD heights = FUN_004b25c0(DAT_0076cc24[count - 1], TAKEN(at_x, at_y),
                                                        (now - before) / 64, 1, 1);
                            DAT_0076cbe8[count].x = at_x;
                            DAT_0076cbe8[count].y = at_y;
                            DAT_0076cc24[count] = heights;
                            DAT_0076cc10[count] &= ~TILE_CHANGES;
                            if (!heights) {
                                if (!fresh)
                                    break;
                                // Back to the last one that it can change its height at
                                i = count;
                                do {
                                    i--;
                                    while (i >= 0 && DAT_0076cc10[i] & TILE_CHANGES) {
                                        DAT_0076cc10[i] &= ~TILE_CHANGES;
                                        i--;
                                    }
                                    if (i < 0)
                                        break;
                                    at_y = DAT_0076cbe8[i].y;
                                    at_x = DAT_0076cbe8[i].x;
                                    DAT_0076cc24[i] = FUN_004b23e0(DAT_0076cc24[i],
                                                                   TAKEN(at_x, at_y),
                                                                   &DAT_0076cc10[i], 1);
                                } while (!(DAT_0076cc10[i] & TILE_CHANGES));
                                if (i < 0) {
                                    reached = count - 1;
                                    count = -1;
                                    if (field_138)
                                        fresh = 0;
                                    break;
                                }
                                now = GROUND(at_x, at_y) * 2;
                                count = i;
                            }
                            count++;
                            before = now;
                        }
                        if (count <= (int)STEPS(field_128) && count >= 0
                            && (reached < 0 || !fresh)) {
                            // Not with what it had chosen already
                            if (!(field_138 >> 8)) {
                                if (fresh)
                                    break;
                                fresh = 1;
                            } else {
                                leave_route(x, y, 1);
                            }
                            planned = 1;
                        }
                        if (count > (int)STEPS(field_128) || reached >= 0 && count == reached + 1)
                            break;
                    }
                    int last = count - 1;
                    if (last == 0) {
                        if (!DAT_0076cc24[0]) {
                            // It can't leave its height
                            if ((int)DAT_0076cc98[0].field_c.field_4[0] < DAT_0076cc98[0].field_0
                                && DAT_0076cc98[0].field_20 < DAT_0076cc98[0].field_4) {
                                DAT_0076cc98[0].field_20++;
                                DAT_0076cc98[0].field_c.field_4[0]++;
                                *height = *after = field_24.field_4;
                                field_128 &= ROUTE_REGIONS | 7;
                                return FUN_004b38f0(x, y, 0, 9, 0, 0);
                            }
                            *height = *after = field_24.field_4;
                            field_128 &= ROUTE_REGIONS | 7;
                            field_138 = ((int)field_138 & 15) << 4 | (int)field_138 & 15;
                            return -40;
                        }
                        if (tries < 2) {
                            ended = 1;
                        } else {
                            if (tries != 2 && searched) {
                                *height = *after = field_24.field_4;
                                field_128 &= ROUTE_REGIONS | 7;
                                field_138 = ((int)field_138 & 15) << 4 | (int)field_138 & 15;
                                return -40;
                            }
                            if (tries != 2
                                || (int)DAT_0076cc98[1].field_c.field_4[0] >= DAT_0076cc98[1].field_0
                                || DAT_0076cc98[1].field_20 >= DAT_0076cc98[1].field_4) {
                                *height = *after = field_24.field_4;
                                field_128 &= ROUTE_REGIONS | 7;
                                field_138 = ((int)field_138 & 15) << 4 | (int)field_138 & 15;
                                return -20;
                            }
                            DAT_0076cc98[1].field_20++;
                            DAT_0076cc98[1].field_c.field_4[0]++;
                            searched = 1;
                            ended = 1;
                        }
                    } else {
                        // One height for each: at the last the one nearest to what's
                        // wanted there, and in between towards it
                        int wanted;
                        if (field_128 & ROUTE_ENDS && field_11e & 3)
                            wanted = (field_11e & 3) > 2 ? 14 : 0;
                        else
                            wanted = 4;
                        int to = nearest(DAT_0076cc24[last], wanted);
                        int from;
                        if (!DAT_0076cc10[planned - 1]) {
                            for (from = 0; from < 15; from++)
                                if (DAT_0076cc24[planned - 1] & 1 << from)
                                    break;
                            if (from == 15)
                                from = -1;
                        } else if (field_138 & (unsigned __int64)0xff << (planned * 8 - 8)) {
                            from = ((int)(field_138 >> (planned * 8 - 8)) & 15) - 1;
                        } else {
                            from = 0;
                        }
                        DAT_0076cc24[last] = 1 << to;
                        from += (DAT_007c00a0[DAT_0076cbe8[planned - 1].y]
                                             [DAT_0076cbe8[planned - 1].x] & 0xfe0) * 2 >> 6;
                        to += (DAT_007c00a0[DAT_0076cbe8[last].y][DAT_0076cbe8[last].x] & 0xfe0) * 2
                            >> 6;
                        for (i = last - 1; i >= planned; i--) {
                            int here_x = DAT_0076cbe8[i].x;
                            int here_y = DAT_0076cbe8[i].y;
                            now = GROUND(here_x, here_y) * 2;
                            if (!(DAT_0076cc10[i] & TILE_CHANGES)) {
                                DAT_0076cc24[i] &= FUN_004b25c0(DAT_0076cc24[i + 1],
                                                                TAKEN(here_x, here_y),
                                                                (now - before) / 64, 1, 1);
                                int want = (to - from) * (i - planned + 1) / (last - planned + 1)
                                    - now / 64 + from;
                                DAT_0076cc24[i] = 1 << nearest(DAT_0076cc24[i], in_heights(want));
                            } else {
                                int prior = GROUND(DAT_0076cbe8[i - 1].x, DAT_0076cbe8[i - 1].y) * 2;
                                WORD on = FUN_004b25c0(DAT_0076cc24[i + 1], TAKEN(here_x, here_y),
                                                       (now - before) / 64, 1, 1);
                                WORD through = DAT_0076cc24[i];
                                DAT_0076cc24[i] =
                                    FUN_004b26f0(FUN_004b25c0(DAT_0076cc24[i - 1],
                                                              TAKEN(here_x, here_y),
                                                              (now - prior) / 64, 1, 1),
                                                 through, on);
                            }
                            before = now;
                        }
                        int first = planned - 1;
                        if (planned > 0 && DAT_0076cc10[first] & TILE_CHANGES) {
                            // Where it changes its height: to the next one's
                            int here_x = DAT_0076cbe8[first].x;
                            int here_y = DAT_0076cbe8[first].y;
                            now = GROUND(here_x, here_y) * 2;
                            __int64 whole = 0xff << (planned * 8 - 8);
                            if (!(field_138 & whole)) {
                                field_138 = 1;
                            } else {
                                FUN_004b22f0(0, here_x, here_y,
                                             ((int)(field_138 >> (planned * 8 - 8)) & 15) - 1,
                                             ((int)(field_138 >> (planned * 8 - 4)) & 15) - 1, 1);
                                field_138 &= ~(__int64)(0xf << (planned * 8 - 4));
                            }
                            from -= now / 64;
                            WORD heights = FUN_004b25c0(DAT_0076cc24[planned], TAKEN(here_x, here_y),
                                                        (now - before) / 64, 1, 1);
                            int chosen = nearest(heights, in_heights(from));
                            field_138 |= (__int64)(chosen + 1) << (planned * 8 - 4);
                            FUN_004b22f0(1, DAT_0076cbe8[first].x, DAT_0076cbe8[first].y, from,
                                         chosen, 1);
                            if (!(field_138 & whole))
                                DAT_0076cc10[first] |= TILE_CHANGES | TILE_UP;
                        }
                        // And those up to the seventh taken
                        int bits = planned * 8;
                        for (i = planned; i <= last; i++, bits += 8) {
                            if (bits >= 0x38)
                                break;
                            int heights = DAT_0076cc24[i];
                            int least, most;
                            for (least = 0; least < 15; least++)
                                if (heights & 1 << least)
                                    break;
                            for (most = 14; most >= 0; most--)
                                if (heights & 1 << most)
                                    break;
                            int goes_up = DAT_0076cc10[i] & TILE_UP;
                            int in = goes_up ? least : most;
                            int out = goes_up ? most : least;
                            field_138 &= ~((unsigned __int64)0xff << bits);
                            field_138 |= (__int64)((out + 1) << 4 | (in + 1)) << bits;
                            FUN_004b22f0(1, DAT_0076cbe8[i].x, DAT_0076cbe8[i].y, in, out, 1);
                        }
                    }
                    if (STEPS(field_128) && field_138 & 0xff00) {
                        field_4 |= 0x2000;
                        *height = AT(x, y, (int)(field_138 >> 4) & 15);
                        step(x, y, (int)field_128 & 7);
                        *after = AT(x, y, (int)(field_138 >> 8) & 15);
                        return (int)field_128 & 7;
                    }
                    if (!STEPS(field_128)) {
                        *height = AT(x, y, (int)(field_138 >> 4) & 15);
                        return LOOK_AGAIN;
                    }
                }
            }
        }
        if (ended || field_140.field_8 == 0) {
            // From the start
            drop_all(field_140);
            field_155 = field_11d;
            field_154 = field_11c;
            leave_route(x, y, 1);
            field_128 = 0;
            ended = 0;
        }
        // On from the route's last tile
        int end_x = x, end_y = y;
        unsigned __int64 steps = STEPS(field_128);
        if (steps)
            for (i = 0; i >= 0 && (unsigned __int64)i < steps; i++)
                step(end_x, end_y, (int)((unsigned __int64)field_128 >> i * 3) & 7);
        unsigned __int64 more;
        if (tries == 2) {
            if (FUN_00567990(end_x, end_y, field_154, field_155))
                more = FUN_00567d00(end_x, end_y, 0);
            else
                more = 0;
        } else {
            more = FUN_005655c0(end_x, end_y, field_11c, field_11d,
                                KIND() == 3 ? -1 : faced(field_2a));
        }
        field_128 = FUN_00565950(field_128, more);
        if (!field_128) {
            *height = *after = field_24.field_4 & 0x1fff;
            field_128 = KIND() == 3 ? 0 : faced(field_2a);
            return LOOK_AGAIN;
        }
        tries++;
    }
}
