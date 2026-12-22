// The credits' window (src/briefing.cpp, src/credits.cpp)
#ifndef CREDITS_H
#define CREDITS_H

#include "string.h"
#include "widgets.h"
#include "window.h"

extern "C" BYTE DAT_00a3c960;           // bit 0: the window behind is let go of
extern "C" Class_0073b1bc *DAT_00a3c964;    // the window
extern "C" Class_0073b1bc *DAT_00a3c968;    // the one behind it
extern "C" int DAT_00a3c96c;            // bit 0: they're shown
extern "C" int DAT_00a3c970;            // how far the first line is scrolled, in pixels
extern "C" int DAT_00a3c974;            // the lines shown: where they start in the text
extern "C" int DAT_00a3c978;            // and end
extern "C" LSType_00715ff0 *DAT_00a3c97c; // the text

// The credits' text on their window
class Class_0073b100 : public Class_0073b97c {
public:
    Class_0073b100 *FUN_00626560(unsigned flags);   // slot 0: the deleting destructor

    static const Vftable vftable;
};

// The next line of the credits' file that says something, or 0 (src/briefing.cpp)
extern "C" WCHAR *__stdcall FUN_00626cd0(Class_0073d078 *file, WCHAR *line);
// Its text added to one, or 0 (src/credits.cpp)
extern "C" int __stdcall FUN_00626590(LSType_00715ff0 *text);
extern "C" int __stdcall FUN_00626090(Class_0073b1bc *dialog);  // the window's controls made
// The windows' procedures
extern "C" int __stdcall FUN_00625900(Class_0073b1bc *dialog, unsigned message, int a, int b);
extern "C" int __stdcall FUN_006259f0(Class_0073b1bc *dialog, unsigned message, int a, int b);

#endif
