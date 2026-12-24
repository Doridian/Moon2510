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

extern "C" Type_004639c0 DAT_00759f28;  // held by the ticks or a frame
extern "C" volatile __int64 DAT_00759ef0;       // the shortest time between two frames,
extern "C" volatile __int64 DAT_00759ee8;       // and the longest; 0: a frame for every tick
extern "C" Type_004639c0 DAT_00759f24;  // the ticks go on
extern "C" volatile __int64 DAT_00759f18;       // when the next is due
extern "C" __int64 game_clock();        // the clock
extern "C" int DAT_00a66d74;            // the clock's counts a millisecond
extern "C" void FUN_005f9de0();         // the cameras, for a frame
extern "C" void __stdcall draw_screen(int still);
void moon_show_later(bool later);       // port/platform/windows_programs.cpp
void moon_show();

// What drawing moves on by itself
extern "C" int DAT_007518f0;            // whether the time goes on in it
extern "C" BYTE DAT_00a3c98d;           // the angle of the meshes in the buttons
extern "C" int DAT_009dcd9c;
extern "C" int DAT_009db904;            // how much longer the logo is shown
extern "C" float DAT_00751240;          // how many frames a second, which the rain falls by
extern "C" float DAT_007518bc;          // how far the land is drawn, by how long frames take
extern "C" int DAT_009db3f0;
extern "C" int DAT_009db3f4;

int moon_frames = 20;
int moon_frames_between;

// How long it had the turn
static int64_t draw_between()
{
    WaitForSingleObject(DAT_00759f28.field_0, INFINITE);
    int64_t held = platform::clock_now();
    FUN_005f9de0();
    int time_on = DAT_007518f0, turned = DAT_009dcd9c, logo = DAT_009db904;
    int counted = DAT_009dcddc, first_counted = DAT_009dcde0;
    int timed = DAT_009db3f4, first_timed = DAT_009db3f0;
    float rate = DAT_00751240, land = DAT_007518bc;
    BYTE angle = DAT_00a3c98d;
    DAT_007518f0 = 0;
    DAT_00a3c98d -= 0x16;               // (it adds that before the first is drawn)
    moon_random_again(true);
    moon_point_ahead(true);
    moon_show_later(true);
    draw_screen(1);
    moon_point_ahead(false);
    moon_random_again(false);
    DAT_007518f0 = time_on;
    DAT_00a3c98d = angle;
    DAT_009dcd9c = turned;
    DAT_009db904 = logo;
    DAT_009dcddc = counted;
    DAT_009dcde0 = first_counted;
    DAT_009db3f4 = timed;
    DAT_009db3f0 = first_timed;
    DAT_00751240 = rate;
    DAT_007518bc = land;
    moon_frames_between++;
    ReleaseSemaphore(DAT_00759f28.field_0, 1, 0);
    held = platform::clock_now() - held;
    moon_show();
    return held;
}

// A tick that's due while a frame is drawn waits for it, and the game goes
// slower: then the frame waits for the tick, which is over soon
static void let_tick_go(int64_t held)
{
    if (!DAT_00759f24.field_0 || WaitForSingleObject(DAT_00759f24.field_0, 0) != WAIT_OBJECT_0)
        return;                         // the game is held
    int64_t left = (DAT_00759f18 - game_clock()) / DAT_00a66d74 * (platform::CLOCK_RATE / 1000);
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
    if (!DAT_00759ee8 || left <= 0 || !DAT_00a66d74)
        return left;
    const int64_t A_MILLISECOND = platform::CLOCK_RATE / 1000;
    static int64_t took, held;          // the last one's time, and that with the turn
    int64_t whole = DAT_00759ef0 / DAT_00a66d74 * A_MILLISECOND;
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
