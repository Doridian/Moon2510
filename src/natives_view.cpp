// The script natives on the views: the camera, the briefings
// (docs/HOOK.md, "The views").
#include <windows.h>
#include "mission.h"
#include "view.h"
#include "scripterror.h"

extern "C" const char DAT_0074a6a0[];   // CallCamera
extern "C" const char DAT_0074a6ac[];   // AddBriefing
extern "C" void __stdcall FUN_006242c0(int a);

// The current view to the mission's level
extern "C" void __stdcall CallCamera(Class_0073ac24 *mission)
{
    if (mission) {
        Class_0073a940 *level = mission->field_4c;
        Class_0073c828 *view = current_view();
        if (view)
            FUN_00654380(level, view, 0);
    } else
        ReportScriptError_V(DAT_0074a6a0, 0);
}

// A briefing added, by its text's key; the current view brought to the
// mission's level unless it's there
extern "C" void __stdcall AddBriefing_733(Class_0073ac24 *mission, const char *key)
{
    if (mission && key) {
        const char *text = FUN_006eda90(key);
        Class_00734fac *briefings = &mission->field_64;
        int count = briefings->field_8;
        briefings->FUN_004095a0(count + 1, -1, 1);
        briefings->field_4[count].assign(text);
        if (current_view_level() != mission->field_4c && current_view())
            FUN_00654380(mission->field_4c, current_view(), 0);
        FUN_006242c0(0);
    } else
        ReportScriptError_S(DAT_0074a6ac, mission, key);
}
