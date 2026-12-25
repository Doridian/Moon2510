// What a shot meets on its way, as src/weaponpath.cpp finds it. Not in weapon.h,
// for the reason src/unitactions.h gives.
#ifndef E2150_WEAPONPATH_H
#define E2150_WEAPONPATH_H

// What a path is found to be (Weapon::find_path)
enum {
    PATH_NONE = 0,                      // too far, or on another layer
    PATH_PAST_TURN = 1,                 // further round than the weapon turns,
    PATH_PAST_BARREL = 2,               // or higher or lower than its barrel goes
    PATH_BLOCKED = 3,                   // something's between
    PATH_CLEAR = 4
};

#endif
