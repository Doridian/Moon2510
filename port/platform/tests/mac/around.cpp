#include "../around.h"

// (nobody looks into the other: there's one place for it on a Mac)
std::string steam_place(const std::string &home, SteamPlace which)
{
    return home + (which == SteamPlace::Own ? "/Library/Application Support/Steam" : "/another Steam");
}

void name_steam_twice(const std::string &) {}
