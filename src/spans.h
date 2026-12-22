// The tiles a shape on the ground covers: by row, the columns it runs from
// and to (src/interface.cpp, src/selection.cpp).
#ifndef E2150_SPANS_H
#define E2150_SPANS_H

#include <windows.h>
#include "terrain.h"

struct Type_004812f0 {
    int field_0;                        // from, -1 for none
    int field_4;                        // to
};

// The rows of what the camera shows of a rectangle, within the edges given
extern "C" void __stdcall FUN_00480ce0(const RECT *edges, short x1, short y1, short x2, short y2,
                                       int camera, Type_004812f0 *rows);
// Rows by tile to rows by the grid's cells
extern "C" void __stdcall FUN_004812f0(const Type_004812f0 *points, Type_004812f0 *out);

// Bits 1 and 2 of a tile's four corners, and whether any tile of a cell has
// them
extern "C" int __stdcall FUN_00481960(int x, int y);
extern "C" int __stdcall FUN_004819a0(int x, int y);

static __forceinline BYTE corners(int x, int y)
{
    return (DAT_00a20474[x][y] | DAT_00a20474[x + 1][y] | DAT_00a20474[x][y + 1]
            | DAT_00a20474[x + 1][y + 1]) & 6;
}

#endif
