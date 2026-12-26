// How fast the game runs, for whoever asks.
#include <algorithm>
#include <stdlib.h>
#include "../platform/windows_objects.h"
#include "../platform/clock.h"
#include "../platform/error.h"
#include "../../src/console.h"
#include "../../src/player.h"
#include "../../src/state.h"
#include "../../src/view.h"
#include "../../src/terrain.h"
#include "runtime.h"
#include "smooth.h"

extern "C" DrawnView g_current_view;    // the view that was drawn last

// Asked for by MOON_PACE: every ten seconds (or as many as it says) how many
// frames and ticks there were in each, the longest time between two of the
// original's frames, where the camera is, and the ticks that waited for a frame
void moon_tell_pace(int mouse_x, int mouse_y)
{
    static const char *asked = getenv("MOON_PACE");
    if (!asked || moon_is_between)
        return;
    static const uint32_t every = atoi(asked) > 0 ? atoi(asked) * 1000 : 10000;
    static uint32_t start, last, longest, frames;
    static int between;
    static unsigned tick;
    uint32_t now = platform::clock_milliseconds();
    longest = std::max(longest, frames ? now - last : 0);
    last = now;
    frames++;
    if (now - start < every)
        return;
    moon_tell_minimap();
    float seconds = (now - start) / 1000.0f;
    const int shown = g_current_view.camera_index;
    const CameraRecord *camera = shown >= 0 && shown < g_camera_records.count ? &g_camera_records.elements[shown] : 0;
    platform::log_line("%.1f frames and %.1f between, %.2f ticks a second of %d, longest %u ms, camera %.2f %.2f"
                       " far %.2f angle %.3f %.3f, mouse %d %d, %d ticks waited %.1f ms",
                       frames / seconds, (moon_frames_between - between) / seconds,
                       (g_world_tick - tick) / seconds, g_ticks_a_second, longest, camera ? camera->look_at[0] : 0,
                       camera ? camera->look_at[1] : 0, camera ? camera->distance : 0,
                       camera ? camera->angle : 0, camera ? camera->wanted_slope : 0,
                       mouse_x, mouse_y, moon_ticks_late, (double)moon_ticks_waited / (platform::CLOCK_RATE / 1000.0));
    moon_ticks_late = 0;
    moon_ticks_waited = 0;
    between = moon_frames_between;
    start = now;
    tick = g_world_tick;
    longest = frames = 0;
}
