// What g_cell_marks (src/terrain.h) says of a cell, for the files that draw
// cells.
#ifndef E2150_CELLMARKS_H
#define E2150_CELLMARKS_H

enum {
    CELL_LOOKED_AT = 1,                 // whether the camera sees it is known,
    CELL_SEEN = 2,                      // and it does
    CELL_UNDER_WATER = 4,               // the water is higher than its ground,
    CELL_DEEP_UNDER_WATER = 8,          // and by more than a tile
    CELL_PLACED = 0x10                  // where its corner is on the screen has been found
};

#endif
