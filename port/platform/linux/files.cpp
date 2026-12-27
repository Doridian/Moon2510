// The places of files on Linux
#include "../system.h"
#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

namespace platform::os {

bool has_name(const std::string &directory, const std::string &name)
{
    struct stat own;
    return !lstat((directory + "/" + name).c_str(), &own);
}

std::string program_path()
{
    char path[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", path, sizeof path);
    return length > 0 && length < (ssize_t)sizeof path ? std::string(path, length) : std::string();
}

std::string current_directory()
{
    char *directory = get_current_dir_name();
    std::string path = directory ? directory : "";
    free(directory);
    return path;
}

std::string data_directory()
{
    const char *base = getenv("XDG_DATA_HOME");
    if (base && base[0] == '/')
        return base;
    std::string home = home_directory();
    return is_absolute(home) ? home + "/.local/share" : std::string();
}

const char PLAYER_DIRECTORY[] = "$XDG_DATA_HOME/moon2510-player (~/.local/share/moon2510-player)";

std::vector<FontDirectory> font_directories()
{
    std::vector<FontDirectory> all;
    std::string home = home_directory();
    if (!home.empty()) {
        all.push_back({home + "/.local/share/fonts", 4});
        all.push_back({home + "/.fonts", 4});
    }
    all.push_back({"/usr/local/share/fonts", 4});
    all.push_back({"/usr/share/fonts", 4});
    all.push_back({"/run/current-system/sw/share/X11/fonts", 4});       // NixOS (fonts.fontDir.enable)
    return all;
}

// The usual one, the links to it, Debian's and Ubuntu's package, the Flatpak and the snap
static const char *const STEAMS[] = {
    ".local/share/Steam",
    ".steam/steam",
    ".steam/root",
    ".steam/debian-installation",
    ".var/app/com.valvesoftware.Steam/.local/share/Steam",
    ".var/app/com.valvesoftware.Steam/data/Steam",
    "snap/steam/common/.local/share/Steam",
};

std::vector<std::string> steam_directories(const std::string &home)
{
    std::vector<std::string> all;
    for (const char *steam : STEAMS)
        all.push_back(home + "/" + steam);
    return all;
}

}
