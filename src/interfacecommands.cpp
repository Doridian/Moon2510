// The console's commands and variables of the interface, all registered by
// one function as the interface is made.
#include <windows.h>
#include "string.h"
#include "console.h"

extern "C" int LSDAT_00a5e3f8;          // whether all are

extern "C" const char DAT_00752180[], DAT_00752168[], DAT_00752150[], DAT_0075213c[];
extern "C" const char DAT_00752128[], DAT_00752114[], DAT_007520fc[], DAT_007520d0[];
extern "C" const char LSDAT_007710b0[];

extern "C" unsigned g_panels_shown;     // which panels are shown and where, by bit
extern "C" int DAT_00752074;
extern "C" int LSDAT_00771064;          // how far a turn of the wheel takes the view

extern "C" int __stdcall FUN_0064dbe0(const char *scheme);
extern "C" int __stdcall FUN_0064f220(int bits);
extern "C" void __stdcall FUN_0064dc00(int surface);
extern "C" void __stdcall FUN_00652910(int shown);
extern "C" void __stdcall FUN_00652810(int shown);
extern "C" void __stdcall FUN_00652a70(int show);

extern "C" void FUN_0064dc30()
{
    int added = Command().FUN_006f1080(DAT_00752180, FUN_0064dbe0)->add();
    if (added)
        added = Command().FUN_006f0ec0(DAT_00752168, FUN_0064f220)->add();
    if (added)
        added = Command().FUN_006f07c0(DAT_00752150, FUN_0064dc00)->add();
    if (added)
        added = Command().FUN_006f07c0(DAT_0075213c, FUN_00652910)->add();
    if (added)
        added = Command().FUN_006f07c0(DAT_00752128, FUN_00652810)->add();
    if (added)
        added = Command().FUN_006f07c0(DAT_00752114, FUN_00652a70)->add();
    if (added)
        added = Command().FUN_006f0260(DAT_007520fc, g_panels_shown)->FUN_006f1430(0x40000)->add();
    if (added)
        added = Command().add_int(DAT_007520d0, DAT_00752074)->add();
    if (added)
        added = Command().add_int(LSDAT_007710b0, LSDAT_00771064)->limits(1, 100)
                    ->add();
    LSDAT_00a5e3f8 = added != 0;
}
