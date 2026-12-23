// The way a vehicle on the ground goes on from a tile (Class_00732688's
// 0x4aab10, src/vehicle.h): the next step of its route, the route looked for
// again once it's done or can't be gone, and what's in the way.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "mean.h"
#include "player.h"
#include "region.h"

extern "C" const BYTE DAT_0073a888[8];          // the ways back, by way
extern "C" const signed char DAT_0073a878[8];   // the ways' steps in x,
extern "C" const signed char DAT_0073a880[8];   // and in y
extern "C" Type_00564e10 DAT_0076cc4c;          // its speeds, for the search
extern "C" const WORD DAT_00746388[];

extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, Class_0073d150 **out);
extern "C" void __stdcall FUN_00549c30(int x, int y, int height, Class_0073d150 **out);

// What's returned besides a way (0 to 7) and the ticks to wait (below 0)
const int IS_THERE = 0x80000000;
const int LOOK_AGAIN = 0x80000001;      // once it has turned, or was let through
const int BY_ITSELF = 0x80000002;       // the building leaves it to it
const int NO_WAY_IN = 0x80000003;

const unsigned __int64 ROUTE_STEPS = (unsigned __int64)0xf8000000 << 32;

// A route without its steps, but for the ways themselves
#define FORGET(route) route = route & ((unsigned __int64)0x5ffffff << 32 | 0xffffffff)
#define STEPS(route) ((unsigned __int64)(route) >> 59)

// One step of it done
static __forceinline void go_on(__int64 &route)
{
    unsigned __int64 steps = STEPS(route);
    if (steps)
        route = (steps - 1) << 59 | (unsigned __int64)route >> 3 & (((unsigned __int64)1 << 54) - 1)
            | route & (ROUTE_ENDS | ROUTE_REGIONS);
}

static __forceinline int is_vehicle(Class_00732688 *object)
{
    return object && (object->FUN_00404110() & 0xc00101) == 0xc00101;
}

static __forceinline int is_building(Class_0073d150 *object)
{
    return object && (object->FUN_00404110() & 0x10101) == 0x10101;
}

// Which of the ways it faces
static __forceinline int faced(BYTE angle)
{
    int i;
    for (i = 0; DAT_0073a8b8[i].field_2 != angle; i++)
        ;
    return i;
}

static __forceinline void empty(Class_00732c54 &regions)
{
    if (regions.field_4) {
        Type_006cde90 *gone = (Type_006cde90 *)regions.field_4;
        for (int count = regions.field_8; count; count--, gone++)
            gone->FUN_006cdeb0(0);
        FUN_0071e2bc(regions.field_4);
        regions.field_4 = 0;
    }
    regions.field_8 = regions.field_c = 0;
}

static __forceinline void remove_from(Class_00732c54 &regions, int index, int count)
{
    int move = regions.field_8 - count - index;
    Type_0063b4f0 *gone = &regions.field_4[index];
    for (int left = count; left; left--, gone++)
        if (gone->field_0)
            gone->field_0->less();
    if (move)
        memcpy(&regions.field_4[index], &regions.field_4[index + count],
               move * sizeof *regions.field_4);
    regions.field_8 -= count;
}

#define KIND() (field_10[38] >> 3 & 1)
#define FIND_ON_GROUND(x, y)                                                                      \
    (clear(found.field_0, 0), FUN_005499b0(x, y, layer, (Class_0073d150 **)&found.field_0))

// Let through by the one that waited for it: that one goes first
#define LET_GO_FIRST()                                                                            \
    found.field_0->field_4 |= 0x2000;                                                             \
    found.field_0->field_4 &= ~0x4000;                                                            \
    found.field_0->field_4 |= 0x10000;                                                            \
    if (next)                                                                                     \
        go_on(field_128);                                                                         \
    if (field_4 & 0x400000)                                                                       \
        field_130 = field_128;                                                                    \
    field_4 |= 0x8000;

int Class_00732688::FUN_004aab10(int x, int y, int layer, int next)
{
    int to_x = 0x7fffffff, to_y = 0x7fffffff;
    Held<Class_0072c744> building((Class_0073d150 *)0, 0);
    Held<Class_00732688> found((Class_0073d150 *)0, 0);
    int ended = 0;
    if (field_4 & 0x2000)
        return (int)field_128 & 7;
    if (field_4 & 0x10000) {
        if ((field_15a & 0xf0) < 0x80) {
            // The one that waits to come where it was a step ago
            int last_x = x, last_y = y;
            step(last_x, last_y, DAT_0073a888[(int)field_128 & 7]);
            if (occupant(last_x, last_y, layer) != 4)
                set_occupant(last_x, last_y, layer, 1);
            to_x = last_x, to_y = last_y;
            step(to_x, to_y, DAT_0073a888[field_15a >> 4]);
            found.field_0 = 0;
            FUN_005499b0(to_x, to_y, layer, (Class_0073d150 **)&found.field_0);
            if (!found.field_0 || !found.field_0->is_free_in_air())
                return -20;
            found.field_0->field_160 = 1;
            LET_GO_FIRST()
        }
        if ((field_15a & 0xf0) == 0x80) {
            // One in the air, to come down there
            int last_x = x, last_y = y;
            step(last_x, last_y, DAT_0073a888[(int)field_128 & 7]);
            clear(found.field_0, 0);
            FUN_00549c30(last_x, last_y, top_half(last_x, last_y),
                         (Class_0073d150 **)&found.field_0);
            if (!found.field_0->is_free_in_air())
                return -20;
            found.field_0->field_160 = 1;
            found.field_0->FUN_00547380(1, last_x, last_y, layer, 1);
            LET_GO_FIRST()
        }
        field_4 &= ~0x10000;
    }
    if (field_4 & 0x8000) {
        if (next)
            return LOOK_AGAIN;
        field_4 &= ~0x8000;
        if (field_128 & ROUTE_STEPS) {
            // It goes one step on, and no further
            to_x = x, to_y = y;
            step(to_x, to_y, (int)field_128 & 7);
            field_11c = to_x;
            field_11d = to_y;
            field_11e = field_11e & ~2 | (layer ? 2 : 0);
            field_128 &= ROUTE_REGIONS | 7;
        }
        return -(int)field_15c;
    }
    if (field_4 & 0x4000)
        return -0x7fff;
    if (field_4 & 0x20000) {
        // In a building, that says how it's to go through it
        to_x = x, to_y = y;
        if (occupant(x, y, layer) != 4)
            step(to_x, to_y,
                 field_128 & ROUTE_ENDS ? (int)field_128 & 7 : DAT_0073a888[(int)field_128 & 7]);
        FUN_00549010(to_x, to_y, layer, (Class_0073d150 **)&building.field_0);
        int from_x = x, from_y = y;
        step(from_x, from_y, DAT_0073a888[(int)field_128 & 7]);
        if (is_building(building.field_0)) {
            int way = building.field_0->FUN_00437920(this, from_x, from_y);
            if (way != BY_ITSELF) {
                if (way < 0 || way > 7)
                    return way == NO_WAY_IN ? -1 : way;
                to_x = x, to_y = y;
                step(to_x, to_y, way);
                DWORD cell = DAT_008dc8a0[to_y][to_x];
                int kind = ground(cell, layer);
                if (DAT_00745d08[kind] == 0xff || !field_10[0x7c / 4 + DAT_00745d08[kind]])
                    return -200;
                int what = cell >> (layer * 3 + 12) & 7;
                if (what == 4) {
                    FUN_00549010(to_x, to_y, layer, (Class_0073d150 **)&found.field_0);
                    if ((Class_0073d150 *)found.field_0 != building.field_0)
                        return -2000;
                }
                if (occupant(x, y, layer) == 4 && (what == 2 || what == 3 || what == 1)) {
                    // Another is where it goes out
                    FIND_ON_GROUND(to_x, to_y);
                    FORGET(field_128);
                    if (!next) {
                        int facing = faced(field_2a);
                        if (((int)field_128 & 7) == facing && facing >= 0)
                            return FUN_004b38f0(to_x, to_y, layer, way, 1, (__int64)way);
                    }
                    return -20;
                }
                if (what == 0)
                    set_occupant(to_x, to_y, layer, 1);
                field_128 = field_128 & (ROUTE_ENDS | ROUTE_REGIONS) | way;
                field_4 |= 0x2000;
                return way;
            }
        }
        field_4 &= ~0x820000;
    }
    int listed = field_4 & 0x400000;
    if (listed && next)
        go_on(field_130);
    int i = field_140.field_8;
    while (--i >= 0)
        if (!(field_140.field_4[i].field_0->field_10 & 0x80))
            break;
    if (i >= 0 || field_140.field_8 == 0)
        ended = 1;
    if (next)
        go_on(field_128);
    if (listed)
        field_128 = field_130;
    if (!ended
        && !(field_154 == field_11c && field_155 == field_11d
             && (field_11e >> 1 & 1) == (field_11e & 1))) {
        // Sent elsewhere since its route was found: whether it does still
        if (field_140.field_8 > 3 && !(field_128 & ROUTE_REGIONS)) {
            Class_0073a9c8 *before = region_at(field_154, field_155, field_11e & 1, KIND());
            Class_0073a9c8 *now = region_at(field_11c, field_11d, field_11e >> 1 & 1, KIND());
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
        } else {
            ended = 1;
        }
    }
    if (!(field_11e & 0x800)) {
        if (!(field_11e & 0xf000)) {
            field_11d = y;
            field_11c = x;
            field_11e = field_11e & ~2 | (layer ? 2 : 0) | 0x800;
        } else {
            field_11e = (field_11e & 0xf000) - 0x1000 | field_11e & 0xfff;
        }
    }
    if (x == field_11c && y == field_11d && layer == (field_11e >> 1 & 1)
        && !(field_128 & ROUTE_STEPS))
        return IS_THERE;
    Class_0073a9c8 *here = 0, *there = 0;
    for (int tries = 0;; tries++) {
        int what = 0;
        if (!ended) {
            if (field_128 & ROUTE_STEPS) {
                int way = (int)field_128 & 7;
                to_x = x, to_y = y;
                step(to_x, to_y, way);
                what = occupant(to_x, to_y, layer);
                if (what == 0) {
                    if (way >= 4) {
                        // Aslant, between two others: one of them may cross it
                        int one_x = x, one_y = y;
                        step(one_x, one_y, (int)field_128 & 3);
                        if (occupant(one_x, one_y, layer) == 1) {
                            int other_x = x, other_y = y;
                            step(other_x, other_y, (way + 3) % 4);
                            if (occupant(other_x, other_y, layer) == 1) {
                                int crossing;
                                int across;
                                FIND_ON_GROUND(other_x, other_y);
                                if (is_vehicle(found.field_0)) {
                                    crossing = found.field_0->field_4 & 0x1000
                                                       && found.field_0->field_4 & 0x2000
                                                   ? (int)found.field_0->field_128 & 7
                                                   : -1;
                                    across = (((int)field_128 & 7) + 1) % 4 + 4;
                                } else {
                                    one_x = x, one_y = y;
                                    step(one_x, one_y, (int)field_128 & 3);
                                    FIND_ON_GROUND(one_x, one_y);
                                    if (!is_vehicle(found.field_0))
                                        goto free_to_go;
                                    crossing = found.field_0->field_4 & 0x1000
                                                       && found.field_0->field_4 & 0x2000
                                                   ? (int)found.field_0->field_128 & 7
                                                   : -1;
                                    across = (((int)field_128 & 7) - 1) % 4 + 4;
                                }
                                if (crossing == across)
                                    what = 6;
                            }
                        }
                    }
                } else if (field_4 & 0x400000 && (what == 1 || what == 2 || what == 3)) {
                    // Who's there, or comes there
                    FIND_ON_GROUND(to_x, to_y);
                    if (!found.field_0) {
                        for (i = 0; i < 8; i++) {
                            int near_x = DAT_0073a878[i] + to_x;
                            int near_y = DAT_0073a880[i] + to_y;
                            FIND_ON_GROUND(near_x, near_y);
                            if (is_vehicle(found.field_0) && found.field_0->field_4 & 0x2000
                                && ((int)found.field_0->field_128 & 7) == DAT_0073a888[i])
                                break;
                        }
                    }
                }
                if (what == 0) {
                free_to_go:
                    set_occupant(to_x, to_y, layer, 1);
                    field_4 |= 0x2000;
                    return (int)field_128 & 7;
                }
                if (field_4 & 0x400000 && (what == 2 || what == 3 || what == 1)
                    && is_vehicle(found.field_0) && found.field_0->field_4 & 0x400000
                    && found.field_0->field_6c == field_6c && field_6c
                    && field_6c->FUN_004c5b40(this, found.field_0)) {
                    FORGET(field_128);
                    return -20;
                }
                if (tries == 0) {
                    // Another route, if there have been few searches
                    FORGET(field_128);
                    if (DAT_0076cc98[0].field_0 <= (int)DAT_0076cc98[0].field_c.field_4[0]
                        || DAT_0076cc98[0].field_4 <= DAT_0076cc98[0].field_20) {
                        field_130 = field_128;
                        return -40;
                    }
                    DAT_0076cc98[0].field_20++;
                    DAT_0076cc98[0].field_c.field_4[0]++;
                } else {
                    int other = 0;
                    if (tries == 1) {
                        here = region_at(x, y, layer, KIND());
                        there = region_at(to_x, to_y, layer, KIND());
                        other = here != there;
                    }
                    if (other) {
                        // And one that doesn't go into that region so
                        what = 0x8000;
                        FORGET(field_128);
                    } else {
                        if ((what == 2 || what == 3) && field_128 & ROUTE_ENDS
                            && STEPS(field_128) <= 4 && field_11e & 4) {
                            // All of what's left is taken by those that stand: near enough
                            int steps = (int)STEPS(field_128);
                            int at_x = x, at_y = y;
                            for (i = 0; i < steps; i++) {
                                int on = (int)((unsigned __int64)field_128 >> i * 3) & 7;
                                at_x += DAT_0073a878[on];
                                at_y += DAT_0073a880[on];
                                int stands = occupant(at_x, at_y, layer);
                                if (stands != 2 && stands != 3)
                                    break;
                            }
                            if (i == steps && i >= 0) {
                                FORGET(field_128);
                                field_130 = field_128;
                                return LOOK_AGAIN;
                            }
                        }
                        if (what == 4 && STEPS(field_128) == 1) {
                            // Into a building, at the end
                            FUN_00549010(to_x, to_y, layer, (Class_0073d150 **)&found.field_0);
                            if (!is_building(found.field_0))
                                return -2000;
                            int from_x = x, from_y = y;
                            step(from_x, from_y, DAT_0073a888[(int)field_128 & 7]);
                            int in = ((Class_0072c744 *)(Class_0073d150 *)found.field_0)
                                         ->FUN_00437920(this, from_x, from_y);
                            if (in >= 0 && in < 8 || in == NO_WAY_IN) {
                                field_4 |= 0x820000;
                                if (occupant(x, y, layer) == 2)
                                    set_occupant(x, y, layer, 3);
                                if (in == NO_WAY_IN)
                                    return -1;
                                return FUN_004aab10(x, y, layer, next);
                            }
                            return in;
                        }
                        unsigned __int64 route = field_128;
                        FORGET(field_128);
                        if (next)
                            return -20;
                        int facing = faced(field_2a);
                        if (((int)field_128 & 7) != facing || facing < 0)
                            return -20;
                        return FUN_004b38f0(to_x, to_y, layer, (int)route & 7, (int)(route >> 59),
                                            route);
                    }
                }
            }
        }
        if (ended || field_140.field_8 == 0 && !(field_4 & 0x400000)) {
            // From the start
            empty(field_140);
            field_11e &= ~1;
            field_154 = field_11c;
            field_155 = field_11d;
            if (field_11e & 2)
                field_11e |= 1;
            field_128 = 0;
            ended = 0;
        }
        if (field_128 & ROUTE_STEPS)
            continue;
        const int *speeds = field_4 & 0x400000 && field_6c ? field_6c->FUN_004c5400(this)
                                                           : (const int *)&field_10[0x7c / 4];
        for (i = 0; i < 16; i++) {
            if (DAT_00745d08[i] == 0xff || !speeds[DAT_00745d08[i]])
                ((WORD *)&DAT_0076cc4c)[i] = 0;
            else
                ((WORD *)&DAT_0076cc4c)[i] = speeds[DAT_00745d08[i]];
        }
        if (what == 6)
            set_occupant(to_x, to_y, layer, 4);
        else if (what == 0x8000)
            here->FUN_00562d50(here->FUN_00562d90(there), 1);
        if (field_128 & ROUTE_REGIONS)
            empty(field_140);
        if (!(field_4 & 0x400000) || !field_6c
            || !(field_128 = field_6c->FUN_004c59f0(this, &field_140))) {
            field_128 = FUN_00564e10(x, y, layer, field_154, field_155, field_11e & 1,
                                     field_10[38] >> 3 & 7, &DAT_0076cc4c, DAT_00746388,
                                     &field_140);
            if (field_4 & 0x400000 && field_6c)
                field_6c->FUN_004c5ae0((int)this);
        }
        if (field_4 & 0x400000)
            field_130 = field_128;
        if (what == 0x8000)
            here->FUN_00562d50(here->FUN_00562d90(there), 0);
        else if (what == 6)
            set_occupant(to_x, to_y, layer, 0);
        if (!(field_128 & ROUTE_STEPS)) {
            field_128 = faced(field_2a);
            return LOOK_AGAIN;
        }
    }
}
