// The tiles an object's footprint takes. Its cells are 16 bits, a row of four
// after the other from the highest (Mesh::turned_footprints); as rows it's 64 bits, a
// byte to a row with a free tile around, to tell which cells are at an edge.
#ifndef E2150_FOOTPRINT_H
#define E2150_FOOTPRINT_H

#include <windows.h>

// The cells as such rows (src/unitroot.cpp)
extern "C" void __stdcall turned_footprint_rows(unsigned bits, unsigned __int64 *rows);
// The rectangle of tiles that rows take, their first bit at x and y (src/unitroot.cpp)
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);
// Whether the ground of some tiles can be made level, to what height, and how much is
// moved for it (src/editorland.cpp)
extern "C" int __stdcall can_be_levelled(RECT tiles, const RECT *edges, int *height, float *volume);
// Whether a building near has a tile as that before its door, or where units land or
// load there (src/buildingjoin.cpp)
extern "C" int __stdcall is_access_tile_of_any(int x, int y, int layer, const RECT *edges);

#endif
