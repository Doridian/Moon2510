// The window and its events by SDL3, on X11 and Wayland.
//
// Two keys are the window's own and the game isn't told: control, alt and G
// lets the mouse go, until a button is pressed in the window; alt and return
// goes to the whole screen and back.
#include "../clock.h"
#include "../error.h"
#include "../events.h"
#include "../scaled.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace platform {

static SDL_Window *window;
static SDL_GLContext context;
static bool natively;                   // the window is for a renderer that draws on it by itself
static bool had_focus;                  // this window, once
static WindowSize picture;              // the game's, whatever the window's size
static bool full;                       // over the whole screen
static bool window_held;                // none of that is to be changed now
static Uint64 returned_at;              // back from there since, or 0
static bool sized_later;                // the picture's size is to be the window's, soon after that
static bool held;                       // the mouse is to be the window's own,
static bool let_go;                     // the player has let it go
static bool buttons[3];                 // as they were told
static SDL_Scancode own;                // the window's own key that's down
static float wheel_left;                // what's too little to tell yet, of the wheel
static float motion_left[2];            // and of the motion

static void size_after_return();

static bool good(bool worked)
{
    if (!worked)
        set_last_error(SDL_GetError());
    return worked;
}

// SDL's keys as DirectInput numbers them
static int key_of(SDL_Scancode code)
{
    static const struct { SDL_Scancode code; uint8_t key; } keys[] = {
        {SDL_SCANCODE_ESCAPE, 0x01}, {SDL_SCANCODE_1, 0x02}, {SDL_SCANCODE_2, 0x03},
        {SDL_SCANCODE_3, 0x04}, {SDL_SCANCODE_4, 0x05}, {SDL_SCANCODE_5, 0x06},
        {SDL_SCANCODE_6, 0x07}, {SDL_SCANCODE_7, 0x08}, {SDL_SCANCODE_8, 0x09},
        {SDL_SCANCODE_9, 0x0a}, {SDL_SCANCODE_0, 0x0b}, {SDL_SCANCODE_MINUS, 0x0c},
        {SDL_SCANCODE_EQUALS, 0x0d}, {SDL_SCANCODE_BACKSPACE, 0x0e}, {SDL_SCANCODE_TAB, 0x0f},
        {SDL_SCANCODE_Q, 0x10}, {SDL_SCANCODE_W, 0x11}, {SDL_SCANCODE_E, 0x12},
        {SDL_SCANCODE_R, 0x13}, {SDL_SCANCODE_T, 0x14}, {SDL_SCANCODE_Y, 0x15},
        {SDL_SCANCODE_U, 0x16}, {SDL_SCANCODE_I, 0x17}, {SDL_SCANCODE_O, 0x18},
        {SDL_SCANCODE_P, 0x19}, {SDL_SCANCODE_LEFTBRACKET, 0x1a},
        {SDL_SCANCODE_RIGHTBRACKET, 0x1b}, {SDL_SCANCODE_RETURN, 0x1c},
        {SDL_SCANCODE_LCTRL, 0x1d}, {SDL_SCANCODE_A, 0x1e}, {SDL_SCANCODE_S, 0x1f},
        {SDL_SCANCODE_D, 0x20}, {SDL_SCANCODE_F, 0x21}, {SDL_SCANCODE_G, 0x22},
        {SDL_SCANCODE_H, 0x23}, {SDL_SCANCODE_J, 0x24}, {SDL_SCANCODE_K, 0x25},
        {SDL_SCANCODE_L, 0x26}, {SDL_SCANCODE_SEMICOLON, 0x27}, {SDL_SCANCODE_APOSTROPHE, 0x28},
        {SDL_SCANCODE_GRAVE, 0x29}, {SDL_SCANCODE_LSHIFT, 0x2a}, {SDL_SCANCODE_BACKSLASH, 0x2b},
        {SDL_SCANCODE_NONUSHASH, 0x2b}, {SDL_SCANCODE_Z, 0x2c}, {SDL_SCANCODE_X, 0x2d},
        {SDL_SCANCODE_C, 0x2e}, {SDL_SCANCODE_V, 0x2f}, {SDL_SCANCODE_B, 0x30},
        {SDL_SCANCODE_N, 0x31}, {SDL_SCANCODE_M, 0x32}, {SDL_SCANCODE_COMMA, 0x33},
        {SDL_SCANCODE_PERIOD, 0x34}, {SDL_SCANCODE_SLASH, 0x35}, {SDL_SCANCODE_RSHIFT, 0x36},
        {SDL_SCANCODE_KP_MULTIPLY, 0x37}, {SDL_SCANCODE_LALT, 0x38}, {SDL_SCANCODE_SPACE, 0x39},
        {SDL_SCANCODE_CAPSLOCK, 0x3a}, {SDL_SCANCODE_F1, 0x3b}, {SDL_SCANCODE_F2, 0x3c},
        {SDL_SCANCODE_F3, 0x3d}, {SDL_SCANCODE_F4, 0x3e}, {SDL_SCANCODE_F5, 0x3f},
        {SDL_SCANCODE_F6, 0x40}, {SDL_SCANCODE_F7, 0x41}, {SDL_SCANCODE_F8, 0x42},
        {SDL_SCANCODE_F9, 0x43}, {SDL_SCANCODE_F10, 0x44}, {SDL_SCANCODE_NUMLOCKCLEAR, 0x45},
        {SDL_SCANCODE_SCROLLLOCK, 0x46}, {SDL_SCANCODE_KP_7, 0x47}, {SDL_SCANCODE_KP_8, 0x48},
        {SDL_SCANCODE_KP_9, 0x49}, {SDL_SCANCODE_KP_MINUS, 0x4a}, {SDL_SCANCODE_KP_4, 0x4b},
        {SDL_SCANCODE_KP_5, 0x4c}, {SDL_SCANCODE_KP_6, 0x4d}, {SDL_SCANCODE_KP_PLUS, 0x4e},
        {SDL_SCANCODE_KP_1, 0x4f}, {SDL_SCANCODE_KP_2, 0x50}, {SDL_SCANCODE_KP_3, 0x51},
        {SDL_SCANCODE_KP_0, 0x52}, {SDL_SCANCODE_KP_PERIOD, 0x53},
        {SDL_SCANCODE_NONUSBACKSLASH, 0x56}, {SDL_SCANCODE_F11, 0x57}, {SDL_SCANCODE_F12, 0x58},
        {SDL_SCANCODE_KP_ENTER, 0x9c}, {SDL_SCANCODE_RCTRL, 0x9d}, {SDL_SCANCODE_KP_DIVIDE, 0xb5},
        {SDL_SCANCODE_PRINTSCREEN, 0xb7}, {SDL_SCANCODE_RALT, 0xb8}, {SDL_SCANCODE_PAUSE, 0xc5},
        {SDL_SCANCODE_HOME, 0xc7}, {SDL_SCANCODE_UP, 0xc8}, {SDL_SCANCODE_PAGEUP, 0xc9},
        {SDL_SCANCODE_LEFT, 0xcb}, {SDL_SCANCODE_RIGHT, 0xcd}, {SDL_SCANCODE_END, 0xcf},
        {SDL_SCANCODE_DOWN, 0xd0}, {SDL_SCANCODE_PAGEDOWN, 0xd1}, {SDL_SCANCODE_INSERT, 0xd2},
        {SDL_SCANCODE_DELETE, 0xd3}, {SDL_SCANCODE_LGUI, 0xdb}, {SDL_SCANCODE_RGUI, 0xdc},
        {SDL_SCANCODE_APPLICATION, 0xdd},
    };
    static uint8_t table[SDL_SCANCODE_COUNT];
    if (!table[SDL_SCANCODE_ESCAPE])
        for (const auto &pair : keys)
            table[pair.code] = pair.key;
    return code >= 0 && code < SDL_SCANCODE_COUNT ? table[code] : 0;
}

// Letters and digits are what the player's layout has there
static int windows_key_of(int key, SDL_Keycode made)
{
    if (made >= SDLK_A && made <= SDLK_Z)
        return (int)made - 'a' + 'A';
    int american = american_key(key);
    bool letter = american >= 'A' && american <= 'Z';
    if (letter && made >= SDLK_0 && made <= SDLK_9)
        return (int)made;
    return american;
}

static void put_text(Event *event, const char *text)
{
    int count = 0;
    while (uint32_t c = SDL_StepUTF8(&text, nullptr)) {
        if (count + (c > 0xffff) >= 3)
            break;
        if (c > 0xffff) {
            event->text[count++] = (char16_t)(0xd7c0 + (c >> 10));
            event->text[count++] = (char16_t)(0xdc00 | (c & 0x3ff));
        } else {
            event->text[count++] = (char16_t)c;
        }
    }
    event->text[count] = 0;
}

// The whole part of what has added up, the rest kept
static int whole_of(float *left, float more)
{
    *left += more;
    float whole = truncf(*left);
    *left -= whole;
    return (int)whole;
}

static void take_mouse()
{
    good(SDL_SetWindowRelativeMouseMode(window, held && !let_go));
}

// The window's own keys, as they're pressed
static bool own_key(const SDL_KeyboardEvent &from)
{
    if (!(from.mod & SDL_KMOD_ALT))
        return false;
    if (from.mod & SDL_KMOD_CTRL && from.key == SDLK_G) {
        let_go = !let_go;
        take_mouse();
        return true;
    }
    if (!(from.mod & SDL_KMOD_CTRL) && from.key == SDLK_RETURN) {
        fill_screen(!full);
        return true;
    }
    return false;
}

// A key, with the characters it writes: those come right after it, as an event
// of their own, which is taken here. False: not to be told
static bool read_key(const SDL_KeyboardEvent &from, Event *event)
{
    event->kind = Event::Key;
    event->down = from.down;
    event->key = key_of(from.scancode);
    event->windows_key = windows_key_of(event->key, from.key);
    SDL_Event next;
    if (event->down && SDL_PeepEvents(&next, 1, SDL_PEEKEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST) == 1
        && next.type == SDL_EVENT_TEXT_INPUT) {
        put_text(event, next.text.text);
        SDL_PeepEvents(&next, 1, SDL_GETEVENT, SDL_EVENT_TEXT_INPUT, SDL_EVENT_TEXT_INPUT);
    }
    if (from.repeat)                    // (the game repeats keys itself)
        return false;
    if (from.down && own_key(from)) {
        own = from.scancode;
        return false;
    }
    if (own != SDL_SCANCODE_UNKNOWN && from.scancode == own) {
        own = SDL_SCANCODE_UNKNOWN;
        return false;
    }
    return event->key != 0;
}

static bool read_button(const SDL_MouseButtonEvent &from, Event *event)
{
    event->kind = Event::Button;
    event->down = from.down;
    switch (from.button) {
    case SDL_BUTTON_LEFT:
        event->key = 0;
        break;
    case SDL_BUTTON_RIGHT:
        event->key = 1;
        break;
    case SDL_BUTTON_MIDDLE:
        event->key = 2;
        break;
    default:
        return false;
    }
    if (held && let_go) {
        // The press that takes the mouse back is no more than that
        if (from.down) {
            let_go = false;
            take_mouse();
        }
        return false;
    }
    if (buttons[event->key] == from.down)
        return false;
    buttons[event->key] = from.down;
    return true;
}

// What's let go of while another window has the keyboard isn't told (the keys
// SDL lets go of by itself)
static void release_buttons(uint32_t time)
{
    for (int button = 0; button < 3; button++) {
        Event event = {};
        event.kind = Event::Button;
        event.time = time;
        event.key = button;
        if (buttons[button])
            push_event(event);
        buttons[button] = false;
    }
}

// What SDL says as the layer tells it. False: nothing it's told of
static bool read_event(const SDL_Event &from, Event *event)
{
    switch (from.type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        event->kind = Event::Close;
        return true;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        event->kind = Event::Focus;
        event->down = from.type == SDL_EVENT_WINDOW_FOCUS_GAINED;
        release_buttons(event->time);
        if (let_go) {
            let_go = false;
            take_mouse();
        }
        return true;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
        event->kind = Event::Resized;
        event->x = from.window.data1;
        event->y = from.window.data2;
        return true;
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:     // the desktop can do it too
        full = from.type == SDL_EVENT_WINDOW_ENTER_FULLSCREEN;
        return false;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        return read_key(from.key, event);
    case SDL_EVENT_TEXT_INPUT:
        event->kind = Event::Text;
        put_text(event, from.text.text);
        return true;
    case SDL_EVENT_MOUSE_MOTION:
        if (held && let_go)             // it's the desktop's
            return false;
        event->kind = Event::Motion;
        event->x = whole_of(&motion_left[0], from.motion.xrel);
        event->y = whole_of(&motion_left[1], from.motion.yrel);
        return event->x || event->y;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        return read_button(from.button, event);
    case SDL_EVENT_MOUSE_WHEEL:
        if (held && let_go)
            return false;
        event->kind = Event::Wheel;
        event->x = whole_of(&wheel_left, from.wheel.y * 120);
        return event->x != 0;
    }
    return false;
}

void pump_events()
{
    if (!window)
        return;
    size_after_return();
    SDL_Event from;
    while (SDL_PollEvent(&from)) {
        Event event = {};
        uint64_t since = SDL_GetTicksNS() - from.common.timestamp;
        event.time = clock_milliseconds() - (uint32_t)(since / 1000000);
        if (read_event(from, &event))
            push_event(event);
    }
}

// The player can make it another size: the picture is drawn as large as fits
static void tell_limits()
{
    float shape = full || picture.height <= 0 ? 0 : (float)picture.width / (float)picture.height;
    good(SDL_SetWindowMinimumSize(window, 320, 240));
    good(SDL_SetWindowAspectRatio(window, shape, shape));
}

// Hidden, for OpenGL or for another that draws on it by itself: which can't be
// changed later (under Wayland both would hang their pictures on it)
static SDL_Window *make_window(const char *title, int width, int height)
{
    had_focus = false;
    const SDL_WindowFlags flags = SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (natively) {
        SDL_PropertiesID asked = SDL_CreateProperties();
        SDL_SetStringProperty(asked, SDL_PROP_WINDOW_CREATE_TITLE_STRING, title);
        SDL_SetNumberProperty(asked, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, width);
        SDL_SetNumberProperty(asked, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, height);
        SDL_SetNumberProperty(asked, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, (Sint64)flags);
        SDL_SetBooleanProperty(asked, SDL_PROP_WINDOW_CREATE_EXTERNAL_GRAPHICS_CONTEXT_BOOLEAN, true);
        SDL_Window *made = SDL_CreateWindowWithProperties(asked);
        SDL_DestroyProperties(asked);
        return made;
    }
    SDL_Window *made = SDL_CreateWindow(title, width, height, flags | SDL_WINDOW_OPENGL);
    if (!made) {                        // no OpenGL there, perhaps
        good(false);
        made = SDL_CreateWindow(title, width, height, flags);
    }
    return made;
}

static bool start_video()
{
    // Its own handlers would end the program behind the game's back
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    SDL_SetHint(SDL_HINT_APP_ID, "moon2510");
    // Held, the mouse moves as far as the desktop's does
    SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_SYSTEM_SCALE, "1");
    return good(SDL_InitSubSystem(SDL_INIT_VIDEO));
}

bool open_window(const char *title, int width, int height)
{
    close_window();
    if (!start_video())
        return false;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    // The game asks for no smoothed edges; a driver may still give them, as Wine's does
    const char *set = getenv("MOON_SAMPLES");
    int samples = set ? atoi(set) : 0;
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
    picture = {width, height};
    window = make_window(title, width, height);
    if (!good(window != nullptr)) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return false;
    }
    tell_limits();
    SDL_StartTextInput(window);
    return true;
}

void close_window()
{
    if (!window)
        return;
    end_context();
    SDL_DestroyWindow(window);
    window = nullptr;
    natively = full = held = let_go = false;
    sized_later = false;
    returned_at = 0;
    memset(buttons, 0, sizeof buttons);
    own = SDL_SCANCODE_UNKNOWN;
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool window_open() { return window != nullptr; }

void show_window(bool shown)
{
    if (!window)
        return;
    if (shown) {
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
    } else {
        SDL_HideWindow(window);
    }
}

static bool under_wayland()
{
    const char *driver = SDL_GetCurrentVideoDriver();
    return driver && !strcmp(driver, "wayland");
}

void size_window(int width, int height)
{
    if (!window || width <= 0 || height <= 0)
        return;
    picture = {width, height};
    if (window_held)
        return;
    tell_limits();
    if (full)
        return;
    // Under Wayland the desktop puts a window back where it was: a larger one asked for
    // meanwhile keeps its corner, and runs off the screen. One that's back there is moved
    sized_later = returned_at && under_wayland() && SDL_GetTicks() < returned_at + 250;
    if (sized_later)
        return;
    // the window counts in the desktop's units, which can be larger than pixels
    float density = SDL_GetWindowPixelDensity(window);
    if (density <= 0)
        density = 1;
    int wide = (int)lroundf(width / density), high = (int)lroundf(height / density), was_wide, was_high;
    SDL_GetWindowSize(window, &was_wide, &was_high);
    if (wide != was_wide || high != was_high) {     // from its middle, not over the screen's edge
        good(SDL_SetWindowSize(window, wide, high));
        int middle = (int)SDL_WINDOWPOS_CENTERED_DISPLAY(SDL_GetDisplayForWindow(window));
        SDL_SetWindowPosition(window, middle, middle);  // (Wayland places it itself, and refuses)
    }
    SDL_SyncWindow(window);
}

// Where it goes is the desktop's, or the player's: the game's 0, 0 would put the
// frame off the screen
void move_window(int, int) {}

void hold_window(bool now_held)
{
    window_held = now_held;
    if (!now_held && window)
        size_window(picture.width, picture.height);
}

void fill_screen(bool filled)
{
    if (!window || full == filled || window_held)
        return;
    full = filled;
    tell_limits();
    good(SDL_SetWindowFullscreen(window, filled));
    returned_at = filled ? 0 : SDL_GetTicks();
    if (!filled)                        // the picture's size may be another by now
        size_window(picture.width, picture.height);
}

static void size_after_return()
{
    if (sized_later)
        size_window(picture.width, picture.height);
}

WindowSize window_size() { return window ? picture : WindowSize{0, 0}; }

WindowSize window_inside()
{
    WindowSize size = {0, 0};
    if (window)
        SDL_GetWindowSizeInPixels(window, &size.width, &size.height);
    return size;
}

bool fills_screen() { return window && full; }

static WindowSize in_pixels(const SDL_DisplayMode &mode)
{
    return {(int)lroundf(mode.w * mode.pixel_density), (int)lroundf(mode.h * mode.pixel_density)};
}

static WindowSize size_of_display(SDL_DisplayID display)
{
    const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(display);
    return mode ? in_pixels(*mode) : WindowSize{0, 0};
}

// The displays are asked for before there's a window, too: SDL knows them only once
// it's started
static bool knows_displays()
{
    return SDL_WasInit(SDL_INIT_VIDEO) || start_video();
}

// The window's, or before there's one the one it's likely to come up on: desktops
// take the pointer's (which Wayland doesn't tell of)
static SDL_DisplayID display_of_window()
{
    if (window)
        return SDL_GetDisplayForWindow(window);
    SDL_DisplayID display = 0;
    if (!under_wayland()) {
        float x = 0, y = 0;
        SDL_GetGlobalMouseState(&x, &y);
        SDL_Point pointer = {(int)x, (int)y};
        display = SDL_GetDisplayForPoint(&pointer);
    }
    return display ? display : SDL_GetPrimaryDisplay();
}

WindowSize screen_size()
{
    if (!knows_displays())
        return {0, 0};
    return size_of_display(display_of_window());
}

std::vector<WindowSize> screen_sizes()
{
    std::vector<WindowSize> sizes;
    int count = 0;
    SDL_DisplayMode **modes = knows_displays() ? SDL_GetFullscreenDisplayModes(display_of_window(), &count) : nullptr;
    for (int i = 0; modes && i < count; i++)
        sizes.push_back(in_pixels(*modes[i]));
    SDL_free(modes);
    return sizes;
}

float screen_rate()
{
    const SDL_DisplayMode *mode = knows_displays() ? SDL_GetDesktopDisplayMode(display_of_window()) : nullptr;
    return mode ? mode->refresh_rate : 0;
}

// (it has the keyboard only once it's there)
bool window_placed() { return window && SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS; }

WindowSize largest_screen_size()
{
    WindowSize largest = {0, 0};
    int count = 0;
    SDL_DisplayID *displays = knows_displays() ? SDL_GetDisplays(&count) : nullptr;
    for (int i = 0; displays && i < count; i++) {
        WindowSize size = size_of_display(displays[i]);
        if ((int64_t)size.width * size.height > (int64_t)largest.width * largest.height)
            largest = size;
    }
    SDL_free(displays);
    return largest;
}

// Under Wayland a window is only there with its first picture, and gets the
// keyboard after that; the game draws none without. So it counts as having it
// until it first does
bool window_focused()
{
    if (!window)
        return false;
    if (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS)
        return had_focus = true;
    return !had_focus && under_wayland();
}

void hold_mouse(bool now)
{
    if (!window || held == now)
        return;
    held = now;
    take_mouse();
}

void show_cursor(bool shown)
{
    if (window)
        shown ? SDL_ShowCursor() : SDL_HideCursor();
}

void keep_awake(bool awake)
{
    if (window)
        awake ? SDL_DisableScreenSaver() : SDL_EnableScreenSaver();
}

Lights keyboard_lights()
{
    SDL_Keymod now = window ? SDL_GetModState() : SDL_KMOD_NUM;
    return {(now & SDL_KMOD_NUM) != 0, (now & SDL_KMOD_CAPS) != 0, (now & SDL_KMOD_SCROLL) != 0};
}

NativeWindow native_window()
{
    if (!window)
        return {NativeWindow::Nothing, nullptr, 0};
    SDL_PropertiesID of = SDL_GetWindowProperties(window);
    if (void *surface = SDL_GetPointerProperty(of, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr))
        return {NativeWindow::Wayland, SDL_GetPointerProperty(of, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr),
                (uintptr_t)surface};
    if (Sint64 number = SDL_GetNumberProperty(of, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0))
        return {NativeWindow::X11, SDL_GetPointerProperty(of, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr),
                (uintptr_t)number};
    return {NativeWindow::Nothing, nullptr, 0};
}

bool draw_natively(bool on)
{
    if (!window || natively == on)
        return window != nullptr;
    end_context();
    natively = on;
    int width, height;
    SDL_GetWindowSize(window, &width, &height);
    bool shown = !(SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN);
    SDL_Window *made = make_window(SDL_GetWindowTitle(window), width, height);
    if (!good(made != nullptr)) {
        natively = !on;
        return false;
    }
    SDL_DestroyWindow(window);
    window = made;
    tell_limits();
    SDL_StartTextInput(window);
    if (full)
        good(SDL_SetWindowFullscreen(window, true));
    take_mouse();
    show_window(shown);
    return true;
}

bool make_context(int depth_bits, int stencil_bits)
{
    if (!window)
        return false;
    end_context();
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, depth_bits);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, stencil_bits);
    context = SDL_GL_CreateContext(window);
    if (!good(context != nullptr) || !good(SDL_GL_MakeCurrent(window, context)))
        return false;
    scaled_start(picture);
    return true;
}

void end_context()
{
    if (context)
        SDL_GL_DestroyContext(context);
    context = nullptr;
}

void show_frame()
{
    if (!context)
        return;
    WindowSize inside = window_inside();
    scaled_frame(picture, inside);
    SDL_GL_SwapWindow(window);
    scaled_next(picture, inside);
}

void swap_interval(int frames)
{
    if (context)
        good(SDL_GL_SetSwapInterval(frames));
}

void *gl_function(const char *name)
{
    // (before there's a context too: the game asks for all as it starts)
    return window && SDL_GL_LoadLibrary(nullptr) ? (void *)SDL_GL_GetProcAddress(name) : nullptr;
}

std::string clipboard_text()
{
    if (!window)
        return std::string();
    char *text = SDL_GetClipboardText();
    std::string made = text ? text : "";
    SDL_free(text);
    return made;
}

bool set_clipboard_text(const std::string &text)
{
    return window && good(SDL_SetClipboardText(text.c_str()));
}

}
