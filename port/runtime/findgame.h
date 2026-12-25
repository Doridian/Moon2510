#ifndef MOON_FINDGAME_H
#define MOON_FINDGAME_H

#include <string>

struct FoundGame {
    std::string executable;
    std::string chosen;                 // the folder, if the player was asked for it: to be kept
};
// The player's executable: in the directory that was named; or if none was (null), in
// the one that was kept, here, beside the program or where Steam has it, else the player
// is asked. False: there's none of the known version, and that has been said (findgame.cpp)
bool moon_find_game(const char *named, const std::string &kept, FoundGame *found);
// The folder that a text means: with quotes, as file://, with ~ or with the executable's name
std::string moon_folder_meant(std::string text);

#endif
