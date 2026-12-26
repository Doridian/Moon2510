// The frames' pace (smooth.h). The original draws at most 20 a second, and
// counts them: the panels slide, marks blink, a view turned by a key turns by
// so much in each. Those stay, each at its time, but they aren't all that's
// drawn: between two of them the port draws as many more as the display shows.
// The mouse and the keys are read in each, the cameras move by the time, and
// what the ticks and the counted frames move is shown on its way from the last
// but one to the last.
//
// The ticks go on in their own thread, and wait while a frame is drawn. A frame
// that a tick would have to wait for lets it go first.
#include <algorithm>
#include <math.h>
#include <optional>
#include <stdlib.h>
#include <vector>
#include "../platform/clock.h"
#include "../platform/window.h"
#include <windows.h>
#include "../../src/objects.h"
#include "../../src/state.h"
#include "../../src/renderer.h"
#include "../../src/view.h"
#include "display.h"
#include "runtime.h"
#include "smooth.h"

#undef min                              // windows.h has them as macros
#undef max

extern "C" OwnedHandle g_tick_mutex;    // held by the ticks or a frame
extern "C" volatile __int64 g_shortest_frame_interval;  // the shortest time between two frames,
extern "C" volatile __int64 g_longest_frame_interval;  // and the longest; 0: a frame for every tick
extern "C" OwnedHandle g_not_paused_event;  // the ticks go on
extern "C" OwnedHandle g_tick_thread_end;   // there are none
extern "C" volatile __int64 g_next_tick_time;   // when the next is due, by the clock (clock_now),
extern "C" volatile __int64 g_tick_length;      // and how long one lasts
extern "C" void __stdcall tick_view_controls(int ticks);
extern "C" void move_pushed_cameras();  // the cameras, for a frame
extern "C" void __stdcall draw_screen(int still);
void moon_show_later(bool later);       // port/platform/windows_programs.cpp
void moon_show();

// What drawing moves on by itself
extern "C" int g_weather_moves;         // whether the time goes on in it
extern "C" BYTE g_interface_mesh_angle;  // the angle of the meshes in the buttons
extern "C" int g_view_turn;
extern "C" int g_logo_ticks_left;       // how much longer the logo is shown
extern "C" float g_frames_a_second;     // how many frames a second, which the rain falls by
extern "C" float g_draw_distance;       // how far the land is drawn, by how long frames take
extern "C" int g_first_frame_index;
extern "C" int g_next_frame_index;
extern "C" int g_frame_number;
extern "C" int g_tile_under_mouse_x;
extern "C" int g_tile_under_mouse_y;
extern "C" int g_tile_under_mouse_layer;
extern "C" MapObject *g_object_under_mouse;

const int MESH_TURN = 0x16;             // what a frame adds to g_interface_mesh_angle
const int64_t A_MILLISECOND = platform::CLOCK_RATE / 1000;

int moon_frames = 20;
int moon_frames_between;
int moon_numbers_between;
int moon_ticks_late;
int64_t moon_ticks_waited;
bool moon_is_between;
thread_local float moon_frame_share = 1;

static int64_t shown_at;                // the moment the frame shows: as even as the display's,
                                        // whenever it's drawn
static int64_t counted_at;              // when the last counted frame was due
static int64_t begun;                   // when it was begun
static bool drawing;                    // ours is being drawn, not one that something else asks for
static float tick_share = 1;            // how far it is on the way from the last tick but one to
                                        // the last, 0 to 1
static float counted_share = 1;         // and the same by the counted frames
static float drawn_share = 1;           // moon_frame_share, for what's drawn

// MOON_BETWEEN: so many between each two of the original's, for a test that must
// not go by the clock. Theirs stay the original's
static int asked_between()
{
    static const char *asked = getenv("MOON_BETWEEN");
    static const int count = asked ? atoi(asked) : -1;
    return count;
}

static int rate()
{
    if (moon_frames)
        return moon_frames;
    static int shown;
    static uint32_t asked;
    uint32_t now = platform::clock_milliseconds();
    if (!shown || now - asked > 1000) {
        // (the display can be another one by now)
        asked = now;
        shown = moon_frame_limit(0);
    }
    return shown;
}

bool moon_is_smooth()
{
    return asked_between() < 0 && g_longest_frame_interval && moon_frames != 20 && rate() > 20;
}

bool moon_shows_between() { return asked_between() > 0 || moon_is_smooth(); }

float moon_tick_part() { return drawing ? tick_share - 1 : 0; }
int64_t moon_shown_at() { return shown_at; }
float moon_counted_part() { return drawing ? counted_share : 1; }

double moon_weather_often(double often)
{
    return moon_is_smooth() && drawing ? 1 / std::max(drawn_share, 0.01f) : often;
}

static bool ticks_go_on()
{
    return g_not_paused_event.handle && WaitForSingleObject(g_not_paused_event.handle, 0) == WAIT_OBJECT_0
        && WaitForSingleObject(g_tick_thread_end.handle, 0) != WAIT_OBJECT_0;
}

// --- a frame ------------------------------------------------------------------------

static float within_one(int64_t part, int64_t whole)
{
    return (float)std::clamp((double)part / (double)whole, 0.0, 1.0);
}

void moon_frame_begins()
{
    begun = platform::clock_now();
    if (moon_is_smooth()) {
        int64_t now = platform::clock_now();
        if (shown_at > now + g_shortest_frame_interval || shown_at < now - g_shortest_frame_interval)
            shown_at = now;             // the first, or something took long
        if (!moon_is_between && (shown_at > counted_at + g_shortest_frame_interval
                                 || shown_at < counted_at - g_shortest_frame_interval / 2))
            counted_at = shown_at;
        tick_share = g_tick_length > 0 ? 1 - within_one(g_next_tick_time - shown_at, g_tick_length) : 1;
        counted_share = within_one(shown_at - counted_at, g_shortest_frame_interval);
        drawn_share = moon_frame_share;
        moon_windows_go();
    } else if (!moon_is_between) {
        tick_share = counted_share = drawn_share = 1;
    }
    drawing = true;
    if (!moon_is_between)
        moon_windows_counted();
    moon_places_begin();
}

void moon_frame_placed()
{
    moon_frame_share = 1;
    if (!moon_is_between)
        moon_random_frame();
    moon_places_cameras();
    moon_windows_shift(true);
    moon_show_later(true);
}

void moon_views_drawn()
{
    if (!drawing)
        return;
    moon_log_frame();
    moon_places_back();
}

void moon_frame_over()
{
    moon_places_back();                 // (if it wasn't drawn)
    moon_windows_shift(false);
    drawing = false;
    const int64_t due = g_next_tick_time, now = platform::clock_now();
    if (due < now && due > begun && ticks_go_on()) {
        moon_ticks_late++;
        moon_ticks_waited += now - due;
    }
}

namespace {

// A global that has its value back when this goes
template <class Value>
class Kept {
public:
    explicit Kept(Value &global) : global(global), before(global) {}
    ~Kept() { global = before; }
    Kept(const Kept &) = delete;
    Kept &operator=(const Kept &) = delete;

private:
    Value &global;
    const Value before;
};

// What's under the mouse, found by drawing. In a test it stays what the counted
// frame found: that's what the replays are compared by
class KeptUnderMouse {
public:
    KeptUnderMouse() : x(g_tile_under_mouse_x), y(g_tile_under_mouse_y), layer(g_tile_under_mouse_layer),
        object(g_object_under_mouse)
    {
        if (object)
            object->references++;
    }
    ~KeptUnderMouse()
    {
        if (g_object_under_mouse)
            g_object_under_mouse->give_up();
        g_object_under_mouse = object;
    }

private:
    Kept<int> x, y, layer;
    MapObject *object;                  // held
};

// The cameras stand still in it, where the last counted frame shook them to
class NotShaken {
public:
    NotShaken()
    {
        for (int i = 0; i < g_camera_records.count; i++) {
            before.push_back(g_camera_records.elements[i].shaking);
            g_camera_records.elements[i].shaking = 0;
        }
    }
    ~NotShaken()
    {
        for (int i = 0; i < g_camera_records.count && i < (int)before.size(); i++)
            g_camera_records.elements[i].shaking = before[i];
    }

private:
    std::vector<float> before;
};

}

// The screen, and nothing that's counted moved on by it
static void draw_uncounted()
{
    Kept<int> weather_moves(g_weather_moves), view_turn(g_view_turn), logo(g_logo_ticks_left);
    Kept<int> next_record(g_next_frame_record), first_record(g_first_frame_record);
    Kept<int> next_index(g_next_frame_index), first_index(g_first_frame_index);
    Kept<float> rate(g_frames_a_second), distance(g_draw_distance);
    Kept<BYTE> angle(g_interface_mesh_angle);
    NotShaken cameras;
    std::optional<KeptUnderMouse> under_mouse;
    if (!moon_is_smooth())
        under_mouse.emplace();
    if (!moon_is_smooth())
        g_weather_moves = 0;
    g_interface_mesh_angle += (BYTE)(int)(MESH_TURN * counted_share) - MESH_TURN;      // (it adds that first)
    int number = g_frame_number;
    moon_random_again(true);
    draw_screen(1);
    moon_random_again(false);
    moon_numbers_between += g_frame_number - number;
    moon_frames_between++;
}

// A frame between, and how long the ticks couldn't go on for it
static int64_t draw_between()
{
    WaitForSingleObject(g_tick_mutex.handle, INFINITE);
    int64_t held = platform::clock_now();
    moon_is_between = true;
    if (moon_is_smooth())
        tick_view_controls(0);
    moon_frame_begins();
    if (moon_is_smooth())
        move_pushed_cameras();
    moon_frame_placed();
    draw_uncounted();
    moon_frame_over();
    moon_is_between = false;
    ReleaseSemaphore(g_tick_mutex.handle, 1, 0);
    held = platform::clock_now() - held;
    moon_show();
    return held;
}

// --- their pace ----------------------------------------------------------------------

// A tick that's due before a frame would be over goes first, and all that are behind:
// else they waited for the frame, and the game went slower. Till the next counted frame
// at most, which the original draws too. A tick that doesn't come isn't waited for again:
// it has something else to wait for itself (a network game's turn)
static void let_tick_go(int64_t held, int64_t next)
{
    static int64_t in_vain = -1;        // the tick that didn't come
    int64_t ahead = held;
    for (int64_t now = platform::clock_now(); now < next && ticks_go_on(); ) {
        const int64_t due = g_next_tick_time;
        if (due - now > ahead || due == in_vain)
            return;
        for (const int64_t end = std::max(now, due) + 10 * A_MILLISECOND; g_next_tick_time == due; ) {
            platform::clock_sleep_until(now + A_MILLISECOND / 10);
            now = platform::clock_now();
            if (now >= end) {
                in_vain = due;
                return;
            }
        }
        ahead = 0;                      // one that's still to come once only: frames may be longer than ticks
    }
}

static int draw_smoothly()
{
    static int64_t held;                // how long one keeps the ticks, about
    const int64_t whole = g_shortest_frame_interval, next = counted_at + whole;
    while (moon_is_smooth()) {
        const int64_t period = platform::CLOCK_RATE / rate();
        int64_t at = shown_at + period, now = platform::clock_now();
        if (now > at + period / 2 || at > now + whole) {
            at = now;                   // the display is slower than that, or something took long
        } else if (now < at) {
            platform::clock_sleep_until(at);
        } else {
            at += (now - at) / 10;      // the display's own time, without its unevenness
        }
        moon_frame_share = within_one(at - shown_at, whole);
        shown_at = at;
        let_tick_go(held, next);
        if (at + period / 2 >= next) {
            counted_at = next;
            return 0;
        }
        held = std::max(draw_between(), held - held / 16);
    }
    moon_frame_share = 1;
    return 0;
}

int moon_draw_between(int left)
{
    const int count = asked_between();
    if (count > 0)
        for (int i = 1; i <= count; i++) {
            // NOLINTNEXTLINE(clang-analyzer-optin.taint.TaintedDiv): count is more than 0
            tick_share = counted_share = (float)i / (float)(count + 1);
            draw_between();
        }
    return moon_is_smooth() ? draw_smoothly() : left;
}
