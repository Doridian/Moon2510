// The console's commands and variables of the interface, all registered by
// one function as the interface is made.
#include <windows.h>
#include "string.h"
#include "console.h"

extern "C" int LSDAT_00a5e3f8;          // whether all are

extern "C" const char DAT_00752180[], DAT_00752168[], DAT_00752150[], DAT_0075213c[];
extern "C" const char DAT_00752128[], DAT_00752114[], DAT_007520fc[], DAT_007520d0[];
extern "C" const char LSDAT_007710b0[];

extern "C" unsigned DAT_00752078;       // which panels are shown and where, by bit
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
    int added = Command().FUN_006f1080(DAT_00752180, FUN_0064dbe0)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f0ec0(DAT_00752168, FUN_0064f220)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f07c0(DAT_00752150, FUN_0064dc00)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f07c0(DAT_0075213c, FUN_00652910)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f07c0(DAT_00752128, FUN_00652810)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f07c0(DAT_00752114, FUN_00652a70)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f0260(DAT_007520fc, DAT_00752078)->FUN_006f1430(0x40000)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f0090(DAT_007520d0, DAT_00752074)->FUN_006f1480();
    if (added)
        added = Command().FUN_006f0090(LSDAT_007710b0, LSDAT_00771064)->FUN_006f1410(1, 100)
                    ->FUN_006f1480();
    LSDAT_00a5e3f8 = added != 0;
}
