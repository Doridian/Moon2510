// What the map view shows: a level as a player sees it, on a surface
// (src/mapview.cpp)
#ifndef E2150_MAPVIEW_H
#define E2150_MAPVIEW_H

#include "player.h"

extern "C" int FUN_00569460();              // its surfaces let go of
extern "C" int __stdcall FUN_00569ad0(Class_0073a940 *level);
extern "C" int __stdcall FUN_00569b90(Class_0073a940 *level);
extern "C" int __stdcall FUN_00569bb0(Class_00730a1c *player);
extern "C" int __stdcall FUN_00569c70(Class_00730a1c *player);
extern "C" void FUN_00569d50();             // all of it drawn again

// (src/mapview.cpp)
extern "C" int __stdcall FUN_0056aec0(int x, int y, int other_x, int other_y);

#endif
