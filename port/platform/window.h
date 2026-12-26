// The window, what's done to it and what's pressed in it (docs/PLATFORM.md,
// "The window and its messages", "The input"). There's one. Texts are UTF-8.
// All of it is for the thread that main() runs on.
//
// port/platform/sdl/ makes it with SDL3; port/platform/headless/ only keeps
// what it's told, and events come from push_event.
#ifndef MOON_PLATFORM_WINDOW_H
#define MOON_PLATFORM_WINDOW_H

#include <stdint.h>
#include <string>
#include <vector>

namespace platform {

struct Event {
    enum Kind {
        // the window's
        Close,                          // the player wants it closed
        Focus,                          // down: it has the keyboard now, or not
        Resized,                        // x, y: how large it is inside, in pixels
        // the input's
        Key,                            // down or up, never repeated
        Text,                           // characters without a key (an input method's)
        Motion,                         // x, y: how far the mouse moved, in pixels
        Button,                         // key: 0 left, 1 right, 2 middle
        Wheel                           // x: how far, 120 a notch, up is positive
    };

    Kind kind;
    uint32_t time;                      // clock_milliseconds() as it happened
    bool down;
    int x, y;
    int key;                            // a key's number as DirectInput has it (DIK_), which the
                                        // players' key settings hold; an extended one's | 0x80
    int windows_key;                    // and as Windows has it (VK_), by the player's layout
    char16_t text[4];                   // the characters it gives, ended by 0
};

inline bool is_input(const Event &event) { return event.kind >= Event::Key; }

// What's next of what has come, if anything; the two kinds are asked for
// apart, as the game does, and neither loses the other's
bool next_window_event(Event *event);
bool next_input_event(Event *event);
// How far the mouse has gone by the input's events that haven't been read
void unread_motion(int *x, int *y);
void push_event(const Event &event);    // as if it had come (headless: a replay's, a test's)
void drop_input();                      // what has come of the input's, unread

// As the last events read have left it
bool key_down(int key);
bool button_down(int button);

// Windows' number for a key on the American layout, 0 if it has none
int american_key(int key);

struct Lights { bool num, caps, scroll; };
Lights keyboard_lights();               // the locks, as the system has them

struct WindowSize { int width, height; };

// False: there can't be one (last_error says why). It's hidden until
// show_window, and it can have an OpenGL context
bool open_window(const char *title, int width, int height);
void close_window();
bool window_open();
void show_window(bool shown);
void size_window(int width, int height);        // inside, in pixels
void move_window(int x, int y);
void fill_screen(bool filled);          // over the whole screen, without a frame
void hold_window(bool held);            // held, the window stays as it is, and has the last size after
                                        // that: a renderer's start sets several, and goes to the whole
                                        // screen and back, and the desktop would lose the window's place
bool fills_screen();                    // also after Alt+Enter, or by the desktop
WindowSize window_size();               // the game's picture, in pixels
WindowSize screen_size();               // the monitor's; without a window, the one with the pointer
                                        // where that's known, else the first
std::vector<WindowSize> screen_sizes(); // those it can be set to, some of them maybe twice
float screen_rate();                    // how many frames a second that shows, 0: not known
bool window_placed();                   // the desktop has put it on a monitor: screen_size() is that one's
WindowSize largest_screen_size();       // the largest monitor's; 0 by 0 without a display
bool window_focused();
// The mouse the window's own: hidden, kept in it, told by its motion only
void hold_mouse(bool held);
void show_cursor(bool shown);
void keep_awake(bool awake);            // no screen saver, no sleep

// The window as the system has it, for a renderer that draws on it by itself
// (port/render/): X's display and window, or Wayland's display and surface.
// Nothing: there is none
struct NativeWindow {
    enum System { Nothing, X11, Wayland } system;
    void *display;
    uintptr_t window;
};
NativeWindow native_window();
// Such a renderer draws on the window, and it's shown without a context; false:
// it's for OpenGL again. It may be another window after that, of the same size
bool draw_natively(bool on);
WindowSize window_inside();             // how large the window is now, whatever the picture's size

// OpenGL's compatibility context, for the original's renderer: made current
bool make_context(int depth_bits, int stencil_bits);
void end_context();
void show_frame();                      // the buffers swapped
void swap_interval(int frames);         // 0: at once
void *gl_function(const char *name);

std::string clipboard_text();
bool set_clipboard_text(const std::string &text);

// A folder chosen by the player in the desktop's window for that; empty: none after
// all. False: there's no such window here (last_error says why)
bool choose_folder(std::string *folder);

}

#endif
