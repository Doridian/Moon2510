// The settings: what the registry was to the game (docs/PLATFORM.md, "The
// settings"), in a file of the user's.
//
// A key is a path ("Graphics\Default") below the game's own; it has values
// by name, each a number of 32 bits or a text. Case is ignored in both and
// kept as first written. There are two roots, as the game asks them: the
// player's, which is the file, and the machine's, which the port fills at
// its start (where the files are) and nothing writes to disk.
//
// The file is an .ini that can be edited: [Graphics\Default], Width=1024,
// Renderer="OpenGL". A text is all between the first quote and the last.
// Lines it doesn't know are kept where they are.
#ifndef MOON_PLATFORM_SETTINGS_H
#define MOON_PLATFORM_SETTINGS_H

#include <stdint.h>
#include <string>
#include <vector>

namespace platform {

enum class Root { Player, Machine };

struct Setting {
    bool is_text;
    uint32_t number;
    std::string text;
};

// The player's root read from a file by the system's path, which each change
// is then written to. No file: no settings. False: it's there and can't be read
bool settings_start(const std::string &file);

bool read_setting(Root root, const char *key, const char *name, Setting *value);
// False: a name or a text that the file can't hold (a line's end, "=" in a
// name), or the file couldn't be written; the value is there all the same then
bool write_setting(Root root, const char *key, const char *name, const Setting &value);
bool write_number(Root root, const char *key, const char *name, uint32_t number);
bool write_text(Root root, const char *key, const char *name, const std::string &text);

bool has_key(Root root, const char *key);       // it, or one below it
bool make_key(Root root, const char *key);      // as write_setting
std::vector<std::string> setting_names(Root root, const char *key);     // its values', in order
std::vector<std::string> keys_below(Root root, const char *key);        // straight below it

}

#endif
