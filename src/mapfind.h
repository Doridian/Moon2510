// The first object on a tile's layer that each wants, held in a slot
// (src/mapfind.cpp)
#ifndef E2150_MAPFIND_H
#define E2150_MAPFIND_H

#include "unit.h"

extern "C" void __stdcall find_object_at(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall hittable_object_at(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall first_object_on(int x, int y, int layer, CountedObject **out);
extern "C" PlacedObject *__stdcall teleport_or_tunnel_at(int x, int y, int layer);
extern "C" void __stdcall bridge_part_at(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall vehicle_on_tile(int x, int y, int layer, CountedObject **out);
extern "C" void __stdcall standing_vehicle_on(int x, int y, int layer, CountedObject **out);

#endif
