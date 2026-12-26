// The player's mods (docs/PORT.md, "Mods"): each a .wd archive or a folder in the
// directory "mods" of the player's, switched on and off and put into an order on a page of the
// menu (modspage.cpp). A file of one that's on takes the place of the game's of that
// name whatever their dates are, and of a mod's that is before it.
#ifndef MOON_MODS_H
#define MOON_MODS_H

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

class NameIndex;

// What a mod's files are, in bits
enum ModFiles {
    MOD_SCRIPTS = 1,
    MOD_UNITS = 2,                      // the parameters: units, weapons, research
    MOD_MODELS = 4,
    MOD_MAPS = 8,
    MOD_PICTURES = 0x10,
    MOD_SOUNDS = 0x20,
    MOD_TEXTS = 0x40,
    // With these another game is played. The others can differ between players
    // and since a game was saved
    MOD_CHANGES_GAME = MOD_SCRIPTS | MOD_UNITS | MOD_MODELS | MOD_MAPS
};

struct Mod {
    std::string name;                   // its file's or its folder's
    bool is_on;
    bool is_fixed;                      // in CustomWDFiles, as for the original: always on, by its date
    const char *fault;                  // why it can't be used and is never on, or 0
    unsigned files;                     // ModFiles
    int64_t size;
    std::vector<std::string> units;     // the names of its parameters' files
};

// All there are: those that are on in their order, then the others by name, then the fixed
// ones. As they're chosen now, which the game takes at its next start
std::vector<Mod> moon_mods();
bool moon_choose_mods(const std::vector<std::string> &on);
// Whether those chosen are the ones the game was started with
bool moon_mods_are_as_chosen();
// The directory they are put into, by the system's name; made if it isn't there
std::string moon_mods_directory();

// The directories of the mods that the game was started with and that are folders, by the game's
// name, in their order: a file in a later one wins. For what isn't found by the game's index
std::vector<std::string> moon_mod_directories();

// (src/index.cpp) The mods that are on added to the index that's just been filled; whether
// what's in a directory isn't taken in as the game's files: the mods' directory, and a player's file
// that isn't sound; and a file's stamp, by which it wins over another of its name: a mod's over all others
void moon_add_mods(NameIndex *index);
bool moon_is_left_out(const char *directory, const char *below, const char *name);
uint64_t moon_stamp(uint64_t stamp);

// The mods this game was started with that change it: a line for each, its name, a tab and
// the sum of its files. "" without any
const std::string &moon_mods_in_use();
// Their names, for a player
std::string moon_names_of_mods(const std::string &mods);

// (archivecheck.cpp) Why the game can't take in a file, by the game's path, or one of this
// name, or 0: words for the player that end "can't be used: "
const char *moon_file_fault(const char *path, bool is_archive);
const char *moon_name_fault(const std::string &name);

// (src/saved.cpp) They're noted at the end of a saved game that has just been written
void moon_note_mods(const char *file);
// (src/savedialog.cpp) What to say before a saved game is loaded that was played with other
// mods, or "". It can't be loaded without one it was played with
enum ModsOfSave { MODS_SAME, MODS_OTHER, MODS_MISSING };
ModsOfSave moon_mods_of_save(const char *file, std::string *said);

#endif
