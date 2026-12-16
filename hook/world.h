// The harness's view of the game's world (docs/HOOK.md, "Probes"): only
// what the probes read or call, with the original's address names.
#ifndef E2150_WORLD_H
#define E2150_WORLD_H

#include <windows.h>
#include "../src/unit.h"
#include "../src/array.h"
#include "../src/player.h"

// An object on the map, in the grid: one of many classes, all on the map
// object (Class_00730aec, src/unit.h), which the harness tells apart by
// their vtables. Its slot 48 (GetHP's) reads a word and nothing else in
// every class seen in the grid (0x54b690: +0x44; the base's 0x5463b0: 0).
struct GridObject : Class_00730aec {
    BYTE unknown_28[0x6c - 0x28];
    DWORD field_6c;         // what the multiplayer encoder (0x491f80) sends for a unit; -1 in
                            // a single-player game, and in some classes other things
};




// The cells the current level covers, or false.
bool grid_bounds(int &x0, int &y0, int &x1, int &y1);
Class_00733c70 *grid_cell(int cell);

// An object by its place in the grid now: its cell and its rank among the
// cell's live objects. Both the same from run to run at a tick boundary.
bool grid_find(const GridObject *object, WORD &cell, WORD &rank);
GridObject *grid_at(WORD cell, WORD rank);

// An object's class: its vtable's address.
inline DWORD class_of(const GridObject *object)
{
    return *(const DWORD *)object;
}

// A command's parameters as an orders file carries them (OrderRecord):
// field_10 to field_20, little-endian, then four zero bytes where the
// target (field_24) is, which isn't carried: a pointer means nothing in
// another run.
const int PARAMS = 0x18;
void command_params(const Class_0072dd94 *command, BYTE *params);

// A new command of the type, with its parameters (PARAMS bytes) and no
// target.
Class_0072dd94 *new_command(WORD type, const BYTE *params);

// Gives the command to the object, as a script native does: the units'
// slot 346 (src/unit.h).
void give_command(GridObject *object, Class_0072dd94 *command);

#endif
