// What g_game_state says (src/state.h), by what sets it and what's done with
// it: none has a name in the game. 1 and 2 are games started from the dialogs;
// what tells the one from the other isn't settled, so they stay numbers.
#ifndef E2150_GAMESTATE_H
#define E2150_GAMESTATE_H

enum GameState {
    GAME_CAMPAIGN = 0,
    GAME_EDITOR = 3,
    GAME_NONE = 4,                  // no game is shown
    GAME_NOT_YET = 5                // before the first
};

#endif
