// What the tests need of the system besides what the port asks of it (../system.h):
// around.cpp in linux/, mac/, posix/ (what these two have alike) and windows/
#pragma once
#include "../font.h"
#include <string>
#include <vector>

bool make_link(const std::string &to, const std::string &at);  // false on Windows, where it takes rights
std::string new_directory(const std::string &in);       // with a name nobody has; empty: it can't be made

// Steam's directories for a player with this home, which the system knows of from then on
enum class SteamPlace { Own, Other };
std::string steam_place(const std::string &home, SteamPlace which);
void name_steam_twice(const std::string &home);         // its own is found by another path, too
void change_home(const std::string &home);              // the player's, where the environment says it; empty: back

// What the system itself makes of a font: its sizes and the widths of the first characters.
// False: it has no fonts of that kind (Linux)
bool system_font(const platform::FontWanted &wanted, platform::FontMetrics *sizes, std::vector<int> *widths);

// This program started again beside itself
class Again {
    long long process;
public:
    Again(const char *program, const char *what, size_t size);
    bool is_over(int *status);          // without waiting
};
