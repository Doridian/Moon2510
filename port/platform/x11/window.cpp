// The window and its events by Xlib and GLX, for the 32-bit build where there
// is no 32-bit SDL3; under Wayland by Xwayland. The clipboard is the program's
// own, and a message box is a line of the log (headless/).
//
// Two keys are the window's own and the game isn't told: control, alt and G
// lets the mouse go, until a button is pressed in the window; alt and return
// goes to the whole screen and back.
#include "../clock.h"
#include "../error.h"
#include "../events.h"
#include "../scaled.h"
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <GL/glx.h>
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XInput2.h>
#include <X11/keysym.h>

namespace platform {

static Display *display;
static Window window;
static XVisualInfo *visual;
static GLXContext context;
static Atom close_message;
static bool managed;                    // there's a window manager
static Atom state, state_full;
static KeyCode mouse_key;               // the key that lets the mouse go
static bool pressed[256];               // the keys, by X's numbers
static uint8_t told_as[256];            // and what each was told as
static bool buttons[3];
static WindowSize inside;               // the window's size
static WindowSize picture;              // the game's
static bool wanted, mapped;             // to be shown, and shown
static bool natively;                   // drawn on without a context
static bool full;                       // over the whole screen
static bool focused;
static bool held;                       // the mouse is to be the window's own,
static bool grabbed;                    // it is,
static bool let_go;                     // the player has let it go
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

static void grab_mouse();
static void free_mouse();

// The window's own keys, as they're pressed
static bool own_key(const XKeyEvent *event, KeySym name)
{
    if (!(event->state & Mod1Mask))
        return false;
    if (event->state & ControlMask && (name == XK_g || name == XK_G)) {
        let_go = !let_go;
        let_go ? free_mouse() : grab_mouse();
        return true;
    }
    if (!(event->state & ControlMask) && name == XK_Return) {
        fill_screen(!full);
        return true;
    }
    return false;
}

static void push_key(XKeyEvent *from, bool down)
{
    int code = from->keycode & 0xff;
    if (pressed[code] == down)          // a key that repeats is only pressed again and again
        return;
    pressed[code] = down;
    Event event = {};
    event.kind = Event::Key;
    event.time = time_of(from->time);
    event.down = down;
    event.key = down ? key_of(from) : told_as[code];
    event.windows_key = american_key(event.key);
    char text[4];
    KeySym name;
    // (Delete is a character to X11, and none to Windows)
    if (XLookupString(from, text, sizeof text, &name, nullptr) == 1 && down && text[0] != 0x7f)
        event.text[0] = (unsigned char)text[0];
    if (name >= XK_a && name <= XK_z)
        event.windows_key = (int)(name - XK_a) + 'A';
    if (down && own_key(from, XLookupKeysym(from, 0)))
        event.key = 0;
    told_as[code] = (uint8_t)event.key;
    if (event.key)
        push_event(event);
}

// What's let go of while another window has the keyboard isn't told
static void release_all()
{
    Event event = {};
    event.time = clock_milliseconds();
    event.kind = Event::Key;
    for (int code = 0; code < 256; code++) {
        event.key = told_as[code];
        event.windows_key = american_key(event.key);
        if (pressed[code] && event.key)
            push_event(event);
        pressed[code] = false;
    }
    event.kind = Event::Button;
    event.windows_key = 0;
    for (int button = 0; button < 3; button++) {
        event.key = button;
        if (buttons[button])
            push_event(event);
        buttons[button] = false;
    }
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

// How far the mouse itself moves, by XInput 2's library if it's there: where
// the pointer is, and is put, has no part in that. A device that gives places
// and not movements (a tablet, a virtual machine's mouse) counts by the pointer
static int raw_events;                  // the extension's number, 0 without it
static bool raw_counts;                 // the last movement was one of those
static signed char movements[256];      // whether a device gives those, by its number: 0, not asked yet
static double part_x, part_y;           // what's left of a pixel
static decltype(&XIQueryDevice) query_device;
static decltype(&XIFreeDeviceInfo) free_devices;

static void find_raw_motion()
{
    raw_events = 0;
    raw_counts = false;
    static void *library = getenv("MOON_NO_XINPUT") ? nullptr : dlopen("libXi.so.6", RTLD_NOW);
    if (!library)
        return;
    auto version = (decltype(&XIQueryVersion))dlsym(library, "XIQueryVersion");
    auto select = (decltype(&XISelectEvents))dlsym(library, "XISelectEvents");
    query_device = (decltype(&XIQueryDevice))dlsym(library, "XIQueryDevice");
    free_devices = (decltype(&XIFreeDeviceInfo))dlsym(library, "XIFreeDeviceInfo");
    int number, event, error, major = 2, minor = 2;     // before 2.1 a grab keeps them back
    if (!version || !select || !query_device || !free_devices
        || !XQueryExtension(display, "XInputExtension", &number, &event, &error)
        || version(display, &major, &minor) != Success || major * 100 + minor < 201)
        return;
    unsigned char bits[XIMaskLen(XI_LASTEVENT)] = {};
    XISetMask(bits, XI_RawMotion);
    XIEventMask mask = {XIAllMasterDevices, sizeof bits, bits};
    if (select(display, DefaultRootWindow(display), &mask, 1) == Success)
        raw_events = number;
}

// Whether a device's first two axes are movements; asked for once for each
static bool gives_movements(int device)
{
    if (device < 0 || device >= 256)
        return false;
    if (!movements[device]) {
        int count = 0, axes = 0;
        XIDeviceInfo *info = query_device(display, device, &count);
        for (int i = 0; info && i < info->num_classes; i++) {
            const XIValuatorClassInfo *axis = (const XIValuatorClassInfo *)info->classes[i];
            if (axis->type == XIValuatorClass && axis->number < 2 && axis->mode == XIModeRelative)
                axes++;
        }
        if (info)
            free_devices(info);
        movements[device] = axes == 2 ? 1 : -1;
    }
    return movements[device] > 0;
}

static void push_raw(const XIRawEvent *raw)
{
    if (!grabbed)
        return;
    raw_counts = gives_movements(raw->sourceid);
    if (!raw_counts)
        return;
    const double *value = raw->valuators.values;
    for (int axis = 0; axis < 2 && axis < raw->valuators.mask_len * 8; axis++)
        if (XIMaskIsSet(raw->valuators.mask, axis))
            (axis ? part_y : part_x) += *value++;
    Event event = {};
    event.kind = Event::Motion;
    event.time = time_of(raw->time);
    event.x = (int)part_x;
    event.y = (int)part_y;
    part_x -= event.x;
    part_y -= event.y;
    if (event.x || event.y)
        push_event(event);
}

static void grab_mouse()
{
    if (!mapped || grabbed)
        return;
    // It fails while another has it, a menu of the desktop's for one:
    // pump_events tries again. All of it goes to the one window (False): with
    // True the server gives each raw movement twice
    grabbed = XGrabPointer(display, window, False, PointerMotionMask | ButtonPressMask | ButtonReleaseMask,
                           GrabModeAsync, GrabModeAsync, window, no_cursor, CurrentTime) == GrabSuccess;
    memset(movements, 0, sizeof movements);     // there may be another mouse by now
    if (grabbed)
        centre_mouse();
}

static void free_mouse()
{
    if (grabbed)
        XUngrabPointer(display, CurrentTime);
    grabbed = false;
}

static void push_motion(int x, int y, Time time, unsigned long serial)
{
    if (held && let_go)                 // it's the desktop's
        return;
    bool before = (long)(serial - centred) < 0;
    int &from_x = before ? before_x : mouse_x, &from_y = before ? before_y : mouse_y;
    Event event = {};
    event.kind = Event::Motion;
    event.time = time_of(time);
    event.x = x - from_x;
    event.y = y - from_y;
    from_x = x;
    from_y = y;
    if ((event.x || event.y) && !(grabbed && raw_counts))
        push_event(event);
    // Held, it never comes near an edge, which would cut a movement short
    if (grabbed && !before && (abs(x - inside.width / 2) > inside.width / 5
                               || abs(y - inside.height / 2) > inside.height / 5))
        centre_mouse();
}

static void push_button(unsigned button, bool down, Time time)
{
    if (held && let_go) {
        // The press that takes the mouse back is no more than that
        if (down && button <= Button3) {
            let_go = false;
            grab_mouse();
        }
        return;
    }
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
    if (event.kind == Event::Button) {
        if (buttons[event.key] == down)
            return;
        buttons[event.key] = down;
    }
    push_event(event);
}

void pump_events()
{
    while (display && XPending(display)) {
        XEvent event;
        XNextEvent(display, &event);
        switch (event.type) {
        case GenericEvent:
            if (raw_events && event.xcookie.extension == raw_events && XGetEventData(display, &event.xcookie)) {
                if (event.xcookie.evtype == XI_RawMotion)
                    push_raw((const XIRawEvent *)event.xcookie.data);
                XFreeEventData(display, &event.xcookie);
            }
            break;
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
                let_go = false;
                release_all();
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
        case MappingNotify:
            XRefreshKeyboardMapping(&event.xmapping);
            break;
        }
    }
    if (held && !let_go && focused)
        grab_mouse();
}

// The player can make it another size: the picture is drawn as large as
// fits, in its own shape
static void tell_hints()
{
    XSizeHints hints = {};
    hints.flags = PMinSize | PAspect;
    hints.min_width = 320;
    hints.min_height = 240;
    hints.min_aspect = hints.max_aspect = {picture.width, picture.height};
    if (full)
        hints.flags = PMinSize;
    XSetWMNormalHints(display, window, &hints);
}

// The monitors, by XRandR's library if it's there: the display is all of them
// together
struct Monitor {                        // XRRMonitorInfo
    Atom name;
    int primary, automatic, outputs, x, y, width, height, width_mm, height_mm;
    void *list;
};

static Monitor find_monitor(Display *on)
{
    int screen = DefaultScreen(on);
    Monitor found = {};
    found.width = DisplayWidth(on, screen);
    found.height = DisplayHeight(on, screen);
    static void *library = dlopen("libXrandr.so.2", RTLD_NOW);
    if (!library)
        return found;
    auto version = (int (*)(Display *, int *, int *))dlsym(library, "XRRQueryVersion");
    auto list = (Monitor *(*)(Display *, Window, int, int *))dlsym(library, "XRRGetMonitors");
    auto free_list = (void (*)(Monitor *))dlsym(library, "XRRFreeMonitors");
    int major = 0, minor = 0, count = 0;
    if (!version || !list || !free_list || !version(on, &major, &minor) || major * 100 + minor < 105)
        return found;
    Monitor *all = list(on, RootWindow(on, screen), True, &count);
    for (int i = 0; i < count; i++)
        if (!i || all[i].primary)
            found = all[i];
    if (all)
        free_list(all);
    return found;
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
    // (a window manager says so by a window of its own)
    Atom type;
    int format;
    unsigned long items = 0, rest;
    unsigned char *value = nullptr;
    XGetWindowProperty(display, RootWindow(display, root),
                       XInternAtom(display, "_NET_SUPPORTING_WM_CHECK", False), 0, 1, False, XA_WINDOW,
                       &type, &format, &items, &rest, &value);
    if (value)
        XFree(value);
    managed = items > 0;
    state = XInternAtom(display, "_NET_WM_STATE", False);
    state_full = XInternAtom(display, "_NET_WM_STATE_FULLSCREEN", False);
    // The game asks for no smoothed edges; a driver may still give them, as Wine's does
    const char *set = getenv("MOON_SAMPLES");
    int samples = set ? atoi(set) : 0;
    int kind[] = {GLX_RGBA, GLX_DOUBLEBUFFER, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8,
                    GLX_DEPTH_SIZE, 24, GLX_STENCIL_SIZE, 8,
                    GLX_SAMPLE_BUFFERS, samples > 0, GLX_SAMPLES, samples, None};
    visual = glXChooseVisual(display, root, kind);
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
    inside = picture = {width, height};
    XStoreName(display, window, title);
    char name[] = "moon2510";
    XClassHint hint = {name, name};
    XSetClassHint(display, window, &hint);
    close_message = XInternAtom(display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(display, window, &close_message, 1);
    XkbSetDetectableAutoRepeat(display, True, nullptr);
    find_raw_motion();
    tell_hints();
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
    focused = held = grabbed = let_go = wanted = mapped = natively = full = false;
    memset(pressed, 0, sizeof pressed);
    memset(buttons, 0, sizeof buttons);
}

bool window_open() { return window != None; }

// It has its size and its place before it's first seen: the game makes it 640
// by 480 and changes that at once, and the window manager would be behind
static void map_window()
{
    XWindowAttributes now;
    XMapRaised(display, window);
    for (int tries = 0; tries < 100; tries++) {
        XSync(display, False);
        if (XGetWindowAttributes(display, window, &now) && now.map_state == IsViewable) {
            // Without a window manager nobody else gives it the keyboard
            if (!managed)
                XSetInputFocus(display, window, RevertToParent, CurrentTime);
            XFlush(display);
            break;
        }
        clock_sleep(10);
    }
    mapped = true;
}

// (a window that nothing draws on is shown once something does)
void show_window(bool shown)
{
    if (!window)
        return;
    wanted = shown;
    if (!shown) {
        free_mouse();
        XUnmapWindow(display, window);
        XFlush(display);
        mapped = false;
    } else if ((context || natively) && !mapped) {
        map_window();
    }
}

NativeWindow native_window()
{
    return {window ? NativeWindow::X11 : NativeWindow::Nothing, display, window};
}

bool draw_natively(bool on)
{
    natively = on && window;
    if (natively && wanted && !mapped)
        map_window();
    return natively == on;
}

WindowSize window_inside() { return window ? inside : WindowSize{0, 0}; }

void size_window(int width, int height)
{
    if (!window || width <= 0 || height <= 0)
        return;
    picture = {width, height};
    tell_hints();
    if (full)
        return;
    XResizeWindow(display, window, width, height);
    XSync(display, False);
    inside = {width, height};
}

// Where it goes is the window manager's, or the player's
void move_window(int, int) {}

void fill_screen(bool filled)
{
    if (!window || full == filled)
        return;
    full = filled;
    tell_hints();
    if (!managed) {
        Monitor on = find_monitor(display);
        WindowSize size = filled ? WindowSize{on.width, on.height} : picture;
        XMoveResizeWindow(display, window, filled ? on.x : 0, filled ? on.y : 0, size.width, size.height);
    } else if (mapped) {
        XEvent ask = {};
        ask.xclient.type = ClientMessage;
        ask.xclient.window = window;
        ask.xclient.message_type = state;
        ask.xclient.format = 32;
        ask.xclient.data.l[0] = filled;
        ask.xclient.data.l[1] = (long)state_full;
        ask.xclient.data.l[3] = 1;      // a program asks
        XSendEvent(display, DefaultRootWindow(display), False,
                   SubstructureNotifyMask | SubstructureRedirectMask, &ask);
    } else {
        XChangeProperty(display, window, state, XA_ATOM, 32, PropModeReplace,
                        (unsigned char *)&state_full, filled);
    }
    XSync(display, False);
}

WindowSize window_size() { return window ? picture : WindowSize{0, 0}; }

WindowSize screen_size()
{
    Display *on = display ? display : XOpenDisplay(nullptr);
    if (!on)
        return {0, 0};
    Monitor found = find_monitor(on);
    if (on != display)
        XCloseDisplay(on);
    return {found.width, found.height};
}

bool window_focused() { return window && focused; }

void hold_mouse(bool now)
{
    if (!window || held == now)
        return;
    held = now;
    if (held && !let_go)
        grab_mouse();
    else
        free_mouse();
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
    if (context && wanted && !mapped)
        map_window();
    if (context && glXMakeCurrent(display, window, context)) {
        scaled_start(picture);
        return true;
    }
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
    if (!context)
        return;
    scaled_frame(picture, inside);
    glXSwapBuffers(display, window);
    scaled_next(picture, inside);
}

// Each driver has its own way
void swap_interval(int frames)
{
    if (!context)
        return;
    const char *has = glXQueryExtensionsString(display, DefaultScreen(display));
    auto find = [has](const char *extension, const char *name) {
        return has && strstr(has, extension) ? (void *)glXGetProcAddress((const GLubyte *)name) : nullptr;
    };
    if (void *set = find("GLX_EXT_swap_control", "glXSwapIntervalEXT"))
        ((void (*)(Display *, GLXDrawable, int))set)(display, window, frames);
    else if (void *set = find("GLX_MESA_swap_control", "glXSwapIntervalMESA"))
        ((int (*)(unsigned))set)((unsigned)frames);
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
