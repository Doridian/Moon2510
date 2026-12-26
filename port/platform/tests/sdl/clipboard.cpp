// The clipboard between two programs: this one, and itself started again. It
// takes a display, one of its own (tools/platform_check.py)
#include "../../clock.h"
#include "../../error.h"
#include "../../events.h"
#include "../../window.h"
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "clipboard.h"

using namespace platform;

static const char SHORT[] = "https://10.0.0.1:2510/moon2510#k\xc3\xa4y";

static std::string text_of(size_t size) { return std::string(size, 'x') + SHORT; }

static pid_t started(const char *program, const char *what, size_t size)
{
    pid_t child = fork();
    if (!child) {
        execl(program, program, what, std::to_string(size).c_str(), nullptr);
        _exit(9);
    }
    return child;
}

// Another program reads what this one has, which goes on as the game does
static bool other_reads(const char *program, size_t size)
{
    pid_t child = started(program, "read", size);
    int status = 0;
    while (!waitpid(child, &status, WNOHANG)) {
        pump_events();
        clock_sleep(1);
    }
    return status == 0;
}

// The game's window has been there for long before anything is copied. Until SDL has read X's
// first events it takes a change of the clipboard before its time for one after its own copy,
// and lets go of that
static void go_on(int milliseconds)
{
    for (int i = 0; i < milliseconds; i++) {
        pump_events();
        clock_sleep(1);
    }
}

int test_clipboard(int count, char **arguments)
{
    const char *what = arguments[1];
    size_t size = count > 2 ? std::stoul(arguments[2]) : 0;
    bool good = open_window("clipboard", 320, 240);
    go_on(100);
    if (!strcmp(what, "read"))
        return good && clipboard_text() == text_of(size) ? 0 : 1;
    if (!strcmp(what, "copy")) {        // and gives it for two seconds
        good = good && set_clipboard_text(SHORT);
        go_on(2000);
        return good ? 0 : 1;
    }
    good = good && set_clipboard_text(SHORT) && clipboard_text() == SHORT && other_reads(arguments[0], 0);
    good = good && set_clipboard_text(text_of(100000)) && other_reads(arguments[0], 100000)
        && other_reads(arguments[0], 100000);
    pid_t child = started(arguments[0], "copy", 0);
    std::string there;
    for (int i = 0; i < 100 && there != SHORT; i++) {
        clock_sleep(20);
        pump_events();
        there = clipboard_text();
    }
    good = there == SHORT && good;
    waitpid(child, nullptr, 0);
    printf("sdl      the clipboard: %s\n", good ? "ok" : "FAILED");
    return good ? 0 : 1;
}
