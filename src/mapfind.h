// The first object on a tile's layer that each wants, held in a slot
// (src/mapfind.cpp)
#ifndef E2150_MAPFIND_H
#define E2150_MAPFIND_H

#include "unit.h"

extern "C" void find_object_at(int x, int y, int layer, CountedObject **out);
extern "C" void hittable_object_at(int x, int y, int layer, CountedObject **out);
extern "C" void first_object_on(int x, int y, int layer, CountedObject **out);
extern "C" PlacedObject *teleport_or_tunnel_at(int x, int y, int layer);
extern "C" void bridge_part_at(int x, int y, int layer, CountedObject **out);
extern "C" void vehicle_on_tile(int x, int y, int layer, CountedObject **out);
extern "C" void standing_vehicle_on(int x, int y, int layer, CountedObject **out);

#endif
