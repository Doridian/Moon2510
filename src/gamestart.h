// What a game's started with, as the menu's page has set it up (GameSetup::start_game): who
// plays in each place, the map and the script of the game's kind.
#ifndef E2150_GAMESTART_H
#define E2150_GAMESTART_H

#include <windows.h>
#include "string.h"

class RunningScript;                    // a script's running copy, src/script.h

class GameStart {
public:
    void set_place(int index, int a, int b, int c, const WCHAR *name, RunningScript *script);
    void set_game(const GUID *map, RunningScript *script, int b, int c, int d, int e);

    int place_values[16];               // each place's: a, the player's number, 0x10 a script's or
                                        // 0x11 nobody's; its race from bit 8; bit 5 for c, the
                                        // machine's own player
    RunningScript *place_scripts[16];   // the running copy that plays in it, or 0
    WideText player_names[16];          // the player's name
    RunningScript *kind_script;         // the running copy of the script of the game's kind
    unsigned start_flags;               // bits: 30 for c, 29 for e, 31 for d, and b
    GUID map_id;                        // the map's id
};

#endif
