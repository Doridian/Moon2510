// The races (Player::race), by the language table's keys src/allies.cpp shows
// each with: translateRaceUCS, translateRaceED and translateRaceLC. The players'
// files count them from 0 (src/profiles.cpp).
#ifndef E2150_RACE_H
#define E2150_RACE_H

enum Race {
    RACE_UCS = 1,
    RACE_ED = 2,
    RACE_LC = 3
};

#endif
