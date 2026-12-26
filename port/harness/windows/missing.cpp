// What the harness can't do on Windows yet: it says so when it's asked for
#include <stdlib.h>
#include "../play/trace.h"

// (they're tried in copies of the program that fork makes, natives.cpp)
void moon_try_natives(unsigned)
{
    static const bool asked = getenv("MOON_TRY_NATIVES") && (say("MOON_TRY_NATIVES: not on Windows\n"), true);
    (void)asked;
}

// (what they're told comes from a pipe in the file system, pages.cpp)
void pages_frame()
{
    static const bool asked = getenv("MOON_PAGES") && (say("MOON_PAGES: not on Windows\n"), true);
    (void)asked;
}
