// A person's game recorded, and played again (docs/REPLAY.md, "Recordings").
//
// The game's main thread draws and has the interface act while it holds the
// semaphore that the tick thread ticks under, so what a player does reaches
// the world between two ticks. In a single-player game it gets there through
// few places, and each is read just before a tick runs:
//
// - the queue of each player's part (PlayerPart +0x10c, src/part.h): the
//   orders to units and the player's own (PlayerPart::order_command), and the designs (PlayerPart::order_record_added,
//   PlayerPart::order_record_changed). The part's tick empties it (PlayerPart::carry_out_waiting_orders), so what's in it before a
//   tick is what was put in since the last;
// - the campaign's numbers that the globe and the mission's end leave for its
//   next tick (start_chosen_mission, 0x574290);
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
#include "../../../src/console.h"
#include "../../../src/part.h"
#include "../../../src/production.h"
#include "../../../src/saved.h"
#include "../../../src/state.h"
#include "../../../src/widgets.h"
#include "../../../src/window.h"

extern "C" int load_game_called(const char *file, int a);               // a saved game loaded
extern "C" BYTE check_saved_game(const char *file, ByteText *missing);               // whether it can
extern "C" int start_campaign_by_name(const char *name);                // a campaign started
class GameStart;
extern "C" int start_game(const GameStart *settings);                   // a game started
extern "C" void draw_screen(int a);                                     // a frame drawn
extern "C" int create_profile(const char *name, int a);                 // a player's settings written,
extern "C" int load_profile(const char *name, int a);                   // and read
extern "C" void pause_game(int paused);
extern "C" int g_random_state;          // the random generators' states
extern "C" int g_second_random_state;
extern "C" int g_land_random_state;
extern "C" int g_ai_start_mission;      // the campaign's numbers (src/script.cpp)
extern "C" int g_can_choose_mission;
extern "C" int g_mission_end_asked_by_button;
extern "C" int g_mission_end_asked;
extern "C" WindowArrayInUse g_shown_windows; // the windows on the screen

static int *const GLOBALS[] = { &g_ai_start_mission, &g_can_choose_mission, &g_mission_end_asked_by_button,
                               &g_mission_end_asked };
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
    RecordedEvent e = { g_world_tick, kind, player, level, 0, size + moreSize };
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
        return load_game_called(file, a);
    char from[MAX_PATH], to[MAX_PATH + 16];
    end_recording();
    // the names are in the game's output directory (tools/port_replay.py)
    wsprintfA(from, "out\\%s", file);
    wsprintfA(to, "%s\\%u.sav", g_dir, ++g_number);
    bool kept = CopyFileA(from, to, FALSE) != 0;
    if (!kept)
        note("recording: no copy of saved game %lu (error %lu)\r\n", g_number, GetLastError());
    int loaded = load_game_called(file, a);
    g_on = g_starting = loaded && kept;
    if (g_on)
        note("recording: game %lu\r\n", g_number);
    return loaded;
}

// 0x464699, 0x467229, 0x5238e4: the calls of load_game_called
extern "C" int probe_load(const char *file, int a)
{
    g_reload = false;
    return load(file, a);
}

// 0x525c1f, 0x665e15: a campaign's start; 0x64b3e8, 0x64c74f: a game's
extern "C" int probe_campaign(const char *name)
{
    end_recording();
    int started = start_campaign_by_name(name);
    g_reload = started && g_out != INVALID_HANDLE_VALUE;
    return started;
}

extern "C" int probe_game(const GameStart *settings)
{
    end_recording();
    int started = start_game(settings);
    g_reload = started && g_game_state == 1 && g_out != INVALID_HANDLE_VALUE;
    return started;
}

// --- recording -----------------------------------------------------------------

static UnitRef place_of(const CountedObject *object)
{
    UnitRef r;
    if (!object || !grid_find(static_cast<const GridObject *>(object), r.cell, r.rank)) {
        r.cell = NO_CELL;
        r.rank = 0;
    }
    return r;
}

const int UNITS = 1024;

static void write_order(BYTE player, BYTE level, const PendingOrder &order)
{
    static UnitRef refs[UNITS];
    OrderedUnits o;
    const UnitCommand *command = order.command;
    o.type = command->type;
    o.units = 0;
    command_params(command, o.params);
    UnitRef target = place_of(command->target_object);
    o.target[0] = target.cell;
    o.target[1] = target.rank;
    if (command->target_object && target.cell == NO_CELL)
        note("recording: tick %lu: order %#lx's target has no place\r\n", g_world_tick, o.type);
    for (int i = 0; i < order.objects.count && o.units < UNITS; i++) {
        const CountedObject *unit = order.objects.elements[i];
        if (!unit || !(unit->flags & 1))
            continue;                   // gone since
        refs[o.units] = place_of(unit);
        if (refs[o.units].cell == NO_CELL)
            note("recording: tick %lu: a unit given order %#lx has no place\r\n", g_world_tick,
                 o.type);
        o.units++;
    }
    write(EVENT_ORDER, player, level, &o, sizeof o, refs, o.units * sizeof *refs);
}

static void write_design(BYTE player, BYTE level, const PendingOrder &order)
{
    const ProductionRecord &r = order.record;
    Design d;
    d.what = order.kind;
    d.fields[0] = r.record_id;
    d.fields[1] = r.product;
    d.fields[2] = (int)r.kind_flags;
    d.fields[3] = r.build_ticks;
    d.fields[4] = r.cost;
    d.fields[5] = r.shield;
    *(GUID *)d.id = r.script_id;
    for (int i = 0; i < 4; i++) {
        d.places[(size_t)2 * i] = r.places[i].equipment;
        d.places[2 * i + 1] = r.places[i].entry_in_equipment;
    }
    write(EVENT_DESIGN, player, level, &d, sizeof d, r.record_name.buffer->text,
          r.record_name.buffer->length * sizeof(WCHAR));
}

static void record()
{
    int i;
    if (g_starting) {
        StartedGame s = { g_number, g_traced,
                         { g_random_state, g_second_random_state, g_land_random_state } };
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
        for (BYTE level = 0; g_players[n] && level < 4; level++) {
            const PlayerPart *part = g_players[n]->parts[level];
            for (i = 0; part && i < part->pending_orders.count; i++) {
                const PendingOrder &order = part->pending_orders.elements[i];
                if (order.kind)
                    write_design(n, level, order);
                else if (order.command)
                    write_order(n, level, order);
            }
        }
}

// 0x666726: the console's window giving it a line
extern "C" int probe_console(Console *console, int, const char *line)
{
    if (g_on && g_out != INVALID_HANDLE_VALUE)
        write(EVENT_CONSOLE, 0, 0, line, lstrlenA(line) + 1);
    return console->run_line(line);
}

// A movie opened. The films are AVIs, and Wine's quartz reads
// through a null pointer as it looks for what decodes one (11.23): not opened
// at all they're passed over, as when there's no DirectShow.
extern "C" int probe_film(MoviePlayer *player, int, const char *file)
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
    return player->open(file);
}

// --- playing -------------------------------------------------------------------

static PlayerPart *part_of(const RecordedEvent &e)
{
    PlayerPart *part = e.player < 16 && e.level < 4 && g_players[e.player]
                           ? g_players[e.player]->parts[e.level] : NULL;
    if (!part)
        note("recording: tick %lu: player %lu has no part there\r\n", e.tick, e.player);
    return part;
}

static void give_order(const RecordedEvent &e, const OrderedUnits &o)
{
    PlayerPart *part = part_of(e);
    if (!part)
        return;
    GridObject *target = o.target[0] == NO_CELL ? NULL : grid_at(o.target[0], o.target[1]);
    UnitCommand *command = new_command(o.type, o.params, target);
    if (!command)
        return;
    // queued for nobody, then its units put in as the array holds them
    ListSlot none = { NULL };
    part->order_command(command, &none);
    release(command);
    OrderArray &units = part->pending_orders.elements[part->pending_orders.count - 1].objects;
    const UnitRef *refs = (const UnitRef *)(&o + 1);
    for (WORD i = 0; i < o.units; i++) {
        GridObject *unit = refs[i].cell == NO_CELL ? NULL : grid_at(refs[i].cell, refs[i].rank);
        if (!unit) {
            note("recording: tick %lu: no unit for order %#lx\r\n", e.tick, o.type);
            continue;
        }
        int at = units.count;
        units.set_size(at + 1, -1, 1);
        InterlockedIncrement((LONG *)&unit->references);
        units.elements[at] = unit;
    }
}

static void give_design(const RecordedEvent &e, const Design &d)
{
    PlayerPart *part = part_of(e);
    if (!part)
        return;
    ProductionRecord record;
    record.construct();
    record.record_id = d.fields[0];
    record.product = d.fields[1];
    record.kind_flags = d.fields[2];
    record.build_ticks = d.fields[3];
    record.cost = d.fields[4];
    record.shield = d.fields[5];
    record.script_id = *(const GUID *)d.id;
    for (int i = 0; i < 4; i++) {
        record.places[i].equipment = d.places[(size_t)2 * i];
        record.places[i].entry_in_equipment = d.places[2 * i + 1];
    }
    int length = (int)((e.size - sizeof d) / sizeof(WCHAR));
    record.record_name.make_empty_buffer(length);  // no CRT here: not assign's memcpy
    for (int k = 0; k < length; k++)
        record.record_name.buffer->text[k] = ((const WCHAR *)(&d + 1))[k];
    record.record_name.buffer->length = length;
    record.record_name.buffer->text[length] = 0;
    if (d.what == 1)
        part->order_record_added(&record);
    else
        part->order_record_changed(&record);
    record.destruct_called();
}

static void play()
{
    while (g_inAt + sizeof(RecordedEvent) <= g_inSize) {
        const RecordedEvent &e = *(const RecordedEvent *)(g_in + g_inAt);
        const void *data = &e + 1;
        DWORD end = g_inAt + sizeof e + e.size;
        if (e.tick > g_world_tick || end > g_inSize)
            break;
        g_inAt = end;
        if (e.tick < g_world_tick) {
            note("recording: an event of tick %lu came at %lu\r\n", e.tick, g_world_tick);
            continue;
        }
        switch (e.kind) {
        case EVENT_START: {
            const StartedGame &s = *(const StartedGame *)data;
            g_random_state = s.random[0];
            g_second_random_state = s.random[1];
            g_land_random_state = s.random[2];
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
            g_console.run_line((const char *)data);
            break;
        }
    }
}

// 0x40abf1: the main thread drawing a frame
extern "C" void probe_draw(int a)
{
    static DWORD drawn;
    if (g_in && g_on) {
        DWORD now = GetTickCount();
        if (now - drawn < DRAWN)
            return;
        drawn = now;
    }
    draw_screen(a);
}

// --- both ----------------------------------------------------------------------

void recording_before_tick()
{
    if (g_on && g_game_state > 1)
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
        ByteText name;
        name.init();
        saved_game_path(&name, 999999);
        load(name.buffer->text, 0);
        name.release();
    }
    if (!g_in)
        return;
    if (!g_loaded && g_shown_windows.count > 0 && ++g_frames > MENU_FRAMES) {
        g_loaded = true;
        g_on = true;                    // its first tick may come before the load returns
        // a player's settings, made and read as the editor's start does
        // (start_editor): the interface can't be made without
        create_profile(PLAYER, -1);
        load_profile(PLAYER, -1);
        // the index has the files that were there as it was made, but not this
        // directory's: the game puts in what it writes itself (IndexedFile::own_finish)
        g_index.add_file(g_index.data_directory.buffer->text, PLAYED);
        g_on = load_game_called(PLAYED, 0) != 0;
        if (g_on) {
            say("recording: loaded\r\n");
        } else {
            ByteText missing;
            missing.init();
            note("recording: can't load the saved game (%lu); missing: ",
                 check_saved_game(PLAYED, &missing));
            say(missing.buffer->text);
            say("\r\n");
            missing.release();
        }
    }
    if (g_on && WaitForSingleObject(g_not_paused_event.handle, 0) != WAIT_OBJECT_0)
        pause_game(0);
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

DWORD recording_place()
{
    return g_inAt;
}

void recording_goes_back(DWORD place)
{
    g_inAt = place;
}

void recording_close()
{
    if (g_out == INVALID_HANDLE_VALUE)
        return;
    end_recording();
    CloseHandle(g_out);
}
