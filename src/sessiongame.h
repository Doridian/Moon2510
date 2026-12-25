// What the players of a session agree on before a game starts
#ifndef E2150_SESSIONGAME_H
#define E2150_SESSIONGAME_H

#include "part.h"

class Stream;

// The game that's set up (0x70 bytes), as it's sent and as a list of
// sessions keeps it
struct SessionSettings {
    int FUN_0063b7f0(Stream *stream);           // written, and read: 0 if the stream's bad
    int FUN_0063b960(Stream *stream);

    int session_state;
    int field_4;
    int choices_size;                   // choices's size
    BYTE *choices;                      // the choices, as the game type's script keeps them
    IdArray file_ids;                   // ids of files
    int players_values[15];             // a player's each
    BYTE chosen_races[15];
};

#endif
