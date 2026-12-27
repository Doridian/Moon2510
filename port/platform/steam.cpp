#include "steam.h"
#include "system.h"
#include <algorithm>
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

namespace platform {

struct Pair {
    std::string key, value;
};

// The pairs of texts in one of Steam's files, whatever they're nested in
static std::vector<Pair> read_pairs(const std::string &path)
{
    std::vector<Pair> pairs;
    FILE *file = os::open_stream(path, "r");
    if (!file)
        return pairs;
    char line[2 * PATH_MAX];
    while (fgets(line, sizeof line, file)) {
        std::string texts[2];
        int count = 0;
        for (const char *at = line; count < 2 && (at = strchr(at, '"')); count++) {
            for (at++; *at && *at != '"'; at++) {
                if (*at == '\\' && at[1])
                    at++;
                texts[count] += *at;
            }
            if (!*at)
                break;
            at++;
        }
        if (count == 2)
            pairs.push_back({texts[0], texts[1]});
    }
    fclose(file);
    return pairs;
}

// Whether a pair of libraryfolders.vdf names a library: "path", or in the files
// of years ago the library's number
static bool names_library(const Pair &pair)
{
    bool number = !pair.key.empty() && std::all_of(pair.key.begin(), pair.key.end(),
                                                   [](unsigned char c) { return isdigit(c); });
    return (number || !strcasecmp(pair.key.c_str(), "path")) && os::is_absolute(pair.value);
}

// Without links, so that no place counts twice, and only if it's there
static void add(std::vector<std::string> *places, const std::string &path)
{
    std::string real = os::real_path(path);
    if (!real.empty() && std::find(places->begin(), places->end(), real) == places->end())
        places->push_back(real);
}

std::vector<std::string> steam_installs(const std::string &home, int app)
{
    std::vector<std::string> libraries, installs;
    for (const std::string &own : os::steam_directories(home)) {
        add(&libraries, own);
        for (const Pair &pair : read_pairs(own + "/steamapps/libraryfolders.vdf"))
            if (names_library(pair))
                add(&libraries, os::as_path(pair.value));
    }
    for (const std::string &library : libraries) {
        std::string apps = library + "/steamapps/";
        for (const Pair &pair : read_pairs(apps + "appmanifest_" + std::to_string(app) + ".acf"))
            if (!strcasecmp(pair.key.c_str(), "installdir") && !pair.value.empty())
                add(&installs, apps + "common/" + pair.value);
    }
    return installs;
}

std::string find_file(const std::string &directory, const std::string &name, int depth)
{
    std::vector<std::string> names, files, below;
    if (!os::list_names(directory, &names))
        return std::string();
    std::string inside = directory + "/";
    for (const std::string &one : names) {
        std::string path = inside + one;
        os::PathInfo info;
        if (!os::path_info(path, &info))
            continue;
        if (info.directory) {
            // (the game's app for the Mac has Wine in it, with links to the whole disk and the player's folders)
            if (path.find(".app/") == std::string::npos || !os::is_link(path))
                below.push_back(path);
        }
        else if (info.file && !strcasecmp(one.c_str(), name.c_str()))
            files.push_back(path);
    }
    if (!files.empty())
        return *std::min_element(files.begin(), files.end());
    std::sort(below.begin(), below.end());
    // (level by level, so that the nearest is found first)
    for (int deeper = 0; deeper < depth; deeper++)
        for (const std::string &one : below) {
            std::string found = find_file(one, name, deeper);
            if (!found.empty())
                return found;
        }
    return std::string();
}

}
