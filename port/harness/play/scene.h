// The harness's own orders that make something to draw (port/harness/play/scene.cpp): by
// tick, as any order (port/harness/play/orders.h), most of them for nobody's unit. Their parameters
// are WORDs, signed.
#ifndef E2150_SCENE_H
#define E2150_SCENE_H

#include <windows.h>

class MapObject;

// The camera put, as E2150_CAMERA puts it (native_put_camera): x, y, height, the two
// angles, then 1 for the tunnels, and the level's index
const WORD VIEWED = 0xFFF7;
// The weather: its kind, then what the script native takes after its mission:
// 0 Rain, 1 Snow, 2 Storm, 3 MeteorRain, 4 Meteor, 5 Wind
// (src/natives_mission.cpp). In the level the camera looks at.
const WORD WEATHER = 0xFFF6;
// A drawing setting (src/terrain.h, GRAPH_), then 1 for on, 0 for off;
// or FOG_OF_WAR, then its mode (set_fog_mode).
const WORD SETTING = 0xFFF5;
const short FOG_OF_WAR = 100;
// An explosion or another mark on the ground (GroundMark, kind 0x20401),
// as a shot's or a vehicle's tracks are made: its entry in the parameters
// (group, index: tools/par.py dump), the tile's x and y, its turn
const WORD MARKED = 0xFFF4;
// The world's clock put on: so many ticks more (a DWORD), to have it night.
// The orders of the ticks between are lost, and the trace takes what follows
// for another game.
const WORD WAITED = 0xFFF3;

// Which bars there are over the units (src/bars.cpp): BAR_ bits
const WORD BARRED = 0xFFF2;
const WORD BAR_HP = 1, BAR_SHIELD = 2, BAR_ELECTRONICS = 4, BAR_AMMO = 8, BAR_RANK = 0x10,
           BAR_TEMPERATURE = 0x20, BAR_UNDER_MOUSE = 0x40, BAR_HIT_LATELY = 0x80,
           BAR_OTHERS_MARKS = 0x100;
// Those with units: they alone selected by the player,
const WORD SELECTED = 0xFFF1;
// one platoon made of them,
const WORD GROUPED = 0xFFF0;
// and a value of each set: STATE_, then the value
const WORD STATED = 0xFFEF;
enum { STATE_HP, STATE_SHIELD_KIND, STATE_SHIELD, STATE_ELECTRONICS, STATE_TEMPERATURE, STATE_RANK,
       STATE_HIT_NOW, STATE_SEEN };      // the last: by which players, by bit

// A beam between two of the units, by its entry (group, index): the light a
// builder has on its building (BuildingBeam)
const WORD JOINED = 0xFFEE;
// A shot of nobody's (Shot), by its entry: from a tile's x and y and
// a height in 1/256ths of a tile, to a tile's x and y on the ground
const WORD SHOT = 0xFFED;

// The vehicles that stand on an area's tiles put in tunnels, dug for them: the area
// (left, top, right, bottom), then where its corner is there (x, y);
// 1: those that are in tunnels already, instead of those on the ground
const WORD BURIED = 0xFFEC;

// Two players, by their numbers, made allies (1) or enemies (0)
const WORD ALLIED = 0xFFEB;

// A unit made by the console's NewOne, for the player whose turn it is: a tile's x and y, its angle, then its
// chassis' name, 14 characters at most
const WORD MADE = 0xFFEA;

// Whether it was one of these; its units are the objects, count of them
bool scene_order(WORD type, const BYTE *params, MapObject *const *objects, int count);

#endif
