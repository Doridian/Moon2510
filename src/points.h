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
extern "C" void __stdcall line_tiles(PositionArgument from, PositionArgument to, int width,
                                     PositionArray *list);

// The ways between two places in a tunnel, for the works 7 and 8
extern "C" int __stdcall plan_tunnel(PositionArgument from, PositionArgument to, PositionArray *list);
extern "C" int __stdcall plan_narrow_tunnel(PositionArgument from, PositionArgument to, PositionArray *list);

// A bridge's ways: two tiles wide (the work 5) and one (6). Each point's
// third word is 0 for none, 1 for a part of it and 2 for an end; the height it
// has is given
extern "C" int __stdcall plan_bridge(PositionArgument from, PositionArgument to, PositionArray *list,
                                     int *height);
extern "C" int __stdcall plan_narrow_bridge(PositionArgument from, PositionArgument to, PositionArray *list,
                                            int *height);

// And one put on the map at once, two tiles wide and one, of parts of an entry's kind
extern "C" int __stdcall make_wide_bridge(WORD x, WORD y, WORD to_x, WORD to_y, int entry);
extern "C" int __stdcall make_narrow_bridge(WORD x, WORD y, WORD to_x, WORD to_y, int entry);

// Whether a bridge can begin at a tile: two wide, one, and one to a side
extern "C" int __stdcall can_begin_wide_bridge(int x, int y, int layer);
extern "C" int __stdcall can_begin_narrow_bridge(int x, int y, int layer);
extern "C" int __stdcall can_begin_bridge(int x, int y, int side);
// Whether a tunnel can
extern "C" int __stdcall can_be_tunnel(int x, int y, int layer);
// The ground's height behind a bridge's end and ahead of it, two wide and one
extern "C" void __stdcall heights_at_wide_bridge_end(int x, int y, int beside_x, int beside_y, int dx, int dy,
                                                     int *behind, int *ahead);
extern "C" void __stdcall heights_at_bridge_end(int x, int y, int dx, int dy, int *behind, int *ahead);
// Whether one can end at a tile (and the one beside it), and the height it has then
extern "C" int __stdcall can_wide_bridge_end(int x, int y, int beside_x, int beside_y, int dx, int dy,
                                             int on_bridge, int height, int other, int *out);
extern "C" int __stdcall can_narrow_bridge_go_on(int x, int y, int dx, int dy, int on_bridge, int height,
                                                 int other, int *out);

// A static array of points, with what destroys it as the program ends; and
// made as it's first needed, a bit of `made` for each
#define POINTS(points, destroyed)                                                                 \
    extern "C" PositionArray points;                                                              \
    extern "C" void destroyed()                                                                   \
    {                                                                                             \
        set_vftable(&points, &PositionArrayBase::vftable);                                        \
        if (points.elements) {                                                                    \
            deallocate(points.elements);                                                          \
            points.elements = 0;                                                                  \
        }                                                                                         \
        set_vftable(&points, &ArrayRoot::vftable);                                                \
    }

#define NEED(points, made, bit, destroyed)                                                        \
    if (!(made & bit)) {                                                                          \
        made |= bit;                                                                              \
        points.elements = 0;                                                                      \
        points.grow_by = 0;                                                                       \
        points.room = 0;                                                                          \
        points.count = 0;                                                                         \
        set_vftable(&points, &PositionArray::vftable);                                            \
        atexit(destroyed);                                                                        \
    }

#endif
