// What a game's started with, as the menu's page has set it up
// (GameSetup::start_game): who plays in each place, the map and the script of
// the game's kind.
#ifndef E2150_GAMESTART_H
#define E2150_GAMESTART_H

#include <windows.h>
#include "string.h"

class RunningScript;                    // a script's running copy, src/script.h

// Who plays in a place, if not a person, whose number it is then
enum {
    PLACE_COMPUTER = 0x10,              // a script
    PLACE_NOBODY = 0x11
};

class GameStart {
public:
    void set_place(int index, int who, int race, int is_own, const WCHAR *name,
                   RunningScript *script);
    void set_game(const GUID *map, RunningScript *script, int b, int c, int d, int e);

    int place_values[16];               // each place's: who plays in it (above), its race from bit
                                        // 8, and bit 5 for the machine's own player
    RunningScript *place_scripts[16];   // the running copy that plays in it, or 0
    WideText player_names[16];          // the player's name
    RunningScript *kind_script;         // the running copy of the script of the game's kind
    unsigned start_flags;               // bits: 30 for c, 29 for e, 31 for d, and b
    GUID map_id;                        // the map's id
};

#endif
