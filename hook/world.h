// The harness's view of the game's world (docs/HOOK.md, "Probes"): only
// what the probes read or call, with the original's address names.
#ifndef E2150_WORLD_H
#define E2150_WORLD_H

#include <windows.h>
#include "../src/unit.h"

// An object on the map, in the grid: one of many classes on the counted
// base (src/counted.h), which the harness tells apart by their vtables.
struct GridObject : Class_0073d150 {
    BYTE unknown_0c[0x60];
    DWORD field_6c;         // what the multiplayer encoder (0x491f80) sends for a unit; -1 in
                            // a single-player game, and in some classes other things
};

struct GridList {
    void *unknown_00;
    GridObject **items;
    int count;
};

// A level (the world tick walks four, DAT_00767aac): the tiles it covers,
// x from field_8 to field_10 and y from field_c to field_14, a cell being
// four tiles each way.
struct Level {
    BYTE unknown_00[8];
    int field_8;
    int field_c;
    int field_10;
    int field_14;
};

const int GRID_WIDTH = 64;  // cells a row of DAT_009cc8b8

// The cells the current level covers, or false.
bool grid_bounds(int &x0, int &y0, int &x1, int &y1);
GridList *grid_cell(int cell);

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
