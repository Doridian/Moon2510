// Where the player's Lost Souls is. Who starts the port from a file manager can't
// say it on a command's line, so it's looked for, and else asked for.
#include "findgame.h"
#include "../platform/error.h"
#include "../platform/steam.h"
#include "../platform/window.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include "runtime.h"

static const int STEAM_APP = 259300;

// How far below Steam's directory for it the game is looked for: it's in it, or
// under "Game" where Steam's wrapper for other systems is there too
static const int WRAPPED = 4;
// And below a folder the player chose, which may be the one it's in
static const int CHOSEN = 1;

static const char NOT_FOUND[] =
    "Earth 2150: Lost Souls was not found on this computer.\n\n"
    "Moon2510 needs the files of the original game. If the game is already installed, choose its folder: "
    "the one with LostSouls.exe in it. If not, install it with Steam first.";
static const char NO_GAME_THERE[] = "There is no LostSouls.exe in this folder:\n";
static const char CHOOSE_AGAIN[] = "\n\nChoose the folder of Earth 2150: Lost Souls.";
static const char OTHER_VERSION[] =
    "Moon2510 does not work with the version of Earth 2150: Lost Souls in this folder:\n";
static const char NEEDS_VERSION[] =
    "\n\nIt needs version 2.1.0.1 from Steam. If this is the game from Steam, right-click it there and "
    "choose Properties, Installed Files, Verify integrity of game files. Then try again.";

static std::string directory_of(const std::string &path)
{
    size_t end = path.rfind('/');
    return end == std::string::npos ? "." : path.substr(0, end ? end : 1);
}

static std::string here()
{
    char *directory = get_current_dir_name();
    std::string path = directory ? directory : "";
    free(directory);
    return path;
}

// Where the player put the port: the AppImage, whose own program is in a place
// made for as long as it runs, or the program
static std::string beside_program()
{
    const char *image = getenv("APPIMAGE");
    if (image && image[0] == '/')
        return directory_of(image);
    char path[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", path, sizeof path);
    return length > 0 && length < (ssize_t)sizeof path ? directory_of(std::string(path, length)) : ".";
}

struct Look {
    std::string executable;             // the known version's
    std::string other;                  // or else where there's one of another
};

static bool look_in(const std::string &directory, int depth, Look *look)
{
    std::string executable = directory.empty() ? "" : platform::find_file(directory, moon_executable, depth);
    if (executable.empty())
        return false;
    if (moon_is_known(executable.c_str()))
        look->executable = executable;
    else if (look->other.empty())
        look->other = directory_of(executable);
    return !look->executable.empty();
}

// Without the player: where it was the last time, here, beside the program, in Steam
static Look look_around(const std::string &kept)
{
    Look look;
    if (look_in(kept, CHOSEN, &look) || look_in(here(), 0, &look) || look_in(beside_program(), 0, &look))
        return look;
    const char *home = getenv("HOME");
    for (const std::string &install : platform::steam_installs(home ? home : "", STEAM_APP))
        if (look_in(install, WRAPPED, &look))
            break;
    return look;
}

// A folder as somebody writes it, or a file manager copies it
std::string moon_folder_meant(std::string text)
{
    size_t from = text.find_first_not_of(" \t'\""), to = text.find_last_not_of(" \t'\"");
    text = from == std::string::npos ? "" : text.substr(from, to + 1 - from);
    if (!text.compare(0, 7, "file://")) {
        std::string path;
        for (size_t i = 7; i < text.size(); i++) {
            unsigned code;
            if (text[i] == '%' && i + 2 < text.size() && sscanf(text.c_str() + i + 1, "%2x", &code) == 1) {
                path += (char)code;
                i += 2;
            } else
                path += text[i];
        }
        text = path;
    }
    const char *home = getenv("HOME");
    if (home && text[0] == '~' && (text.size() == 1 || text[1] == '/'))
        text = home + text.substr(1);
    // (the program itself, for its folder)
    size_t end = text.rfind('/');
    if (end != std::string::npos && !strcasecmp(text.c_str() + end + 1, moon_executable))
        text = directory_of(text);
    return text;
}

bool moon_find_game(const char *named, const std::string &kept, FoundGame *found)
{
    if (named) {
        Look look;
        if (!look_in(named, 0, &look)) {
            std::string why = look.other.empty() ? NO_GAME_THERE + std::string(named)
                                                 : OTHER_VERSION + look.other + NEEDS_VERSION;
            platform::ask("Moon2510", why.c_str());
        }
        found->executable = look.executable;
        return !found->executable.empty();
    }
    Look look = look_around(kept);
    found->executable = look.executable;
    std::string folder = look.other;
    std::string why = look.other.empty() ? NOT_FOUND : OTHER_VERSION + look.other + NEEDS_VERSION;
    while (found->executable.empty()) {
        if (!platform::ask_folder("Moon2510", why.c_str(), &folder))
            return false;
        folder = moon_folder_meant(folder);
        look = Look();
        if (look_in(folder, CHOSEN, &look)) {
            found->executable = look.executable;
            found->chosen = directory_of(look.executable);
        } else if (folder.empty())
            why = NOT_FOUND;
        else
            why = look.other.empty() ? NO_GAME_THERE + folder + CHOOSE_AGAIN : OTHER_VERSION + look.other + NEEDS_VERSION;
    }
    return true;
}
