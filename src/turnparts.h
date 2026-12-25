// What the machines of a network game tell each other (docs/NETPLAY.md, "Turns").
#ifndef E2150_TURNPARTS_H
#define E2150_TURNPARTS_H

// What a message, or a part of one, is, where it isn't orders
enum {
    PART_SEVERAL = -1,              // parts, each after its size
    PART_AGAIN = -2,                // numbers whose orders or turns are missing
    PART_FILE = -3,                 // a part of a file
    PART_HAVE = -4,                 // all before a number have come
    PART_STATE = -5,                // one of the next
#ifdef PORT
    PART_SUMS = -6,                 // the sums of a world at a turn (port/runtime/worldcheck.cpp)
#endif
};
enum {
    STATE_WAITS = 2,                // the sender waits, at a turn
    STATE_PAUSE = 3,                // the pause, asked for or over
    STATE_NEW = 4,                  // the sender decides from now on, from a turn
    STATE_HAS = 5,                  // the turns and orders a machine has, for a new one that decides
    STATE_ALL = 6,                  // all have sent them, and the game goes on
};

#endif
