// What GameInterface::diplomacy_changed (src/game.h) is told.
// Not in src/game.h, which nearly every file has: one more enum there, and
// VC6 gives some functions other code.
#ifndef E2150_DIPLOMACYCHANGE_H
#define E2150_DIPLOMACYCHANGE_H

enum DiplomacyChange {
    BECAME_ALLIES = 0, BECAME_NEUTRAL = 1, BECAME_ENEMIES = 2,
    ALLIANCE_OFFERED = 3, ALLIANCE_REFUSED = 4
};

#endif
