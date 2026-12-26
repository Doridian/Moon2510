// The port's start: the original's data, what its C runtime calls before
// WinMain, then WinMain.
#include "../platform/error.h"
#include "../platform/files.h"
#include "../platform/font.h"
#include "../platform/settings.h"
#include "../platform/window.h"
#include "../net/link.h"
#include "../net/session.h"
#include "../render/options.h"
#include <limits.h>
#include <string>
#include <unistd.h>
#include <utility>
#include <vector>
#include <windows.h>
#include "findgame.h"
#include "runtime.h"

extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR line, int show);

// Only where the harness is linked in (port/harness/harness.cpp)
extern "C" __attribute__((weak)) void moon_harness_start();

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
        {"Graphics\\Default", "RendererType", 1, 0},
        {"Graphics\\Default", "Renderer", 0, "OpenGL Hardware"},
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
    "         [--renderer opengl|vulkan] [--anti-aliasing off|4|8]\n"
    "         [--texture-filtering standard|2|4|8|16] [--texture-detail standard|full]\n"
    "         [--own-sounds on|off]\n"
    "  --install     where Lost Souls is (it's only read); else $MOON_INSTALL, or this\n"
    "                directory, the program's own, where Steam has it, or what\n"
    "                you choose in the window that asks for it\n"
    "  --size        the picture's size; fit: by the monitor's, as it is without this\n"
    "  --fullscreen  over the whole monitor; --window: in a window, as at first\n"
    "  --frames      so many a second: 60, as it is without this; 20, as the\n"
    "                original has. The game's speed is the same with any\n"
    "  --renderer    what draws: opengl, the original's own, as it is without\n"
    "                this; or vulkan, where there's a driver for it\n"
    "  --own-sounds  off: the sounds you put into the directory Sounds in place\n"
    "                of the game's aren't used\n"
    "  Only with vulkan, and off without these:\n"
    "  --anti-aliasing      smooth edges, by so many samples a pixel\n"
    "  --texture-filtering  sharper ground into the distance, 16 the most\n"
    "  --texture-detail     full: every texture at its largest at once\n"
    "These are kept for the next time.\n"
    "  --host        a network game made, listening at ADDRESS[:PORT], port 2510 if none is given\n"
    "  --join        one joined: a file with the invite its host has, or - for the standard input\n"
    "  --name        the player's name for it\n"
    "  --version     says which build this is\n"
    "Keys: Ctrl+Alt+G lets the mouse go (a click takes it back),\n"
    "      Alt+Enter goes to the whole screen and back.\n"
    "Settings, players, saved games and moon2510.log are in\n"
    "$MOON_USER, or $XDG_DATA_HOME/moon2510-player (~/.local/share/moon2510-player).\n";

struct Asked {
    const char *directory;
    std::string size;                   // "": as it was
    int whole;                          // -1: as it was
    int frames;                         // 0: as it was
    const char *host, *join, *name;     // a network game, or null
    std::string renderer;               // "": as it was
    std::string own_sounds;             // the same
    std::vector<std::pair<std::string, std::string>> options;   // the picture's, port/render/options.h
};

static bool read_size(const char *text, platform::WindowSize *size)
{
    char more;
    return sscanf(text, "%dx%d%c", &size->width, &size->height, &more) == 2
        && size->width >= 640 && size->height >= 480 && size->width <= 16384 && size->height <= 16384;
}

// False: it's not one of ours. What's behind them is the game's own line
static bool read_arguments(int *count, char ***arguments, Asked *asked)
{
    char **at = *arguments + 1;
    platform::WindowSize size;
    for (; *at && !strncmp(*at, "--", 2); at++) {
        if (!strcmp(*at, "--install") && at[1])
            asked->directory = *++at;
        else if (!strcmp(*at, "--size") && at[1] && (!strcmp(at[1], "fit") || read_size(at[1], &size)))
            asked->size = *++at;
        else if (!strcmp(*at, "--frames") && at[1] && atoi(at[1]) >= 20 && atoi(at[1]) <= 240)
            asked->frames = atoi(*++at);
        else if (!strcmp(*at, "--renderer") && at[1] && (!strcmp(at[1], "opengl") || !strcmp(at[1], "vulkan")))
            asked->renderer = *++at;
        else if (!strcmp(*at, "--own-sounds") && at[1] && (!strcmp(at[1], "on") || !strcmp(at[1], "off")))
            asked->own_sounds = *++at;
        else if (render::Options tried = {}; at[1] && render::set_option(&tried, *at + 2, at[1])) {
            asked->options.push_back({*at + 2, at[1]});
            at++;
        }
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

// The largest usual size that leaves the desktop some room
static platform::WindowSize fitting(platform::WindowSize screen)
{
    static const platform::WindowSize sizes[] = {
        {2560, 1600}, {2560, 1440}, {1920, 1200}, {1920, 1080}, {1680, 1050}, {1440, 900},
        {1280, 800}, {1024, 768},
    };
    for (const platform::WindowSize &size : sizes)
        if (size.width * 10 <= screen.width * 9 && size.height * 20 <= screen.height * 17)
            return size;
    return {800, 600};
}

// The size the game starts with, where its setup would have left it
static void write_size(const Asked &asked)
{
    using namespace platform;
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    std::string own = std::string(root) + "\\Moon2510", game = std::string(root) + "\\Graphics\\Default";
    if (!asked.size.empty())
        write_text(Root::Player, own.c_str(), "Size", asked.size);
    if (asked.frames)
        write_number(Root::Player, own.c_str(), "Frames", asked.frames);
    if (asked.whole >= 0)
        write_number(Root::Player, own.c_str(), "FullScreen", asked.whole);
    Setting value;
    bool whole = read_setting(Root::Player, own.c_str(), "FullScreen", &value) && value.number;
    WindowSize size;
    if (!read_setting(Root::Player, own.c_str(), "Size", &value) || !read_size(value.text.c_str(), &size)) {
        WindowSize screen = screen_size();
        if (!screen.width)
            screen = {1280, 960};       // no display: the window will say so
        size = whole ? screen : fitting(screen);
    }
    write_number(Root::Player, game.c_str(), "Width", size.width);
    write_number(Root::Player, game.c_str(), "Height", size.height);
    write_number(Root::Player, game.c_str(), "FullScreen", whole);
}

// Which of the original's renderers the game looks for: 1 is OpenGL's. In
// Glide's place, 2, the port has its own (port/render/)
static void write_renderer(const Asked &asked)
{
    using namespace platform;
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    std::string own = std::string(root) + "\\Moon2510", game = std::string(root) + "\\Graphics\\Default";
    if (!asked.renderer.empty())
        write_text(Root::Player, own.c_str(), "Renderer", asked.renderer);
    Setting value;
    bool vulkan = read_setting(Root::Player, own.c_str(), "Renderer", &value) && value.text == "vulkan";
    write_number(Root::Player, game.c_str(), "RendererType", vulkan ? 2 : 1);
}

static void write_sound_options(const Asked &asked)
{
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    if (!asked.own_sounds.empty())
        platform::write_number(platform::Root::Player, (std::string(root) + "\\Moon2510").c_str(), "NoOwnSounds",
                               asked.own_sounds == "off");
}

static void write_picture_options(const Asked &asked)
{
    if (asked.options.empty())
        return;
    render::Options options = render::read_options();
    for (const auto &one : asked.options)
        render::set_option(&options, one.first.c_str(), one.second.c_str());
    render::write_options(options);
}

// How many frames there are with those between the original's
static void set_frames()
{
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    platform::Setting value;
    bool there = platform::read_setting(platform::Root::Player, (std::string(root) + "\\Moon2510").c_str(),
                                        "Frames", &value);
    moon_frames = there ? value.number : 60;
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
    if (!strcmp(given, "-") && isatty(STDIN_FILENO))
        fputs("The invite: ", stderr);
    FILE *file = strcmp(given, "-") ? fopen(given, "r") : stdin;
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

// The fonts that come with a package, beside the program's directory. A player's
// own Arial is still taken before them (port/platform/font.cpp)
static std::string shipped_fonts()
{
    char path[PATH_MAX];
    ssize_t length = readlink("/proc/self/exe", path, sizeof path);
    std::string program(path, length > 0 ? length : 0);
    return program.substr(0, program.rfind('/') + 1) + "../share/moon2510/fonts";
}

static int cannot_use(const std::string &user)
{
    std::string text = "Moon2510 cannot use the folder for its settings and saved games:\n" + user
        + "\n\nMake sure that you are allowed to write to it, then start Moon2510 again.";
    platform::ask("Moon2510", text.c_str());
    return 2;
}

int main(int count, char **arguments)
{
    if (count == 2 && !strcmp(arguments[1], "--version")) {
        puts("Moon2510 " MOON_VERSION);
        return 0;
    }
    Asked asked = {getenv("MOON_INSTALL"), "", -1, 0, 0, 0, 0, "", "", {}};
    if (!read_arguments(&count, &arguments, &asked)) {
        fputs(usage, stderr);
        return 2;
    }
    moon_watch_faults();
    platform::add_font_directory(shipped_fonts());
    const char *own = getenv("MOON_USER");
    std::string user = own ? own : platform::user_directory();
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
    platform::log_start((user + "/moon2510.log").c_str());
    // Said at once: until there's a window the game looks through all its files
    platform::log_line("Moon2510 %s starts with the game in %s;", MOON_VERSION, moon_install);
    platform::log_line("players, saved games, settings and moon2510.log are in %s", user.c_str());
    platform::add_font_directory(user + "/fonts");
    write_machine_settings();
    write_first_settings();
    write_size(asked);
    write_renderer(asked);
    static char invite[LINK_INVITE_MOST + 2];
    if (asked.join && !read_invite(asked.join, invite, sizeof invite))
        return 2;
    if (asked.join)
        asked.join = invite;
    write_picture_options(asked);
    write_sound_options(asked);
    // The game has no standard input, and reads it as the renderer starts
    // (src/opengl.cpp's scanf): never the terminal's
    if (!freopen("/dev/null", "r", stdin))
        fclose(stdin);
    static std::string listens;
    if (asked.host && !moon_harness_start)          // (the tests' connection has a socket's path there)
        asked.host = (listens = with_port(asked.host)).c_str();
    moon_session_ask(asked.host, asked.join, asked.name);
    moon_start_fpu();
    moon_run_starts();
    if (moon_harness_start)
        moon_harness_start();
    else {
        set_frames();
        moon_go_on = true;
    }
    return WinMain(0, 0, command_line(count - 1, arguments + 1), SW_SHOWNORMAL);
}
