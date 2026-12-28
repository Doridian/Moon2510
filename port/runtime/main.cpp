// The port's start: the original's data, what its C runtime calls before
// WinMain, then WinMain.
#include "../platform/error.h"
#include "../platform/files.h"
#include "../platform/font.h"
#include "../platform/ownsounds.h"
#include "../platform/settings.h"
#include "../platform/system.h"
#include "../platform/window.h"
#include "../net/link.h"
#include "../net/session.h"
#include <string>
#include <utility>
#include <vector>
#include <windows.h>
#include "display.h"
#include "findgame.h"
#include "fixes.h"
#include "runtime.h"

extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR line, int show);

// Only where the harness is linked in (port/harness/harness.cpp). Declared so in this file alone: with
// two, the linker for Windows takes it for missing, and there's one that ends the program
extern "C" __attribute__((weak)) void moon_harness_start();

bool moon_is_tested()
{
    return moon_harness_start != nullptr;
}

#ifndef MOON_VERSION                    // tools/port.py, which makes the programs, says it
#define MOON_VERSION "unknown"
#endif

const char *moon_install;

// The functions that make the game's static objects, in the original's order,
// and 0 (tools/port_link.py)
extern "C" void (*const moon_starts[])();

void moon_start_fpu()
{
#if defined(__x86_64__)
    unsigned short control = 0x027f;
    __asm__ __volatile__("fldcw %0" : : "m"(control));
#endif
}

void moon_run_starts()
{
    for (void (*const *start)() = moon_starts; *start; start++)
        (*start)();
}

// Something may end the program from the middle of a frame: Xlib does when the X
// server goes, as at the end of a session, and platform::fail(). What the game has
// is still in use then, so it isn't taken apart. (What was to be done at the end
// and was said after this one is done before it)
static bool running;

static void end_at_once(int status)
{
    if (!running)
        return;
    fflush(nullptr);
    platform::os::end_at_once(status);
}

// The arguments as WinMain gets them: one line
static char *command_line(int count, char **arguments)
{
    size_t size = 1;
    for (int i = 0; i < count; i++)
        size += strlen(arguments[i]) + 3;
    char *line = (char *)calloc(size, 1);
    for (int i = 0; i < count; i++) {
        int quoted = strchr(arguments[i], ' ') != 0;
        sprintf(line + strlen(line), quoted ? "%s\"%s\"" : "%s%s", i ? " " : "", arguments[i]);
    }
    return line;
}

// What the game's installer leaves in the registry: where the files are.
// The names are the executable's.
static void write_machine_settings()
{
    char root[256], part[256], name[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    LoadStringA(0, 0x1f03, part, sizeof part);
    std::string key = std::string(root) + "\\" + part;
    LoadStringA(0, 0x1f10, name, sizeof name);
    platform::write_text(platform::Root::Machine, key.c_str(), name, "G:\\/>;U:\\/>");
    LoadStringA(0, 0x1f11, name, sizeof name);
    platform::write_text(platform::Root::Machine, key.c_str(), name, "U:\\");
    // The widths the game keeps in files are another font's once the player
    // has another: always measured
    LoadStringA(0, 0x1f37, part, sizeof part);
    platform::write_number(platform::Root::Player, (std::string(root) + "\\" + part).c_str(),
                           "UseFontsCache", 0);
}

// What the game's setup leaves among the player's settings, without which
// the game starts it and ends. Only where there's nothing yet
static void write_first_settings()
{
    using namespace platform;
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    std::string game = std::string(root) + "\\";
    static const struct {
        const char *key, *name;
        unsigned number;
        const char *text;               // or null
    } settings[] = {
        {"Graphics\\Default", "BitDepth", 32, 0},
        {"Intro", "ShowOnStart", 0, 0},                 // there are no films yet
        {"Interface", "AllFontsAtStart", 1, 0},
        {"Interface", "TranslateNumKeys", 1, 0},
        {"Sound", "Frequency", 22050, 0},
        {"Sound", "HardwareChannels", 16, 0},
        {"Sound", "SoftwareChannels", 16, 0},
        {"Sound", "SoundType", 2, 0},
    };
    for (const auto &one : settings) {
        Setting there;
        std::string key = game + one.key;
        if (read_setting(Root::Player, key.c_str(), one.name, &there))
            continue;
        if (one.text)
            write_text(Root::Player, key.c_str(), one.name, one.text);
        else
            write_number(Root::Player, key.c_str(), one.name, one.number);
    }
}

// --- what the player asks for on the command's line -------------------------------

static const char usage[] =
    "moon2510 [--install DIR] [--size WxH|fit] [--window|--fullscreen] [--frames N]\n"
    "         [--anti-aliasing off|2|4|8]\n"
    "         [--texture-filtering standard|2|4|8|16] [--texture-detail standard|full]\n"
    "         [--show-underground on|off] [--better-water on|off]\n"
    "         [--own-pictures on|off] [--own-sounds on|off]\n"
    "  --install     where Lost Souls is (it's only read); else $MOON_INSTALL, or this\n"
    "                directory, the program's own, where Steam has it, or what\n"
    "                you choose in the window that asks for it\n"
    "  --size        the picture's size; fit: by the monitor's, as it is without this\n"
    "  --fullscreen  over the whole monitor; --window: in a window, as at first\n"
    "  --frames      so many a second, 20 to 240: 20 are the original's. 0, as it is\n"
    "                without this: as many as the monitor shows. The game's speed is\n"
    "                the same with any\n"
    "  Off without these:\n"
    "  --anti-aliasing      smooth edges, by so many samples a pixel\n"
    "  --texture-filtering  sharper ground into the distance, 16 the most\n"
    "  --texture-detail     full: every texture at its largest at once\n"
    "  --show-underground   off: units in tunnels aren't seen from the surface\n"
    "  --better-water       off: the original's water, without waves and soft shores\n"
    "  --own-pictures       off: the original's pictures, not the port's redrawn ones\n"
    "                or those you put into the directory Pictures\n"
    "  --own-sounds         off: nor the sounds in the directory Sounds\n"
    "From --size on these are for this run only. The game's options have them, too,\n"
    "under Video, and keep them, but for --own-pictures and --own-sounds.\n"
    "  --host        a network game made, listening at ADDRESS[:PORT], port 2510 if none is given\n"
    "  --join        one joined: a file with the invite its host has, or - for the standard input\n"
    "  --name        the player's name for it\n"
    "  --version     says which build this is\n"
    "Keys: Ctrl+Alt+G lets the mouse go (a click takes it back),\n"
    "      Alt+Enter goes to the whole screen and back.\n"
    "Settings, players, saved games and moon2510.log are in\n"
    "$MOON_USER, or ";

// Where nobody could read it, it's a message
static void say_usage()
{
    const std::string text = std::string(usage) + platform::os::PLAYER_DIRECTORY + ".\n";
    if (platform::os::says_to_somebody())
        fputs(text.c_str(), stderr);
    else
        platform::ask("Moon2510", text.c_str());
}

struct Asked {
    const char *directory;
    std::string size;                   // "": as it was
    int whole;                          // -1: as it was
    int frames;                         // -1: as it was; 0: as many as the monitor shows
    const char *host, *join, *name;     // a network game, or null
    std::vector<std::pair<std::string, std::string>> options;   // the picture's, port/render/options.h
};

// False: it's not one of ours. What's behind them is the game's own line
static bool read_arguments(int *count, char ***arguments, Asked *asked)
{
    char **at = *arguments + 1;
    platform::WindowSize size;
    for (; *at && !strncmp(*at, "--", 2); at++) {
        if (!strcmp(*at, "--install") && at[1])
            asked->directory = *++at;
        else if (!strcmp(*at, "--size") && at[1] && moon_read_size(at[1], &size))
            asked->size = *++at;
        else if (!strcmp(*at, "--frames") && at[1] && (atoi(at[1]) >= LEAST_FRAMES || !strcmp(at[1], "0"))
                 && atoi(at[1]) <= MOST_FRAMES)
            asked->frames = atoi(*++at);
        else if (render::Options tried = {}; at[1] && render::set_option(&tried, *at + 2, at[1])) {
            asked->options.push_back({*at + 2, at[1]});
            at++;
        }
        else if (!strcmp(*at, "--own-sounds") && at[1] && (!strcmp(at[1], "on") || !strcmp(at[1], "off")))
            platform::use_own_sounds(!strcmp(*++at, "on"));
        else if (!strcmp(*at, "--fullscreen") || !strcmp(*at, "--window"))
            asked->whole = !strcmp(*at, "--fullscreen");
        else if (!strcmp(*at, "--host") && at[1])
            asked->host = *++at;
        else if (!strcmp(*at, "--join") && at[1])
            asked->join = *++at;
        else if (!strcmp(*at, "--name") && at[1])
            asked->name = *++at;
        else
            return false;
    }
    if (asked->host && asked->join)
        return false;
    *count -= (int)(at - 1 - *arguments);
    *arguments = at - 1;
    return true;
}

// What the file has, but for what's asked for: that counts for this run only
static DisplaySettings display_asked_for(const Asked &asked)
{
    DisplaySettings settings = moon_saved_display();
    if (!asked.size.empty())
        moon_read_size(asked.size.c_str(), &settings.size);
    if (asked.whole >= 0)
        settings.whole_screen = asked.whole != 0;
    if (asked.frames >= 0)
        settings.frames = asked.frames;
    for (const auto &one : asked.options)
        render::set_option(&settings.picture, one.first.c_str(), one.second.c_str());
    return settings;
}

// An invite is as good as a key, and anybody on the machine can read a program's
// arguments: so it's a file with it, or "-", the standard input. The harness's
// programs take it as it is, for tools/netplay.py
static bool read_invite(const char *given, char *invite, int size)
{
    if (moon_harness_start) {
        snprintf(invite, size, "%s", given);
        return true;
    }
    if (!strcmp(given, "-") && platform::os::is_terminal(stdin))
        fputs("The invite: ", stderr);
    FILE *file = strcmp(given, "-") ? platform::os::open_stream(platform::os::as_path(given), "r") : stdin;
    bool there = file && fgets(invite, size, file);
    if (file && file != stdin)
        fclose(file);
    if (!there) {
        fputs("moon2510: --join takes a file with the invite in it, or - to read it from the standard input\n", stderr);
        return false;
    }
    invite[strcspn(invite, "\r\n")] = 0;
    return true;
}

// Where --host listens: an address, with the usual port if none is given
static std::string with_port(const std::string &address)
{
    size_t colon = address.rfind(':'), bracket = address.rfind(']');
    bool is_bare_ipv6 = bracket == std::string::npos && address.find(':') != colon;
    if (is_bare_ipv6)
        return "[" + address + "]:2510";
    bool has_port = colon != std::string::npos && (bracket == std::string::npos || colon > bracket);
    return has_port ? address : address + ":2510";
}

// What comes with the program: fonts, though a player's own Arial is still taken
// before them (port/platform/font.cpp), and pictures. Beside its directory, or in it
// where all of the port is in one folder, as on Windows; a Mac's app has a directory for it
static std::string shipped()
{
    std::string program = platform::os::program_path();
    std::string directory = program.substr(0, program.rfind('/') + 1), inside = directory + "share/moon2510";
    std::string in_app = directory + "../Resources/share/moon2510";
    return platform::os::exists(inside) ? inside : platform::os::exists(in_app) ? in_app : directory + "../share/moon2510";
}

static int cannot_use(const std::string &user)
{
    std::string text = "Moon2510 cannot use the folder for its settings and saved games:\n" + platform::os::shown_path(user)
        + "\n\nMake sure that you are allowed to write to it, then start Moon2510 again.";
    platform::ask("Moon2510", text.c_str());
    return 2;
}

// The program that crashed can't be trusted with a window, so the next one tells of it.
// The log has been put aside by then, and the start after this one replaces it
static void tell_of_crash(const std::string &user)
{
    std::string text = "Moon2510 stopped because of an error the last time you played.\n\nThe log has the details:\n"
        + platform::os::shown_path(user + "/moon2510.log.old")
        + "\n\nTo report the error, make a copy of this file now. It is replaced the next time you start Moon2510.";
    if (platform::ask("Moon2510", text.c_str(), platform::Choices::FolderContinue) == platform::Answer::Folder
            && !platform::show_folder(user))
        platform::log_line("the folder can't be shown: %s", platform::last_error());
}

int main(int count, char **arguments)
{
    platform::os::take_arguments(&count, &arguments);
    if (count == 2 && !strcmp(arguments[1], "--version")) {
        puts("Moon2510 " MOON_VERSION);
        return 0;
    }
    Asked asked = {platform::os::environment("MOON_INSTALL"), "", -1, -1, 0, 0, 0, {}};
    if (!read_arguments(&count, &arguments, &asked)) {
        say_usage();
        return 2;
    }
    moon_watch_faults();
    platform::add_font_directory(shipped() + "/fonts");
    if (!moon_harness_start || platform::os::environment("MOON_SHIPPED"))       // what it compares is the game's own
        platform::files_of_port(shipped());
    const char *own = platform::os::environment("MOON_USER");
    std::string user = own ? platform::os::as_path(own) : platform::user_directory();
    if (!platform::settings_start(user + "/moon2510.ini"))
        return cannot_use(user);
    platform::Setting kept;
    platform::read_setting(platform::Root::Player, "Moon2510", "Install", &kept);
    FoundGame game;
    if (!moon_find_game(asked.directory, kept.text, &game) || !moon_load_data(game.executable.c_str()))
        return 2;
    static std::string install = game.executable.substr(0, game.executable.rfind('/'));
    moon_install = install.c_str();
    if (!platform::files_start(moon_install, user))
        return cannot_use(user);
    if (!game.chosen.empty())
        platform::write_text(platform::Root::Player, "Moon2510", "Install", game.chosen);
    const std::string log = user + "/moon2510.log";
    const bool crashed = !moon_harness_start && moon_ended_by_mistake(log.c_str());
    const bool put_aside = platform::log_start(log.c_str());
    // Said at once: until there's a window the game looks through all its files
    platform::log_line("Moon2510 %s starts with the game in %s;", MOON_VERSION, moon_install);
    platform::log_line("players, saved games, settings and moon2510.log are in %s", user.c_str());
    if (crashed && put_aside)
        tell_of_crash(user);
    platform::add_font_directory(user + "/fonts");
    write_machine_settings();
    write_first_settings();
    DisplaySettings display = display_asked_for(asked);
    moon_start_display(display);
    static char invite[LINK_INVITE_MOST + 2];
    if (asked.join && !read_invite(asked.join, invite, sizeof invite))
        return 2;
    if (asked.join)
        asked.join = invite;
    // The game has no standard input: never the terminal's
    platform::os::no_standard_input();
    static std::string listens;
    if (asked.host && !moon_harness_start)          // (the tests' connection has a socket's path there)
        asked.host = (listens = with_port(asked.host)).c_str();
    moon_session_ask(asked.host, asked.join, asked.name);
    if (!moon_choose_mends(!moon_harness_start))
        return 2;
    moon_start_fpu();
    moon_run_starts();
    platform::os::call_at_exit(end_at_once);
    if (moon_harness_start)
        moon_harness_start();
    else {
        moon_limit_frames(display.frames);
        moon_go_on = true;
    }
    running = true;
    int status = WinMain(0, 0, command_line(count - 1, arguments + 1), SW_SHOWNORMAL);
    running = false;
    return status;
}
