// The progress window, shown while a game is loaded or started: a title and a
// bar
#ifndef E2150_PROGRESS_H
#define E2150_PROGRESS_H

#include "widgets.h"

extern "C" Class_0073b1bc *DAT_00767a28;
extern "C" int DAT_00767b38;
extern "C" float DAT_007679f0;          // how far it is, in hundredths: a float, as
extern "C" float DAT_007679f4[];        // each step adds its share of them
static Class_0073b1bc *const DAT_0073095c = 0;      // none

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

static __forceinline void show_progress(const char *title, int a)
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

// Hidden, and let go of: by 0x462c20's code inline, or by a call of it
static __forceinline void hide_progress()
{
    FUN_005d6f80(0, 0);
    DAT_00767a28->FUN_006278e0(-1);
    Class_0073b1bc *none = DAT_0073095c;
    if (DAT_00767a28)
        DAT_00767a28->give_up();
    DAT_00767a28 = none;
    DAT_00767b38 = 0;
    DAT_007679f0 = 0;
}
static __forceinline void hide_progress_called()
{
    FUN_005d6f80(0, 0);
    DAT_00767a28->FUN_006278e0(-1);
    Class_0073b1bc *none = DAT_0073095c;
    if (DAT_00767a28)
        DAT_00767a28->FUN_00462c20();
    DAT_00767a28 = none;
    DAT_00767b38 = 0;
    DAT_007679f0 = 0;
}

#endif
