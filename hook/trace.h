// The replay harness's trace (docs/HOOK.md, "Probes").
#ifndef E2150_TRACE_H
#define E2150_TRACE_H

#include <windows.h>

// Appends to the trace file; nothing when tracing is off.
void trace_write(const void *data, DWORD size);
void trace_install();   // the probes' settings from the environment

// The file starts with TraceHeader, then one record per world tick.
struct TraceHeader {
    char magic[4];      // "E2TR"
    DWORD version;
    DWORD recordSize;
};

struct TickRecord {
    DWORD worldTicks;   // DAT_00767a50: counted by the world tick in the game proper
    DWORD otherTicks;   // DAT_00767b3c: counted instead when the state is above 2
    int state;          // DAT_00745420
    DWORD random[3];    // DAT_00757134, DAT_00757138, DAT_0075713c: the generators' states
    DWORD objects;      // the live objects in the current level's grid
    DWORD objectHash;   // FNV-1a over each one's cell and class (its vtable), cell by cell
};

#define TRACE_VERSION 2

#endif
