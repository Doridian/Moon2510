#include "steam.h"
#include <algorithm>
#include <ctype.h>
#include <dirent.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

namespace platform {

// Steam's own directory, from the player's: the usual one, the links to it,
// Debian's and Ubuntu's package, the Flatpak and the snap, and a Mac's
static const char *const STEAMS[] = {
    ".local/share/Steam",
    ".steam/steam",
    ".steam/root",
    ".steam/debian-installation",
    ".var/app/com.valvesoftware.Steam/.local/share/Steam",
    ".var/app/com.valvesoftware.Steam/data/Steam",
    "snap/steam/common/.local/share/Steam",
    "Library/Application Support/Steam",        // macOS
};

struct Pair {
    std::string key, value;
};

// The pairs of texts in one of Steam's files, whatever they're nested in
static std::vector<Pair> read_pairs(const std::string &path)
{
    std::vector<Pair> pairs;
    FILE *file = fopen(path.c_str(), "r");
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
    return (number || !strcasecmp(pair.key.c_str(), "path")) && pair.value[0] == '/';
}

// The path without links, so that no place counts twice; empty: it isn't there
static std::string real_path(const std::string &path)
{
    char *found = realpath(path.c_str(), nullptr);
    std::string real = found ? found : "";
    free(found);
    return real;
}

static void add(std::vector<std::string> *places, const std::string &path)
{
    std::string real = real_path(path);
    if (!real.empty() && std::find(places->begin(), places->end(), real) == places->end())
        places->push_back(real);
}

std::vector<std::string> steam_installs(const std::string &home, int app)
{
    std::vector<std::string> libraries, installs;
    for (const char *steam : STEAMS) {
        std::string own = home + "/" + steam;
        add(&libraries, own);
        for (const Pair &pair : read_pairs(own + "/steamapps/libraryfolders.vdf"))
            if (names_library(pair))
                add(&libraries, pair.value);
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
    DIR *open = opendir(directory.c_str());
    if (!open)
        return std::string();
    std::vector<std::string> files, below;
    while (dirent *entry = readdir(open)) {
        std::string path = directory + "/" + entry->d_name;
        struct stat info;
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..") || stat(path.c_str(), &info))
            continue;
        if (S_ISDIR(info.st_mode)) {
#ifdef __APPLE__                        // (links in such an app can lead to the whole disk)
            if (!lstat(path.c_str(), &info) && S_ISLNK(info.st_mode))
                continue;
#endif
            below.push_back(path);
        }
        else if (S_ISREG(info.st_mode) && !strcasecmp(entry->d_name, name.c_str()))
            files.push_back(path);
    }
    closedir(open);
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
