// What the log says of the program's end where that's a mistake: a fault, a
// function nobody has written, or a game that stands still and is told to end.
#include "../platform/error.h"
#include "../platform/system.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "runtime.h"

namespace os = platform::os;

static const int STANDARD_ERROR = 2;    // its number, on any system

static const char BEFORE_IT[] = "what came before it (seconds since the start):\n";

static void report(const char *what, uintptr_t stack)
{
    // The way back last: where the stack is spoilt, looking for it is a fault
    // of its own, and the rest is written by then
    for (int file : {STANDARD_ERROR, platform::log_file()}) {
        if (file < 0)
            continue;
        os::say(file, what);
        if (file != STANDARD_ERROR) {
            os::say(file, BEFORE_IT);
            platform::write_notes(file);
        }
        if (stack)
            os::write_stack(file, stack);
    }
    void *callers[48];
    int count = os::find_callers(callers, 48);
    for (int file : {STANDARD_ERROR, platform::log_file()})
        if (file >= 0) {
            os::say(file, "the way back:\n");
            os::write_callers(file, callers + 1, count - 1);
        }
    if (platform::log_file() >= 0)
        os::say(STANDARD_ERROR, "moon2510: moon2510.log in the player's directory has more\n");
}

bool moon_go_on;

extern "C" void moon_missing(const char *name)
{
    static const char *asked = getenv("MOON_GO_ON");
    if (asked ? atoi(asked) != 0 : moon_go_on) {
        static const char *said[256];
        static int count;
        for (int i = 0; i < count; i++)
            if (said[i] == name)
                return;
        if (count < 256)
            said[count++] = name;
        platform::log_line("gone on without %s", name);
        return;
    }
    fflush(stdout);
    char what[300];
    snprintf(what, sizeof what, "moon2510: not there yet: %s\n", name);
    report(what, 0);
    os::end_at_once(3);
}

void moon_watch_faults() { os::watch_crashes(report); }

// By the first two lines of a report, which are there even if the rest of it never
// came to be written
bool moon_ended_by_mistake(const char *log)
{
    FILE *file = os::open_stream(log, "r");
    if (!file)
        return false;
    char line[400];
    bool begins = true, what = false, found = false;    // begins: a line, not the rest of a long one
    while (!found && fgets(line, sizeof line, file)) {
        found = what && !strcmp(line, BEFORE_IT);
        what = begins && !strncmp(line, "moon2510: ", 10) && strcmp(line, os::TOLD_TO_END) != 0;
        begins = strchr(line, '\n') != nullptr;
    }
    fclose(file);
    return found;
}
