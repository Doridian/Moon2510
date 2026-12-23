// What the ways vehicles go on share (src/vehicleway.cpp on the ground,
// src/vehicleflight.cpp in the air)
#ifndef E2150_VEHICLEWAY_H
#define E2150_VEHICLEWAY_H

#include "vehicle.h"
#include "building.h"
#include "mean.h"
#include "region.h"

extern "C" const BYTE DAT_0073a888[8];          // the ways back, by way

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

static __forceinline int is_building(Class_0073d150 *object)
{
    return object && (object->FUN_00404110() & 0x10101) == 0x10101;
}

#endif
