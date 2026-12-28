// A network game that was saved, on this machine (docs/NETPLAY.md, "Saved and gone on with"): what the
// note at its end says of it, those there are, and the one that this session goes on with.
#ifndef MOON_SAVEDGAME_H
#define MOON_SAVEDGAME_H

#include <string>
#include <vector>
#include <windows.h>
#include "savedplay.h"
#include "../../src/string.h"

enum { SIDES = 16 };                    // by the players' numbers in the game

struct SavedSide {
    enum Kind { NOBODY, PERSON, COMPUTER, GONE } kind = NOBODY;         // GONE: its player had left the game
    int race = 0;
    std::string name;                   // the person's, also once a computer plays for them
    GUID script = {};                   // a computer's
};

struct SavedGame {
    int number = 0;                     // its file's
    std::string id;                     // the game's: the same for all of its saves, on every machine
    unsigned tick = 0;
    int how = SAVED_BY_HAND;
    std::string title, map_name, saved; // as they're shown; the last is when, by this machine's clock
    int seconds = 0;                    // that it was played for
    GUID kind = {}, map = {}, land = {};
    std::vector<GUID> computers;        // the computer players' scripts that there were to choose from
    unsigned mends = 0;                 // the original's faults that are mended in it (fixes.h),
    bool are_mends_known = false;       // if this program has them all
    std::string choices;                // of the kind of game's, in bytes
    std::string world;                  // the world's sums (worldsum.h), by which two saves are the same
    unsigned size = 0;                  // of the file without its notes,
    std::string sum;                    // and its sum, by which a damaged one is found out
    SavedSide sides[SIDES];
};

// The note's text and back; 0 if it says something else
std::string moon_saved_text(const SavedGame &game);
bool moon_read_saved_text(const std::string &text, SavedGame *game);

// The files' numbers. The original's lists have none from 100000 on, and it keeps copies up to 139999
enum { FIRST_NETWORK_SAVE = 200000, LAST_NETWORK_SAVE = 299999 };

// This player's, the last first. Read once for each player, and again if asked to
const std::vector<SavedGame> &moon_saved_games(bool again = false);
void moon_add_saved_game(const SavedGame &game);
bool moon_delete_saved_game(int number);
std::string moon_saved_file(int number);        // its name for the game's index
// Whether the file is as it was written
bool moon_save_is_sound(const SavedGame &game);

// What the host's state says of the save that its session goes on with: "" for a new game
std::string moon_saved_for_guests(const SavedGame &game);

// The one this session goes on with, or 0: the host's is chosen, a guest's is what the host has said
const SavedGame *moon_goes_on_with();
void moon_go_on_with(const SavedGame *game);
// The host's text has come. "" or why this machine can't go on with it, in words for the player
std::string moon_find_hosts_save(const std::string &said);
void moon_forget_hosts_save();          // another session: it's looked for again

std::string moon_bytes_of(const WideText &text);        // in the game's code page

#endif
