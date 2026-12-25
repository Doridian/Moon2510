// x11/clipboard.cpp between two programs: this one, and itself started again.
// Without a display there's nothing to test.
#include "../../x11/clipboard.h"
#include <stdio.h>
#include <string.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>

using namespace platform;

static const char SHORT[] = "https://10.0.0.1:2510/moon2510#k\xc3\xa4y";

static std::string text_of(size_t size) { return std::string(size, 'x') + SHORT; }

// Asks for the text, and is gone before it can come
static int ask_and_leave()
{
    Display *display = XOpenDisplay(nullptr);
    Window window = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, 1, 1, 0, 0, 0);
    XConvertSelection(display, XInternAtom(display, "CLIPBOARD", False), XInternAtom(display, "UTF8_STRING", False),
                      XA_PRIMARY, window, CurrentTime);
    XSync(display, False);
    XCloseDisplay(display);
    return 0;
}

// Copies a text and gives it for two seconds
static int copy_and_serve()
{
    if (!set_clipboard_text(SHORT))
        return 1;
    for (int i = 0; i < 2000; i++) {
        serve_clipboard();
        usleep(1000);
    }
    return 0;
}

// Another program does `what` while this one serves
static bool other(const char *program, const char *what, size_t size = 0)
{
    pid_t child = fork();
    if (!child) {
        execl(program, program, what, std::to_string(size).c_str(), nullptr);
        _exit(9);
    }
    int status = 0;
    while (!waitpid(child, &status, WNOHANG)) {
        serve_clipboard();
        usleep(1000);
    }
    return status == 0;
}

int main(int count, char **arguments)
{
    size_t size = count > 2 ? std::stoul(arguments[2]) : 0;
    if (count > 1 && !strcmp(arguments[1], "read"))
        return clipboard_text() == text_of(size) ? 0 : 1;
    if (count > 1 && !strcmp(arguments[1], "leave"))
        return ask_and_leave();
    if (count > 1)
        return copy_and_serve();

    if (!getenv("DISPLAY")) {
        puts("x11      not run: no display here");
        return 0;
    }
    bool good = set_clipboard_text(SHORT) && clipboard_text() == SHORT;
    good = other(arguments[0], "read") && good;
    good = set_clipboard_text(text_of(100000)) && other(arguments[0], "read", 100000) && good;
    good = other(arguments[0], "leave") && other(arguments[0], "read", 100000) && good;
    pid_t child = fork();
    if (!child)
        execl(arguments[0], arguments[0], "copy", nullptr);
    std::string there;
    for (int i = 0; i < 100 && there != SHORT; i++) {
        usleep(20000);
        there = clipboard_text();
    }
    good = there == SHORT && good;
    waitpid(child, nullptr, 0);         // whoever had it is gone, and so is the text
    good = clipboard_text().empty() && good;
    puts(good ? "x11      the clipboard: good" : "x11      the clipboard: BAD");
    return good ? 0 : 1;
}
