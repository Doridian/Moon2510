// What the players of a session agree on before a game starts
#ifndef E2150_SESSIONGAME_H
#define E2150_SESSIONGAME_H

#include "part.h"

class Stream;

// Where the ids of the game's files are in SessionSettings::file_ids
enum {
    FILE_KIND = 0,                      // the script of the game's kind,
    FILE_MAP = 1,                       // the map's .mis,
    FILE_LAND = 2,                      // and its .lnd
    FIRST_FILE_COMPUTER = 3             // the computer players' scripts, then what else the
                                        // players have
};

// What GameSetup::find_missing_file says is missing, if anything is
enum {
    MISSING_KIND = 1,
    MISSING_MAP = 2,
    MISSING_LAND = 4,
    MISSING_COMPUTER = 8,               // a computer player's script
    MISSING_OTHER = 0x10
};

// What of the host's game a guest's page shows: what changed in it, and which
// files find_missing_file has found here
enum {
    CHANGED_KIND = 1,
    CHANGED_MAP = 2,
    FOUND_KIND = 0x10,
    FOUND_LAND = 0x20,
    FOUND_MAP = 0x40
};

// The game that's set up (0x70 bytes), as the host sends it to the guests
// (GameSetup, src/setupnetwork.cpp)
struct SessionSettings {
    int write_settings(Stream *stream);         // written, and read: 0 if the stream's bad
    int read_settings(Stream *stream);

    int session_state;                  // bit 0: the races are given by the map; the rest says
                                        // what the setup does next (STATE_*, src/setupnetwork.cpp)
    int computer_script_count;          // how many computer players' scripts file_ids has
    int choices_size;
    BYTE *choices;                      // what's chosen of the kind's choices: its script's
                                        // variables
    IdArray file_ids;                   // the files the game needs
    int players_values[15];             // by place: GameSetup::place_owners
    BYTE chosen_races[15];              // by place
};

#endif
