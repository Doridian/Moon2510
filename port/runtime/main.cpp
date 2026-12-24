// The port's start: the original's data, what its C runtime calls before
// WinMain, then WinMain.
#include "../platform/files.h"
#include "../platform/font.h"
#include "../platform/settings.h"
#include "../platform/window.h"
#include <execinfo.h>
#include <signal.h>
#include <unistd.h>
#include <windows.h>
#include "runtime.h"

extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR line, int show);

// Only where the harness is linked in (port/harness/harness.cpp)
extern "C" __attribute__((weak)) void moon_harness_start();

const char *moon_install;

// Address and function; the last has neither. A function that's 0 is one
// nobody has written (tools/port_link.py)
struct Start {
    void (*function)();
    uintptr_t address;
};
extern "C" const Start moon_starts[];

extern "C" void moon_missing(const char *name)
{
    static const bool go_on = getenv("MOON_GO_ON") != 0;
    if (go_on) {
        static const char *said[256];
        static int count;
        for (int i = 0; i < count; i++)
            if (said[i] == name)
                return;
        if (count < 256)
            said[count++] = name;
        fprintf(stderr, "moon2510: gone on without %s\n", name);
        return;
    }
    fflush(stdout);
    fprintf(stderr, "moon2510: not there yet: %s\n", name);
    void *callers[16];
    int count = backtrace(callers, 16);
    backtrace_symbols_fd(callers + 1, count - 1, STDERR_FILENO);
    _exit(3);
}

void moon_start_fpu()
{
#if defined(__i386__) || defined(__x86_64__)
    unsigned short control = 0x027f;
    __asm__ __volatile__("fldcw %0" : : "m"(control));
#endif
}

void moon_run_starts()
{
    int skipped = 0;
    for (const Start *start = moon_starts; start->address; start++) {
        if (start->function)
            start->function();
        else
            skipped++;
    }
    if (skipped)
        fprintf(stderr, "moon2510: %d start-up functions aren't written\n", skipped);
}

// A fault says where, then ends the program as it would have
static void say_fault(int number, siginfo_t *about, void *)
{
    void *callers[32];
    int count = backtrace(callers, 32);
    fprintf(stderr, "moon2510: signal %d at address %p\n", number, about->si_addr);
    backtrace_symbols_fd(callers + 1, count - 1, STDERR_FILENO);
    raise(number);
}

static void watch_faults()
{
    void *once[1];
    backtrace(once, 1);                 // loads what it needs, which a handler shouldn't
    struct sigaction action = {};
    action.sa_sigaction = say_fault;
    action.sa_flags = SA_SIGINFO | SA_RESETHAND;
    for (int number : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT})
        sigaction(number, &action, 0);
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
    "moon2510 [--install DIR] [--size WxH|fit] [--window|--fullscreen]\n"
    "  --install     where Lost Souls is (it's only read); else $MOON_INSTALL, or here\n"
    "  --size        the picture's size; fit: by the monitor's, as it is without this\n"
    "  --fullscreen  over the whole monitor; --window: in a window, as at first\n"
    "The size and the window are kept for the next time.\n"
    "Keys: Ctrl+Alt+G lets the mouse go (a click takes it back),\n"
    "      Alt+Enter goes to the whole screen and back.\n"
    "Settings, players, saved games and moon2510.log are in\n"
    "$MOON_USER, or $XDG_DATA_HOME/moon2510 (~/.local/share/moon2510).\n";

struct Asked {
    const char *directory;
    std::string size;                   // "": as it was
    int whole;                          // -1: as it was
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
        else if (!strcmp(*at, "--fullscreen") || !strcmp(*at, "--window"))
            asked->whole = !strcmp(*at, "--fullscreen");
        else
            return false;
    }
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

int main(int count, char **arguments)
{
    Asked asked = {getenv("MOON_INSTALL"), "", -1};
    if (!read_arguments(&count, &arguments, &asked)) {
        fputs(usage, stderr);
        return 2;
    }
    const char *directory = asked.directory;
    watch_faults();
    const char *own = getenv("MOON_USER");
    std::string user = own ? own : platform::user_directory();
    moon_install = directory ? directory : ".";
    if (!moon_load_data(moon_install))
        return 2;
    if (!platform::files_start(moon_install, user)
        || !platform::settings_start(user + "/moon2510.ini")) {
        fprintf(stderr, "moon2510: can't use %s and %s\n", moon_install, user.c_str());
        return 2;
    }
    platform::add_font_directory(user + "/fonts");
    write_machine_settings();
    write_first_settings();
    write_size(asked);
    // The game has no standard input, and reads it as the renderer starts
    // (src/opengl.cpp's scanf): never the terminal's
    if (!freopen("/dev/null", "r", stdin))
        fclose(stdin);
    moon_start_fpu();
    moon_run_starts();
    if (moon_harness_start)
        moon_harness_start();
    return WinMain(0, 0, command_line(count - 1, arguments + 1), SW_SHOWNORMAL);
}
