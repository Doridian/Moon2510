// The progress window, shown while a game is loaded or started: a title and a
// bar
#ifndef E2150_PROGRESS_H
#define E2150_PROGRESS_H

#include "widgets.h"

extern "C" Dialog *DAT_00767a28;
extern "C" int DAT_00767b38;
extern "C" float DAT_007679f0;          // how far it is, in hundredths: a float, as
extern "C" float DAT_007679f4[12];        // each step adds its share of them

// Whose the window is while the scripts have it: 0x46b500 keeps it open after
// the levels are read (DAT_00788cb4) and sets the first; 0x46b520 has it go
// after any level; 0x46b530 has the briefing's window (0x51b670) go with it
extern "C" int LSDAT_00763cfc;          // -1 for none
extern "C" int LSDAT_00788cb4;
extern "C" int LSDAT_00788cb8;
extern "C" int LSDAT_00788cbc;          // 1: the briefing's picture is kept for the dialog that follows
                                        // (src/statistics.cpp)
extern "C" int __stdcall LS_0046b540();           // LSDAT_00788cbc
extern "C" void LS_0051ba10();          // the briefing's window gone

extern "C" void __stdcall show_only_interface(int shown, Dialog *window);

static __forceinline ProgressBar *bar(Dialog *window)
{
    return (ProgressBar *)window->control(0x56c);
}

// The progress window another, or none
static __forceinline void set_progress(Dialog *window)
{
    if (DAT_00767a28)
        DAT_00767a28->release_reference();
    DAT_00767a28 = window;
}

static __forceinline void show_progress(const WCHAR *title, int a)
{
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    set_progress(window ? window->FUN_00626db0(MAKEINTRESOURCE(0x3cab), 0) : 0);
    if (DAT_00767a28) {
        DAT_00767b38 = a;
        ((ProgressBar *)DAT_00767a28->control(0x56c))->set_range(0, 100);
        DAT_00767a28->FUN_0062af90(0x56b, title);
        show_only_interface(1, DAT_00767a28);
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
        show_only_interface(0, 0);
        DAT_00767a28->close(-1);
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
        show_only_interface(0, 0);
        DAT_00767a28->close(-1);
        if (DAT_00767a28)
            DAT_00767a28->release_reference();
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
