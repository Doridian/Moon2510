// Probes (docs/HOOK.md): ours, called in place of one of the original's
// calls (config/probes.tsv). Each calls the original's function and records
// what the harness compares.
#include <windows.h>
#include "trace.h"

extern "C" int __stdcall FUN_00469610(unsigned flags);  // the world tick
extern "C" DWORD DAT_00767a50;
extern "C" DWORD DAT_00767b3c;
extern "C" int DAT_00745420;
extern "C" DWORD DAT_00757134;
extern "C" DWORD DAT_00757138;
extern "C" DWORD DAT_0075713c;

// The tick thread's call of the world tick.
extern "C" int __stdcall probe_world_tick(unsigned flags)
{
    int result = FUN_00469610(flags);
    TickRecord r;
    r.worldTicks = DAT_00767a50;
    r.otherTicks = DAT_00767b3c;
    r.state = DAT_00745420;
    r.random[0] = DAT_00757134;
    r.random[1] = DAT_00757138;
    r.random[2] = DAT_0075713c;
    trace_write(&r, sizeof r);
    return result;
}
