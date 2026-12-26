// What moved in each drawn frame, for whoever measures it: MOON_FRAME_LOG=FILE has a
// line a frame and one for each vehicle and shot in sight, as they're drawn. In
// 1/1000 s, pixels, and 1/256 of a tile or of a turn. A window: its place, its size and
// which images its animated pictures are at.
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include "../platform/system.h"         // (before windows.h, whose max is a macro)
#include <windows.h>
#include "../platform/clock.h"
#include "../../src/scene.h"
#include "../../src/state.h"
#include "../../src/gamestate.h"
#include "../../src/objectkind.h"
#include "../../src/looks.h"
#include "../../src/pages.h"
#include "runtime.h"
#include "smooth.h"

extern "C" Dialog *g_map_window;        // the map's panel
extern "C" float g_mouse_screen_x;      // where the pointer is drawn
extern "C" float g_mouse_screen_y;
extern "C" int g_tile_under_mouse_x;    // the tile under it
extern "C" int g_tile_under_mouse_y;
extern "C" DrawnView g_current_view;    // the view that was drawn last
extern "C" unsigned g_world_tick;

static void tell_place(FILE *log, const char *name, const Dialog *panel)
{
    if (panel)
        fprintf(log, " %s %d %d", name, (int)panel->screen_place.left, (int)panel->screen_place.top);
}

static void tell_object(FILE *log, const char *name, const MapObject *object)
{
    fprintf(log, "%s %p %d %d %d %d", name, (const void *)object, object->position.x, object->position.y,
            object->position.z & 0x1fff, object->heading);
}

// Which of their images the animated pictures of a window and of what's in it are at, in all
static unsigned animated(Window *window)
{
    unsigned sum = 0;
    for (int i = 0; i < window->images.count; i++)
        if (const WindowLook *look = window->images.elements[i])
            for (int j = 0; j < look->pieces.count; j++)
                if (look->pieces.elements[j]->animation & 0x10000000)
                    sum += look->pieces.elements[j]->animation >> 16 & 0xfff;
    Window *child;
    for (int i = 0; (child = window->child_window(i)) != 0; i++)
        sum += animated(child);
    return sum;
}

void moon_log_frame()
{
    static const char *asked = platform::os::environment("MOON_FRAME_LOG");
    static FILE *log = asked ? platform::os::open_stream(asked, "w") : 0;
    if (!log)
        return;
    fprintf(log, "frame %.2f %s tick %u mouse %d %d", (double)platform::clock_now() * 1000.0 / platform::CLOCK_RATE,
            moon_is_between ? "between" : "counted", g_world_tick, (int)g_mouse_screen_x, (int)g_mouse_screen_y);
    tell_place(log, "map", g_map_window);
    tell_place(log, "selection", g_selection_panel);
    tell_place(log, "production", g_production_panel);
    const int shown = g_current_view.camera_index;
    if (shown >= 0 && shown < g_camera_records.count) {
        const CameraRecord &camera = g_camera_records.elements[shown];
        fprintf(log, " camera %.4f %.4f %.4f %.4f", camera.look_at[0], camera.look_at[1], camera.distance, camera.angle);
    }
    fprintf(log, " tile %d %d\n", g_tile_under_mouse_x, g_tile_under_mouse_y);
    for (int i = 0; i < g_shown_windows.count; i++) {
        const RECT &place = g_shown_windows.elements[i]->screen_place;
        fprintf(log, "window %p %d %d %d %d %u\n", (const void *)g_shown_windows.elements[i], (int)place.left,
                (int)place.top, (int)(place.right - place.left), (int)(place.bottom - place.top),
                animated(g_shown_windows.elements[i]));
    }
    if (g_game_state >= GAME_NONE || g_view_index < 0)
        return;                         // nothing has been gathered
    for (int i = 0; i < g_seen_objects.count; i++) {
        MapObject *object = g_seen_objects.elements[i];
        if ((object->class_bits() & OBJECT_VEHICLE) != OBJECT_VEHICLE)
            continue;
        const MapObject *turret = object->child(0);
        tell_object(log, "unit", object);
        fprintf(log, " turret %d\n", turret ? turret->heading : 0);
    }
    for (const DrawnObjectArray *seen : {&g_seen_objects, &g_seen_effects})
        for (int i = 0; i < seen->count; i++)
            if ((seen->elements[i]->class_bits() & OBJECT_SHOT) == OBJECT_SHOT) {
                tell_object(log, "shot", seen->elements[i]);
                fputc('\n', log);
            }
}
