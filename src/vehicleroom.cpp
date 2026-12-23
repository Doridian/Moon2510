// The vehicles making room for each other: one that finds another where it
// goes has it move aside, by the way that takes the fewest ticks, and those
// in that one's way in turn. And the effects that go with a vehicle.
#include <windows.h>
#include "vehicle.h"
#include "player.h"
#include "effects.h"
#include "mesh.h"
#include "mapfind.h"
#include "region.h"
#include "lists.h"

extern "C" void __stdcall FUN_00549c30(int x, int y, int height, Class_0073d150 **out);
extern "C" WORD FUN_00567820();         // a new number for a search
extern "C" WORD DAT_009d08be;           // the last one
extern "C" const signed char DAT_0073a878[8];   // the ways' steps in x,
extern "C" const signed char DAT_0073a880[8];   // and in y;
extern "C" const BYTE DAT_0073a888[8];          // the opposite ones

int Class_00732688::FUN_004b38f0(int x, int y, int layer, int way, int steps,
                                 unsigned __int64 route)
{
    Class_00732688 *other;
    if (way < 8 && (!flies() || field_4 & 0xc0000) || way == 8) {
        other = 0;
        FUN_005499b0(x, y, layer, (Class_0073d150 **)&other);
    } else {
        other = 0;
        FUN_00549c30(x, y, layer, (Class_0073d150 **)&other);
    }
    if (!other)
        return -20;
    if ((other->FUN_00404110() & 0xc00101) != 0xc00101) {
        other->give_up();
        return -20;
    }
    if (!other->flies()) {
        int wait;
        if (other->is_free())
            wait = -(int)other->field_160;
        else
            wait = other->FUN_004aa490(0, 0);
        if (wait > 0) {
            release(other);
            return -1 - wait;
        }
    } else if (!is_free_in_air()) {         // itself, not the other
        other->give_up();
        return -20;
    }
    field_156 = FUN_00567820();
    field_158 = 0xffff;
    int ticks = other->FUN_004b3c20(steps, route, !flies() || field_4 & 0xc0000 ? 2 : 0);
    if (ticks < 0) {
        release(other);
        return ticks;
    }
    field_4 = field_4 & ~0x18000 | 0x4000;
    field_15a = way | 0xf0;
    ticks = other->FUN_004b4190(ticks, way);
    release(other);
    return -ticks;
}

int Class_00732688::FUN_004b3c20(int steps, unsigned __int64 route, int up)
{
    int best = 0x7fffffff;
    Class_00732688 *other = 0;
    if (field_156 == DAT_009d08be)
        return (short)field_158;
    field_156 = DAT_009d08be;
    field_158 = 0xffff;
    if (field_4 & 0x183c000)
        return -1;
    int x = tile_x();
    int y = tile_y();
    int on = layer();
    if (flies()) {
        if (!is_free_in_air())
            return -1;
        if ((!flies() || field_4 & 0xc0000) && FUN_00477690()->FUN_004c82b0()->field_f8 >= 12)
            return -1;
        if (((unsigned)field_138 & 15) + up < 15) {
            if (!(DAT_007e80a0[y][x] & 1 << ((field_138 ? up : 0) + ((unsigned)field_138 & 15) + 1))) {
                int ticks = (up * 5 + 5) * 2;
                if (ticks >= 0) {
                    best = ticks;
                    field_15a = up + 9;
                }
            } else {
                release(other);
                other = 0;
                FUN_00549c30(x, y, ((unsigned)field_138 & 15) + (field_138 ? up : 0) + 1,
                             (Class_0073d150 **)&other);
                if (other) {
                    int ticks = other->FUN_004b3c20(steps - 1, route >> 3,
                                                    ((unsigned)field_138 & 15)
                                                        - ((unsigned)other->field_138 & 15)
                                                        + (field_138 ? 0 : -2) + up + 3);
                    if (ticks >= 0 && (ticks += (up * 5 + 5) * 2) >= 0) {
                        best = ticks;
                        field_15a = up + 9;
                    }
                }
            }
        }
    } else {
        int wait;
        if (is_free())
            wait = -(int)field_160;
        else
            wait = FUN_004aa490(0, 0);
        if (wait > 0) {
            release(other);
            return -wait;
        }
        // Each way but the route's own, and at last that one, if it's three
        // times as quick
        for (int i = 0; i < 9; i++) {
            if (steps > 0 && ((int)route & 7) == i)
                continue;
            int way = i;
            if (i == 8) {
                if (steps <= 0)
                    continue;
                way = (int)route & 7;
            }
            int across = x;
            int down = y;
            if (way == 1 || way == 6)
                across++;
            if (way == 7)
                across--;
            if (way == 7 || way == 2 || way == 6)
                down++;
            if (!(DAT_008dc8a0[down][across] & 1 << (way % 2 + (way / 4 + on * 2 + 2) * 2)))
                continue;
            int to_x = DAT_0073a878[way] + x;
            int to_y = DAT_0073a880[way] + y;
            DWORD tile = DAT_008dc8a0[to_y][to_x];
            BYTE ground = DAT_00745d08[on ? (tile >> (on + 0x12) & 1 ? 0 : 15) : tile & 15];
            if (ground == 0xff || !field_10[0x7c / 4 + ground])
                continue;
            int there = tile >> (on * 3 + 12) & 7;
            if (there == 0) {
                int ticks = FUN_004aa490(1, &way);
                if (i == 8 ? ticks * 3 < best : ticks < best) {
                    best = ticks;
                    field_15a = way;
                }
            } else if (there == 2 || there == 3 || there == 1) {
                release(other);
                other = 0;
                FUN_005499b0(to_x, to_y, on, (Class_0073d150 **)&other);
                if (other) {
                    int ticks = other->FUN_004b3c20(steps - 1, route >> 3, up);
                    if (ticks >= 0) {
                        ticks += FUN_004aa490(1, &way);
                        if (ticks >= 0 && (i == 8 ? ticks < best * 3 : ticks < best)) {
                            best = ticks;
                            field_15a = way;
                        }
                    }
                }
            }
        }
    }
    if (best == 0x7fffffff)
        best = -1;
    field_158 = best;
    release(other);
    return (short)best;
}

// A region put after the others the vehicle's way goes through
static __forceinline void add_region(Class_00732c54 &regions, Class_0073a9c8 *region)
{
    int index = regions.field_8;
    regions.FUN_0063b4f0(index + 1, -1, 1);
    regions.field_4[index].set(region);
}

// The way put at its start, one step: on from there to where it was going
// (at its own destination it comes back, unless it has bit 3 of +0x11e, which
// makes the next tile its destination)
static __forceinline void set_step(Class_00732688 *vehicle, int way, int x, int y, int to_x,
                                   int to_y, int on, unsigned bits)
{
    if (vehicle->field_11c == x && vehicle->field_11d == y
        && (vehicle->field_11e & 2) >> 1 == on) {
        if (!(vehicle->field_11e & 8)) {
            vehicle->field_128 = (__int64)0x14000000 << 32
                                 | (unsigned)(DAT_0073a888[way] << 3 | way);
        } else {
            vehicle->field_11c = to_x;
            vehicle->field_11d = to_y;
            vehicle->field_11e = (on ? 2 : 0) | vehicle->field_11e & 1 | 0xfffc;
            vehicle->field_128 = (__int64)0xc000000 << 32 | (unsigned)way;
        }
        vehicle->FUN_00536610(1);
        if (!vehicle->IsMoving())
            vehicle->FUN_00535bb0(2);
    } else {
        vehicle->field_128 = (__int64)bits << 32 | (unsigned)way;
    }
    vehicle->field_130 = vehicle->field_128;
    vehicle->field_140.FUN_0063b4f0(0, -1, 1);
    add_region(vehicle->field_140, region_at(x, y, on, vehicle->field_10[38] >> 3));
    Class_0073a9c8 *next = region_at(to_x, to_y, on, vehicle->field_10[38] >> 3);
    if (vehicle->field_140.field_4[0].field_0 != next)
        add_region(vehicle->field_140, next);
}

int Class_00732688::FUN_004b4190(int ticks, int from)
{
    Class_00732688 *other = 0;
    int y = tile_y();
    int way = field_15a;
    field_15a = from << 4 | field_15a;
    int x = tile_x();
    field_4 &= ~0x1c000;
    int on = layer();
    if (!flies()) {
        int to_y = DAT_0073a880[way] + y;
        int to_x = DAT_0073a878[way] + x;
        DWORD &tile = DAT_008dc8a0[to_y][to_x];
        int shift = on * 3 + 12;
        if (tile >> shift & 7) {
            FUN_005499b0(to_x, to_y, on, (Class_0073d150 **)&other);
            if (other)
                other->FUN_004b4190(ticks, way);
            field_160 = 0x7fff;
            field_15e = 0x7fff;
            field_15c = 20;
            field_4 |= 0x4000;
            set_step(this, way, x, y, to_x, to_y, on, 0x8000000);
            IsMoving();
            field_140.FUN_0063b4f0(0, -1, 1);
        } else {
            field_4 |= 0x10000;
            set_step(this, way, x, y, to_x, to_y, on, 0xc000000);
            if (is_free_in_air())
                field_160 = 1;
            field_4 |= 0x2000;
            tile = tile & ~(7 << shift) | 1 << shift;
            IsMoving();
            field_15c = ticks;
            if (field_15c > 0xfff || field_15c == 0)
                field_15c = 1;
        }
        int step = FUN_004aa490(1, &way) + 1;
        release(other);
        return step;
    }
    if (way < 9 || way > 11)
        return 1;
    WORD &heights = DAT_007e80a0[tile_y()][tile_x()];
    int height = (unsigned)field_138 & 15;
    if (heights & 1 << (height + 1 + (field_138 ? way - 9 : 0))) {
        other = 0;
        FUN_00549c30(x, y, height + 1 + (field_138 ? way - 9 : 0), (Class_0073d150 **)&other);
        if (other)
            ticks = other->FUN_004b4190(ticks, way);
        field_4 |= 0x4000;
        field_15c = 20;
        field_160 = 0x7fff;
        field_15e = 0x7fff;
        if (!IsMoving())
            FUN_00535bb0(2);
        release(other);
        return ticks + 10;
    }
    if (height == 0) {
        field_4 |= 0x100000;
        heights |= 3;
        field_138 = 0x11;
    } else {
        for (int i = 0; i <= way - 9; i++)
            heights |= 1 << (((unsigned)field_138 & 15) + 1 + i);
        field_138 += (way - 8) * 16;
    }
    field_4 |= 0x12000;
    if (is_free_in_air())
        field_160 = 1;
    field_15c = ticks;
    if (field_15c > 0xfff || field_15c == 0)
        field_15c = 1;
    if (!IsMoving())
        FUN_00535bb0(2);
    release(other);
    return 10;
}

// One of a pair of effects made at a place of the vehicle's mesh (0x31: at its middle)
static __forceinline void put_effect(Class_00732688 *vehicle, Class_0073d150 *&slot, int kind,
                                     int place, const Type_004127b0 &point, int stays, int b)
{
    Class_007367d0 *room = (Class_007367d0 *)FUN_00460670(0xac);
    Class_007367d0 *effect = room ? room->FUN_00544f50() : 0;
    let_go(slot);
    slot = effect;
    effect->FUN_004768f0(kind);
    if (b)
        ((Class_007367d0 *)slot)->FUN_00546120();
    else
        ((Class_007367d0 *)slot)->FUN_00546110();
    ((Class_007367d0 *)slot)->FUN_0054b6f0(vehicle->FUN_00477df0());
    if (place == 0x31) {
        ((Class_007367d0 *)slot)->FUN_00477700(&vehicle->field_24, &vehicle->field_2a, 1);
    } else {
        Type_004127b0 position(point);
        ((Class_007367d0 *)slot)->FUN_00477700(&position, &vehicle->field_2a, 1);
    }
    ((Class_007367d0 *)slot)->FUN_00545d80(vehicle);
    ((Class_007367d0 *)slot)->FUN_005460e0();
    if (!stays)
        ((Class_007367d0 *)slot)->FUN_005460f0();
}

void Class_00732688::FUN_004b34c0(Class_0073d150 **slots, int kind, int first, int second,
                                  int stays, int b)
{
    Type_004127b0 point(0, 0, 0);
    if (slots[0]) {
        ((Class_007367d0 *)slots[0])->FUN_005461a0();
        let_go(slots[0]);
        slots[0] = 0;
    }
    if (kind != -1 && (first == 0x31 || field_14->FUN_005f0030(first, field_2a, &point))) {
        point.field_0 += field_24.field_0;
        point.field_2 += field_24.field_2;
        point.field_4 += field_24.field_4;
        put_effect(this, slots[0], kind, first, point, stays, b);
    }
    if (slots[1]) {
        ((Class_007367d0 *)slots[1])->FUN_005461a0();
        let_go(slots[1]);
        slots[1] = 0;
    }
    if (kind != -1 && second < 0x31 && field_14->FUN_005f0030(second, field_2a, &point)) {
        point.field_0 += field_24.field_0;
        point.field_2 += field_24.field_2;
        point.field_4 += field_24.field_4;
        put_effect(this, slots[1], kind, 0, point, stays, b);
    }
}

extern "C" const BYTE DAT_00a671fc[256];    // how many bits a byte has

// Something held where another was, and that let go of
static __forceinline void hold_found(Class_00732688 *&slot, Class_00732688 *object)
{
    Class_00732688 *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

// Whether there's room on a tile for the vehicles that fly: the ground's
// steepness (its number in DAT_007e00a0) and what's over it leave some
int Class_00732688::FUN_004b4c30(int left, __int64 ways, int *x, int *y, int strict)
{
    int best = 0x7fffffff;
    int i = -1;
    Class_00732688 *other = 0;
    if (left < -5)
        return 0x7fffffff;
    int bits = 0;
    unsigned over = DAT_007e80a0[*y][*x];
    for (unsigned byte = 0; byte < 4; byte++)
        bits += DAT_00a671fc[((BYTE *)&over)[byte]];
    if ((!strict || bits < 3) && top_half(*x, *y) + bits < 10)
        return 0;
    if (left == 1) {
        int waiting = -1;
        Class_00733c70 **cell = &DAT_009cc8b8[(*y >> 2) * GRID_WIDTH + (*x >> 2)];
        while (List<ByDestructor>::next_live(*cell, i)) {
            hold_found(other, (Class_00732688 *)((Class_00730aec *)(*cell)->field_4[i])->FUN_004775a0());
            if ((other->FUN_00404110() & 0xc00101) == 0xc00101
                && other->field_24.field_0 == (*x << 8 | 0x80)
                && other->field_24.field_2 == (*y << 8 | 0x80)
                && !(other->field_24.field_4 & 0xe000) && flies() && other->field_138)
                waiting++;
        }
        if ((!strict || !waiting) && waiting < 4 - (top_half(*x, *y) + 2) / 3) {
            let_go(other);
            return 0;
        }
    }
    int best_x, best_y;
    for (int turn = field_138 & 15; turn < (int)(field_138 & 15) + 1; turn++) {
        if (left > 0 && (int)(ways & 7) == turn % 9)
            continue;
        int way = turn % 9;
        if (way == 8) {
            if (left <= 0)
                continue;
            way = (int)(ways & 7);
        }
        int next_x = DAT_0073a878[way] + *x;
        int next_y = DAT_0073a880[way] + *y;
        if ((DAT_007c00a0[next_y][next_x] & 0xf000) == 0xf000)
            continue;
        int steps = FUN_004b4c30(left - 1, (int)((unsigned __int64)ways >> 3), &next_x, &next_y,
                                 strict);
        if (steps < best) {
            best_x = next_x;
            best_y = next_y;
            best = steps;
        }
    }
    if (best < 0x7fffffff) {
        *x = best_x;
        *y = best_y;
        let_go(other);
        return best + 1;
    }
    let_go(other);
    return 0;
}
