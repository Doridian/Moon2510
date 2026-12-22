// The saved games: written and read (src/saved.cpp), under numbers and names
#ifndef E2150_SAVED_H
#define E2150_SAVED_H

#include <windows.h>
#include "position.h"
#include "string.h"
#include "index.h"
#include "window.h"

// A game loaded, and saved under a file name and a title; 1 if it worked. a:
// the last game played is kept beside a numbered one, and put back with it
extern "C" int __stdcall FUN_00464da0(const char *file, int a);
extern "C" int __stdcall FUN_004655d0(const char *file, const WCHAR *title, int a);

// A saved game's path by its number (999999: the last one played); and the
// title for one, from the level and the time in it
extern "C" void __stdcall FUN_00467760(Type_006fe590 *out, int number);
extern "C" void __stdcall FUN_00467360(LSType_00715ff0 *out, int *time);

// A string let go of and cleared
static __forceinline void drop(Type_006fe590 &string)
{
    string.release();
    string.field_0 = 0;
}

static __forceinline void drop(LSType_00715ff0 &string)
{
    string.release();
    string.field_0 = 0;
}

// What the index said of a file let go of: the reference out of line
static __forceinline void let_go(Type_006f67d0 &entry)
{
    ((Type_006cde90 *)&entry.field_14)->FUN_006cde90();
    entry.field_c.release();
}

// The game saved as the last one played, titled by its level and time
static __forceinline int save_last()
{
    int time;
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 title;
    title.init();
    FUN_00467760(&file, 999999);
    FUN_00467360(&title, &time);
    int saved = FUN_004655d0(file.field_0->field_c, title.field_0->field_c, 0);
    title.destroy();
    file.release();
    return saved;
}

extern "C" DWORD DAT_00767a4c;          // the version the game was saved by

#endif
