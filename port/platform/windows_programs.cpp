// Windows' libraries that the game looks for as it runs, and programs it
// starts. Of the libraries one is there, as far as the game asks: user32's list of
// the monitors. The others (kernel32's extras) aren't, which the game expects of old
// systems. And here is which thread draws, and when a frame that's drawn is shown.
#include "windows_objects.h"
#include "error.h"
#include "threads.h"
#include "window.h"
#include <string.h>
#include <strings.h>

using namespace platform;

bool moon_draws_here();

namespace {

char user_library;                      // its handle is this one's address
unsigned drawing_thread;                // the one that draws, 0 if nothing does yet
void (*show_drawn)();                   // the renderer's, which shows a frame; 0: it doesn't run

// The original waits for the graphics card and shows the picture while it has
// the turn, which the ticks wait for. A card that's busy with others, or that
// waits for the monitor, held up the whole game with that. So the window's loop
// does both, once the turn is given back (moon_show_later, moon_show)
bool show_later;                        // a frame that's drawn is only noted,
bool to_show;                           // here

// --- user32's monitors: the one the window is on --------------------------------------

struct MonitorInfo {                    // MONITORINFOEXA
    DWORD size;
    RECT whole;
    RECT work;
    DWORD flags;
    char name[32];
};

RECT whole_screen()
{
    WindowSize size = screen_size();
    return {0, 0, size.width, size.height};
}

BOOL monitor_info(int, MonitorInfo *info)
{
    const DWORD PRIMARY = 1;
    info->whole = info->work = whole_screen();
    info->flags = PRIMARY;
    strcpy(info->name, "DISPLAY");
    return TRUE;
}

BOOL each_monitor(HDC, const RECT *, BOOL (*each)(int, HDC, RECT *, LPARAM), LPARAM data)
{
    RECT place = whole_screen();
    each(1, 0, &place, data);
    return TRUE;
}

struct Named {
    const char *name;
    FARPROC function;
};

#define NAMED(name, function) {name, (FARPROC)(void *)function}
const Named USER[] = {
    NAMED("GetMonitorInfoA", monitor_info), NAMED("EnumDisplayMonitors", each_monitor), {0, 0}
};

// A file's name without its directory and ".dll"
std::string library_name(LPCSTR file)
{
    std::string name(file ? file : "");
    size_t start = name.find_last_of("\\/");
    if (start != std::string::npos)
        name.erase(0, start + 1);
    if (name.size() > 4 && !strcasecmp(name.c_str() + name.size() - 4, ".dll"))
        name.resize(name.size() - 4);
    return name;
}

}

// --- for port/render/ and the window's loop --------------------------------------------

bool moon_draws_here() { return !drawing_thread || current_thread() == drawing_thread; }

// The renderer draws, by this thread, and shows its frames by this function; 0: no longer
void moon_draw_with(void (*show)())
{
    show_drawn = show;
    drawing_thread = show ? current_thread() : 0;
}

// What's drawn is shown, now or by moon_show
bool moon_show_frame()
{
    if (!moon_draws_here())
        return false;
    if (show_later)
        to_show = true;
    else if (show_drawn)
        show_drawn();
    return true;
}

extern bool moon_mouse_counts;          // game_input.cpp: it's the replay

void moon_show_later(bool later) { show_later = later && !moon_mouse_counts; }     // (not for the replay)

void moon_show()
{
    show_later = false;
    if (!to_show)
        return;
    to_show = false;
    moon_show_frame();
}

// --- the libraries and programs ----------------------------------------------------------

extern "C" {

HMODULE LoadLibraryExA(LPCSTR file, HANDLE, DWORD)
{
    std::string name = library_name(file);
    if (!strcasecmp(name.c_str(), "user32"))
        return (HMODULE)&user_library;
    log_line("library not available: %s", name.c_str());
    return 0;
}

HMODULE LoadLibraryA(LPCSTR file) { return LoadLibraryExA(file, 0, 0); }
BOOL FreeLibrary(HMODULE) { return TRUE; }

FARPROC GetProcAddress(HMODULE library, LPCSTR name)
{
    if (library != (HMODULE)&user_library)
        return 0;
    for (const Named *one = USER; one->name; one++)
        if (!strcmp(one->name, name))
            return one->function;
    return 0;
}

// The game starts its setup, a Windows program, and ends: refused, and said
BOOL CreateProcessA(LPCSTR file, LPSTR command, void *, void *, BOOL, DWORD, void *, LPCSTR,
                    STARTUPINFOA *, PROCESS_INFORMATION *made)
{
    log_line("did not start another program: %s", command ? command : file);
    memset(made, 0, sizeof *made);
    return FALSE;
}

}
