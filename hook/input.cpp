// The player's input by frame, for the replay harness (docs/HOOK.md, "Input").
//
// The game's main thread (0x40a980) draws in a loop, and each time round it
// first calls 0x657ec0, which reads the mouse and the keyboard (0x66ec40) and
// has the interface act on them. The tick thread is kept out meanwhile (the
// semaphore DAT_00759f28). E2150_INPUT_IN=FILE: from the first world tick on,
// the probe on the call of 0x66ec40 hands the game FILE's input in place of
// DirectInput's, through the functions 0x66ec40 itself hands each event to.
//
// For a frame to come at the same place in every run, frames and ticks take
// turns: a tick waits for the frame after the last one, and a frame for the
// tick after the last frame, unless the game is paused, when only frames go
// on. The clock has to be pinned (E2150_FRAMES_PIN=clock): it moves with each
// tick, and here with each frame of a paused game. The frame counter is set by
// the frame.
//
// What the interface shows is hashed as each frame begins, and goes into
// every later tick's hash (orders_answer). E2150_INPUT_LOG=FILE: a line for
// each frame where it changed; E2150_INPUT_EVERY, set: one for each frame.
//
// E2150_INPUT_WINDOWS=FRAME: every window of that frame, a line for each.
//
// E2150_INPUT_LIVE, set: where the file ends the game waits for more to be
// added to it, and says so in the log.
#include <windows.h>
#include "frames.h"
#include "input.h"
#include "orders.h"
#include "recording.h"
#include "trace.h"
#include "world.h"
#include "../src/game.h"
#include "../src/part.h"
#include "../src/terrain.h"
#include "../src/unit.h"
#include "../src/view.h"
#include "../src/window.h"

extern "C" int __stdcall FUN_0066ec40(int a);           // the devices read
extern "C" void __stdcall FUN_0066ef40(InputEvent *event);      // an event of the mouse's
extern "C" void __stdcall FUN_0066f240(InputEvent *event);      // and of the keyboard's
extern "C" void __stdcall FUN_005725c0(int x, int y, int z, int a, int b, int c, int level);
extern "C" void __stdcall FUN_0046a1c0(int won, int b);         // the players' results written down
extern "C" HANDLE DAT_00759f28;         // held by the thread that ticks or draws
extern "C" HANDLE DAT_00759f24;         // set while the game isn't paused
extern "C" HANDLE DAT_00759f00;         // set for the tick thread to end
extern "C" DWORD DAT_00759ef0;          // the shortest a frame takes, 64 bits
extern "C" DWORD g_frame_count;         // the frame counter
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;
extern "C" BYTE g_mouse_buttons;        // its buttons down, a bit each
extern "C" MapObject *DAT_009dcd10;             // the object under it
extern "C" Class_0073b254 DAT_00a3d2b0;         // the windows on the screen

const DWORD FRAME_COUNTER = 0x100000;   // where the frame counter starts: past the menus'
const DWORD FRAME_TIME = 50;            // milliseconds, for a double click: a tick's
const DWORD FNV = 2166136261u;
const int DEPTH = 8;                    // windows in windows

static HANDLE g_in = INVALID_HANDLE_VALUE;
static HANDLE g_log = INVALID_HANDLE_VALUE;
static bool g_live;
static bool g_ended;                    // no more in the file
static bool g_have;                     // g_next is yet to be done
static InputRecord g_next;
static DWORD g_frame;
static bool g_every;                    // a line for every frame
static DWORD g_windows = 0xffffffff;    // the frame whose windows are told
static volatile bool g_active;          // from the first world tick on
static volatile bool g_ticked;          // a tick since the last frame,
static volatile bool g_framed;          // and a frame since the last tick

static DWORD fnv(DWORD hash, const void *data, DWORD size)
{
    const BYTE *b = (const BYTE *)data;
    while (size--) {
        hash ^= *b++;
        hash *= 16777619;
    }
    return hash;
}

static DWORD fnv_int(DWORD hash, int n)
{
    return fnv(hash, &n, sizeof n);
}

// --- what the interface shows ----------------------------------------------------

static DWORD hash_object(DWORD hash, const MapObject *object)
{
    if (!object)
        return fnv_int(hash, 0);
    hash = fnv_int(hash, class_of(object));
    return fnv(hash, &object->position, sizeof object->position);
}

// A window and those in it: their classes, places, states and texts
static void tell_window(const Window *window, const WCHAR *text, int state, int depth)
{
    char line[160];
    DWORD n;
    int length = text ? lstrlenW(text) : 0;
    wsprintfA(line, "%d %08lx %ld,%ld-%ld,%ld %08x %d images %d text %d %08lx\r\n", depth,
              class_of(window), window->screen_place.left, window->screen_place.top, window->screen_place.right,
              window->screen_place.bottom, window->window_flags, state, window->images.count, length,
              fnv(FNV, text, length * sizeof *text));
    WriteFile(g_log, line, lstrlenA(line), &n, NULL);
    if (length) {               // what it says, its first characters
        for (n = 0; n < (DWORD)length && n < 60; n++)
            line[n] = text[n] >= ' ' && text[n] < 0x7f ? (char)text[n] : '?';
        line[n++] = '\r';
        line[n++] = '\n';
        WriteFile(g_log, line, n, &n, NULL);
    }
}

static DWORD hash_window(DWORD hash, Window *window, int depth, int &count)
{
    count++;
    hash = fnv_int(hash, class_of(window));
    hash = fnv(hash, &window->screen_place, sizeof window->screen_place);
    hash = fnv_int(hash, window->window_flags);
    hash = fnv_int(hash, window->state());
    const WCHAR *text = window->FUN_0049bd90_s11();
    if (g_frame == g_windows && g_log != INVALID_HANDLE_VALUE)
        tell_window(window, text, window->state(), depth);
    if (text)
        hash = fnv(hash, text, lstrlenW(text) * sizeof *text);
    if (depth < DEPTH)
        for (int i = 0;; i++) {
            Window *child = window->FUN_005463a0(i);
            if (!child)
                break;
            hash = hash_window(hash, child, depth + 1, count);
        }
    return hash;
}

struct Shown {
    DWORD windows;      // the windows' hash
    int count;          // and how many, with those in them
    DWORD game;         // the game object's fields'
    DWORD selected;     // what's selected's,
    int selection;      // and how many
    DWORD camera;
};

static void look(Shown &s)
{
    int i;
    s.windows = FNV;
    s.count = 0;
    for (i = 0; i < DAT_00a3d2b0.count; i++)
        s.windows = hash_window(s.windows, DAT_00a3d2b0.elements[i], 0, s.count);
    s.camera = FNV;
    const View *view = current_view();
    if (view) {
        const Type_005fb9b0 &c = g_camera_records.elements[view->cameras[view->camera_index]->record_index];
        s.camera = fnv(s.camera, c.look_at, sizeof c.look_at);
        s.camera = fnv(s.camera, &c.field_3c, sizeof c.field_3c);
        s.camera = fnv(s.camera, &c.field_54, sizeof c.field_54);
    }
    s.game = s.selected = FNV;
    s.selection = 0;
    const GameInterface *g = g_interface;
    if (!g)
        return;
    DWORD h = s.game;
    h = fnv_int(h, g->level_index);
    h = fnv_int(h, g->field_38);
    h = fnv_int(h, g->mouse_state);
    h = fnv_int(h, g->field_208);
    h = fnv_int(h, g->field_20c);
    h = fnv_int(h, g->field_210);
    h = fnv_int(h, g->click_command);
    h = fnv_int(h, g->field_28c);
    h = fnv(h, g->field_358, sizeof g->field_358);
    h = fnv_int(h, g->field_36c);
    h = fnv_int(h, g->field_394);
    h = fnv_int(h, g->dialog ? g->dialog->class_bits() : 0);
    s.game = h;
    for (i = 0; i < 4; i++) {
        const ObjectArray *list = g->selected[i].array;
        if (!list)
            continue;
        s.selection += list->count;
        for (int j = 0; j < list->count; j++)
            s.selected = hash_object(s.selected, (const MapObject *)list->elements[j]);
    }
}

static void see()
{
    static Shown last;
    Shown s;
    look(s);
    orders_answer(&s, sizeof s);
    orders_answer(&g_mouse_position, sizeof g_mouse_position);
    orders_answer(&DAT_00a3d534, sizeof DAT_00a3d534);
    DWORD over = hash_object(FNV, DAT_009dcd10);
    orders_answer(&over, sizeof over);
    orders_answer(&DAT_009dcd8c, sizeof DAT_009dcd8c);
    orders_answer(&DAT_009dcd90, sizeof DAT_009dcd90);
    if (g_log == INVALID_HANDLE_VALUE)
        return;
    const DWORD *a = (const DWORD *)&s, *b = (const DWORD *)&last;
    bool same = !g_every;
    for (int i = 0; i < sizeof s / sizeof *a; i++)
        same = same && a[i] == b[i];
    if (same)
        return;
    last = s;
    const GameInterface *g = g_interface;
    Position at(0, 0, 0);
    if (DAT_009dcd10)
        at = DAT_009dcd10->position;
    char line[320];
    DWORD n;
    wsprintfA(line, "%lu tick %lu windows %d %08lx game %08lx selected %d %08lx camera %08lx"
                    " mouse %d,%d %02x over %08lx at %d,%d,%d tile %d,%d doing %d command %d dialog %d\r\n",
              g_frame, g_world_tick, s.count, s.windows, s.game, s.selection, s.selected,
              s.camera, g_mouse_position / 8, DAT_00a3d534 / 8, g_mouse_buttons,
              DAT_009dcd10 ? class_of(DAT_009dcd10) : 0, at.x, at.y, at.z, DAT_009dcd8c, DAT_009dcd90,
              g ? g->mouse_state : 0, g ? g->click_command : 0,
              g && g->dialog ? g->dialog->class_bits() : 0);
    WriteFile(g_log, line, lstrlenA(line), &n, NULL);
}

// --- the input -------------------------------------------------------------------

// A line for the log: the frame, and what
static void note(const char *what)
{
    char line[64];
    DWORD n;
    if (g_log == INVALID_HANDLE_VALUE)
        return;
    wsprintfA(line, "%lu %s\r\n", g_frame, what);
    WriteFile(g_log, line, lstrlenA(line), &n, NULL);
}

// The next record, into g_next: false where there's none
static bool next()
{
    DWORD n;
    bool waiting = false;
    while (!g_have && !g_ended) {
        DWORD at = SetFilePointer(g_in, 0, NULL, FILE_CURRENT);
        if (ReadFile(g_in, &g_next, sizeof g_next, &n, NULL) && n == sizeof g_next) {
            g_have = true;
        } else if (g_live) {
            SetFilePointer(g_in, at, NULL, FILE_BEGIN);
            if (!waiting)
                note("waiting");
            waiting = true;
            Sleep(5);
        } else {
            g_ended = true;
            note("done");
        }
    }
    return g_have;
}

static void act(const InputRecord &r)
{
    const int *v = r.values;
    InputEvent e = { v[0], v[1] ? 0x80 : 0, FRAME_COUNTER + g_frame * FRAME_TIME, 0 };
    switch (r.kind) {
    case INPUT_MOVE:
        g_mouse_position = v[0] * 8;
        DAT_00a3d534 = v[1] * 8;
        break;
    case INPUT_BUTTON:
        e.what += 0xc;
        FUN_0066ef40(&e);
        break;
    case INPUT_KEY:
        // The game has Windows make the characters, by the thread's own keys
        if (v[0] == 0x2a || v[0] == 0x36) {
            BYTE keys[256];
            GetKeyboardState(keys);
            keys[VK_SHIFT] = v[1] ? 0x80 : 0;
            SetKeyboardState(keys);
        }
        FUN_0066f240(&e);
        break;
    case INPUT_CAMERA:
        FUN_005725c0(v[0], v[1], v[2], v[3], v[4], 0, 0);
        break;
    case INPUT_WHEEL:
        e.what = 8;
        e.data = v[0];
        FUN_0066ef40(&e);
        break;
    case INPUT_STATISTICS:
        FUN_0046a1c0(1, -1);
        g_interface->FUN_0048e370();
        break;
    }
}

// Whether the tick thread ticks: the game isn't paused, or ending
static bool running()
{
    return WaitForSingleObject(DAT_00759f24, 0) == WAIT_OBJECT_0
        && WaitForSingleObject(DAT_00759f00, 0) != WAIT_OBJECT_0;
}

// 0x657ecd: the main thread's call of 0x66ec40, as a frame begins
extern "C" int __stdcall probe_input(int a)
{
    recording_frame();
    if (!g_active)
        return FUN_0066ec40(a);
    while (!g_ticked && running()) {
        ReleaseSemaphore(DAT_00759f28, 1, NULL);
        Sleep(1);
        WaitForSingleObject(DAT_00759f28, INFINITE);
    }
    if (!g_ticked)
        clock_step();
    g_ticked = false;
    g_framed = true;
    g_frame_count = FRAME_COUNTER + g_frame;
    see();
    while (next() && g_next.frame <= g_frame) {
        act(g_next);
        g_have = false;
    }
    g_frame++;
    return 0;
}

void input_after_tick()
{
    if (g_in == INVALID_HANDLE_VALUE)
        return;
    if (!g_active) {
        DAT_00759ef0 = 0;
        DAT_007518bc = 1000.0f;         // as frames_before_tick has it
        g_mouse_position = 512 * 8;     // the middle of the screen, away from its edges
        DAT_00a3d534 = 384 * 8;
        g_active = true;
    }
    g_ticked = true;
    g_framed = false;
    // the frame's turn: this thread takes the semaphore back once it's drawn,
    // unless it's told to end, as the game's own loop has it
    HANDLE wait[2] = { DAT_00759f00, DAT_00759f28 };
    ReleaseSemaphore(DAT_00759f28, 1, NULL);
    while (!g_framed && running())
        Sleep(1);
    WaitForMultipleObjects(2, wait, FALSE, INFINITE);
}

const char *input_install()
{
    char path[MAX_PATH];
    if (!GetEnvironmentVariableA("E2150_INPUT_IN", path, sizeof path))
        return NULL;
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    InputFileHeader h;
    DWORD n;
    if (f == INVALID_HANDLE_VALUE || !ReadFile(f, &h, sizeof h, &n, NULL) || n != sizeof h
        || h.magic[0] != 'E' || h.magic[1] != '2' || h.magic[2] != 'I' || h.magic[3] != 'N'
        || h.version != INPUT_VERSION)
        return "input: not an input file\r\n";
    g_in = f;
    g_live = GetEnvironmentVariableA("E2150_INPUT_LIVE", path, sizeof path) != 0;
    g_every = GetEnvironmentVariableA("E2150_INPUT_EVERY", path, sizeof path) != 0;
    if (GetEnvironmentVariableA("E2150_INPUT_WINDOWS", path, sizeof path))
        for (g_windows = 0, n = 0; path[n] >= '0' && path[n] <= '9'; n++)
            g_windows = g_windows * 10 + (path[n] - '0');
    if (GetEnvironmentVariableA("E2150_INPUT_LOG", path, sizeof path))
        g_log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, NULL);
    return g_live ? "input: given, and waited for\r\n" : "input: given\r\n";
}
