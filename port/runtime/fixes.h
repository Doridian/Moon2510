// Faults of the original's that change how a game goes, mended for players
// (docs/PORT.md, "Mended faults"). Each has a name. They're off in the replay harness,
// whose games have to be the original's. In src/, with the original's way beside it:
//
//     if (is_mended(MEND_...))
//         ...
//     else
//         ...
//
// All machines of a network game have to have the same ones on: samegame.cpp compares them.
#ifndef MOON_FIXES_H
#define MOON_FIXES_H

enum Mend {
    MEND_HELD_RESEARCH,                 // what a mission holds back stays so when research is handed on
    MEND_SECOND_WEAPON,                 // the range is the further-reaching weapon's
    MEND_FORMATION,                     // platoons told to keep their places do
    // The computer player's (src/aiplan.cpp)
    MEND_BUILDER_WAY,                   // it builds only where a builder can come, and sends that one
    MEND_FIRST_TARGET,                  // the first building it's to attack comes before the kinds of building
    MEND_HERO_AT_HOME,                  // it sees that a hero stands at its starting point, and fetches others
    MEND_SHADOW_UNITS,                  // it makes the units that hide its groups
    MENDS
};

extern unsigned moon_mends;             // a bit each

static inline bool is_mended(Mend mend) { return moon_mends >> mend & 1; }

// Before the game starts: all on for a player and none in the harness, or those that
// $MOON_MENDS names: "all", "none", "formation,held-research", "all,-formation".
// Whether it could be read
bool moon_choose_mends(bool all);
// The names of those that differ from the program's own, for the log: "formation, held-research"
const char *moon_mends_that_differ(unsigned others);

// Those chosen when the program started, whatever game is played
unsigned moon_own_mends();
// A saved network game goes on by those that it was begun with, on every machine, until
// another game begins (savedstart.cpp)
void moon_adopt_mends(unsigned mends);
void moon_own_mends_again();
// Their names, as a save's note has them, "none" for none; and back: false if one of them isn't known
const char *moon_names_of_mends(unsigned mends);
bool moon_mends_named(const char *names, unsigned *mends);

#endif
