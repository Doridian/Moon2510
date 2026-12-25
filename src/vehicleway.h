// What the ways vehicles go on share (src/vehicleway.cpp on the ground,
// src/vehicleflight.cpp in the air)
#ifndef E2150_VEHICLEWAY_H
#define E2150_VEHICLEWAY_H

#include "vehicle.h"
#include "building.h"
#include "mean.h"
#include "region.h"

extern "C" const BYTE g_opposite_ways[8];       // the ways back, by way

extern "C" void __stdcall standing_vehicle_on(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall object_at_height(int x, int y, int height, CountedObject **out);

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

// Which of the ways it faces
static __forceinline int faced(BYTE angle)
{
    int i;
    for (i = 0; g_tile_ways[i].angle != angle; i++)
        ;
    return i;
}

static __forceinline void empty(RegionArray &regions)
{
    if (regions.elements) {
        HeldReference *gone = (HeldReference *)regions.elements;
        for (int count = regions.count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(regions.elements);
        regions.elements = 0;
    }
    regions.count = regions.room = 0;
}

static __forceinline void remove_from(RegionArray &regions, int index, int count)
{
    int move = regions.count - count - index;
    HeldRegion *gone = &regions.elements[index];
    for (int left = count; left; left--, gone++)
        if (gone->region)
            gone->region->less();
    if (move)
        memcpy(&regions.elements[index], &regions.elements[index + count],
               move * sizeof *regions.elements);
    regions.count -= count;
}

static __forceinline int is_building(CountedObject *object)
{
    return object && (object->class_bits() & 0x10101) == 0x10101;
}

#endif
