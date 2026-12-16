// The script natives counting a player's buildings and units (docs/HOOK.md,
// "The script natives"): the overloads that need nothing but their report.
#include <windows.h>
#include "player.h"
#include "scripterror.h"

extern "C" const char DAT_00749bcc[];   // GetNumberOfBuildings
extern "C" const char DAT_00749be4[];   // GetNumberOfUnits

// With three integers: nothing counted, 0
extern "C" int __stdcall GetNumberOfBuildings_456(Class_00733b90 *player, int a, int b, int c)
{
    if (!player)
        ReportScriptError_III(DAT_00749bcc, 0, a, b, c);
    return 0;
}

extern "C" int __stdcall GetNumberOfUnits_459(Class_00733b90 *player, int a, int b, int c)
{
    if (!player)
        ReportScriptError_III(DAT_00749be4, 0, a, b, c);
    return 0;
}
