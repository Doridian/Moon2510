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
// object (MapObject, src/unit.h), which the harness tells apart by
// their vtables. The units and buildings (slot 0's bits 0x101) are all on
// CActive.
typedef MapObject GridObject;

inline bool is_unit(const GridObject *object)
{
    return (const_cast<GridObject *>(object)->class_bits() & 0x101) == 0x101;
}

// The cells the current level covers, or false.
bool grid_bounds(int &x0, int &y0, int &x1, int &y1);
CellArray *grid_cell(int cell);

// The cells every level covers (g_levels: they share the grid, each in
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
inline DWORD class_of(const void *object)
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
void command_params(const UnitCommand *command, BYTE *params);

// A new command of the type, with its parameters (PARAMS bytes) and its
// target, held, or none.
UnitCommand *new_command(WORD type, const BYTE *params, GridObject *target);

// Gives the command to the object, as a script native does: the units'
// slot 346 (src/unit.h).
void give_command(GridObject *object, UnitCommand *command);

// A player's part in the current level, by the player's number, or none.
PlayerPart *player_part(WORD number);

#endif
