// The desktop's clipboard by X. There, a copied text stays with the program
// that has it, and others ask that program for it: so while ours is the last
// one copied, serve_clipboard() has to be called now and then. A connection and a
// window of its own keep the text while the game's window is made anew.
#include "clipboard.h"
#include "../clock.h"
#include <poll.h>
#include <string.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>

namespace platform {

static const uint32_t PATIENCE = 500;   // milliseconds for another program to answer

static Display *display;
static Window window;
static Atom clipboard, targets, utf8, utf8_by_mime, answer;
static std::string copied;
static bool is_ours;                    // nobody has copied anything since

// A program that asked may be gone before it's answered: that's an error of X's,
// which would end the game
static XErrorHandler handler_before;

static int ignore_ours(Display *where, XErrorEvent *error)
{
    return where == display ? 0 : handler_before(where, error);
}

static bool connect()
{
    if (display)
        return true;
    display = XOpenDisplay(nullptr);
    if (!display)
        return false;
    handler_before = XSetErrorHandler(ignore_ours);
    window = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 1, 1, 0, 0, 0);
    clipboard = XInternAtom(display, "CLIPBOARD", False);
    targets = XInternAtom(display, "TARGETS", False);
    utf8 = XInternAtom(display, "UTF8_STRING", False);
    utf8_by_mime = XInternAtom(display, "text/plain;charset=utf-8", False);
    answer = XInternAtom(display, "MOON2510_CLIPBOARD", False);
    return true;
}

// Another program asks for our text, or in which forms it can have it
static void give(const XSelectionRequestEvent &asked)
{
    Atom property = asked.property ? asked.property : asked.target;     // (old programs name none)
    XEvent reply = {};
    reply.xselection.type = SelectionNotify;
    reply.xselection.requestor = asked.requestor;
    reply.xselection.selection = asked.selection;
    reply.xselection.target = asked.target;
    reply.xselection.time = asked.time;
    reply.xselection.property = property;
    if (asked.target == targets) {
        Atom forms[] = {targets, utf8, utf8_by_mime};
        XChangeProperty(display, asked.requestor, property, XA_ATOM, 32, PropModeReplace,
                        (const unsigned char *)forms, sizeof forms / sizeof *forms);
    } else if (asked.target == utf8 || asked.target == utf8_by_mime) {
        XChangeProperty(display, asked.requestor, property, asked.target, 8, PropModeReplace,
                        (const unsigned char *)copied.data(), (int)copied.size());
    } else {
        reply.xselection.property = None;
    }
    XSendEvent(display, asked.requestor, False, 0, &reply);
    XFlush(display);
}

// True for the answer to what we asked for
static bool take(const XEvent &event)
{
    if (event.type == SelectionRequest)
        give(event.xselectionrequest);
    else if (event.type == SelectionClear)
        is_ours = false;
    return event.type == SelectionNotify;
}

void serve_clipboard()
{
    while (display && XPending(display)) {
        XEvent event;
        XNextEvent(display, &event);
        take(event);
    }
}

static bool wait_for_answer(XEvent *event)
{
    uint32_t start = clock_milliseconds();
    for (;;) {
        while (XPending(display)) {
            XNextEvent(display, event);
            if (take(*event))
                return true;
        }
        uint32_t waited = clock_milliseconds() - start;
        if (waited >= PATIENCE)
            return false;
        pollfd connection = {ConnectionNumber(display), POLLIN, 0};
        poll(&connection, 1, (int)(PATIENCE - waited));
    }
}

std::string clipboard_text()
{
    if (!connect())
        return copied;
    serve_clipboard();
    if (is_ours)
        return copied;
    XConvertSelection(display, clipboard, utf8, answer, window, CurrentTime);
    XEvent event;
    if (!wait_for_answer(&event) || event.xselection.property == None)
        return "";
    // A text too long for one answer comes in pieces, with another type: not taken
    Atom type;
    int format;
    unsigned long size = 0, rest;
    unsigned char *bytes = nullptr;
    XGetWindowProperty(display, window, answer, 0, 0x100000, True, utf8, &type, &format, &size, &rest, &bytes);
    std::string text;
    if (bytes && type == utf8 && format == 8)
        text.assign((const char *)bytes, size);
    if (bytes)
        XFree(bytes);
    return text;
}

bool set_clipboard_text(const std::string &text)
{
    copied = text;
    if (!connect())
        return false;
    XSetSelectionOwner(display, clipboard, window, CurrentTime);
    is_ours = XGetSelectionOwner(display, clipboard) == window;
    return is_ours;
}

}
