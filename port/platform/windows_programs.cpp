// Windows' libraries that the game looks for as it runs, and programs it
// starts. Of the libraries two are there, as far as the game asks: OpenGL's,
// over the window's context, and user32's list of the monitors. The others
// (Glide's, kernel32's extras) aren't, which the game expects of old systems.
#include "windows_objects.h"
#include "error.h"
#include "threads.h"
#include "window.h"
#include <mutex>
#include <string.h>
#include <strings.h>
#include <vector>

using namespace platform;

bool moon_draws_here();

namespace {

char opengl_library, user_library;      // their handles are these ones' addresses
char gl_context;                        // so is OpenGL's context
bool context_current;
unsigned drawing_thread;                // the one that draws, 0 if nothing does yet
void (*show_other)();                   // shows a frame of a renderer that isn't OpenGL; 0: it's OpenGL's

// The original waits for the graphics card and shows the picture while it has
// the turn, which the ticks wait for. A card that's busy with others, or that
// waits for the monitor, held up the whole game with that. So the window's loop
// does both, once the turn is given back (moon_show_later, moon_show)
bool show_later;                        // a frame that's drawn is only noted,
bool to_show;                           // here

// --- opengl32's own functions, which the window's system has otherwise ---------------

const unsigned GL_RENDERER = 0x1f01, GL_VERSION = 0x1f02;

// The one format there is: the window's
int describe_format(HDC, int index, UINT size, PIXELFORMATDESCRIPTOR *format)
{
    if (!format)
        return 1;
    if (index != 1 || size < sizeof *format)
        return 0;
    memset(format, 0, sizeof *format);
    format->nSize = sizeof *format;
    format->nVersion = 1;
    format->dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format->iPixelType = PFD_TYPE_RGBA;
    format->cColorBits = 32;
    format->cRedBits = format->cGreenBits = format->cBlueBits = format->cAlphaBits = 8;
    format->cRedShift = 16;
    format->cGreenShift = 8;
    format->cAlphaShift = 24;
    format->cDepthBits = 24;
    format->cStencilBits = 8;
    return 1;
}

int choose_format(HDC, const PIXELFORMATDESCRIPTOR *) { return 1; }
BOOL set_format(HDC, int, const PIXELFORMATDESCRIPTOR *) { return TRUE; }

const char *gl_text(unsigned what)
{
    const char *(*get)(unsigned) = (const char *(*)(unsigned))gl_function("glGetString");
    const char *text = get ? get(what) : 0;
    return text ? text : "?";
}

HGLRC create_context(HDC)
{
    if (!make_context(24, 8)) {
        log_line("could not create an OpenGL context: %s", last_error());
        return 0;
    }
    drawing_thread = current_thread();
    swap_interval(1);
    log_line("OpenGL %s, %s", gl_text(GL_VERSION), gl_text(GL_RENDERER));
    return (HGLRC)&gl_context;
}

BOOL make_current(HDC, HGLRC context)
{
    context_current = context != 0;     // it stays the thread's: there's no other
    return TRUE;
}

BOOL delete_context(HGLRC)
{
    context_current = false;
    drawing_thread = 0;
    end_context();
    return TRUE;
}

HDC current_dc() { return context_current ? GetDC(0) : 0; }
// (one thread's, as in Windows: port/harness/play/frames.cpp asks on the ticks' too)
HGLRC current_context() { return context_current && moon_draws_here() ? (HGLRC)&gl_context : 0; }

}

bool moon_draws_here() { return !drawing_thread || current_thread() == drawing_thread; }

namespace {

// The ticks' thread lets go of pictures too (a font's page, as a text is laid
// out). It has no context: Windows' OpenGL does nothing then, some drivers
// here end in a fault. They wait for the frame's end
std::mutex unwanted_lock;
std::vector<unsigned> unwanted_pictures;

void delete_textures(int count, const unsigned *names)
{
    if (moon_draws_here()) {
        ((void (*)(int, const unsigned *))gl_function("glDeleteTextures"))(count, names);
        return;
    }
    std::lock_guard<std::mutex> held(unwanted_lock);
    unwanted_pictures.insert(unwanted_pictures.end(), names, names + count);
}

void delete_unwanted()
{
    std::vector<unsigned> pictures;
    {
        std::lock_guard<std::mutex> held(unwanted_lock);
        pictures.swap(unwanted_pictures);
    }
    if (!pictures.empty())
        delete_textures((int)pictures.size(), pictures.data());
}

void finish()
{
    if (!show_later && !show_other)
        ((void (*)())gl_function("glFinish"))();
}

BOOL swap_buffers(HDC)
{
    if (!moon_draws_here())
        return FALSE;
    if (show_later) {
        to_show = true;
        return TRUE;
    }
    if (show_other) {
        show_other();
    } else {
        show_frame();
        delete_unwanted();
    }
    return TRUE;
}

FARPROC extension(LPCSTR name) { return (FARPROC)gl_function(name); }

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
const Named OPENGL[] = {
    NAMED("wglChoosePixelFormat", choose_format), NAMED("wglDescribePixelFormat", describe_format),
    NAMED("wglSetPixelFormat", set_format), NAMED("wglCreateContext", create_context),
    NAMED("wglMakeCurrent", make_current), NAMED("wglDeleteContext", delete_context),
    NAMED("wglGetCurrentDC", current_dc), NAMED("wglGetCurrentContext", current_context),
    NAMED("glDeleteTextures", delete_textures), NAMED("glFinish", finish),
    NAMED("wglSwapBuffers", swap_buffers), NAMED("wglGetProcAddress", extension),
    {0, 0}
};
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

// A renderer that isn't OpenGL draws, by this thread, and shows its frames by
// this function; 0: no longer
void moon_draw_with(void (*show)())
{
    show_other = show;
    drawing_thread = show ? current_thread() : 0;
}

bool moon_show_frame() { return swap_buffers(0) != FALSE; }     // what's drawn, now or by moon_show

extern bool moon_mouse_counts;          // game_input.cpp: it's the replay

void moon_show_later(bool later) { show_later = later && !moon_mouse_counts; }     // (not for the replay)

void moon_show()
{
    show_later = false;
    if (!to_show)
        return;
    to_show = false;
    swap_buffers(0);
    finish();                           // no more than this one is on its way
}

// --- the libraries and programs ----------------------------------------------------------

extern "C" {

HMODULE LoadLibraryExA(LPCSTR file, HANDLE, DWORD)
{
    std::string name = library_name(file);
    if (!strcasecmp(name.c_str(), "opengl32")) {
        if (gl_function("glClear"))
            return (HMODULE)&opengl_library;
        log_line("OpenGL is not available without a window");
        return 0;
    }
    if (!strcasecmp(name.c_str(), "user32"))
        return (HMODULE)&user_library;
    log_line("library not available: %s", name.c_str());
    return 0;
}

HMODULE LoadLibraryA(LPCSTR file) { return LoadLibraryExA(file, 0, 0); }
BOOL FreeLibrary(HMODULE) { return TRUE; }

FARPROC GetProcAddress(HMODULE library, LPCSTR name)
{
    bool opengl = library == (HMODULE)&opengl_library;
    if (!opengl && library != (HMODULE)&user_library)
        return 0;
    for (const Named *one = opengl ? OPENGL : USER; one->name; one++)
        if (!strcmp(one->name, name))
            return one->function;
    // OpenGL's own; a name of Windows' that isn't above stays empty
    return opengl && strncmp(name, "wgl", 3) ? (FARPROC)gl_function(name) : 0;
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
