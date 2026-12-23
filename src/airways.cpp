// The ways of what flies, over the heights of the air (DAT_007c00a0's high
// four bits by tile, 15 where it can't be flown): to climb costs more than to
// go down, and a tile that's taken more still.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "vehicle.h"

extern "C" Class_0073a940 *DAT_00767abc;        // the current level
extern "C" const signed char DAT_0073a878[8];   // the ways' steps in x,
extern "C" const signed char DAT_0073a880[8];   // and in y

// How far each tile is (0xffff: not seen, 0xfefe: outside the level), as
// src/regionways.cpp's, and the tiles to go on from, the nearest first
union Type_0078c0a0 {
    WORD distances[256][256];
    class Class_0073a9c8 *regions[256 * 256 * sizeof(WORD) / sizeof(class Class_0073a9c8 *)];
};
extern "C" Type_0078c0a0 DAT_0078c0a0;

struct Type_007ac0a0 {
    BYTE field_0;                       // x
    BYTE field_1;                       // y
    WORD field_2;                       // how far it is
};
extern "C" Type_007ac0a0 DAT_007ac0a0[0x1000];

extern "C" void *__cdecl FUN_0071eb10(void *to, const void *from, unsigned size);

enum { AIR_CLOSED = 15, AIR_STEEP = 8, OUTSIDE = 0xfefe };

static __forceinline int air_height(int x, int y)
{
    return DAT_007c00a0[y][x] >> 12;
}

// What going from a height to another costs, but for the height itself
static __forceinline int climb(int from, int to)
{
    if (to < from - 1)
        return (from - to - 1) * from * 4;
    if (to > from + 1)
        return (to - from + 1) * from;
    return 0;
}

// Where the first tile as far or farther is
static __forceinline int place_of(WORD distance, int count)
{
    int low = 0;
    int high = count;
    while (low < high) {
        int middle = (low + high) / 2;
        if (DAT_007ac0a0[middle].field_2 < distance)
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

// How far it is from a tile to another, or 0 if there's no way; it's left in
// the distances, for 0x567d00
extern "C" WORD __stdcall FUN_00567990(int to_x, int to_y, int x, int y)
{
    memset(DAT_0078c0a0.distances, 0xff, sizeof DAT_0078c0a0.distances);
    DAT_007ac0a0[0].field_0 = (BYTE)x;
    DAT_007ac0a0[0].field_1 = (BYTE)y;
    DAT_007ac0a0[0].field_2 = 0;
    DAT_0078c0a0.distances[y][x] = 0;
    WORD best = 0xffff;
    int count = 1;
    int next = 0;                       // not looked at before the best is
    do {
        int at_x = DAT_007ac0a0[0].field_0;
        int at_y = DAT_007ac0a0[0].field_1;
        WORD distance = DAT_0078c0a0.distances[at_y][at_x];
        int height = air_height(at_x, at_y);
        count--;
        FUN_0071eb10(&DAT_007ac0a0[0], &DAT_007ac0a0[1], count * sizeof DAT_007ac0a0[0]);
        // The last tile looked at, not the next to go on from
        if (best < (WORD)next)
            break;
        for (int way = 0; way < 8; way++) {
            int next_x = DAT_0073a878[way] + at_x;
            int next_y = DAT_0073a880[way] + at_y;
            if (next_x < DAT_00767abc->field_8.left || next_x >= DAT_00767abc->field_8.right
                || next_y < DAT_00767abc->field_8.top || next_y >= DAT_00767abc->field_8.bottom) {
                // Outside of the array too, where the level's edge is its own
                DAT_0078c0a0.distances[0][next_y * 256 + next_x] = OUTSIDE;
                continue;
            }
            WORD was = DAT_0078c0a0.distances[next_y][next_x];
            if (was == OUTSIDE)
                continue;
            int there = air_height(next_x, next_y);
            if (there == AIR_CLOSED)
                continue;
            int apart = there - height;
            if (apart < 0)
                apart = -apart;
            if (apart >= AIR_STEEP)
                continue;
            next = climb(height, there) + there + distance;
            if (DAT_007e80a0[next_y][next_x])
                next += there * 4 < 0x40 ? 0x40 : there * 4;
            if (was <= (WORD)next)
                continue;
            int at;
            if (was == 0xffff) {
                at = place_of((WORD)next, count);
                FUN_0071eb10(&DAT_007ac0a0[at + 1], &DAT_007ac0a0[at],
                             (count - at) * sizeof DAT_007ac0a0[0]);
                count++;
            } else {
                int from = place_of(was, count);
                while (DAT_007ac0a0[from].field_0 != next_x || DAT_007ac0a0[from].field_1 != next_y)
                    from++;
                at = place_of((WORD)next, count);
                FUN_0071eb10(&DAT_007ac0a0[at + 1], &DAT_007ac0a0[at],
                             (from - at) * sizeof DAT_007ac0a0[0]);
            }
            DAT_007ac0a0[at].field_2 = (WORD)next;
            DAT_007ac0a0[at].field_0 = (BYTE)next_x;
            DAT_007ac0a0[at].field_1 = (BYTE)next_y;
            DAT_0078c0a0.distances[next_y][next_x] = (WORD)next;
            if (next_x == to_x && next_y == to_y)
                best = (WORD)next;
        }
    } while (count > 0);
    return best == 0xffff ? 0 : best;
}

// The steps from a tile down the distances, up to 19 (src/regionways.cpp)
extern "C" unsigned __int64 __stdcall FUN_00567d00(int x, int y, int layer)
{
    unsigned __int64 route = 0;
    int height = air_height(x, y);
    WORD distance = DAT_0078c0a0.distances[y][x];
    WORD least = distance;
    int steps = 0;
    int shift = 0;
    int best_x, best_y, best_height;
    do {
        int best = 8;
        for (int way = 0; way < 8; way++) {
            int next_y = DAT_0073a880[way] + y;
            int next_x = DAT_0073a878[way] + x;
            int there = air_height(next_x, next_y);
            if (height == AIR_CLOSED)
                continue;
            int apart = height - there;
            if (apart < 0)
                apart = -apart;
            if (apart >= AIR_STEEP)
                continue;
            WORD further = DAT_0078c0a0.distances[next_y][next_x];
            if (further >= least)
                continue;
            int more = 0;
            if (DAT_007e80a0[y][x])
                more = height * 4 < 0x40 ? 0x40 : height * 4;
            if (distance == further + more + climb(there, height) + height) {
                best_height = there;
                least = further;
                best_x = next_x;
                best_y = next_y;
                best = way;
            }
        }
        x = best_x;
        y = best_y;
        distance = least;
        height = best_height;
        route |= (__int64)best << shift;
        steps++;
        if (least == 0) {
            route |= ROUTE_ENDS;
            break;
        }
        shift += 3;
    } while (shift < 57);
    return route | (unsigned __int64)steps << 59;
}
