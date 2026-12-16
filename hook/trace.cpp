// Probes (docs/HOOK.md): ours, called in place of one of the original's
// calls (config/probes.tsv). Each calls the original's function and records
// what the harness compares.
#include <windows.h>
#include "trace.h"
#include "orders.h"
#include "world.h"
#include "../src/player.h"

extern "C" int __stdcall FUN_00469610(unsigned flags);  // the world tick
extern "C" DWORD DAT_00767a50;
extern "C" DWORD DAT_00767b3c;
extern "C" int DAT_00745420;
// The generators' states: signed, as the game shifts them arithmetically
// (0x6d1f10)
extern "C" int DAT_00757134;
extern "C" int DAT_00757138;
extern "C" int DAT_0075713c;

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
    wsprintfA(line, "%d %08lx %08lx\r\n", cell, o->field_6c, class_of(o));
    WriteFile(f, line, lstrlenA(line), &n, NULL);
}

static void hash_grid(TickRecord &r)
{
    r.objects = 0;
    r.objectHash = 2166136261u;
    int x0, y0, x1, y1;
    if (!grid_bounds(x0, y0, x1, y1))
        return;     // no level, or not one we know how to read
    HANDLE dump = INVALID_HANDLE_VALUE;
    if (DAT_00767a50 == g_dumpTick)
        dump = CreateFileA("grid.dump", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            const Class_00733c70 *list = grid_cell(y * GRID_WIDTH + x);
            if (!list)
                continue;
            for (int i = 0; i < list->field_8; i++) {
                const GridObject *o = static_cast<const GridObject *>(list->field_4[i]);
                if (!o || !(o->field_4 & 1))
                    continue;
                r.objects++;
                r.objectHash = fnv(fnv(r.objectHash, y * GRID_WIDTH + x), class_of(o));
                r.objectHash = fnv(r.objectHash, const_cast<GridObject *>(o)->FUN_005463b0());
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

// Who plays which race, on which cells: what the menus set up, so the
// harness can tell a game set up differently from one that plays differently.
static void setup(TickRecord &r)
{
    for (int i = 0; i < 16; i++)
        r.races[i] = DAT_00767a6c[i] ? (BYTE)DAT_00767a6c[i]->field_2c : 0xFF;
    int x0, y0, x1, y1;
    if (!grid_bounds(x0, y0, x1, y1))
        x0 = y0 = x1 = y1 = 0xFF;
    r.cells[0] = (BYTE)x0;
    r.cells[1] = (BYTE)y0;
    r.cells[2] = (BYTE)x1;
    r.cells[3] = (BYTE)y1;
}

// The tick thread's call of the world tick.
extern "C" int __stdcall probe_world_tick(unsigned flags)
{
    orders_before_tick();
    calls_tick();
    int result = FUN_00469610(flags);
    TickRecord r;
    r.worldTicks = DAT_00767a50;
    r.otherTicks = DAT_00767b3c;
    r.state = DAT_00745420;
    r.random[0] = DAT_00757134;
    r.random[1] = DAT_00757138;
    r.random[2] = DAT_0075713c;
    hash_grid(r);
    setup(r);
    trace_write(&r, sizeof r);
    return result;
}
