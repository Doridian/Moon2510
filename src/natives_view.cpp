// The script natives on the views: the camera, the briefings
// (docs/HOOK.md, "The views").
#include <windows.h>
#include "mission.h"
#include "view.h"
#include "scripterror.h"

extern "C" const char DAT_0074a6a0[];   // CallCamera
extern "C" const char DAT_0074a6ac[];   // AddBriefing
extern "C" void __stdcall FUN_006242c0(const char *text);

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
        const WCHAR *text = FUN_006eda90(key);
        LSClass_00751158 *briefings = &mission->field_64;
        int count = briefings->field_8;
        briefings->FUN_004095a0(count + 1, -1, 1);
        briefings->field_4[count].assign(text);
        if (current_view_level() != mission->field_4c && current_view())
            FUN_00654380(mission->field_4c, current_view(), 0);
        FUN_006242c0(0);
    } else
        ReportScriptError_S(DAT_0074a6ac, mission, key);
}

extern "C" const float DAT_0073d12c;    // pi, as a float (3.1415925), a global of the
                                        // engine's

// The camera of the current view, brought to the level of this index, put
// at a point; the last two are angles (in 128ths of pi)
extern "C" void __stdcall FUN_005725c0(int x, int y, int z, int a, int b, int c, int level)
{
    if (level >= 0 && level < 4 && DAT_00767aac[level] && current_view()
        && FUN_00654380(DAT_00767aac[level], current_view(), 0)) {
        if (current_view())
            FUN_006544c0(c == 0, current_view(), 0);
        FUN_005fca20(-1);
        FUN_005fc1e0((float)x, (float)y, (float)z, a * DAT_0073d12c / 128,
                     b * DAT_0073d12c / 128, -1);
    }
}

// 0x5fc800 and 0x5fc5e0 for the current view, or for a view by its index
extern "C" void __stdcall FUN_00572570()
{
    FUN_005fc800(-1);
}

extern "C" void __stdcall FUN_00572560()
{
    FUN_005fc5e0(-1);
}

extern "C" void __stdcall FUN_005725a0(int view)
{
    if (view >= -1 && view < 3)
        FUN_005fc800(view);
}

extern "C" void __stdcall FUN_00572580(int view)
{
    if (view >= -1 && view < 3)
        FUN_005fc5e0(view);
}

// As 0x5725c0, through 0x5fc2c0 with two more arguments
extern "C" void __stdcall FUN_005727c0(int x, int y, int z, int a, int b, int c, int level,
                                       int d, int e)
{
    if (level >= 0 && level < 4 && DAT_00767aac[level] && current_view()
        && FUN_00654380(DAT_00767aac[level], current_view(), 0)) {
        if (current_view())
            FUN_006544c0(c == 0, current_view(), 0);
        FUN_005fc2c0(d, (float)x, (float)y, (float)z, a * DAT_0073d12c / 128,
                     b * DAT_0073d12c / 128, e, -1);
    }
}

// As 0x5725c0 and 0x5727c0, for a view by its index (-1 the current one)
extern "C" void __stdcall FUN_005726a0(int x, int y, int z, int a, int b, int c, int level,
                                       int view)
{
    if (level >= 0 && level < 4 && DAT_00767aac[level] && view >= -1 && view < 3
        && view_by_index(view)
        && FUN_00654380(DAT_00767aac[level], view_by_index(view), 0)) {
        if (current_view())
            FUN_006544c0(c == 0, current_view(), 0);
        FUN_005fca20(view);
        FUN_005fc1e0((float)x, (float)y, (float)z, a * DAT_0073d12c / 128,
                     b * DAT_0073d12c / 128, view);
    }
}

extern "C" void __stdcall FUN_005728a0(int x, int y, int z, int a, int b, int c, int level,
                                       int d, int e, int view)
{
    if (level >= 0 && level < 4 && DAT_00767aac[level] && view >= -1 && view < 3
        && view_by_index(view)
        && FUN_00654380(DAT_00767aac[level], view_by_index(view), 0)) {
        if (current_view())
            FUN_006544c0(c == 0, current_view(), 0);
        FUN_005fc2c0(d, (float)x, (float)y, (float)z, a * DAT_0073d12c / 128,
                     b * DAT_0073d12c / 128, e, view);
    }
}
