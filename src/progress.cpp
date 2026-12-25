// The progress window (src/progress.h) as Lost Souls' scripts have it: kept
// open by them, and closed
#include <windows.h>
#include "progress.h"

extern "C" void LS_0046b480()
{
    hide_progress();
}

extern "C" void __stdcall LS_0046b500(int level_count)
{
    LSDAT_00788cb4 = 1;
    LSDAT_00763cfc = level_count;
}

extern "C" void __stdcall LS_0046b520()
{
    LSDAT_00788cb8 = 1;
}

extern "C" void __stdcall LS_0046b530()
{
    g_keeps_briefing_picture = 1;
}

extern "C" int __stdcall keeps_briefing_picture()
{
    return g_keeps_briefing_picture;
}
