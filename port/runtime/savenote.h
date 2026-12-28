// Notes after a saved game's own end. The game's data say where they end, so nobody reads what's
// behind them but us, and a game saved with notes loads in the original as well. Each has a mark of
// its own, and its size last: they're found from the file's end.
#ifndef MOON_SAVENOTE_H
#define MOON_SAVENOTE_H

#include <string>

const char MODS_NOTE[] = "\nMoon2510 mods\n";       // the player's mods (mods.h)
const char GAME_NOTE[] = "\nMoon2510 game\n";       // what's known of the game without loading it: there
                                                    // if it was saved whole (wholesave.h)

// Where the game puts a file it writes by a name, or has one
std::string moon_path_of(const char *file);
// A saved game by the name that the game has for its file. 0: it couldn't be written
bool moon_add_note(const char *file, const char *mark, const std::string &text);
// Whether there's one with that mark, and what it says
bool moon_read_note(const char *file, const char *mark, std::string *text);

// What GAME_NOTE says of a saved game that's whole but for its notes, or 0 for nothing
extern std::string (*moon_about_game)(const char *file);

#endif
