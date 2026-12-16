// The harness's view of the game's world (docs/HOOK.md, "Probes"): only
// what the probes read or call, with the original's address names.
#ifndef E2150_WORLD_H
#define E2150_WORLD_H

#include <windows.h>

// The game's reference-counted base: the command objects and the objects
// on the map share it. A release at zero calls +0x14 when bit 0 of flags
// is set, then the deleting destructor at +0xc (as the script natives do,
// CommandMove at 0x5897f0).
struct Counted {
    void **vtable;
    DWORD flags;            // bit 0: live; a map object without it is dropped from its list
    int refs;
};

void release(Counted *object);

// An object on the map, in the grid.
struct GridObject : Counted {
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

// An order (0x455b50 constructs one, 0x28 bytes, from 0x4614b0's pool).
struct Command : Counted {
    WORD type;
    WORD unknown_0e;
    BYTE params[0x18];      // by type: a move's three bytes at the start (CommandMove)
};

const int GRID_WIDTH = 64;  // cells a row of DAT_009cc8b8

// The cells the current level covers, or false.
bool grid_bounds(int &x0, int &y0, int &x1, int &y1);
GridList *grid_cell(int cell);

// An object by its place in the grid now: its cell and its rank among the
// cell's live objects. Both the same from run to run at a tick boundary.
bool grid_find(const GridObject *object, WORD &cell, WORD &rank);
GridObject *grid_at(WORD cell, WORD rank);

// A new command of the type, with its parameters.
Command *new_command(WORD type, const BYTE *params);

// Gives the command to the object, as a script native does (vtable +0x568).
void give_command(GridObject *object, Command *command);

#endif
