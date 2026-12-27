// Where the game is found, over directories made up here
#include "test.h"
#include "around.h"
#include "../steam.h"
#include "../system.h"
#include "../../runtime/findgame.h"
#include <stdio.h>
#include <string.h>

using namespace platform;

static const int APP = 259300;

// A file, with the directories it's in
static void put(const std::string &path, const std::string &text)
{
    for (size_t at = 1; (at = path.find('/', at)) != std::string::npos; at++)
        os::make_directory(path.substr(0, at));
    FILE *file = os::open_stream(path, "wb");
    CHECK(file);
    if (file) {
        fputs(text.c_str(), file);
        fclose(file);
    }
}

static void put_app(const std::string &library, const std::string &directory)
{
    put(library + "/steamapps/appmanifest_259300.acf",
        "\"AppState\"\n{\n\t\"appid\"\t\t\"259300\"\n\t\"installdir\"\t\t\"" + directory + "\"\n}\n");
}

static std::string libraries(const std::string &first, const std::string &second)
{
    return "\"libraryfolders\"\n{\n\t\"0\"\n\t{\n\t\t\"path\"\t\t\"" + first + "\"\n\t\t\"apps\"\n\t\t{\n\t\t\t\"228980\"\t\t\"1\"\n"
        "\t\t}\n\t}\n\t\"1\"\n\t{\n\t\t\"path\"\t\t\"" + second + "\"\n\t}\n}\n";
}

// The known version here: a file with "known" in it (the tests' moon_executable is Made.exe)
bool moon_is_known(const char *executable)
{
    char text[8] = "";
    FILE *file = os::open_stream(executable, "rb");
    if (file) {
        fgets(text, sizeof text, file);
        fclose(file);
    }
    return !strcmp(text, "known");
}

static void test_choices()
{
    const std::string home = test_directory + "/another home", own = steam_place(home, SteamPlace::Own), steam = own + "/steamapps/";
    const std::string kept = test_directory + "/kept", game = "common/Lost Souls";
    change_home(home);
    FoundGame found;
    // (nobody to ask here: the answer is that there's none)
    CHECK(!moon_find_game(nullptr, "", &found) && found.executable.empty());

    put_app(own, "Lost Souls");
    put(steam + game + "/Made.exe", "other");
    CHECK(!moon_find_game(nullptr, "", &found));
    put(steam + game + "/Made.exe", "known");
    CHECK(moon_find_game(nullptr, "", &found) && strstr(found.executable.c_str(), "/Lost Souls/Made.exe"));

    // What was kept is first, but not when it's gone or another version by now
    put(kept + "/MADE.EXE", "known");
    CHECK(moon_find_game(nullptr, kept, &found) && found.executable == kept + "/MADE.EXE" && found.chosen.empty());
    put(kept + "/MADE.EXE", "other");
    CHECK(moon_find_game(nullptr, kept, &found) && found.executable != kept + "/MADE.EXE");
    CHECK(moon_find_game(nullptr, kept + "/gone", &found));

    // What was named is the only one that's looked at
    CHECK(!moon_find_game(kept.c_str(), "", &found) && !moon_find_game((kept + "/gone").c_str(), "", &found));
    CHECK(moon_find_game((steam + game).c_str(), kept, &found));
    change_home("");
}

void test_steam()
{
    test_choices();
    const std::string home = test_directory + "/home", drive = test_directory + "/a drive";
    const std::string own = steam_place(home, SteamPlace::Own);
    CHECK(steam_installs(home, APP).empty());

    // Its own library, reached by another path too: one, not two
    std::string game = "/steamapps/common/Lost Souls";
    put(own + "/steamapps/libraryfolders.vdf", libraries(own, drive));
    put_app(own, "Lost Souls");
    CHECK(steam_installs(home, APP).empty());           // the manifest is there and the files aren't
    put(own + game + "/LostSouls.exe", "one");
    name_steam_twice(home);
    const bool has_more = os::steam_directories(home).size() > 1;       // (a Mac has the one place)
    std::vector<std::string> found = steam_installs(home, APP);
    CHECK(found.size() == 1 && found[0].size() > game.size()
          && !found[0].compare(found[0].size() - game.size(), game.size(), game));
    CHECK(steam_installs(home, APP + 1).empty());

    // Another drive's, and another Steam's whose list is as it was years ago
    put_app(drive, "Lost Souls");
    put(drive + game + "/Game/Earth Universe/Earth 2150/lostsouls.EXE", "two");
    std::string other = steam_place(home, SteamPlace::Other), old = test_directory + "/old";
    put(other + "/steamapps/libraryfolders.vdf",
        "\"LibraryFolders\"\n{\n\t\"TimeNextStatsReport\"\t\t\"1\"\n\t\"1\"\t\t\"" + old + "\"\n}\n");
    put_app(old, "Other name");
    put(old + "/steamapps/common/Other name/LostSouls.exe", "three");
    CHECK(steam_installs(home, APP).size() == (has_more ? 3 : 2));

    // Files cut short or without sense
    put(own + "/steamapps/libraryfolders.vdf", "\"path\" \"");
    put(own + "/steamapps/appmanifest_259300.acf", "\"installdir\"\n\"installdir\" \"\"\n\"");
    CHECK(steam_installs(home, APP).size() == (has_more ? 1 : 0));

    // An app for the Mac, with links out of it that aren't followed
    const std::string app = test_directory + "/Lost Souls.app/Contents";
    put(app + "/drive_c/Lost Souls/LostSouls.exe", "four");
    make_link(drive + game, app + "/a link");
    CHECK(find_file(app, "LostSouls.exe", 3) == app + "/drive_c/Lost Souls/LostSouls.exe");
    CHECK(os::remove_file(app + "/drive_c/Lost Souls/LostSouls.exe") && find_file(app, "LostSouls.exe", 9).empty());

    // The executable, whatever its case, as near as it is
    CHECK(find_file(own + game, "lostsouls.exe", 0) == own + game + "/LostSouls.exe");
    CHECK(find_file(drive + game, "LostSouls.exe", 2).empty());
    CHECK(find_file(drive + game, "LostSouls.exe", 3) == drive + game + "/Game/Earth Universe/Earth 2150/lostsouls.EXE");
    CHECK(find_file(test_directory + "/none", "LostSouls.exe", 3).empty());
}
