// The place the player is choosing for an order, as src/marks.cpp goes through
// it: its kind, and how far the choosing has come.
#ifndef E2150_ORDERPLACE_H
#define E2150_ORDERPLACE_H

// What kind of place the player is choosing for an order
// (OrderMarks::place_kind)
enum {
    PLACE_TILE,                         // one tile
    PLACE_NARROW_LINE,                  // two ends, and the line between them: a tile wide,
    PLACE_WIDE_LINE,                    // or two
    PLACE_WIDE_BRIDGE,                  // where one begins and ends: a bridge two tiles wide,
    PLACE_NARROW_BRIDGE,                // or one,
    PLACE_WIDE_TUNNEL,                  // and a tunnel likewise
    PLACE_NARROW_TUNNEL,
    PLACE_RECTANGLE,                    // two corners, and the tiles between (mark_between)
    PLACE_BUILDING,                     // a building's, turned as the player likes
    PLACE_CARRIED_BUILDING              // where a builder puts down the building it carries
};

// How far the choosing has come (OrderMarks::order_step): which of the places
// is under the mouse
enum {
    STEP_NONE,                          // there's nothing to choose
    STEP_ONLY_PLACE,                    // the only one there is
    STEP_FIRST_END, STEP_OTHER_END,
    STEP_WIDE_BRIDGE_START, STEP_WIDE_BRIDGE_END,
    STEP_NARROW_BRIDGE_START, STEP_NARROW_BRIDGE_END,
    STEP_WIDE_TUNNEL_START, STEP_WIDE_TUNNEL_END,
    STEP_NARROW_TUNNEL_START, STEP_NARROW_TUNNEL_END
};

#endif
