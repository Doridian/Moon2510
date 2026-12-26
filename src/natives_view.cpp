// The script natives on the views: the camera, the briefings
// (docs/GAME.md, "The views").
#include <windows.h>
#include "mission.h"
#include "view.h"
#include "scripterror.h"

extern "C" const char g_call_camera_name[];  // CallCamera
extern "C" const char g_add_briefing_name[];  // AddBriefing
extern "C" void __stdcall open_briefing(const char *text);

// The current view to the mission's level
extern "C" void __stdcall CallCamera(Mission *mission)
{
    if (mission) {
        Level *level = mission->level;
        View *view = current_view();
        if (view)
            bring_view_to(level, view, 0);
    } else
        ReportScriptError_V(g_call_camera_name, 0);
}

// A briefing added, by its text's key; the current view brought to the
// mission's level unless it's there
extern "C" void __stdcall AddBriefing_1071(Mission *mission, const char *key)
{
    if (mission && key) {
        const WCHAR *text = kept_text(key);
        WideTextArray *briefings = &mission->briefings;
        int count = briefings->count;
        briefings->set_size(count + 1, -1, 1);
        briefings->elements[count].assign(text);
        if (current_view_level() != mission->level && current_view())
            bring_view_to(mission->level, current_view(), 0);
        open_briefing(0);
    } else
        ReportScriptError_S(g_add_briefing_name, mission, key);
}

extern "C" const float g_pi;            // pi, as a float (3.1415925), a global of the
                                        // engine's

// The camera of the current view, brought to the level of this index, put
// at a point; the last two are angles (in 128ths of pi)
extern "C" void __stdcall native_put_camera(int x, int y, int distance, int angle, int slope, int layer,
                                            int level)
{
    if (level >= 0 && level < 4 && g_levels[level] && current_view()
        && bring_view_to(g_levels[level], current_view(), 0)) {
        if (current_view())
            show_surface_or_tunnels(layer == 0, current_view(), 0);
        take_ground_height_at_once(-1);
        put_camera((float)x, (float)y, (float)distance, angle * g_pi / 128,
                   slope * g_pi / 128, -1);
    }
}

// restore_camera and keep_camera for the current view, or for a view by its index
extern "C" void __stdcall native_restore_camera()
{
    restore_camera(-1);
}

extern "C" void __stdcall native_keep_camera()
{
    keep_camera(-1);
}

extern "C" void __stdcall native_restore_camera_of_view(int view)
{
    if (view >= -1 && view < 3)
        restore_camera(view);
}

extern "C" void __stdcall native_keep_camera_of_view(int view)
{
    if (view >= -1 && view < 3)
        keep_camera(view);
}

// As native_put_camera, through send_camera with two more arguments
extern "C" void __stdcall native_send_camera(int x, int y, int distance, int angle, int slope, int layer,
                                             int level, int steps, int up)
{
    if (level >= 0 && level < 4 && g_levels[level] && current_view()
        && bring_view_to(g_levels[level], current_view(), 0)) {
        if (current_view())
            show_surface_or_tunnels(layer == 0, current_view(), 0);
        send_camera(steps, (float)x, (float)y, (float)distance, angle * g_pi / 128,
                    slope * g_pi / 128, up, -1);
    }
}

// As native_put_camera and native_send_camera, for a view by its index (-1 the current one)
extern "C" void __stdcall native_put_camera_of_view(int x, int y, int distance, int angle, int slope,
                                                    int layer,
                                                    int level, int view)
{
    if (level >= 0 && level < 4 && g_levels[level] && view >= -1 && view < 3
        && view_by_index(view)
        && bring_view_to(g_levels[level], view_by_index(view), 0)) {
        if (current_view())
            show_surface_or_tunnels(layer == 0, current_view(), 0);
        take_ground_height_at_once(view);
        put_camera((float)x, (float)y, (float)distance, angle * g_pi / 128,
                   slope * g_pi / 128, view);
    }
}

extern "C" void __stdcall native_send_camera_of_view(int x, int y, int distance, int angle, int slope,
                                                     int layer,
                                                     int level, int steps, int up, int view)
{
    if (level >= 0 && level < 4 && g_levels[level] && view >= -1 && view < 3
        && view_by_index(view)
        && bring_view_to(g_levels[level], view_by_index(view), 0)) {
        if (current_view())
            show_surface_or_tunnels(layer == 0, current_view(), 0);
        send_camera(steps, (float)x, (float)y, (float)distance, angle * g_pi / 128,
                    slope * g_pi / 128, up, view);
    }
}
