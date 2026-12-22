// The progress window (src/progress.h) as Lost Souls' scripts have it: kept
// open by them, and closed
#include <windows.h>
#include "progress.h"

extern "C" void LS_0046b480()
{
    hide_progress();
}

extern "C" void __stdcall LS_0046b500(int a)
{
    LSDAT_00788cb4 = 1;
    LSDAT_00763cfc = a;
}

extern "C" void __stdcall LS_0046b520()
{
    LSDAT_00788cb8 = 1;
}

extern "C" void __stdcall LS_0046b530()
{
    LSDAT_00788cbc = 1;
}

extern "C" int __stdcall LS_0046b540()
{
    return LSDAT_00788cbc;
}
