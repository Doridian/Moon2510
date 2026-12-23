// A person's game recorded, and played again (docs/HOOK.md, "Recordings").
//
// The game's main thread draws and has the interface act while it holds the
// semaphore that the tick thread ticks under, so what a player does reaches
// the world between two ticks. In a single-player game it gets there through
// few places, and each is read just before a tick runs:
//
// - the queue of each player's part (Class_00733b90 +0x10c, src/part.h): the
//   orders to units and the player's own (0x4c9fb0), and the designs (0x4c99a0,
//   0x4c9d00). The part's tick empties it (0x4c86b0), so what's in it before a
//   tick is what was put in since the last;
// - the campaign's numbers that the globe and the mission's end leave for its
//   next tick (0x572320, 0x572310);
// - the lines typed into the console.
//
// A recording starts from a saved game, the only start that's whole: loading
// one is the player's own doing, or, for a game or a campaign just started,
// the save that the game makes of each at its start (999999), which is loaded
// at the next frame. A game goes on differently from its save than without it
// (the random generators', at least), so the player has to play the loaded
// one too.
//
// Played again, the saved game is loaded from the menu, and each event done
// before its tick. Nobody closes the dialogs then, so a pause is ended at the
// next frame, and only one frame a second is drawn.
#include <windows.h>
#include "orders.h"
#include "recording.h"
#include "trace.h"
#include "world.h"
#include "../src/console.h"
#include "../src/part.h"
#include "../src/production.h"
#include "../src/saved.h"
#include "../src/state.h"
#include "../src/widgets.h"
#include "../src/window.h"

extern "C" int __stdcall FUN_00464da0(const char *file, int a);         // a saved game loaded
extern "C" BYTE __stdcall FUN_00466bc0(const char *file, Type_006fe590 *missing);    // whether it can
extern "C" int __stdcall FUN_00463580(const char *name);                // a campaign started
struct Type_00464530;
extern "C" int __stdcall FUN_00464530(const Type_00464530 *settings);   // a game started
extern "C" void __stdcall FUN_005d7010(int a);                          // a frame drawn
extern "C" int __stdcall FUN_005526f0(const char *name, int a);         // a player's settings written,
extern "C" int __stdcall FUN_00552f10(const char *name, int a);         // and read
extern "C" void __stdcall FUN_00652db0(int paused);
extern "C" int DAT_00757134;            // the random generators' states
extern "C" int DAT_00757138;
extern "C" int DAT_0075713c;
extern "C" int DAT_007497ec;            // the campaign's numbers (src/script.cpp)
extern "C" int DAT_009d0914;
extern "C" int DAT_009d08d8;
extern "C" int DAT_009d08dc;
extern "C" Class_0073b254 DAT_00a3d2b0; // the windows on the screen

static int *const GLOBALS[] = { &DAT_007497ec, &DAT_009d0914, &DAT_009d08d8, &DAT_009d08dc };
const int GLOBAL_COUNT = sizeof GLOBALS / sizeof *GLOBALS;

const DWORD MENU_FRAMES = 60;           // the menu's first frames, before a game is loaded
const DWORD DRAWN = 1000;               // milliseconds between the frames drawn in a game played
static const char PLAYED[] = "replay.sav";      // the saved game, put there by tools/recording.py
static const char PLAYER[] = "replay";

static char g_dir[MAX_PATH];
static HANDLE g_out = INVALID_HANDLE_VALUE;     // recording
static bool g_on;                       // in a game that's recorded, or played
static bool g_starting;                 // loaded: its first tick is still to come
static bool g_reload;                   // started: its save to be loaded at the next frame
static DWORD g_number;                  // of its saved game
static DWORD g_traced;                  // the trace's records so far
static int g_globals[GLOBAL_COUNT];     // as the last tick left them

static BYTE *g_in;                      // playing: the events, read whole
static DWORD g_inSize;
static DWORD g_inAt;
static DWORD g_frames;
static bool g_loaded;

static void write(BYTE kind, BYTE player, BYTE level, const void *data, DWORD size,
                  const void *more = NULL, DWORD moreSize = 0)
{
    RecordedEvent e = { DAT_00767a50, kind, player, level, 0, size + moreSize };
    DWORD n;
    WriteFile(g_out, &e, sizeof e, &n, NULL);
    WriteFile(g_out, data, size, &n, NULL);
    if (moreSize)
        WriteFile(g_out, more, moreSize, &n, NULL);
}

static void note(const char *format, DWORD a, DWORD b = 0)
{
    char line[128];
    wsprintfA(line, format, a, b);
    say(line);
}

static void end_recording()
{
    if (g_on && g_out != INVALID_HANDLE_VALUE)
        write(EVENT_END, 0, 0, &g_traced, sizeof g_traced);
    g_on = false;
}

// --- starting ------------------------------------------------------------------

// A saved game loaded, a copy of it kept beside the events first
static int load(const char *file, int a)
{
    if (g_out == INVALID_HANDLE_VALUE)
        return FUN_00464da0(file, a);
    char from[MAX_PATH], to[MAX_PATH + 16];
    end_recording();
    // the names are in the game's output directory (tools/run.py)
    wsprintfA(from, "out\\%s", file);
    wsprintfA(to, "%s\\%lu.sav", g_dir, ++g_number);
    bool kept = CopyFileA(from, to, FALSE) != 0;
    if (!kept)
        note("recording: no copy of saved game %lu (error %lu)\r\n", g_number, GetLastError());
    int loaded = FUN_00464da0(file, a);
    g_on = g_starting = loaded && kept;
    if (g_on)
        note("recording: game %lu\r\n", g_number);
    return loaded;
}

// 0x462e29, 0x465939, 0x52224b: the calls of 0x464da0
extern "C" int __stdcall probe_load(const char *file, int a)
{
    g_reload = false;
    return load(file, a);
}

// 0x524473, 0x65597e: a campaign's start; 0x63bc7f, 0x63d05b: a game's
extern "C" int __stdcall probe_campaign(const char *name)
{
    end_recording();
    int started = FUN_00463580(name);
    g_reload = started && g_out != INVALID_HANDLE_VALUE;
    return started;
}

extern "C" int __stdcall probe_game(const Type_00464530 *settings)
{
    end_recording();
    int started = FUN_00464530(settings);
    g_reload = started && DAT_00745420 == 1 && g_out != INVALID_HANDLE_VALUE;
    return started;
}

// --- recording -----------------------------------------------------------------

static UnitRef place_of(const Class_0073d150 *object)
{
    UnitRef r;
    if (!object || !grid_find(static_cast<const GridObject *>(object), r.cell, r.rank)) {
        r.cell = NO_CELL;
        r.rank = 0;
    }
    return r;
}

const int UNITS = 1024;

static void write_order(BYTE player, BYTE level, const Type_004c99a0 &order)
{
    static UnitRef refs[UNITS];
    OrderedUnits o;
    const Class_0072dd94 *command = order.field_4;
    o.type = command->field_c;
    o.units = 0;
    command_params(command, o.params);
    UnitRef target = place_of(command->field_24);
    o.target[0] = target.cell;
    o.target[1] = target.rank;
    if (command->field_24 && target.cell == NO_CELL)
        note("recording: tick %lu: order %#lx's target has no place\r\n", DAT_00767a50, o.type);
    for (int i = 0; i < order.field_8.field_8 && o.units < UNITS; i++) {
        const Class_0073d150 *unit = order.field_8.field_4[i];
        if (!unit || !(unit->field_4 & 1))
            continue;                   // gone since
        refs[o.units] = place_of(unit);
        if (refs[o.units].cell == NO_CELL)
            note("recording: tick %lu: a unit given order %#lx has no place\r\n", DAT_00767a50,
                 o.type);
        o.units++;
    }
    write(EVENT_ORDER, player, level, &o, sizeof o, refs, o.units * sizeof *refs);
}

static void write_design(BYTE player, BYTE level, const Type_004c99a0 &order)
{
    const Class_00732cc0 &r = order.field_1c;
    Design d;
    d.what = order.field_0;
    d.fields[0] = r.field_4;
    d.fields[1] = r.field_8;
    d.fields[2] = (int)r.field_c;
    d.fields[3] = r.field_10;
    d.fields[4] = r.field_14;
    d.fields[5] = r.field_18;
    *(GUID *)d.id = r.field_1c;
    for (int i = 0; i < 4; i++) {
        d.places[2 * i] = r.field_2c[i].field_0;
        d.places[2 * i + 1] = r.field_2c[i].field_4;
    }
    write(EVENT_DESIGN, player, level, &d, sizeof d, r.field_4c.field_0->field_c,
          r.field_4c.field_0->field_8 * sizeof(WCHAR));
}

static void record()
{
    int i;
    if (g_starting) {
        StartedGame s = { g_number, g_traced, { DAT_00757134, DAT_00757138, DAT_0075713c } };
        write(EVENT_START, 0, 0, &s, sizeof s);
        for (i = 0; i < GLOBAL_COUNT; i++)
            g_globals[i] = *GLOBALS[i];
        g_starting = false;
    }
    for (i = 0; i < GLOBAL_COUNT; i++)
        if (*GLOBALS[i] != g_globals[i]) {
            int changed[2] = { i, *GLOBALS[i] };
            write(EVENT_GLOBAL, 0, 0, changed, sizeof changed);
        }
    for (BYTE n = 0; n < 16; n++)
        for (BYTE level = 0; DAT_00767a6c[n] && level < 4; level++) {
            const Class_00733b90 *part = DAT_00767a6c[n]->field_8[level];
            for (i = 0; part && i < part->field_10c.field_8; i++) {
                const Type_004c99a0 &order = part->field_10c.field_4[i];
                if (order.field_0)
                    write_design(n, level, order);
                else if (order.field_4)
                    write_order(n, level, order);
            }
        }
}

// 0x6562e3: the console's window giving it a line
extern "C" int __fastcall probe_console(Class_0073d024 *console, int, const char *line)
{
    if (g_on && g_out != INVALID_HANDLE_VALUE)
        write(EVENT_CONSOLE, 0, 0, line, lstrlenA(line) + 1);
    return console->FUN_006f1f00(line);
}

// Lost Souls: a movie opened. Its films are AVIs, and Wine's quartz reads
// through a null pointer as it looks for what decodes one (11.23): not opened
// at all they're passed over, as when there's no DirectShow.
extern "C" int __fastcall probe_film(Type_00677620 *player, int, const char *file)
{
    DWORD head[3] = { 0, 0, 0 };
    DWORD n;
    HANDLE f = CreateFileA(file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        ReadFile(f, head, sizeof head, &n, NULL);
        CloseHandle(f);
    }
    if (head[0] == 0x46464952 && head[2] == 0x20495641) {       // "RIFF", "AVI "
        say("recording: a film passed over\r\n");
        return 0;
    }
    return player->FUN_00677800(file);
}

// --- playing -------------------------------------------------------------------

static Class_00733b90 *part_of(const RecordedEvent &e)
{
    Class_00733b90 *part = e.player < 16 && e.level < 4 && DAT_00767a6c[e.player]
                           ? DAT_00767a6c[e.player]->field_8[e.level] : NULL;
    if (!part)
        note("recording: tick %lu: player %lu has no part there\r\n", e.tick, e.player);
    return part;
}

static void give_order(const RecordedEvent &e, const OrderedUnits &o)
{
    Class_00733b90 *part = part_of(e);
    if (!part)
        return;
    GridObject *target = o.target[0] == NO_CELL ? NULL : grid_at(o.target[0], o.target[1]);
    Class_0072dd94 *command = new_command(o.type, o.params, target);
    if (!command)
        return;
    // queued for nobody, then its units put in as the array holds them
    Type_00455890 none = { NULL };
    part->FUN_004c9fb0(command, &none);
    release(command);
    Class_0072b384 &units = part->field_10c.field_4[part->field_10c.field_8 - 1].field_8;
    const UnitRef *refs = (const UnitRef *)(&o + 1);
    for (WORD i = 0; i < o.units; i++) {
        GridObject *unit = refs[i].cell == NO_CELL ? NULL : grid_at(refs[i].cell, refs[i].rank);
        if (!unit) {
            note("recording: tick %lu: no unit for order %#lx\r\n", e.tick, o.type);
            continue;
        }
        int at = units.field_8;
        units.FUN_0056cee0(at + 1, -1, 1);
        InterlockedIncrement((LONG *)&unit->field_8);
        units.field_4[at] = unit;
    }
}

static void give_design(const RecordedEvent &e, const Design &d)
{
    Class_00733b90 *part = part_of(e);
    if (!part)
        return;
    Class_00732cc0 record;
    record.FUN_004b9140();
    record.field_4 = d.fields[0];
    record.field_8 = d.fields[1];
    record.field_c = d.fields[2];
    record.field_10 = d.fields[3];
    record.field_14 = d.fields[4];
    record.field_18 = d.fields[5];
    record.field_1c = *(const GUID *)d.id;
    for (int i = 0; i < 4; i++) {
        record.field_2c[i].field_0 = d.places[2 * i];
        record.field_2c[i].field_4 = d.places[2 * i + 1];
    }
    int length = (e.size - sizeof d) / sizeof(WCHAR);
    record.field_4c.FUN_006fe660(length);       // no CRT here: not assign's memcpy
    for (int k = 0; k < length; k++)
        record.field_4c.field_0->field_c[k] = ((const WCHAR *)(&d + 1))[k];
    record.field_4c.field_0->field_8 = length;
    record.field_4c.field_0->field_c[length] = 0;
    if (d.what == 1)
        part->FUN_004c99a0(&record);
    else
        part->FUN_004c9d00(&record);
    record.FUN_004b9460();
}

static void play()
{
    while (g_inAt + sizeof(RecordedEvent) <= g_inSize) {
        const RecordedEvent &e = *(const RecordedEvent *)(g_in + g_inAt);
        const void *data = &e + 1;
        DWORD end = g_inAt + sizeof e + e.size;
        if (e.tick > DAT_00767a50 || end > g_inSize)
            break;
        g_inAt = end;
        if (e.tick < DAT_00767a50) {
            note("recording: an event of tick %lu came at %lu\r\n", e.tick, DAT_00767a50);
            continue;
        }
        switch (e.kind) {
        case EVENT_START: {
            const StartedGame &s = *(const StartedGame *)data;
            DAT_00757134 = s.random[0];
            DAT_00757138 = s.random[1];
            DAT_0075713c = s.random[2];
            break;
        }
        case EVENT_ORDER:
            give_order(e, *(const OrderedUnits *)data);
            break;
        case EVENT_DESIGN:
            give_design(e, *(const Design *)data);
            break;
        case EVENT_GLOBAL:
            *GLOBALS[((const int *)data)[0] & 3] = ((const int *)data)[1];
            break;
        case EVENT_CONSOLE:
            DAT_00759fe0.FUN_006f1f00((const char *)data);
            break;
        }
    }
}

// 0x40aa06: the main thread drawing a frame
extern "C" void __stdcall probe_draw(int a)
{
    static DWORD drawn;
    if (g_in && g_on) {
        DWORD now = GetTickCount();
        if (now - drawn < DRAWN)
            return;
        drawn = now;
    }
    FUN_005d7010(a);
}

// --- both ----------------------------------------------------------------------

void recording_before_tick()
{
    if (g_on && DAT_00745420 > 1)
        end_recording();                // back in the menus
    if (!g_on)
        return;
    if (g_in)
        play();
    else
        record();
}

void recording_after_tick()
{
    g_traced++;
    for (int i = 0; i < GLOBAL_COUNT; i++)
        g_globals[i] = *GLOBALS[i];
}

void recording_frame()
{
    if (g_reload) {
        g_reload = false;
        Type_006fe590 name;
        name.init();
        FUN_00467760(&name, 999999);
        load(name.field_0->field_c, 0);
        name.release();
    }
    if (!g_in)
        return;
    if (!g_loaded && DAT_00a3d2b0.field_8 > 0 && ++g_frames > MENU_FRAMES) {
        g_loaded = true;
        g_on = true;                    // its first tick may come before the load returns
        // a player's settings, made and read as the editor's start does
        // (0x4648e0): the interface can't be made without
        FUN_005526f0(PLAYER, -1);
        FUN_00552f10(PLAYER, -1);
        // the index has the files that were there as it was made, but not this
        // directory's: the game puts in what it writes itself (0x6f5bf0)
        DAT_00759f58.FUN_006f8570(DAT_00759f58.field_60.field_0->field_c, PLAYED);
        g_on = FUN_00464da0(PLAYED, 0) != 0;
        if (g_on) {
            say("recording: loaded\r\n");
        } else {
            Type_006fe590 missing;
            missing.init();
            note("recording: can't load the saved game (%lu); missing: ",
                 FUN_00466bc0(PLAYED, &missing));
            say(missing.field_0->field_c);
            say("\r\n");
            missing.release();
        }
    }
    if (g_on && WaitForSingleObject(DAT_00759f24.field_0, 0) != WAIT_OBJECT_0)
        FUN_00652db0(0);
}

static HANDLE open(const char *name, DWORD access, DWORD how)
{
    char path[MAX_PATH + 16];
    wsprintfA(path, "%s\\%s", g_dir, name);
    return CreateFileA(path, access, FILE_SHARE_READ, NULL, how, FILE_ATTRIBUTE_NORMAL, NULL);
}

const char *recording_install()
{
    RecordingHeader h = { { 'E', '2', 'R', 'C' }, RECORDING_VERSION };
    DWORD n = 0;
    if (GetEnvironmentVariableA("E2150_RECORD_DIR", g_dir, sizeof g_dir)) {
        g_out = open("events.bin", GENERIC_WRITE, CREATE_ALWAYS);
        if (g_out == INVALID_HANDLE_VALUE)
            return "recording: can't write the events\r\n";
        WriteFile(g_out, &h, sizeof h, &n, NULL);
        return "recording: on\r\n";
    }
    if (GetEnvironmentVariableA("E2150_PLAY_DIR", g_dir, sizeof g_dir)) {
        HANDLE f = open("events.bin", GENERIC_READ, OPEN_EXISTING);
        if (f == INVALID_HANDLE_VALUE)
            return "recording: can't read the events\r\n";
        g_inSize = GetFileSize(f, NULL);
        g_in = (BYTE *)VirtualAlloc(NULL, g_inSize + 1, MEM_COMMIT, PAGE_READWRITE);
        if (g_in)
            ReadFile(f, g_in, g_inSize, &n, NULL);
        CloseHandle(f);
        const RecordingHeader *got = (const RecordingHeader *)g_in;
        if (!g_in || n != g_inSize || n < sizeof h || *(const DWORD *)got->magic != *(DWORD *)h.magic
            || got->version != h.version) {
            g_in = NULL;
            return "recording: not a recording's events\r\n";
        }
        g_inAt = sizeof h;
        return "recording: played\r\n";
    }
    return NULL;
}

DWORD recording_hash()
{
    return g_in || g_out != INVALID_HANDLE_VALUE ? 2166136261u : orders_hash();
}

void recording_close()
{
    if (g_out == INVALID_HANDLE_VALUE)
        return;
    end_recording();
    CloseHandle(g_out);
}
