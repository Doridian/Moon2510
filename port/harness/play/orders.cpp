// Orders by tick, for the replay harness (docs/REPLAY.md, "Orders").
//
// In a single-player game the interface applies an order to the selection
// as soon as it's given (GameInterface::give_command calls PlayerPart::order_command), from its own thread,
// at no particular point of a tick. The multiplayer encoding (GameInterface::encode_command) can't
// carry it either: it names units by an ID they only have in a multiplayer
// game. The harness gives orders its own way, at a tick boundary, on the
// tick thread, as a script native does: a command for each unit, through
// the unit's vtable +0x5e4 (CActive::give_command).
//
// - E2150_ORDERS_OUT=FILE: the probe on GameInterface::give_command's call of PlayerPart::order_command takes
//   the order (its type, its parameters, and the units, each held) instead
//   of applying it. Before the next world tick the order is written to
//   FILE, with the units by their place in the grid, and given.
// - E2150_ORDERS_IN=FILE: before each world tick, the orders FILE has for
//   that tick are given, the units found by their place in the grid. The
//   interface's own orders are applied as the game does.
//
// The file: OrderFileHeader, then for each order an OrderRecord and its
// units, a UnitRef each. An order's target (an attack's unit, say) is
// carried the same way, by its place in the grid. A UnitRef can name a
// player instead (PLAYER_CELL), whose part carries the order out.
#include <windows.h>
#include "orders.h"
#include "world.h"
#include "records.h"
#include "saves.h"
#include "scene.h"

struct Selection {
    void *unknown_00;
    GridObject **items;
    int count;
};

extern "C" unsigned g_world_tick;    // the world tick counter
extern "C" void start_chosen_mission(int mission);            // MISSION_ORDER's

// A member's, called as a function: the object, and nothing in the second
extern "C" void FUN_004caa10(void *controller, int, UnitCommand *command, Selection **units);

const DWORD QUEUE = 32;             // orders given in one tick
const DWORD UNITS = 64;             // units an order is for

struct Pending {
    WORD type;
    BYTE params[PARAMS];
    GridObject *target;             // held
    DWORD count;
    GridObject *units[UNITS];
};

static CRITICAL_SECTION g_lock;
static Pending g_queue[QUEUE];
static DWORD g_queued;
static HANDLE g_out = INVALID_HANDLE_VALUE;

static BYTE *g_in;                  // the orders to give, read whole
static DWORD g_inSize;
static DWORD g_inAt;

// No CRT here: CopyMemory would be its memcpy.
static void copy(void *to, const void *from, DWORD size)
{
    BYTE *d = (BYTE *)to;
    const BYTE *f = (const BYTE *)from;
    while (size--)
        *d++ = *f++;
}

// 0x49344e: the interface's call of PlayerPart::order_command in a single-player game.
extern "C" void probe_order(void *controller, int, UnitCommand *command, Selection **units)
{
    if (g_out == INVALID_HANDLE_VALUE || !command || !units || !*units) {
        FUN_004caa10(controller, 0, command, units);
        return;
    }
    const Selection *s = *units;
    EnterCriticalSection(&g_lock);
    if (g_queued < QUEUE) {
        Pending &p = g_queue[g_queued++];
        p.type = command->type;
        command_params(command, p.params);
        p.target = static_cast<GridObject *>(command->target_object);
        if (p.target)
            InterlockedIncrement((LONG *)&p.target->references);
        p.count = 0;
        for (int i = 0; i < s->count && p.count < UNITS; i++) {
            GridObject *o = s->items[i];
            if (o && (o->flags & 1)) {
                InterlockedIncrement((LONG *)&o->references);
                p.units[p.count++] = o;
            }
        }
    }
    LeaveCriticalSection(&g_lock);
}

static void give(WORD type, const BYTE *params, GridObject *target, GridObject *unit)
{
    UnitCommand *c = new_command(type, params, target);
    if (!c)
        return;
    give_command(unit, c);
    release(c);
}

static DWORD g_answers = 2166136261u;       // FNV-1a's start: no answers

void orders_answer(const void *data, DWORD size)
{
    const BYTE *b = (const BYTE *)data;
    while (size--) {
        g_answers ^= *b++;
        g_answers *= 16777619;
    }
}

DWORD orders_hash()
{
    return g_answers;
}

// One of the harness's own that make something to draw, with its units found
static bool given_to_scene(const OrderRecord *r)
{
    const UnitRef *refs = (const UnitRef *)(r + 1);
    GridObject *objects[UNITS];
    int count = 0;
    for (WORD k = 0; k < r->units && count < (int)UNITS; k++) {
        GridObject *unit = refs[k].cell != PLAYER_CELL ? grid_at(refs[k].cell, refs[k].rank) : NULL;
        if (unit && is_unit(unit))
            objects[count++] = unit;
    }
    return scene_order(r->type, r->params, objects, count);
}

// An order for a player, carried out by its part at once (PLAYER_CELL), or
// one of the harness's own
static void give_player(WORD type, const BYTE *params, WORD number, GridObject *target)
{
    if (record_order(type, params, number, target))
        return;
    PlayerPart *part = player_part(number);
    UnitCommand *c = part ? new_command(type, params, target) : NULL;
    if (!c)
        return;
    part->carry_out_player_command(c);
    release(c);
}

// An order's target, found by its place in the grid now, or none
static GridObject *target_of(const OrderRecord &r)
{
    return r.target.cell == NO_CELL ? NULL : grid_at(r.target.cell, r.target.rank);
}

bool orders_before_tick()
{
    if (g_out != INVALID_HANDLE_VALUE) {
        static Pending now[QUEUE];
        EnterCriticalSection(&g_lock);
        DWORD count = g_queued;
        copy(now, g_queue, count * sizeof(Pending));
        g_queued = 0;
        LeaveCriticalSection(&g_lock);
        for (DWORD i = 0; i < count; i++) {
            const Pending &p = now[i];
            UnitRef refs[UNITS];
            WORD n = 0;
            for (DWORD u = 0; u < p.count; u++)
                if (grid_find(p.units[u], refs[n].cell, refs[n].rank))
                    n++;
            OrderRecord r;
            r.target.cell = NO_CELL;
            r.target.rank = 0;
            if (p.target && !grid_find(p.target, r.target.cell, r.target.rank))
                r.target.cell = NO_CELL;
            r.tick = g_world_tick;
            r.type = p.type;
            r.units = n;
            copy(r.params, p.params, sizeof r.params);
            DWORD written;
            WriteFile(g_out, &r, sizeof r, &written, NULL);
            WriteFile(g_out, refs, n * sizeof(UnitRef), &written, NULL);
            GridObject *target = target_of(r);
            for (WORD k = 0; k < n; k++)
                give(r.type, r.params, target, grid_at(refs[k].cell, refs[k].rank));
            for (DWORD h = 0; h < p.count; h++)
                release(p.units[h]);
            release(p.target);
        }
    }
    while (g_in && g_inAt + sizeof(OrderRecord) <= g_inSize) {
        const OrderRecord *r = (const OrderRecord *)(g_in + g_inAt);
        DWORD end = g_inAt + sizeof(OrderRecord) + r->units * sizeof(UnitRef);
        if (r->tick > g_world_tick || end > g_inSize)
            break;
        if (r->tick == g_world_tick && r->type == MISSION_ORDER) {
            start_chosen_mission(*(const int *)r->params);
        } else if (r->tick == g_world_tick && r->type == SAVE_ORDER) {
            save_game(*(const int *)r->params);
        } else if (r->tick == g_world_tick && r->type == LOAD_ORDER) {
            g_inAt = end;
            load_game();
            return false;
        } else if (r->tick == g_world_tick && !given_to_scene(r)) {
            const UnitRef *refs = (const UnitRef *)(r + 1);
            GridObject *target = target_of(*r);
            for (WORD k = 0; k < r->units; k++) {
                if (refs[k].cell == PLAYER_CELL) {
                    give_player(r->type, r->params, refs[k].rank, target);
                    continue;
                }
                GridObject *unit = grid_at(refs[k].cell, refs[k].rank);
                if (unit)
                    give(r->type, r->params, target, unit);
            }
        }
        g_inAt = end;
    }
    return true;
}

const char *orders_install()
{
    InitializeCriticalSection(&g_lock);
    char path[MAX_PATH];
    if (GetEnvironmentVariableA("E2150_ORDERS_OUT", path, sizeof path)) {
        g_out = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL);
        if (g_out == INVALID_HANDLE_VALUE)
            return "orders: can't write the orders\r\n";
        OrderFileHeader h = { { 'E', '2', 'O', 'R' }, ORDERS_VERSION };
        DWORD n;
        WriteFile(g_out, &h, sizeof h, &n, NULL);
        return "orders: recording\r\n";
    }
    if (GetEnvironmentVariableA("E2150_ORDERS_IN", path, sizeof path)) {
        HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
        if (f == INVALID_HANDLE_VALUE)
            return "orders: can't read the orders\r\n";
        DWORD size = GetFileSize(f, NULL), n = 0;
        g_in = (BYTE *)VirtualAlloc(NULL, size + 1, MEM_COMMIT, PAGE_READWRITE);
        if (g_in)
            ReadFile(f, g_in, size, &n, NULL);
        CloseHandle(f);
        const OrderFileHeader *h = (const OrderFileHeader *)g_in;
        if (!g_in || n != size || size < sizeof *h || h->magic[0] != 'E' || h->magic[1] != '2'
            || h->magic[2] != 'O' || h->magic[3] != 'R' || h->version != ORDERS_VERSION) {
            g_in = NULL;
            return "orders: not an orders file\r\n";
        }
        g_inSize = size;
        g_inAt = sizeof *h;
        return "orders: replaying\r\n";
    }
    return NULL;
}

DWORD orders_place()
{
    return g_inAt;
}

void orders_go_back(DWORD place)
{
    g_inAt = place;
}

void orders_close()
{
    if (g_out != INVALID_HANDLE_VALUE)
        CloseHandle(g_out);
}
