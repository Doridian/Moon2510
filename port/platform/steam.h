// Where Steam has put a game: its libraries are on any drive, and Steam itself
// is somewhere else as a distribution's package, a Flatpak or a snap.
#ifndef MOON_PLATFORM_STEAM_H
#define MOON_PLATFORM_STEAM_H

#include <string>
#include <vector>

namespace platform {

// The directories an app's files are in, by its number on Steam: more than one
// where there's more than one Steam. home: the player's own directory
std::vector<std::string> steam_installs(const std::string &home, int app);

// A file by its name, case ignored, in a directory or up to so many below it:
// the nearest, or empty
std::string find_file(const std::string &directory, const std::string &name, int depth);

}

#endif
