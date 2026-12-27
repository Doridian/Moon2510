// The places of files on a Mac
#include "../system.h"
#include <limits.h>
#include <mach-o/dyld.h>
#include <stdlib.h>
#include <unistd.h>

namespace platform::os {

// (its file system mostly takes any case, and doesn't say which one the name has)
bool has_name(const std::string &directory, const std::string &name)
{
    std::vector<std::string> names;
    list_names(directory, &names);
    for (const std::string &one : names)
        if (one == name)
            return true;
    return false;
}

std::string program_path()
{
    char given[PATH_MAX];
    uint32_t size = sizeof given;
    return _NSGetExecutablePath(given, &size) ? std::string() : real_path(given);
}

std::string current_directory()
{
    char *directory = getcwd(nullptr, 0);
    std::string path = directory ? directory : "";
    free(directory);
    return path;
}

std::string data_directory()
{
    std::string home = home_directory();
    return is_absolute(home) ? home + "/Library/Application Support" : std::string();
}

const char PLAYER_DIRECTORY[] = "~/Library/Application Support/moon2510-player";

std::vector<FontDirectory> font_directories()
{
    std::vector<FontDirectory> all;
    std::string home = home_directory();
    if (!home.empty())
        all.push_back({home + "/Library/Fonts", 4});
    all.push_back({"/Library/Fonts", 4});
    all.push_back({"/System/Library/Fonts/Supplemental", 0});           // Arial is there
    return all;
}

std::vector<std::string> steam_directories(const std::string &home)
{
    return {home + "/Library/Application Support/Steam"};
}

}
