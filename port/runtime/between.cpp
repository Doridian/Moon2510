// Frames between the original's. The original draws at most 20 a second, and
// counts them: the panels slide, marks blink, the water and the rain go on and
// a view turned with the mouse turns by so much a frame, and the interface
// reads the mouse once in each. All that stays as it is. Between two of its
// frames the port draws the same moment again, with the cameras moved on,
// which go by the time, and the pointer where the mouse is by now.
#include <math.h>
#include <stdlib.h>
#include <windows.h>
#include "../platform/clock.h"
#include "../../src/state.h"
#include "../../src/renderer.h"
#include "runtime.h"

extern "C" OwnedHandle g_tick_mutex;    // held by the ticks or a frame
extern "C" volatile __int64 g_shortest_frame_interval;  // the shortest time between two frames,
extern "C" volatile __int64 g_longest_frame_interval;  // and the longest; 0: a frame for every tick
extern "C" OwnedHandle g_not_paused_event;  // the ticks go on
extern "C" volatile __int64 g_next_tick_time;   // when the next is due
extern "C" __int64 game_clock();        // the clock
extern "C" int g_clock_rate;            // the clock's counts a millisecond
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

int moon_frames = 20;
int moon_frames_between;
bool moon_is_between;

void moon_views_drawn()
{
    moon_log_frame();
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

}

// The original's last frame drawn again, and nothing moved on by it
static void draw_again()
{
    Kept<int> weather_moves(g_weather_moves), view_turn(g_view_turn), logo(g_logo_ticks_left);
    Kept<int> next_record(g_next_frame_record), first_record(g_first_frame_record);
    Kept<int> next_index(g_next_frame_index), first_index(g_first_frame_index);
    Kept<float> rate(g_frames_a_second), distance(g_draw_distance);
    Kept<BYTE> angle(g_interface_mesh_angle);
    g_weather_moves = 0;
    g_interface_mesh_angle -= 0x16;     // (it adds that before the first is drawn)
    moon_random_again(true);
    moon_point_ahead(true);
    moon_is_between = true;
    draw_screen(1);
    moon_is_between = false;
    moon_point_ahead(false);
    moon_random_again(false);
}

// A frame between, and how long it had the turn, which the ticks wait for
static int64_t draw_between()
{
    WaitForSingleObject(g_tick_mutex.handle, INFINITE);
    int64_t held = platform::clock_now();
    move_pushed_cameras();
    moon_show_later(true);
    draw_again();
    moon_frames_between++;
    ReleaseSemaphore(g_tick_mutex.handle, 1, 0);
    held = platform::clock_now() - held;
    moon_show();
    return held;
}

// A tick that's due while a frame is drawn waits for it, and the game goes
// slower: then the frame waits for the tick, which is over soon
static void let_tick_go(int64_t held)
{
    if (!g_not_paused_event.handle || WaitForSingleObject(g_not_paused_event.handle, 0) != WAIT_OBJECT_0)
        return;                         // the game is held
    int64_t left = (g_next_tick_time - game_clock()) / g_clock_rate * (platform::CLOCK_RATE / 1000);
    if (left >= 0 && left < held)
        platform::clock_sleep((uint32_t)(left / (platform::CLOCK_RATE / 1000)) + 1);
}

int moon_draw_between(int left)
{
    // MOON_BETWEEN: so many each time, for a test that must not go by the clock
    static const char *asked = getenv("MOON_BETWEEN");
    if (asked) {
        for (int i = atoi(asked); i > 0; i--)
            draw_between();
        return left;
    }
    if (!g_longest_frame_interval || left <= 0 || !g_clock_rate)
        return left;
    const int64_t A_MILLISECOND = platform::CLOCK_RATE / 1000;
    static int64_t took, held;          // the last one's time, and that with the turn
    int64_t whole = g_shortest_frame_interval / g_clock_rate * A_MILLISECOND;
    int64_t end = platform::clock_now() + left * A_MILLISECOND, start = end - whole;
    int parts = (int)lround((double)whole * moon_frames / platform::CLOCK_RATE);
    for (int i = 1; i < parts; i++) {
        int64_t at = start + whole * i / parts, now = platform::clock_now();
        if (now > at + whole / parts / 2)
            continue;                   // too late for this one
        if ((now > at ? now : at) + took > end) {
            took -= took / 4;           // one slow frame isn't held against all to come
            break;
        }
        if (at - now >= A_MILLISECOND)
            platform::clock_sleep((uint32_t)((at - now) / A_MILLISECOND));
        let_tick_go(held);
        now = platform::clock_now();
        held = draw_between();
        took = platform::clock_now() - now;
    }
    return (int)((end - platform::clock_now()) / A_MILLISECOND);
}
