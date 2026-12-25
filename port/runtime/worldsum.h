// Whether the worlds of a network game's machines agree (docs/NETPLAY.md,
// "That the worlds agree"). The original never asks: two games that have come
// apart go on, each with its own.
#ifndef MOON_WORLDSUM_H
#define MOON_WORLDSUM_H

#include <windows.h>

enum { WORLD_LEVELS = 4 };

// A sum over each level's units, things and players' parts, and one over what's
// of no level: the random numbers, the research, the diplomacy
struct WorldSums {
    DWORD levels[WORLD_LEVELS];
    DWORD shared;
};

// worldcheck.cpp. A turn's orders carried out (src/turns.cpp), with the turns'
// mutex held: every so many turns the world is summed, a machine that follows
// sends its sums to the one that decides, and that one compares them with its own
void moon_turn_carried_out(int turn);
// A message for the turns' queue: whether it's sums, which are kept until then
bool moon_take_world_sums(const BYTE *message, DWORD size, DWORD from);

// worldsum.cpp
void moon_sum_world(WorldSums *sums);
// The players told that one's world, by its index in the session, isn't this one's
// any more: at a turn, in these levels by a bit each, 0 for only what's of no level
void moon_tell_worlds_differ(int index, int turn, unsigned levels);

#endif
