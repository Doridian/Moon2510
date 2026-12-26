// Faults of the original's that change how a game goes, mended for players
// (docs/PORT.md, "Mended faults"). Each has a name. They're off in the replay harness,
// whose games have to be the original's. In src/, with the original's way beside it:
//
//     #ifdef PORT
//         if (is_mended(MEND_...))
//             ...
//         else
//     #endif
//             ...
//
// All machines of a network game have to have the same ones on: samegame.cpp compares them.
#ifndef MOON_FIXES_H
#define MOON_FIXES_H

enum Mend {
    MEND_HELD_RESEARCH,                 // what a mission holds back stays so when research is handed on
    MEND_SECOND_WEAPON,                 // the range is the further-reaching weapon's
    MEND_SHORTER_WAY,                   // vehicles sent a little less far don't drive past
    MEND_FORMATION,                     // platoons told to keep their places do
    // The computer player's (src/aiplan.cpp)
    MEND_BUILDER_WAY,                   // it plans no building where its builder can't come
    MEND_HERO_AT_HOME,                  // it sees that a hero stands at its starting point
    MEND_FIRST_TARGET,                  // the first building it's to attack comes before the kinds of building
    MEND_SHADOW_UNITS,                  // it makes the units that hide its groups
    MENDS
};

extern unsigned moon_mends;             // a bit each

static inline bool is_mended(Mend mend) { return moon_mends >> mend & 1; }

// Before the game starts: all on for a player and none in the harness, or those that
// $MOON_MENDS names: "all", "none", "formation,held-research", "all,-formation".
// Whether it could be read
bool moon_choose_mends(bool all);
// The names of those that differ, for the log: "formation, held-research"
const char *moon_mends_that_differ(unsigned others);

#endif
