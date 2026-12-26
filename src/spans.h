// The tiles a shape on the ground covers: by row, the columns it runs from
// and to (src/interface.cpp, src/selection.cpp).
#ifndef E2150_SPANS_H
#define E2150_SPANS_H

#include <windows.h>
#include "terrain.h"

struct Span {
    int first;                          // from, -1 for none
    int last;                           // to
};

// The rows of what the camera shows of a rectangle, within the edges given
extern "C" void rows_of_rectangle(const RECT *edges, short x1, short y1, short x2, short y2,
                                  int camera, Span *rows);
// Rows by tile to rows by the grid's cells
extern "C" void cell_spans_of(const Span *points, Span *out);

// Bits 1 and 2 of a tile's four corners, and whether any tile of a cell has
// them
extern "C" int cell_corner_bits(int x, int y);
extern "C" int cell_has_corners(int x, int y);

static inline BYTE corners(int x, int y)
{
    return (g_cell_marks[x][y] | g_cell_marks[x + 1][y] | g_cell_marks[x][y + 1]
            | g_cell_marks[x + 1][y + 1]) & 6;
}

#endif
