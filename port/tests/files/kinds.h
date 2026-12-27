// The kinds of files whose readers are tried (tools/files_check.py)
#ifndef MOON_TESTS_FILES_KINDS_H
#define MOON_TESTS_FILES_KINDS_H

#include <stddef.h>
#include <stdint.h>
#include <string>

struct Kind {
    const char *name;
    // Once, before the first file
    void (*prepare)();
    // A file read as the game reads it, what came of it used, and all of it let go. False if it isn't
    // taken; there may be a line in the log about it instead (filefaults.h)
    bool (*read)(const std::string &file);
};

extern const Kind kinds[];              // the last one has no name

void set_texts();                       // those of the game's that its readers need, without the game
std::string deflated(const std::string &plain);
uint32_t sum_of(const std::string &data);       // a PNG's, over one of its parts

// Where the player's drive is, and whether the game is there too
extern std::string user_directory;
extern std::string parameters;           // a parameters' file, for the maps without the game
extern bool has_game;

#endif
