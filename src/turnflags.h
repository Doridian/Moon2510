// The bits of the game running (g_turn_flags, src/turns.h). By what the code
// does with them: none has a name in the game.
#ifndef E2150_TURNFLAGS_H
#define E2150_TURNFLAGS_H

enum {
    TURNS_FOLLOWS = 1,              // another machine decides
    TURNS_NETWORK = 4,              // it's one of several machines
    TURNS_RUNNING = 8,              // its turns go on
    TURNS_WAITING = 0x200,          // for others
    TURNS_WAITED_FOR = 0x400,       // others wait
    TURNS_WAITS = 0x800,            // and one that follows waits too
    TURNS_PAUSE_ASKED = 0x1000,
    TURNS_PAUSED = 0x2000,
    TURNS_STOPPED = 0x4000,         // nothing sent
    TURNS_NEW = 0x8000,             // this machine decides only since another left
    TURNS_LOBBY = 0x100000,         // started from the online lobby
    TURNS_GO_ON = 0x1000000,        // the pause ends once the others are there
    TURNS_TOLD = 0x10000000,        // the lobby knows that it goes on
    TURNS_TEXT = 0x20000000,        // DAT_00a3e8c0 is to be shown at the turn's end
};

#endif
