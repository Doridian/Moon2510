// The harness's view of the game's world (docs/HOOK.md, "Probes"): only
// what the probes read or call, with the original's address names.
#ifndef E2150_WORLD_H
#define E2150_WORLD_H

#include <windows.h>
#include "../src/unit.h"
#include "../src/array.h"
#include "../src/player.h"
#include "../src/building.h"

// An object on the map, in the grid: one of many classes, all on the map
// object (Class_00730aec, src/unit.h), which the harness tells apart by
// their vtables. The units and buildings (slot 0's bits 0x101) are all on
// Class_0072b6fc.
typedef Class_00730aec GridObject;

inline bool is_unit(const GridObject *object)
{
    return (const_cast<GridObject *>(object)->FUN_00404110() & 0x101) == 0x101;
}

// The cells the current level covers, or false.
bool grid_bounds(int &x0, int &y0, int &x1, int &y1);
Class_00733c70 *grid_cell(int cell);

// The cells every level covers (DAT_00767aac: they share the grid, each in
// a region of its own), level by level, row by row, each cell once: their
// number, at most GRID_WIDTH * GRID_WIDTH, and the cells in CELLS.
int grid_cells(WORD *cells);

// An object by its place in the grid now: its cell and its rank among the
// cell's live objects. Both the same from run to run at a tick boundary.
bool grid_find(const GridObject *object, WORD &cell, WORD &rank);
GridObject *grid_at(WORD cell, WORD rank);

// An object's class: its vtable's address.
#ifdef PORT
DWORD original_vtable(const void *table);   // port/harness/harness.cpp
#endif
inline DWORD class_of(const GridObject *object)
{
#ifdef PORT
    return original_vtable(*(const void *const *)object);
#else
    return *(const DWORD *)object;
#endif
}

// A command's parameters as an orders file carries them (OrderRecord):
// field_10 to field_20, little-endian. Its target (field_24) is carried
// apart, by its place in the grid: a pointer means nothing in another run.
const int PARAMS = 0x14;
void command_params(const Class_0072dd94 *command, BYTE *params);

// A new command of the type, with its parameters (PARAMS bytes) and its
// target, held, or none.
Class_0072dd94 *new_command(WORD type, const BYTE *params, GridObject *target);

// Gives the command to the object, as a script native does: the units'
// slot 346 (src/unit.h).
void give_command(GridObject *object, Class_0072dd94 *command);

// A player's part in the current level, by the player's number, or none.
Class_00733b90 *player_part(WORD number);

#endif
