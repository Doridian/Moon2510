// What a mark on the map stands for (OrderMark::mark_kind, src/marks.h).
#ifndef E2150_MARKKINDS_H
#define E2150_MARKKINDS_H

enum {
    MARKS_BUILDING,                     // where a building will stand,
    MARKS_BROUGHT_BUILDING,             // or be put down by the vehicle that brings it,
    MARKS_WORK,                         // or a piece of a laser wall will
    // A builder's points still to do, and a minelayer's:
    MARKS_GROUND_WORK,                  // a ditch, flat ground, a wall
    MARKS_BRIDGE,
    MARKS_TUNNEL,
    MARKS_MINE_TILES,
    MARKS_MINE_AREA,                    // a rectangle, and how far in it he has come
    MARKS_GATHERING_POINT,              // where a building sends what it makes
    // What a unit is about:
    MARKS_TARGET,                       // whom it's after
    MARKS_SOURCE_TILE,                  // the tile a carrier takes from,
    MARKS_TARGET_TILE                   // and the one it brings to
};

#endif
