// Whether the players of a session have the same game: the program, the files
// that the world is calculated from, and the map (docs/NETPLAY.md, "The same
// game"). The original compares the ids of the executable, the map and the scripts,
// which say nothing of what's in them, and sends what's missing.
#ifndef MOON_SAMEGAME_H
#define MOON_SAMEGAME_H

#include <windows.h>

class Stream;
struct SessionSettings;

// Whether files are sent and taken before a game (src/setupnetwork.cpp, src/transfers.cpp).
// They aren't: whoever hosts could ask for any file in the index, the saved games too,
// and what comes goes through readers that believe a file. Only tests turn it on
extern bool moon_sends_files;

enum { PROGRAM_SUM = 20, SUM = 8 };
// Of the sources the program is made from: the same for every build of them (tools/port.py)
extern BYTE moon_program_sum[PROGRAM_SUM];
// " - " and its beginning, for the main menu behind the original's version: two players
// who see the same can play together. "" where the original's picture is wanted
const WCHAR *moon_version_shown(const WCHAR *before);

// What the host's state begins with, in every version: its program's sum. The rest
// is only for the same program
struct GameSums {
    BYTE program[PROGRAM_SUM];
    BYTE parameters[SUM];
    BYTE unit_scripts[SUM];
    BYTE models[SUM];
    BYTE terrains[SUM];
    BYTE map[SUM];                      // with its ground
    BYTE kind[SUM];                     // the kind of game's script,
    BYTE computers[SUM];                // and the computer players'
    DWORD mends;                        // which of the original's faults are mended (fixes.h)
    BYTE mods[SUM];                     // the mods that change the game (mods.h), 0 without any
};
// After it come the map's name, the kind of game's and the mods', as they're shown, and the save
// that the game goes on with (savedgame.h), each its length and characters

// (src/sessiongame.cpp) at the start of the host's state
void moon_write_sums(Stream *stream, const SessionSettings *game);
void moon_read_sums(Stream *stream);

// What this machine lacks for the host's game as it was read last: what
// find_missing_file found, and DIFFERS if a file is there, but another one. What it is is
// said on this page and the others', once for each map. LEAVES: it can't be mended here;
// NOT_KNOWN_YET: what a guest says before it has read the host's game
enum { DIFFERS = 0x100, LEAVES = 0x200, NOT_KNOWN_YET = 0x400, LACKS_SAVE = 0x800 };
int moon_what_is_missing(const SessionSettings *game, int missing);
void moon_joined_session();             // a guest's page opens: what's known is of another session
bool moon_host_goes_on();               // whether a guest's host goes on with a save, had here or not
const char *moon_what_was_missing();    // the words for it, or "", for a player who's put out

// The host's program is another one: said to it and on the page for sessions
void moon_tell_other_program(const BYTE *program);

#endif
