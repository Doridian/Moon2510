// The harness's own orders that make something to draw (hook/scene.cpp): by
// tick, as any order (hook/orders.h), but for nobody's unit. Their parameters
// are WORDs, signed.
#ifndef E2150_SCENE_H
#define E2150_SCENE_H

#include <windows.h>

// The camera put, as E2150_CAMERA puts it (0x5725c0): x, y, height, the two
// angles, then 1 for the tunnels, and the level's index
const WORD VIEWED = 0xFFF7;
// The weather: its kind, then what the script native takes after its mission:
// 0 Rain, 1 Snow, 2 Storm, 3 MeteorRain, 4 Meteor, 5 Wind
// (src/natives_mission.cpp). In the level the camera looks at.
const WORD WEATHER = 0xFFF6;
// A drawing setting (src/terrain.h, GRAPH_), then 1 for on, 0 for off;
// or FOG_OF_WAR, then its mode (0x618840).
const WORD SETTING = 0xFFF5;
const short FOG_OF_WAR = 100;
// An explosion or another mark on the ground (Class_0072f9b0, kind 0x20401),
// as a shot's or a vehicle's tracks are made: its entry in the parameters
// (group, index: tools/par.py dump), the tile's x and y, its turn
const WORD MARKED = 0xFFF4;
// The world's clock put on: so many ticks more (a DWORD), to have it night.
// The orders of the ticks between are lost, and the trace takes what follows
// for another game.
const WORD WAITED = 0xFFF3;

bool scene_order(WORD type, const BYTE *params);    // whether it was one of these

#endif
