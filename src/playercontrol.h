// Who plays a player (Player::control, src/player.h).
// Not in src/player.h, which nearly every file has: one more enum there, and
// VC6 gives some functions other code.
#ifndef E2150_PLAYERCONTROL_H
#define E2150_PLAYERCONTROL_H

enum PlayerControl {
    PLAYER_PERSON = 1,                  // here or at another machine
    PLAYER_COMPUTER = 2
};

#endif
