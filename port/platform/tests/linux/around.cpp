#include "../around.h"
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

std::string steam_place(const std::string &home, SteamPlace which)
{
    return home + (which == SteamPlace::Own ? "" : "/.var/app/com.valvesoftware.Steam") + "/.local/share/Steam";
}

// By the link that Steam makes
void name_steam_twice(const std::string &home)
{
    std::string directory = home + "/.steam";
    if (mkdir(directory.c_str(), 0777) || symlink(steam_place(home, SteamPlace::Own).c_str(), (directory + "/steam").c_str()))
        perror(directory.c_str());
}
