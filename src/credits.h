// The credits' window (src/briefing.cpp, src/credits.cpp)
#ifndef CREDITS_H
#define CREDITS_H

#include "string.h"
#include "widgets.h"
#include "window.h"

extern "C" BYTE g_credits_window_released;  // bit 0: the window behind is let go of
extern "C" Dialog *g_credits_window;        // the window
extern "C" Dialog *g_credits_background;    // the one behind it
extern "C" int g_credits_flags;         // bit 0: they're shown
extern "C" int g_credits_scroll;        // how far the first line is scrolled, in pixels
extern "C" int g_credits_text_start;    // the lines shown: where they start in the text
extern "C" int g_credits_text_end;      // and end
extern "C" WideText *g_credits_text; // the text

// The credits' text on their window
class CreditsText : public EditControl {
public:
    CreditsText *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    static const Vftable vftable;
};

// The next line of the credits' file that says something, or 0 (src/briefing.cpp)
extern "C" WCHAR *__stdcall next_credits_line(Stream *file, WCHAR *line);
// Its text added to one, or 0 (src/credits.cpp)
extern "C" int __stdcall add_credits_line(WideText *text);
extern "C" int __stdcall make_credits_controls(Dialog *dialog);  // the window's controls made
// The windows' procedures
extern "C" int __stdcall credits_background_procedure(Dialog *dialog, unsigned message, int id, int param);
extern "C" int __stdcall credits_procedure(Dialog *dialog, unsigned message, int id, int param);

#endif
