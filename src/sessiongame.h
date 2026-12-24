// What the players of a session agree on before a game starts
#ifndef E2150_SESSIONGAME_H
#define E2150_SESSIONGAME_H

#include "part.h"

class Stream;

// The game that's set up (0x70 bytes), as it's sent and as a list of
// sessions keeps it
struct Type_0063b7f0 {
    int FUN_0063b7f0(Stream *stream);           // written, and read: 0 if the stream's bad
    int FUN_0063b960(Stream *stream);

    int field_0;
    int field_4;
    int field_8;                        // field_c's size
    BYTE *field_c;                      // the choices, as the game type's script keeps them
    IdArray file_ids;                   // ids of files
    int field_24[15];                   // a player's each
    BYTE field_60[15];
};

#endif
