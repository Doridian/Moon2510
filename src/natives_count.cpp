// The script natives counting a player's buildings and units (docs/HOOK.md,
// "The script natives"): the overloads that need nothing but their report.
#include <windows.h>
#include "player.h"
#include "building.h"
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

// How many buildings the player has
extern "C" int __stdcall GetNumberOfBuildings_458(Class_00733b90 *player)
{
    if (player) {
        Class_0072bcd4 *buildings = *player->FUN_004cb610();
        if (buildings)
            return buildings->field_8;
    } else {
        ReportScriptError_V(DAT_00749bcc, 0);
    }
    return 0;
}

// How many of the player's buildings, and the buildings they carry, are of
// the kind. The walk lets go of the buildings no longer live (field_4's bit
// 0 clear) as it meets them.
extern "C" int __stdcall GetNumberOfBuildings_457(Class_00733b90 *player, int kind)
{
    if (player) {
        Class_0072bcd4 **list = player->FUN_004cb610();
        int count = 0;
        int i = -1;
        while (Class_0072bcd4::next_live(list, i)) {
            Class_0072c744 *building = static_cast<Class_0072c744 *>((*list)->field_4[i]);
            if (building->field_fc == kind)
                count++;
            int carried = building->field_158.field_8;
            if (carried > 0) {
                Class_0073d150 **each = building->field_158.field_4;
                do {
                    if (static_cast<Class_0072c744 *>(*each)->field_fc == kind)
                        count++;
                    each++;
                } while (--carried);
            }
        }
        return count;
    }
    ReportScriptError_I(DAT_00749bcc, 0, kind);
    return 0;
}
