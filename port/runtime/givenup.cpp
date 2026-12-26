// The player told of what the game itself never says: that something couldn't
// be saved, or that a script has a fault.
#include <stdlib.h>
#include "../platform/files.h"
#include "../platform/windows_objects.h"
#include "../../src/messages.h"
#include "../../src/views.h"
#include "../../src/window.h"
#include "runtime.h"

static const char SEE_LOG[] = " See moon2510.log for details.";

// A line where it's played, a box where there is no place for lines. A file's
// name is in the bytes the game gave it, of its code page
static void tell(const std::string &bytes)
{
    std::vector<WCHAR> text;            // (not a wstring: the library's characters have 32 bits)
    for (unsigned char c : bytes)
        text.push_back((WCHAR)platform::wide_of(c));
    text.push_back(0);
    if (!show_message(text.data()))
        show_message_box(text.data(), 0, 0, 0, g_looks[58], 0, 0);
}

// With the turn held, as the game shows its own. All that failed since the last
// frame: a saved game is two files, by its number and by 100000 more (the game as
// it was started, src/saved.cpp), and is told of once
void moon_tell_given_up()
{
    platform::GivenUp note;
    bool game = false, start = false, kept = false;
    while (platform::take_given_up(&note)) {
        size_t dot = note.name.rfind('.');
        std::string name = note.name.substr(0, dot), kind = dot == std::string::npos ? "" : note.name.substr(dot);
        if (kind == ".sav") {
            if (atoi(name.c_str()) >= 100000) {
                start = true;
            } else {
                game = true;
                kept = note.left == platform::GivenUp::OldOne;
            }
            continue;
        }
        static const char *const LEFT[] = {     // by GivenUp's OldOne, NoneBefore, Half
            " Your previous version has been kept.", "",
            " It is incomplete now. Please save it again under a different name."
        };
        tell("\"" + name + "\" could not be saved." + LEFT[note.left] + SEE_LOG);
    }
    while (const char *script = moon_take_stopped_script())     // (once for each, as it goes on)
        tell("The script \"" + std::string(script) + "\" has an error. Parts of this game may not work." + SEE_LOG);
    if (game)
        tell(std::string("The game could not be saved.") + (kept ? " Your previous save has been kept." : "")
             + SEE_LOG);
    else if (start)
        tell(std::string("The game was saved, but some of its data could not be written.") + SEE_LOG);
}
