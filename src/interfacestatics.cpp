// The game's interface's objects (src/gameinterface.cpp) that are there from
// the program's start to its end: made by functions the C runtime calls
// first, in this order, each of which has it call the one that ends it.
#include <windows.h>
#include <stdlib.h>
#include "counted.h"
#include "string.h"
#include "mesh.h"
#include "window.h"
#include "pages.h"
#include "messages.h"
#include "view.h"
#include "resize.h"

// Those already ended, by bit
extern "C" BYTE DAT_00a3d218;
extern "C" BYTE DAT_00a3d204;

extern "C" Type_006fe590 LSDAT_00a5e3fc;    // the scheme's name
// The windows that no header has: the map's,
extern "C" Class_0073d168 *DAT_00a3d250;
extern "C" Class_0073d168 *DAT_00a3d214;    // the lines between the views
extern "C" Class_0073d168 *DAT_00a3d210;
extern "C" Class_0073d168 *DAT_00a3d20c;    // a window of its own
extern "C" Class_0073d168 *DAT_00a3d208;    // the main menu's page
extern "C" Class_0073d168 *DAT_00a3d228;    // the dialog on it
extern "C" LSType_00715ff0 DAT_00a3d1e0;    // the last message
extern "C" Type_004127b0 DAT_00a3d1d8;      // where the mouse's buttons were pressed: the left
extern "C" Type_004127b0 DAT_00a3d1d2;      // the middle
extern "C" Type_004127b0 DAT_00a3d1c8;      // and the right
extern "C" HANDLE DAT_00a3d1c0;
extern "C" RECT DAT_00a3d240;               // the current view's right top corner
extern "C" Class_0073ae70 *DAT_00a3d1bc;    // the cursors' texture

extern "C" void LS_0065de70()
{
    if (!(DAT_00a3d218 & 1)) {
        DAT_00a3d218 |= 1;
        LSDAT_00a5e3fc.release();
        LSDAT_00a5e3fc.field_0 = 0;
    }
}

extern "C" void LS_0065de50()
{
    LSDAT_00a5e3fc.init();
    atexit(LS_0065de70);
}

// A window held, or 0
#define WINDOW(window, ended_ones, bit, made, ended)                            \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(ended_ones & bit)) {                                              \
            ended_ones |= bit;                                                  \
            Class_0073d168 *held = window;                                      \
            if (held && --held->field_4 == 0)                                   \
                held->FUN_006ffca0(1);                                          \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        window = 0;                                                             \
        atexit(ended);                                                          \
    }

WINDOW(DAT_00a3d250, DAT_00a3d218, 2, FUN_0064df40, FUN_0064df60)
WINDOW(DAT_00a3d254, DAT_00a3d218, 4, FUN_0064dfa0, FUN_0064dfc0)
WINDOW(DAT_00a3d25c, DAT_00a3d218, 8, FUN_0064e000, FUN_0064e020)
WINDOW(DAT_00a3d258, DAT_00a3d218, 0x10, FUN_0064e060, FUN_0064e080)
WINDOW(DAT_00a3d214, DAT_00a3d218, 0x20, FUN_0064e0c0, FUN_0064e0e0)
WINDOW(DAT_00a3d210, DAT_00a3d218, 0x40, FUN_0064e120, FUN_0064e140)
WINDOW(DAT_00a3d224, DAT_00a3d218, 0x80, FUN_0064e180, FUN_0064e1a0)
WINDOW(DAT_00a3d20c, DAT_00a3d204, 1, FUN_0064e1e0, FUN_0064e200)
WINDOW(DAT_00a3d208, DAT_00a3d204, 2, FUN_0064e240, FUN_0064e260)
WINDOW(DAT_00a3d228, DAT_00a3d204, 4, FUN_0064e2a0, FUN_0064e2c0)

#define ARRAY(array, type, bit, made, ended)                                    \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(DAT_00a3d204 & bit)) {                                            \
            DAT_00a3d204 |= bit;                                                \
            destruct_array(&array, &type::vftable, (Class_0073d168 **)0);       \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        set_vftable(&array, &type::vftable);                                    \
        array.field_4 = 0;                                                      \
        array.field_10 = 0;                                                     \
        array.field_c = 0;                                                      \
        array.field_8 = 0;                                                      \
        atexit(ended);                                                          \
    }

ARRAY(DAT_00a3d1f0, Class_0073c738, 8, FUN_0064e300, FUN_0064e330)      // the messages

extern "C" void FUN_0064e3d0()
{
    if (!(DAT_00a3d204 & 0x10)) {
        DAT_00a3d204 |= 0x10;
        DAT_00a3d1e0.release();
        DAT_00a3d1e0.field_0 = 0;
    }
}

extern "C" void FUN_0064e3b0()
{
    DAT_00a3d1e0.init();
    atexit(FUN_0064e3d0);
}

#define POSITION(position, made)                                                \
    extern "C" void made()                                                      \
    {                                                                           \
        position.field_0 = 0;                                                   \
        position.field_2 = 0;                                                   \
        position.field_4 = 0;                                                   \
    }

POSITION(DAT_00a3d1d8, FUN_0064e410)
POSITION(DAT_00a3d1d2, FUN_0064e430)
POSITION(DAT_00a3d1c8, FUN_0064e450)

extern "C" void FUN_0064e490()
{
    if (!(DAT_00a3d204 & 0x20)) {
        DAT_00a3d204 |= 0x20;
        if (DAT_00a3d1c0) {
            HANDLE handle = DAT_00a3d1c0;
            DAT_00a3d1c0 = 0;
            CloseHandle(handle);
        }
    }
}

extern "C" void FUN_0064e470()
{
    DAT_00a3d1c0 = 0;
    atexit(FUN_0064e490);
}

extern "C" void FUN_0064e4d0()
{
    DAT_00a3d240.left = 0;
    DAT_00a3d240.top = 0;
    DAT_00a3d240.right = 0;
    DAT_00a3d240.bottom = 0;
}

extern "C" void FUN_0064e510()
{
    if (!(DAT_00a3d204 & 0x40)) {
        DAT_00a3d204 |= 0x40;
        if (DAT_00a3d1bc)
            DAT_00a3d1bc->FUN_005ed2c0();
    }
}

extern "C" void FUN_0064e4f0()
{
    DAT_00a3d1bc = 0;
    atexit(FUN_0064e510);
}

ARRAY(DAT_00a3d1a0, Class_0073c748, 0x80, FUN_0064e540, FUN_0064e570)   // the cameras
