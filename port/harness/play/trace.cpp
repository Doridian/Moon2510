// The probe (docs/REPLAY.md): called in place of the world tick by its
// caller (tools/port.py, PROBED). It runs the tick and records what's
// compared.
#include <windows.h>
#include "trace.h"
#include "orders.h"
#include "pins.h"
#include "input.h"
#include "recording.h"
#include "../savetrial.h"
#include "world.h"
#include "../../../src/player.h"
#include "../../../src/research.h"

extern "C" int tick_world(unsigned flags);              // the world tick
extern "C" unsigned g_world_tick;
extern "C" DWORD g_menu_ticks;
extern "C" int g_game_state;
// The generators' states: signed, as the game shifts them arithmetically
// (0x6e8140)
extern "C" int g_random_state;
extern "C" int g_second_random_state;
extern "C" int g_land_random_state;

// The records of a tick, built before they're written: the players' parts,
// then the objects
const DWORD MAX_RECORDS = 16384;
static PlayerRecord g_player_records[16 * 4];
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
// name one (docs/REPLAY.md, "Orders")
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
    DWORD id = is_unit(o) ? static_cast<const PlacedObject *>(o)->object_number : 0xFFFFFFFF;
    wsprintfA(line, "%d %08x %08x\r\n", cell, id, class_of(o));
    WriteFile(f, line, lstrlenA(line), &n, NULL);
}

// The second kind of building that holds money
const int KIND_1F = 0x20;

// What the harness compares of an object: its fields, and the slots the Get
// natives read, which in every class on the map object read fields and call
// nothing but other objects' same slot (docs/REPLAY.md, "Probes")
static void read_object(ObjectRecord &r, int cell, const GridObject *object)
{
    GridObject *o = const_cast<GridObject *>(object);
    zero(&r, sizeof r);
    r.vtable = class_of(o);
    r.cell = (WORD)cell;
    r.position[0] = o->position.x;
    r.position[1] = o->position.y;
    r.position[2] = o->position.z;
    r.heading = o->heading;
    r.tilt = o->tilt;
    r.roll = o->roll;
    r.hp = o->GetHP();
    r.shield = o->GetShield();
    r.temperature = o->GetTemperature();
    r.electronics = o->GetElectronics();
    r.ammo = o->GetAmmo();
    r.command = 0xFFFF;
    unsigned kind = o->class_bits();
    if ((kind & 0x101) != 0x101)
        return;
    const CActive *u = static_cast<const CActive *>(o);
    r.unit = 1;
    if (u->command)
        r.command = u->command->type;
    r.commands = (WORD)u->commands.count;
    r.commandBits = u->command_flags;
    r.commandAt = u->command_index;
    if ((kind & 0x10101) == 0x10101) {
        const Building *b = static_cast<const Building *>(u);
        if (b->building_kind == 0xb || b->building_kind == KIND_1F)
            r.money = b->money;
    }
}

static DWORD hash_words(DWORD hash, const NumberArray &array)
{
    hash = fnv_bytes(hash, &array.count, sizeof array.count);
    return fnv_bytes(hash, array.elements, array.count * sizeof *array.elements);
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
static void read_research(int number, const Player *player, WORD &researched,
                          WORD &records, WORD &queued, DWORD &hash, HANDLE dump)
{
    researched = records = 0;
    const ResearchQueue &queue = player->research_queue;
    queued = (WORD)queue.count;
    hash = fnv_bytes(2166136261u, &player->research_index, sizeof player->research_index);
    hash = fnv_bytes(hash, &queue.count, sizeof queue.count);
    // each entry but for the three bytes after its state, which are never set:
    // 0x470090 builds the entry on its stack, writes only the byte of the
    // state there and copies all 0x2c bytes into the queue
    for (int q = 0; q < queue.count; q++) {
        const ResearchQueueEntry &entry = queue.elements[q];
        hash = fnv_bytes(hash, &entry, (const BYTE *)entry.unknown_05 - (const BYTE *)&entry);
        hash = fnv_bytes(hash, &entry.paid,
                         sizeof entry - ((const BYTE *)&entry.paid - (const BYTE *)&entry));
    }
    const PlayerResearch *r = player->research;
    if (!r)
        return;
    const SortedNumberArray *sorted[] = {
        &r->researched_items, &r->open_items, &r->held_back_open_items, &r->held_back_items,
            &r->building_entries,
    };
    int i, j;
    for (i = 0; i < 5; i++)
        hash = hash_words(hash, *sorted[i]);
    for (i = 0; i < 4; i++) {
        hash = hash_words(hash, r->buildings_by_level[i]);
        hash = hash_words(hash, r->held_back_buildings_by_level[i]);
        hash = hash_words(hash, r->disabled_buildings_by_level[i]);
    }
    for (i = 0; i < 7; i++)
        hash = hash_words(hash, r->best_entries[i]);
    researched = (WORD)r->researched_items.count;
    for (i = 0; i < 4; i++) {
        const ProductionRecordArray &list = r->records[i];
        hash = fnv_bytes(hash, &list.count, sizeof list.count);
        records = (WORD)(records + list.count);
        for (j = 0; j < list.count; j++) {
            const ProductionRecord &record = list.elements[j];
            hash = fnv_bytes(hash, &record.record_id, sizeof record.record_id);
            hash = fnv_bytes(hash, &record.product, sizeof record.product);
            hash = fnv_bytes(hash, &record.kind_flags, sizeof record.kind_flags);
            hash = fnv_bytes(hash, &record.build_ticks, sizeof record.build_ticks);
            hash = fnv_bytes(hash, &record.cost, sizeof record.cost);
            hash = fnv_bytes(hash, &record.shield, sizeof record.shield);
            hash = fnv_bytes(hash, &record.script_id, sizeof record.script_id);
            hash = fnv_bytes(hash, record.places, sizeof record.places);
            const WideText &name = record.record_name;
            hash = fnv_bytes(hash, name.buffer->text, name.buffer->length * sizeof(WCHAR));
            if (dump != INVALID_HANDLE_VALUE) {
                dump_printf(dump, "%d record %d %d entry %08x bits %08x\r\n", number, i,
                            record.record_id, record.product, record.kind_flags);
                for (int k = 0; k < 4; k++)
                    if (record.places[k].equipment != -1)
                        dump_printf(dump, "%d record %d place %d %08x %08x\r\n", number,
                                    record.record_id, k, record.places[k].equipment,
                                    record.places[k].entry_in_equipment);
            }
        }
    }
    if (dump != INVALID_HANDLE_VALUE)
        for (j = 0; j < queue.count; j++)
            dump_printf(dump, "%d queued %d: number %d\r\n", number, queue.elements[j].item_index,
                        queue.elements[j].queue_number, 0, 0);
    if (dump != INVALID_HANDLE_VALUE)
        for (j = 0; j < r->researched_items.count; j++)
            dump_printf(dump, "%d researched %d\r\n", number, r->researched_items.elements[j], 0, 0, 0);
}

static void read_players(TickRecord &r)
{
    r.players = 0;
    HANDLE dump = INVALID_HANDLE_VALUE;
    if (g_world_tick == g_researchTick)
        dump = CreateFileA("research.dump", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    for (int n = 0; n < 16; n++) {
        const Player *player = g_players[n];
        if (!player)
            continue;
        WORD researched, records, queued;
        DWORD research;
        read_research(n, player, researched, records, queued, research, dump);
        // its diplomacy: the players by their bits, the offers (src/diplomacy.cpp)
        research = fnv_bytes(research, &player->allies, 7 * sizeof player->allies);
        research = fnv_bytes(research, &player->alliances_offered, sizeof player->alliances_offered);
        research = fnv_bytes(research, &player->alliances_received, sizeof player->alliances_received);
        research = hash_words(research, player->alliance_offer_numbers);
        for (int level = 0; level < 4; level++) {
            const PlayerPart *part = player->parts[level];
            if (!g_levels[level] || !part)
                continue;
            PlayerRecord &p = g_player_records[r.players++];
            p.number = (BYTE)n;
            p.level = (BYTE)level;
            p.unused = 0;
            p.money = part->money;
            p.collected = part->statistics.money_by_reason[0];
            p.field_13c = part->statistics.money_by_reason[2];
            p.sentToBase = part->statistics.money_by_reason[14];
            p.researched = researched;
            p.records = records;
            p.queued = queued;
            p.current = (short)player->research_index;
            p.research = fnv_bytes(research, &part->is_base, sizeof part->is_base);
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
    if (g_world_tick == g_dumpTick)
        dump = CreateFileA("grid.dump", GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    for (int c = 0; c < n; c++) {
        const CellArray *list = grid_cell(cells[c]);
        if (!list)
            continue;
        for (int i = 0; i < list->count; i++) {
            const GridObject *o = static_cast<const GridObject *>(list->elements[i]);
            if (!o || !(o->flags & 1) || r.objects >= MAX_RECORDS)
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
        r.races[i] = g_players[i] ? (BYTE)g_players[i]->race : 0xFF;
    int x0, y0, x1, y1;
    if (!grid_bounds(x0, y0, x1, y1))
        x0 = y0 = x1 = y1 = 0xFF;
    r.cells[0] = (BYTE)x0;
    r.cells[1] = (BYTE)y0;
    r.cells[2] = (BYTE)x1;
    r.cells[3] = (BYTE)y1;
}

// The tick thread's call of the world tick.
extern "C" int probe_world_tick(unsigned flags)
{
    if (!orders_before_tick())
        return 0;
    savetrial_before_tick();
    recording_before_tick();
    pins_before_tick();
    int result = tick_world(flags);
    pins_after_tick();
    TickRecord r;
    r.worldTicks = g_world_tick;
    r.otherTicks = g_menu_ticks;
    r.state = g_game_state;
    r.random[0] = g_random_state;
    r.random[1] = g_second_random_state;
    r.random[2] = g_land_random_state;
    read_players(r);
    read_grid(r);
    r.hash = fnv_bytes(fnv_bytes(recording_hash(), g_player_records, r.players * sizeof(PlayerRecord)),
                       g_objects, r.objects * sizeof(ObjectRecord));
    setup(r);
    recording_after_tick();
    if (r.worldTicks >= g_first && r.worldTicks <= g_last)
        trace_write(&r, sizeof r);
    if (r.worldTicks >= g_first && r.worldTicks <= g_last && !g_short) {
        trace_write(g_player_records, r.players * sizeof(PlayerRecord));
        trace_write(g_objects, r.objects * sizeof(ObjectRecord));
    }
    input_after_tick();
    savetrial_tick(r, g_player_records, g_objects);
    return result;
}
