// Probes (docs/HOOK.md): ours, called in place of one of the original's
// calls (config/probes.tsv). Each calls the original's function and records
// what the harness compares.
#include <windows.h>
#include "trace.h"
#include "orders.h"
#include "frames.h"
#include "input.h"
#include "recording.h"
#include "world.h"
#include "../src/player.h"
#include "../src/research.h"

extern "C" int __stdcall FUN_00469610(unsigned flags);  // the world tick
extern "C" unsigned DAT_00767a50;
extern "C" DWORD DAT_00767b3c;
extern "C" int DAT_00745420;
// The generators' states: signed, as the game shifts them arithmetically
// (0x6d1f10)
extern "C" int DAT_00757134;
extern "C" int DAT_00757138;
extern "C" int DAT_0075713c;

// The records of a tick, built before they're written: the players' parts,
// then the objects
const DWORD MAX_RECORDS = 16384;
static PlayerRecord g_players[16 * 4];
static ObjectRecord g_objects[MAX_RECORDS];

static DWORD fnv_bytes(DWORD hash, const void *data, DWORD size)
{
    const BYTE *b = (const BYTE *)data;
    while (size--) {
        hash ^= *b++;
        hash *= 16777619;
    }
    return hash;
}

static void zero(void *data, DWORD size)
{
    BYTE *b = (BYTE *)data;
    while (size--)
        *b++ = 0;
}

// E2150_GRID_DUMP=N: at world tick N, each live object's cell, field_6c (a
// unit's) and vtable, a line each, in grid.dump (a diagnostic).
static DWORD g_dumpTick = 0xFFFFFFFF;
// E2150_RESEARCH_DUMP=N: at world tick N, each player's research items and
// production records, a line each, in research.dump: what an order needs to
// name one (docs/HOOK.md, "Orders")
static DWORD g_researchTick = 0xFFFFFFFF;

// E2150_TRACE_TICKS=short, or FIRST-LAST: the world ticks that are traced, all
// without it
static bool g_short;
static DWORD g_first = 0;
static DWORD g_last = 0xFFFFFFFF;

static void dump_line(HANDLE f, int cell, const GridObject *o)
{
    char line[48];
    DWORD n;
    DWORD id = is_unit(o) ? static_cast<const Class_007372b8 *>(o)->field_6c : 0xFFFFFFFF;
    wsprintfA(line, "%d %08lx %08lx\r\n", cell, id, class_of(o));
    WriteFile(f, line, lstrlenA(line), &n, NULL);
}

// The second kind of building that holds money: a kind was added before it
// in Lost Souls
#ifdef LOSTSOULS
const int KIND_1F = 0x20;
#else
const int KIND_1F = 0x1f;
#endif

// What the harness compares of an object: its fields, and the slots the Get
// natives read, which in every class on the map object read fields and call
// nothing but other objects' same slot (docs/HOOK.md, "Probes")
static void read_object(ObjectRecord &r, int cell, const GridObject *object)
{
    GridObject *o = const_cast<GridObject *>(object);
    zero(&r, sizeof r);
    r.vtable = class_of(o);
    r.cell = (WORD)cell;
    r.position[0] = o->field_28.field_0;
    r.position[1] = o->field_28.field_2;
    r.position[2] = o->field_28.field_4;
    r.field_2e = o->field_2e;
    r.field_2f = o->field_2f;
    r.field_30 = o->field_30;
    r.hp = o->GetHP();
    r.shield = o->GetShield();
    r.temperature = o->GetTemperature();
    r.electronics = o->GetElectronics();
    r.ammo = o->GetAmmo();
    r.command = 0xFFFF;
    unsigned kind = o->FUN_00404110();
    if ((kind & 0x101) != 0x101)
        return;
    const Class_0072b6fc *u = static_cast<const Class_0072b6fc *>(o);
    r.unit = 1;
    if (u->field_d4)
        r.command = u->field_d4->field_c;
    r.commands = (WORD)u->field_dc.field_8;
    r.commandBits = u->field_d8;
    r.commandAt = u->field_f0;
    if ((kind & 0x10101) == 0x10101) {
        const Class_0072c744 *b = static_cast<const Class_0072c744 *>(u);
        if (b->field_fc == 0xb || b->field_fc == KIND_1F)
            r.money = b->field_218;
    }
}

static DWORD hash_words(DWORD hash, const Class_0072b6a0 &array)
{
    hash = fnv_bytes(hash, &array.field_8, sizeof array.field_8);
    return fnv_bytes(hash, array.field_4, array.field_8 * sizeof *array.field_4);
}

static void dump_printf(HANDLE f, const char *format, int a, int b, int c, unsigned d,
                        unsigned e)
{
    char line[80];
    DWORD n;
    wsprintfA(line, format, a, b, c, d, e);
    WriteFile(f, line, lstrlenA(line), &n, NULL);
}

// A player's research and production: the counts, and the hash over them
static void read_research(int number, const Class_00730a1c *player, WORD &researched,
                          WORD &records, WORD &queued, DWORD &hash, HANDLE dump)
{
    researched = records = 0;
    const Class_00730a48 &queue = player->field_114;
    queued = (WORD)queue.field_8;
    hash = fnv_bytes(2166136261u, &player->field_128, sizeof player->field_128);
    hash = fnv_bytes(hash, &queue.field_8, sizeof queue.field_8);
    // each entry but for the three bytes after its state, which are never set:
    // 0x46e880 builds the entry on its stack, writes only the byte of the
    // state there and copies all 0x2c bytes into the queue
    for (int q = 0; q < queue.field_8; q++) {
        const Type_0046e880 &entry = queue.field_4[q];
        hash = fnv_bytes(hash, &entry, (const BYTE *)entry.unknown_5 - (const BYTE *)&entry);
        hash = fnv_bytes(hash, &entry.field_8,
                         sizeof entry - ((const BYTE *)&entry.field_8 - (const BYTE *)&entry));
    }
    const Class_00735134 *r = player->field_54;
    if (!r)
        return;
    const Class_0072cd70 *sorted[] = {
        &r->field_c, &r->field_24, &r->field_3c, &r->field_54, &r->field_6c,
    };
    int i, j;
    for (i = 0; i < 5; i++)
        hash = hash_words(hash, *sorted[i]);
    for (i = 0; i < 4; i++) {
        hash = hash_words(hash, r->field_94[i]);
        hash = hash_words(hash, r->field_f4[i]);
        hash = hash_words(hash, r->field_154[i]);
    }
    for (i = 0; i < 7; i++)
        hash = hash_words(hash, r->field_1b4[i]);
    researched = (WORD)r->field_c.field_8;
    for (i = 0; i < 4; i++) {
        const Class_00735110 &list = r->field_260[i];
        hash = fnv_bytes(hash, &list.field_8, sizeof list.field_8);
        records = (WORD)(records + list.field_8);
        for (j = 0; j < list.field_8; j++) {
            const Class_00732cc0 &record = list.field_4[j];
            hash = fnv_bytes(hash, &record.field_4, sizeof record.field_4);
            hash = fnv_bytes(hash, &record.field_8, sizeof record.field_8);
            hash = fnv_bytes(hash, &record.field_c, sizeof record.field_c);
            hash = fnv_bytes(hash, &record.field_10, sizeof record.field_10);
            hash = fnv_bytes(hash, &record.field_14, sizeof record.field_14);
            hash = fnv_bytes(hash, &record.field_18, sizeof record.field_18);
            hash = fnv_bytes(hash, &record.field_1c, sizeof record.field_1c);
            hash = fnv_bytes(hash, record.field_2c, sizeof record.field_2c);
            const Type_006fe590 &name = record.field_4c;
            hash = fnv_bytes(hash, name.field_0->field_c, name.field_0->field_8);
            if (dump != INVALID_HANDLE_VALUE) {
                dump_printf(dump, "%d record %d %d entry %08x bits %08x\r\n", number, i,
                            record.field_4, record.field_8, record.field_c);
                for (int k = 0; k < 4; k++)
                    if (record.field_2c[k].field_0 != -1)
                        dump_printf(dump, "%d record %d place %d %08x %08x\r\n", number,
                                    record.field_4, k, record.field_2c[k].field_0,
                                    record.field_2c[k].field_4);
            }
        }
    }
    if (dump != INVALID_HANDLE_VALUE)
        for (j = 0; j < queue.field_8; j++)
            dump_printf(dump, "%d queued %d: number %d\r\n", number, queue.field_4[j].field_0,
                        queue.field_4[j].field_28, 0, 0);
    if (dump != INVALID_HANDLE_VALUE)
        for (j = 0; j < r->field_c.field_8; j++)
            dump_printf(dump, "%d researched %d\r\n", number, r->field_c.field_4[j], 0, 0, 0);
}

static void read_players(TickRecord &r)
{
    r.players = 0;
    HANDLE dump = INVALID_HANDLE_VALUE;
    if (DAT_00767a50 == g_researchTick)
        dump = CreateFileA("research.dump", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    for (int n = 0; n < 16; n++) {
        const Class_00730a1c *player = DAT_00767a6c[n];
        if (!player)
            continue;
        WORD researched, records, queued;
        DWORD research;
        read_research(n, player, researched, records, queued, research, dump);
        // its diplomacy: the players by their bits, the offers (src/diplomacy.cpp)
        research = fnv_bytes(research, &player->field_3c, 5 * sizeof player->field_3c);
        research = fnv_bytes(research, &player->field_6c, sizeof player->field_6c);
        research = fnv_bytes(research, &player->field_6e, sizeof player->field_6e);
        research = hash_words(research, player->field_70);
        for (int level = 0; level < 4; level++) {
            const Class_00733b90 *part = player->field_8[level];
            if (!DAT_00767aac[level] || !part)
                continue;
            PlayerRecord &p = g_players[r.players++];
            p.number = (BYTE)n;
            p.level = (BYTE)level;
            p.unused = 0;
            p.money = part->field_48;
            p.collected = part->field_134.field_0[0];
            p.field_13c = part->field_134.field_0[2];
            p.sentToBase = part->field_134.field_0[14];
            p.researched = researched;
            p.records = records;
            p.queued = queued;
            p.current = (short)player->field_128;
            p.research = fnv_bytes(research, &part->field_24, sizeof part->field_24);
        }
    }
    if (dump != INVALID_HANDLE_VALUE)
        CloseHandle(dump);
}

// Every level's objects (grid_cells): the current level's and the others',
// a campaign's base and its mission at once
static void read_grid(TickRecord &r)
{
    static WORD cells[GRID_WIDTH * GRID_WIDTH];
    r.objects = 0;
    int n = grid_cells(cells);
    HANDLE dump = INVALID_HANDLE_VALUE;
    if (DAT_00767a50 == g_dumpTick)
        dump = CreateFileA("grid.dump", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    for (int c = 0; c < n; c++) {
        const Class_00733c70 *list = grid_cell(cells[c]);
        if (!list)
            continue;
        for (int i = 0; i < list->field_8; i++) {
            const GridObject *o = static_cast<const GridObject *>(list->field_4[i]);
            if (!o || !(o->field_4 & 1) || r.objects >= MAX_RECORDS)
                continue;
            read_object(g_objects[r.objects++], cells[c], o);
            if (dump != INVALID_HANDLE_VALUE)
                dump_line(dump, cells[c], o);
        }
    }
    if (dump != INVALID_HANDLE_VALUE)
        CloseHandle(dump);
}

static DWORD number(const char *&p)
{
    DWORD n = 0;
    for (; *p >= '0' && *p <= '9'; p++)
        n = n * 10 + (*p - '0');
    return n;
}

// A tick from the environment, or none
static DWORD env_tick(const char *name)
{
    char tick[16];
    const char *p = tick;
    return GetEnvironmentVariableA(name, tick, sizeof tick) ? number(p) : 0xFFFFFFFF;
}

bool trace_short()
{
    return g_short;
}

void trace_install()
{
    g_dumpTick = env_tick("E2150_GRID_DUMP");
    g_researchTick = env_tick("E2150_RESEARCH_DUMP");
    char ticks[32];
    const char *p = ticks;
    if (!GetEnvironmentVariableA("E2150_TRACE_TICKS", ticks, sizeof ticks))
        return;
    if (*p == 's') {
        g_short = true;
        return;
    }
    g_first = number(p);
    if (*p++ == '-')
        g_last = number(p);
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
    if (!orders_before_tick())
        return 0;
    recording_before_tick();
    calls_tick();
    frames_before_tick();
    int result = FUN_00469610(flags);
    frames_after_tick();
    TickRecord r;
    r.worldTicks = DAT_00767a50;
    r.otherTicks = DAT_00767b3c;
    r.state = DAT_00745420;
    r.random[0] = DAT_00757134;
    r.random[1] = DAT_00757138;
    r.random[2] = DAT_0075713c;
    read_players(r);
    read_grid(r);
    r.hash = fnv_bytes(fnv_bytes(recording_hash(), g_players, r.players * sizeof(PlayerRecord)),
                       g_objects, r.objects * sizeof(ObjectRecord));
    setup(r);
    recording_after_tick();
    if (r.worldTicks >= g_first && r.worldTicks <= g_last)
        trace_write(&r, sizeof r);
    if (r.worldTicks >= g_first && r.worldTicks <= g_last && !g_short) {
        trace_write(g_players, r.players * sizeof(PlayerRecord));
        trace_write(g_objects, r.objects * sizeof(ObjectRecord));
    }
    input_after_tick();
    return result;
}
