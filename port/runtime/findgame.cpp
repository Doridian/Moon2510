// Where the player's Lost Souls is. Who starts the port from a file manager can't
// say it on a command's line, so it's looked for, and else asked for.
#include "findgame.h"
#include "../platform/error.h"
#include "../platform/program.h"
#include "../platform/steam.h"
#include "../platform/window.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "runtime.h"

static const int STEAM_APP = 259300;

// How far below Steam's directory for it the game is looked for: it's in it, or
// under "Game" where Steam's wrapper for other systems is there too
#ifdef __APPLE__                        // (Steam has it for the Mac as an app with Windows' folders somewhere in it)
static const int WRAPPED = 12;
#else
static const int WRAPPED = 4;
#endif
// And below a folder the player chose, which may be the one it's in
static const int CHOSEN = 1;

static const char NOT_FOUND[] =
    "Earth 2150: Lost Souls was not found on this computer.\n\n"
    "Moon2510 needs the files of the original game. If it is not installed yet, press Cancel and install it with "
    "Steam. If it is, press OK and choose its folder: the one with LostSouls.exe in it.";
static const char NO_GAME_THERE[] = "There is no LostSouls.exe in this folder:\n";
static const char CHOOSE_AGAIN[] = "\n\nPress OK to choose another folder.";
static const char NO_CHOOSER[] =
    "Moon2510 cannot open a window to choose a folder on this system.\n\n"
    "Move Moon2510 into the folder of Earth 2150: Lost Souls, the one with LostSouls.exe in it, and start it "
    "there. You can also name the folder on the command line, after --install.";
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
    char *directory = getcwd(nullptr, 0);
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
    std::string program = platform::program_path();
    return program.empty() ? "." : directory_of(program);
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
    std::string why = look.other.empty() ? NOT_FOUND : OTHER_VERSION + look.other + NEEDS_VERSION + CHOOSE_AGAIN;
    while (look.executable.empty()) {
        if (platform::ask("Moon2510", why.c_str(), platform::Choices::OkCancel) != platform::Answer::Ok)
            return false;
        std::string folder;
        if (!platform::choose_folder(&folder)) {
            platform::log_line("no window to choose a folder: %s", platform::last_error());
            platform::ask("Moon2510", NO_CHOOSER);
            return false;
        }
        if (folder.empty())
            continue;
        look = Look();
        if (look_in(folder, CHOSEN, &look))
            found->chosen = directory_of(look.executable);
        else
            why = (look.other.empty() ? NO_GAME_THERE + folder : OTHER_VERSION + look.other + NEEDS_VERSION) + CHOOSE_AGAIN;
    }
    found->executable = look.executable;
    return true;
}
