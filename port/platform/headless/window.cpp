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

NativeWindow native_window() { return {made ? NativeWindow::Unseen : NativeWindow::Nothing, nullptr, 0}; }
WindowSize window_inside() { return inside; }

std::string clipboard_text() { return clipboard; }

bool set_clipboard_text(const std::string &text)
{
    clipboard = text;
    return true;
}

}
