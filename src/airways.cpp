// The ways of what flies, over the heights of the air (g_height_halves's high
// four bits by tile, 15 where it can't be flown): to climb costs more than to
// go down, and a tile that's taken more still.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "vehicle.h"

extern "C" Level *g_current_level;              // the current level
extern "C" const signed char g_way_steps_x[8];  // the ways' steps in x,
extern "C" const signed char g_way_steps_y[8];  // and in y

// How far each tile is (0xffff: not seen, 0xfefe: outside the level), as
// src/regionways.cpp's, and the tiles to go on from, the nearest first
union Type_0078c0a0 {
    WORD distances[256][256];
    class MapRegion *regions[256 * 256 * sizeof(WORD) / sizeof(class MapRegion *)];
};
extern "C" Type_0078c0a0 g_searched_tiles;

struct Type_007ac0a0 {
    BYTE x;                             // x
    BYTE y;                             // y
    WORD distance;                      // how far it is
};
extern "C" Type_007ac0a0 g_way_queue[0x1000];

extern "C" void *__cdecl move_bytes(void *to, const void *from, unsigned size);

enum { AIR_CLOSED = 15, AIR_STEEP = 8, OUTSIDE = 0xfefe };

static __forceinline int air_height(int x, int y)
{
    return g_height_halves[y][x] >> 12;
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
        if (g_way_queue[middle].distance < distance)
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

// How far it is from a tile to another, or 0 if there's no way; it's left in
// the distances, for pack_air_route
extern "C" WORD __stdcall search_air_way(int to_x, int to_y, int x, int y)
{
    memset(g_searched_tiles.distances, 0xff, sizeof g_searched_tiles.distances);
    g_way_queue[0].x = (BYTE)x;
    g_way_queue[0].y = (BYTE)y;
    g_way_queue[0].distance = 0;
    g_searched_tiles.distances[y][x] = 0;
    WORD best = 0xffff;
    int count = 1;
    int next = 0;                       // not looked at before the best is
    do {
        int at_x = g_way_queue[0].x;
        int at_y = g_way_queue[0].y;
        WORD distance = g_searched_tiles.distances[at_y][at_x];
        int height = air_height(at_x, at_y);
        count--;
        move_bytes(&g_way_queue[0], &g_way_queue[1], count * sizeof g_way_queue[0]);
        // The last tile looked at, not the next to go on from
        if (best < (WORD)next)
            break;
        for (int way = 0; way < 8; way++) {
            int next_x = g_way_steps_x[way] + at_x;
            int next_y = g_way_steps_y[way] + at_y;
            if (next_x < g_current_level->edges.left || next_x >= g_current_level->edges.right
                || next_y < g_current_level->edges.top || next_y >= g_current_level->edges.bottom) {
                // Outside of the array too, where the level's edge is its own
                g_searched_tiles.distances[0][next_y * 256 + next_x] = OUTSIDE;
                continue;
            }
            WORD was = g_searched_tiles.distances[next_y][next_x];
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
            if (g_heights_taken[next_y][next_x])
                next += there * 4 < 0x40 ? 0x40 : there * 4;
            if (was <= (WORD)next)
                continue;
            int at;
            if (was == 0xffff) {
                at = place_of((WORD)next, count);
                move_bytes(&g_way_queue[at + 1], &g_way_queue[at],
                           (count - at) * sizeof g_way_queue[0]);
                count++;
            } else {
                int from = place_of(was, count);
                while (g_way_queue[from].x != next_x || g_way_queue[from].y != next_y)
                    from++;
                at = place_of((WORD)next, count);
                move_bytes(&g_way_queue[at + 1], &g_way_queue[at],
                           (from - at) * sizeof g_way_queue[0]);
            }
            g_way_queue[at].distance = (WORD)next;
            g_way_queue[at].x = (BYTE)next_x;
            g_way_queue[at].y = (BYTE)next_y;
            g_searched_tiles.distances[next_y][next_x] = (WORD)next;
            if (next_x == to_x && next_y == to_y)
                best = (WORD)next;
        }
    } while (count > 0);
    return best == 0xffff ? 0 : best;
}

// The steps from a tile down the distances, up to 19 (src/regionways.cpp)
extern "C" unsigned __int64 __stdcall pack_air_route(int x, int y, int layer)
{
    unsigned __int64 route = 0;
    int height = air_height(x, y);
    WORD distance = g_searched_tiles.distances[y][x];
    WORD least = distance;
    int steps = 0;
    int shift = 0;
    int best_x, best_y, best_height;
    do {
        int best = 8;
        for (int way = 0; way < 8; way++) {
            int next_y = g_way_steps_y[way] + y;
            int next_x = g_way_steps_x[way] + x;
            int there = air_height(next_x, next_y);
            if (height == AIR_CLOSED)
                continue;
            int apart = height - there;
            if (apart < 0)
                apart = -apart;
            if (apart >= AIR_STEEP)
                continue;
            WORD further = g_searched_tiles.distances[next_y][next_x];
            if (further >= least)
                continue;
            int more = 0;
            if (g_heights_taken[y][x])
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
