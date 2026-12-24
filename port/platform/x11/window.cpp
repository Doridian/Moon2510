// The window and its events by Xlib and GLX, for the 32-bit build where there
// is no 32-bit SDL3. The clipboard is the program's own, and a message box is a
// line of the log (headless/).
#include "../clock.h"
#include "../error.h"
#include "../events.h"
#include <stdlib.h>
#include <string.h>
#include <GL/glx.h>
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

namespace platform {

static Display *display;
static Window window;
static XVisualInfo *visual;
static GLXContext context;
static Atom close_message;
static bool pressed[256];               // the keys, by X's numbers
static WindowSize inside;
static bool focused;
static bool held;                       // the mouse
static int mouse_x, mouse_y;            // where it was last
static Cursor no_cursor;
static std::string clipboard;

// When it happened, by our clock: the server counts milliseconds too, from
// another start. An event that came at once says how far they're apart
static uint32_t time_of(Time server)
{
    static bool known;
    static uint32_t apart;
    uint32_t now = clock_milliseconds(), found = now - (uint32_t)server;
    if (!known || (int32_t)(found - apart) < 0)
        apart = found;
    known = true;
    return (uint32_t)server + apart;
}

// DirectInput's numbers are the keyboard's own, which X has 8 higher up to
// F12; the others by their names
static int key_of(XKeyEvent *event)
{
    static const struct { KeySym name; uint8_t key; } others[] = {
        {XK_KP_Enter, 0x9c}, {XK_Control_R, 0x9d}, {XK_KP_Divide, 0xb5}, {XK_Print, 0xb7},
        {XK_Alt_R, 0xb8}, {XK_ISO_Level3_Shift, 0xb8}, {XK_Pause, 0xc5}, {XK_Home, 0xc7},
        {XK_Up, 0xc8}, {XK_Prior, 0xc9}, {XK_Left, 0xcb}, {XK_Right, 0xcd}, {XK_End, 0xcf},
        {XK_Down, 0xd0}, {XK_Next, 0xd1}, {XK_Insert, 0xd2}, {XK_Delete, 0xd3},
        {XK_Super_L, 0xdb}, {XK_Super_R, 0xdc}, {XK_Menu, 0xdd},
    };
    int code = (int)event->keycode - 8;
    if (code > 0 && code <= 0x58)
        return code;
    KeySym name = XLookupKeysym(event, 0);
    for (const auto &one : others)
        if (one.name == name)
            return one.key;
    return 0;
}

static void push_key(XKeyEvent *from, bool down)
{
    bool &was = pressed[from->keycode & 0xff];
    if (was == down)                    // a key that repeats is only pressed again and again
        return;
    was = down;
    Event event = {};
    event.kind = Event::Key;
    event.time = time_of(from->time);
    event.down = down;
    event.key = key_of(from);
    event.windows_key = american_key(event.key);
    char text[4];
    KeySym name;
    if (XLookupString(from, text, sizeof text, &name, nullptr) == 1 && down)
        event.text[0] = (unsigned char)text[0];
    if (name >= XK_a && name <= XK_z)
        event.windows_key = (int)(name - XK_a) + 'A';
    if (event.key)
        push_event(event);
}

// The mouse put in the middle. What it did before the server came to that is
// still on its way, and counts from where it was
static unsigned long centred;           // the request that did it
static int before_x, before_y;          // where the last movement before it ended

static void centre_mouse()
{
    before_x = mouse_x;
    before_y = mouse_y;
    mouse_x = inside.width / 2;
    mouse_y = inside.height / 2;
    centred = NextRequest(display);
    XWarpPointer(display, None, window, 0, 0, 0, 0, mouse_x, mouse_y);
}

static void push_motion(int x, int y, Time time, unsigned long serial)
{
    bool before = (long)(serial - centred) < 0;
    int &from_x = before ? before_x : mouse_x, &from_y = before ? before_y : mouse_y;
    Event event = {};
    event.kind = Event::Motion;
    event.time = time_of(time);
    event.x = x - from_x;
    event.y = y - from_y;
    from_x = x;
    from_y = y;
    if (event.x || event.y)
        push_event(event);
    // Held, it never comes to an edge that would stop it
    if (held && !before && (x <= 0 || y <= 0 || x >= inside.width - 1 || y >= inside.height - 1))
        centre_mouse();
}

static void push_button(unsigned button, bool down, Time time)
{
    Event event = {};
    event.time = time_of(time);
    event.down = down;
    event.kind = Event::Button;
    switch (button) {
    case Button1:
        break;
    case Button2:
        event.key = 2;
        break;
    case Button3:
        event.key = 1;
        break;
    case Button4:
    case Button5:
        if (!down)
            return;
        event.kind = Event::Wheel;
        event.down = false;
        event.x = button == Button4 ? 120 : -120;
        break;
    default:
        return;
    }
    push_event(event);
}

static void push_window(Event::Kind kind, bool down, int x, int y)
{
    Event event = {};
    event.kind = kind;
    event.time = clock_milliseconds();
    event.down = down;
    event.x = x;
    event.y = y;
    push_event(event);
}

void pump_events()
{
    while (display && XPending(display)) {
        XEvent event;
        XNextEvent(display, &event);
        switch (event.type) {
        case KeyPress:
            push_key(&event.xkey, true);
            break;
        case KeyRelease:
            push_key(&event.xkey, false);
            break;
        case MotionNotify:
            push_motion(event.xmotion.x, event.xmotion.y, event.xmotion.time, event.xmotion.serial);
            break;
        case ButtonPress:
        case ButtonRelease:
            push_button(event.xbutton.button, event.type == ButtonPress, event.xbutton.time);
            break;
        case FocusIn:
        case FocusOut:
            if (focused != (event.type == FocusIn)) {
                focused = !focused;
                memset(pressed, 0, sizeof pressed);     // what's let go of elsewhere isn't told
                push_window(Event::Focus, focused, 0, 0);
            }
            break;
        case ConfigureNotify:
            if (event.xconfigure.width != inside.width || event.xconfigure.height != inside.height) {
                inside = {event.xconfigure.width, event.xconfigure.height};
                push_window(Event::Resized, false, inside.width, inside.height);
            }
            break;
        case ClientMessage:
            if ((Atom)event.xclient.data.l[0] == close_message)
                push_window(Event::Close, false, 0, 0);
            break;
        }
    }
}

// The player can't make it another size: the game has its own list of them
static void keep_size(int width, int height)
{
    XSizeHints hints = {};
    hints.flags = PMinSize | PMaxSize;
    hints.min_width = hints.max_width = width;
    hints.min_height = hints.max_height = height;
    XSetWMNormalHints(display, window, &hints);
}

bool open_window(const char *title, int width, int height)
{
    close_window();
    display = XOpenDisplay(nullptr);
    if (!display) {
        set_last_error("no X display");
        return false;
    }
    int root = DefaultScreen(display);
    // The game asks for no smoothed edges; a driver may still give them, as Wine's does
    const char *set = getenv("MOON_SAMPLES");
    int samples = set ? atoi(set) : 0;
    int wanted[] = {GLX_RGBA, GLX_DOUBLEBUFFER, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8,
                    GLX_DEPTH_SIZE, 24, GLX_STENCIL_SIZE, 8,
                    GLX_SAMPLE_BUFFERS, samples > 0, GLX_SAMPLES, samples, None};
    visual = glXChooseVisual(display, root, wanted);
    if (!visual) {
        set_last_error("the X display has no OpenGL of 24 bits, twice, with depth and stencil");
        close_window();
        return false;
    }
    XSetWindowAttributes about = {};
    about.colormap = XCreateColormap(display, RootWindow(display, root), visual->visual, AllocNone);
    about.event_mask = KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask
        | PointerMotionMask | FocusChangeMask | StructureNotifyMask;
    window = XCreateWindow(display, RootWindow(display, root), 0, 0, width, height, 0, visual->depth,
                           InputOutput, visual->visual, CWColormap | CWBorderPixel | CWEventMask, &about);
    inside = {width, height};
    XStoreName(display, window, title);
    char name[] = "moon2510";
    XClassHint hint = {name, name};
    XSetClassHint(display, window, &hint);
    close_message = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &close_message, 1);
    XkbSetDetectableAutoRepeat(display, True, nullptr);
    memset(pressed, 0, sizeof pressed);
    keep_size(width, height);
    char nothing = 0;
    Pixmap empty = XCreateBitmapFromData(display, window, &nothing, 1, 1);
    XColor black = {};
    no_cursor = XCreatePixmapCursor(display, empty, empty, &black, &black, 0, 0);
    XFreePixmap(display, empty);
    return true;
}

void close_window()
{
    if (!display)
        return;
    end_context();
    if (visual)
        XFree(visual);
    XCloseDisplay(display);             // with all that was made on it
    display = nullptr;
    visual = nullptr;
    window = None;
    focused = held = false;
}

bool window_open() { return window != None; }

void show_window(bool shown)
{
    if (!window)
        return;
    if (!shown) {
        XUnmapWindow(display, window);
        XFlush(display);
        return;
    }
    XWindowAttributes now;
    XMapRaised(display, window);
    // Without a window manager nobody else gives it the keyboard
    for (int tries = 0; tries < 100; tries++) {
        XSync(display, False);
        if (XGetWindowAttributes(display, window, &now) && now.map_state == IsViewable) {
            XSetInputFocus(display, window, RevertToParent, CurrentTime);
            XFlush(display);
            return;
        }
        clock_sleep(10);
    }
}

void size_window(int width, int height)
{
    if (!window || width <= 0 || height <= 0)
        return;
    keep_size(width, height);
    XResizeWindow(display, window, width, height);
    XSync(display, False);
    inside = {width, height};
}

void move_window(int x, int y)
{
    if (window)
        XMoveWindow(display, window, x, y);
}

void fill_screen(bool filled)
{
    if (!window || !filled)
        return;
    WindowSize size = screen_size();
    move_window(0, 0);
    size_window(size.width, size.height);
}

WindowSize window_size() { return window ? inside : WindowSize{0, 0}; }

WindowSize screen_size()
{
    if (!display)
        return {0, 0};
    return {DisplayWidth(display, DefaultScreen(display)), DisplayHeight(display, DefaultScreen(display))};
}

bool window_focused() { return window && focused; }

void hold_mouse(bool now)
{
    if (!window || held == now)
        return;
    held = now;
    if (held)
        XGrabPointer(display, window, True, PointerMotionMask | ButtonPressMask | ButtonReleaseMask,
                     GrabModeAsync, GrabModeAsync, window, no_cursor, CurrentTime);
    else
        XUngrabPointer(display, CurrentTime);
    if (held)
        centre_mouse();
}

void show_cursor(bool shown)
{
    if (window)
        shown ? XUndefineCursor(display, window) : XDefineCursor(display, window, no_cursor);
}

void keep_awake(bool) {}

Lights keyboard_lights()
{
    XKeyboardState state = {};
    if (display)
        XGetKeyboardControl(display, &state);
    return {(state.led_mask & 2) != 0, (state.led_mask & 1) != 0, (state.led_mask & 4) != 0};
}

// (the window's visual has settled the bits: 24 and 8)
bool make_context(int, int)
{
    if (!window)
        return false;
    end_context();
    context = glXCreateContext(display, visual, nullptr, True);
    if (context && glXMakeCurrent(display, window, context))
        return true;
    end_context();
    set_last_error("GLX makes no context");
    return false;
}

void end_context()
{
    if (!context)
        return;
    glXMakeCurrent(display, None, nullptr);
    glXDestroyContext(display, context);
    context = nullptr;
}

void show_frame()
{
    if (context)
        glXSwapBuffers(display, window);
}

void swap_interval(int frames)
{
    typedef int (*Set)(unsigned);
    Set set = context ? (Set)glXGetProcAddress((const GLubyte *)"glXSwapIntervalMESA") : nullptr;
    if (set)
        set((unsigned)frames);
}

void *gl_function(const char *name)
{
    return window ? (void *)glXGetProcAddress((const GLubyte *)name) : nullptr;
}

std::string clipboard_text() { return clipboard; }

bool set_clipboard_text(const std::string &text)
{
    clipboard = text;
    return true;
}

}
