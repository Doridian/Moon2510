// The console's variables 0x4d9ad0 and the drawing functions after it read,
// each registered as the program starts.
#include <windows.h>
#include "console.h"

#define VARIABLE(function, done, record, name, type, variable)                  \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" type variable;                                                   \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, variable)->FUN_006f1480();                \
    }

VARIABLE(FUN_004d2ba0, DAT_00781438, FUN_006f0090, DAT_00746960, int, DAT_0078143c)
VARIABLE(FUN_004d2c10, DAT_00781434, FUN_006f0430, DAT_00746978, float, DAT_00746554)
VARIABLE(FUN_004d2c80, DAT_00781430, FUN_006f0430, DAT_00746988, float, DAT_00746558)
VARIABLE(FUN_004d2cf0, DAT_0078142c, FUN_006f0430, DAT_00746998, float, DAT_0074655c)
VARIABLE(FUN_004d2d60, DAT_00781428, FUN_006f0430, DAT_007469a8, float, DAT_00781440)
VARIABLE(FUN_004d2dd0, DAT_00781424, FUN_006f0430, DAT_007469bc, float, DAT_00746560)
VARIABLE(FUN_004d2e40, DAT_00781420, FUN_006f0430, DAT_007469cc, float, DAT_00746564)
VARIABLE(FUN_004d2eb0, DAT_0078141c, FUN_006f0430, DAT_007469e4, float, DAT_00781444)
VARIABLE(FUN_004d2f20, DAT_00781418, FUN_006f0430, DAT_007469fc, float, DAT_00781448)

// The interface's settings
VARIABLE(FUN_0047b280, DAT_0076cbac, FUN_006f0090, DAT_00745724, int, DAT_00745714)
VARIABLE(FUN_0047b2f0, DAT_0076cba8, FUN_006f0090, DAT_00745740, int, DAT_00745718)
VARIABLE(FUN_0047b360, DAT_0076cba4, FUN_006f0090, DAT_0074575c, int, DAT_0074571c)
VARIABLE(FUN_0047b3d0, DAT_0076cba0, FUN_006f0090, DAT_00745784, int, DAT_0074570c)
VARIABLE(FUN_0047b440, DAT_0076cb9c, FUN_006f0090, DAT_007457a8, int, DAT_00745710)

// The panels' settings, each registered if the one before it was
extern "C" int LSDAT_007a25f4;
extern "C" int DAT_0074657c;
extern "C" int DAT_00746580;
extern "C" int DAT_00746584;
extern "C" int DAT_007466bc;
extern "C" int DAT_0078145c;
extern "C" int DAT_00781460;
extern "C" int DAT_00746590;
extern "C" int LSDAT_007650ac;
extern "C" int LSDAT_007650c0;
extern "C" int LSDAT_007a263c;
extern "C" int LSDAT_007650b0;
extern "C" int LSDAT_007a2640;
extern "C" void __stdcall FUN_004d3330(int value);
extern "C" void __stdcall FUN_004d3340(int value);
extern "C" void __stdcall FUN_004d3350(int value);

#define ADDED(command)                                                          \
    if (!command->FUN_006f1480())                                               \
        return 0;

static __forceinline int add_settings()
{
    ADDED(Command().FUN_006f07c0("interface.ShowResearchToolTips", FUN_004d3340))
    ADDED(Command().FUN_006f07c0("interface.ShowResearchNumbers", FUN_004d3350))
    ADDED(Command().FUN_006f07c0("interface.UseRightListClickToSwitchNextTab", FUN_004d3330))
    ADDED(Command().FUN_006f0090("interface.ShowTabToolTips", DAT_0074657c))
    ADDED(Command().FUN_006f0090("interface.ShowShortcutsInToolTips", DAT_00746580))
    ADDED(Command().FUN_006f0090("interface.ShowOtherToolTips", DAT_00746584))
    ADDED(Command().FUN_006f0090("interface.ShowResearchTreeToolTips", DAT_007466bc))
    ADDED(Command().FUN_006f0090("interface.ShowResearchTreeDialogFirst", DAT_0078145c))
    ADDED(Command().FUN_006f0090("interface.OldResearchNextDialogButton", DAT_00781460))
    ADDED(Command().FUN_006f0090("interface.ShowBuildingNumbers", DAT_00746590))
    ADDED(Command().FUN_006f0090("interface.ShowPauseProductionButton", LSDAT_007650ac))
    ADDED(Command().FUN_006f0090("interface.ShowPauseResearchButton", LSDAT_007650c0))
    ADDED(Command().FUN_006f0090("interface.OldPauseResProdButton", LSDAT_007a263c))
    ADDED(Command().FUN_006f0090("interface.ShowUpgradeAllShieldsButton", LSDAT_007650b0))
    ADDED(Command().FUN_006f0090("interface.OldUpgradeAllShieldsButton", LSDAT_007a2640))
    return 1;
}

extern "C" void FUN_004d3000()
{
    LSDAT_007a25f4 = add_settings();
}
