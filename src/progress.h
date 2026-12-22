// The progress window, shown while a game is loaded or started: a title and a
// bar
#ifndef E2150_PROGRESS_H
#define E2150_PROGRESS_H

#include "widgets.h"

extern "C" Class_0073b1bc *DAT_00767a28;
extern "C" int DAT_00767b38;
extern "C" float DAT_007679f0;          // how far it is, in hundredths: a float, as
extern "C" float DAT_007679f4[];        // each step adds its share of them

// Whose the window is while the scripts have it: 0x46b500 keeps it open after
// the levels are read (DAT_00788cb4) and sets the first; 0x46b520 has it go
// after any level; 0x46b530 has the briefing's window (0x51b670) go with it
extern "C" int LSDAT_00763cfc;          // -1 for none
extern "C" int LSDAT_00788cb4;
extern "C" int LSDAT_00788cb8;
extern "C" int LSDAT_00788cbc;
extern "C" int __stdcall LS_0046b540();           // LSDAT_00788cbc
extern "C" void LS_0051ba10();          // the briefing's window gone

extern "C" void __stdcall FUN_005d6f80(int shown, Class_0073b1bc *window);

static __forceinline Class_0073b5e8 *bar(Class_0073b1bc *window)
{
    return (Class_0073b5e8 *)window->FUN_0062a140(0x56c);
}

// The progress window another, or none
static __forceinline void set_progress(Class_0073b1bc *window)
{
    if (DAT_00767a28)
        DAT_00767a28->FUN_00462c20();
    DAT_00767a28 = window;
}

static __forceinline void show_progress(const WCHAR *title, int a)
{
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    set_progress(window ? window->FUN_00626db0(MAKEINTRESOURCE(0x3cab), 0) : 0);
    if (DAT_00767a28) {
        DAT_00767b38 = a;
        ((Class_0073b5e8 *)DAT_00767a28->FUN_0062a140(0x56c))->FUN_00630c60(0, 100);
        DAT_00767a28->FUN_0062af90(0x56b, title);
        FUN_005d6f80(1, DAT_00767a28);
        DAT_007679f0 = 0;
    }
}

// The same by a title still of bytes in ours (src/saved.cpp): UTF-16 there
static __forceinline void show_progress(const char *title, int a)
{
    show_progress((const WCHAR *)title, a);
}

// None of the scripts' has a say in it
static __forceinline void reset_progress()
{
    LSDAT_00763cfc = -1;
    LSDAT_00788cb4 = 0;
    LSDAT_00788cb8 = 0;
}

// Hidden, and let go of, if there's one: by 0x462c20's code inline, or by a
// call of it
static __forceinline void hide_progress()
{
    if (DAT_00767a28) {
        FUN_005d6f80(0, 0);
        DAT_00767a28->FUN_006278e0(-1);
        if (DAT_00767a28)
            DAT_00767a28->give_up();
        DAT_00767a28 = 0;
        DAT_00767b38 = 0;
        DAT_007679f0 = 0;
        reset_progress();
        if (LSDAT_00788cbc) {
            LSDAT_00788cbc = 0;
            LS_0051ba10();
        }
    }
}
static __forceinline void hide_progress_called()
{
    if (DAT_00767a28) {
        FUN_005d6f80(0, 0);
        DAT_00767a28->FUN_006278e0(-1);
        if (DAT_00767a28)
            DAT_00767a28->FUN_00462c20();
        DAT_00767a28 = 0;
        DAT_00767b38 = 0;
        DAT_007679f0 = 0;
        reset_progress();
        if (LSDAT_00788cbc) {
            LSDAT_00788cbc = 0;
            LS_0051ba10();
        }
    }
}

#endif
