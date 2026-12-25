// The progress window (src/progress.h) as Lost Souls' scripts have it: kept
// open by them, and closed
#include <windows.h>
#include "progress.h"

extern "C" void hide_progress_out_of_line()
{
    hide_progress();
}

extern "C" void __stdcall keep_progress_for_levels(int level_count)
{
    g_keeps_progress = 1;
    g_progress_level_count = level_count;
}

extern "C" void __stdcall hide_progress_after_level()
{
    g_hides_progress_after_level = 1;
}

extern "C" void __stdcall keep_briefing_picture()
{
    g_keeps_briefing_picture = 1;
}

extern "C" int __stdcall keeps_briefing_picture()
{
    return g_keeps_briefing_picture;
}
