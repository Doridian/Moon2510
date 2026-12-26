// No window: what's told is kept, and nothing is seen
#include "../error.h"
#include "../events.h"

namespace platform {

static bool made;
static WindowSize inside;
static std::string clipboard;

void pump_events() {}

bool open_window(const char *, int width, int height)
{
    made = true;
    inside = {width, height};
    return true;
}

void close_window() { made = false; }
bool window_open() { return made; }
// As the system would: it has the focus once it is shown
void show_window(bool shown)
{
    Event event = {};
    event.kind = Event::Focus;
    event.down = shown;
    if (made)
        push_event(event);
}

void size_window(int width, int height) { inside = {width, height}; }
void move_window(int, int) {}
void fill_screen(bool) {}
void hold_window(bool) {}
float screen_rate() { return 60; }
bool fills_screen() { return false; }
WindowSize window_size() { return inside; }
WindowSize screen_size() { return {1024, 768}; }
std::vector<WindowSize> screen_sizes() { return {}; }
bool window_placed() { return true; }
WindowSize largest_screen_size() { return {0, 0}; }     // (none that anything has to fit on)
bool window_focused() { return made; }
void hold_mouse(bool) {}
void show_cursor(bool) {}
void keep_awake(bool) {}
Lights keyboard_lights() { return {true, false, false}; }

NativeWindow native_window() { return {NativeWindow::Nothing, nullptr, 0}; }
bool draw_natively(bool on) { return !on; }
WindowSize window_inside() { return inside; }

// An OpenGL that takes everything and draws nothing, so that the original's
// renderer runs as it does with one
bool make_context(int, int) { return made; }

static int gl_nothing() { return 0; }
static const unsigned char *gl_text(unsigned) { return (const unsigned char *)""; }

static void gl_names(int count, unsigned *names)
{
    static unsigned last;
    for (int i = 0; i < count; i++)
        names[i] = ++last;
}

static void gl_number(unsigned, int *value) { *value = 0; }

void end_context() {}
void show_frame() {}
void swap_interval(int) {}
void *gl_function(const char *name)
{
    std::string wanted = name;
    return wanted == "glGetString" ? (void *)gl_text : wanted == "glGenTextures" ? (void *)gl_names
        : wanted == "glGetIntegerv" ? (void *)gl_number : (void *)gl_nothing;
}

std::string clipboard_text() { return clipboard; }

bool set_clipboard_text(const std::string &text)
{
    clipboard = text;
    return true;
}

}
