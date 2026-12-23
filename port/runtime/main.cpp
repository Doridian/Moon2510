// The port's start: the original's data, what its C runtime calls before
// WinMain, then WinMain.
#include "../platform/files.h"
#include "../platform/font.h"
#include "../platform/settings.h"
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
        {"Graphics\\Default", "Width", 1024, 0},
        {"Graphics\\Default", "Height", 768, 0},
        {"Graphics\\Default", "BitDepth", 32, 0},
        {"Graphics\\Default", "FullScreen", 0, 0},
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

int main(int count, char **arguments)
{
    const char *directory = getenv("MOON_INSTALL");
    if (count > 2 && !strcmp(arguments[1], "--install")) {
        directory = arguments[2];
        arguments += 2;
        count -= 2;
    }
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
