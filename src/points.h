// The ways a list of points is laid from one tile to another, for the
// builders (src/builder.cpp, src/ways.cpp)
#ifndef E2150_POINTS_H
#define E2150_POINTS_H

#include <stdlib.h>
#include "array.h"

static inline int absolute(int x)
{
    return x < 0 ? -x : x;
}

// The points from one to another, added to a list
extern "C" void __stdcall FUN_00411ea0(Type_0042cb30 from, Type_0042cb30 to, int width,
                                       Class_0072cd10 *list);

// The ways between two places in a tunnel, for the works 7 and 8
extern "C" int __stdcall FUN_00443d40(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list);
extern "C" int __stdcall FUN_00444080(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list);

// A bridge's ways: two tiles wide (the work 5) and one (6). Each point's
// third word is 0 for none, 1 for a part of it and 2 for an end; the height it
// has is given
extern "C" int __stdcall FUN_00440820(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list,
                                      int *height);
extern "C" int __stdcall FUN_00441370(Type_0042cb30 from, Type_0042cb30 to, Class_0072cd10 *list,
                                      int *height);

// And one put on the map at once, two tiles wide and one, of parts of an entry's kind
extern "C" int __stdcall FUN_004421a0(WORD x, WORD y, WORD to_x, WORD to_y, int entry);
extern "C" int __stdcall FUN_004432b0(WORD x, WORD y, WORD to_x, WORD to_y, int entry);

// Whether a bridge can begin at a tile: two wide, one, and one to a side
extern "C" int __stdcall FUN_004402b0(int x, int y, int layer);
extern "C" int __stdcall FUN_004403e0(int x, int y, int layer);
extern "C" int __stdcall FUN_00440460(int x, int y, int side);
// Whether a tunnel can
extern "C" int __stdcall FUN_00443ce0(int x, int y, int layer);
// The ground's height behind a bridge's end and ahead of it, two wide and one
extern "C" void __stdcall FUN_004417b0(int x, int y, int beside_x, int beside_y, int dx, int dy,
                                       int *behind, int *ahead);
extern "C" void __stdcall FUN_00441b50(int x, int y, int dx, int dy, int *behind, int *ahead);
// Whether one can end at a tile (and the one beside it), and the height it has then
extern "C" int __stdcall FUN_00441cc0(int x, int y, int beside_x, int beside_y, int dx, int dy,
                                      int on_bridge, int height, int other, int *out);
extern "C" int __stdcall FUN_00441f90(int x, int y, int dx, int dy, int on_bridge, int height,
                                      int other, int *out);

// A static array of points, with what destroys it as the program ends; and
// made as it's first needed, a bit of `made` for each
#define POINTS(points, destroyed)                                                                 \
    extern "C" Class_0072cd10 points;                                                             \
    extern "C" void destroyed()                                                                   \
    {                                                                                             \
        set_vftable(&points, &Class_0072cd20::vftable);                                           \
        if (points.field_4) {                                                                     \
            FUN_0071e2bc(points.field_4);                                                         \
            points.field_4 = 0;                                                                   \
        }                                                                                         \
        set_vftable(&points, &Class_0072b394::vftable);                                           \
    }

#define NEED(points, made, bit, destroyed)                                                        \
    if (!(made & bit)) {                                                                          \
        made |= bit;                                                                              \
        points.field_4 = 0;                                                                       \
        points.field_10 = 0;                                                                      \
        points.field_c = 0;                                                                       \
        points.field_8 = 0;                                                                       \
        set_vftable(&points, &Class_0072cd10::vftable);                                           \
        atexit(destroyed);                                                                        \
    }

#endif
