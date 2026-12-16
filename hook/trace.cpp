// Probes (docs/HOOK.md): ours, called in place of one of the original's
// calls (config/probes.tsv). Each calls the original's function and records
// what the harness compares.
#include <windows.h>
#include "trace.h"

// The harness's view of the world's grid; only what it reads. The grid,
// DAT_009cc8b8, has 64 cells a row, each null or a list of the objects in
// it, which the level's tick (0x561460) walks, ticking each object.
struct GridObject {
    void *vtable;
    DWORD flags;            // bit 0: live; without it the tick drops it from its list
    BYTE unknown_08[0x64];
    DWORD field_6c;         // what the multiplayer encoder (0x491f80) sends for a unit;
                            // in other classes other things, some not the same from run to run
};

struct GridList {
    void *unknown_00;
    GridObject **items;
    int count;
};

// A level (the world tick walks four, DAT_00767aac): the tiles it covers,
// x from field_8 to field_10 and y from field_c to field_14, a cell being
// four tiles each way.
struct Level {
    BYTE unknown_00[8];
    int field_8;
    int field_c;
    int field_10;
    int field_14;
};

const int GRID_WIDTH = 64;

extern "C" int __stdcall FUN_00469610(unsigned flags);  // the world tick
extern "C" DWORD DAT_00767a50;
extern "C" DWORD DAT_00767b3c;
extern "C" int DAT_00745420;
extern "C" DWORD DAT_00757134;
extern "C" DWORD DAT_00757138;
extern "C" DWORD DAT_0075713c;
extern "C" GridList *DAT_009cc8b8[];
extern "C" Level *DAT_00767abc;     // the current level; after the tick, 0x4c82b0's

static DWORD fnv(DWORD hash, DWORD value)
{
    for (int i = 0; i < 4; i++) {
        hash ^= value & 0xFF;
        hash *= 16777619;
        value >>= 8;
    }
    return hash;
}

// E2150_GRID_DUMP=N: at world tick N, each live object's cell, field_6c and
// vtable, a line each, in grid.dump (a diagnostic for the hash).
static DWORD g_dumpTick = 0xFFFFFFFF;

static void dump_line(HANDLE f, int cell, const GridObject *o)
{
    char line[48];
    DWORD n;
    wsprintfA(line, "%d %08lx %08lx\r\n", cell, o->field_6c, (DWORD)o->vtable);
    WriteFile(f, line, lstrlenA(line), &n, NULL);
}

static void hash_grid(TickRecord &r)
{
    HANDLE dump = INVALID_HANDLE_VALUE;
    if (DAT_00767a50 == g_dumpTick)
        dump = CreateFileA("grid.dump", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    r.objects = 0;
    r.objectHash = 2166136261u;
    const Level *level = DAT_00767abc;
    if (!level) {
        if (dump != INVALID_HANDLE_VALUE)
            CloseHandle(dump);
        return;
    }
    int x0 = level->field_8 >> 2, x1 = level->field_10 >> 2;
    int y0 = level->field_c >> 2, y1 = level->field_14 >> 2;
    if (x0 < 0 || y0 < 0 || x1 > GRID_WIDTH || y1 > GRID_WIDTH) {
        if (dump != INVALID_HANDLE_VALUE)
            CloseHandle(dump);
        return;     // not a level we know how to read
    }
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            const GridList *list = DAT_009cc8b8[y * GRID_WIDTH + x];
            if (!list)
                continue;
            for (int i = 0; i < list->count; i++) {
                const GridObject *o = list->items[i];
                if (!o || !(o->flags & 1))
                    continue;
                r.objects++;
                r.objectHash = fnv(fnv(r.objectHash, y * GRID_WIDTH + x), (DWORD)o->vtable);
                if (dump != INVALID_HANDLE_VALUE)
                    dump_line(dump, y * GRID_WIDTH + x, o);
            }
        }
    }
    if (dump != INVALID_HANDLE_VALUE)
        CloseHandle(dump);
}

void trace_install()
{
    char tick[16];
    if (GetEnvironmentVariableA("E2150_GRID_DUMP", tick, sizeof tick)) {
        DWORD n = 0;
        for (const char *p = tick; *p >= '0' && *p <= '9'; p++)
            n = n * 10 + (*p - '0');
        g_dumpTick = n;
    }
}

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
    hash_grid(r);
    trace_write(&r, sizeof r);
    return result;
}
