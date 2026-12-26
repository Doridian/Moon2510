// The windows that slide, between the steps they make in the counted frames
// (smooth.h). A window has its place after the last step, and is drawn as far
// back from it as is left of the time until the next. For all but the drawing
// it's at its place, which it has back at once.
#include <math.h>
#include <vector>
#include <windows.h>
#include "../../src/looks.h"
#include "../../src/pages.h"
#include "../../src/views.h"
#include "../../src/window.h"
#include "smooth.h"

extern "C" void place_view_lines();
extern "C" int place_views();
extern "C" ScreenState g_panels_shown;

namespace {

struct Slide {
    Window *window;
    int x, y;                           // its last step
    int back_x, back_y;                 // how far back it's drawn, now
};

std::vector<Slide> steps, slides;       // those of the counted frame that's begun; of the last

// It may be closed by now. A window, or one right in one (the credits' text)
bool is_there(const Window *window)
{
    for (int i = 0; i < g_shown_windows.count; i++) {
        if (g_shown_windows.elements[i] == window)
            return true;
        const Window *child;
        for (int j = 0; (child = g_shown_windows.elements[i]->child_window(j)) != 0; j++)
            if (child == window)
                return true;
    }
    return false;
}

}

void moon_window_slid(Window *window, int x, int y)
{
    if (!moon_shows_between() || moon_is_between)
        return;
    for (Slide &one : steps)
        if (one.window == window) {
            one.x += x;
            one.y += y;
            return;
        }
    steps.push_back({window, x, y, 0, 0});
}

void moon_windows_counted()
{
    slides.swap(steps);
    steps.clear();
}

void moon_windows_shift(bool there)
{
    bool panels = false;
    for (Slide &one : slides) {
        if (there) {
            const float left = 1 - moon_counted_part();
            one.back_x = is_there(one.window) ? (int)lroundf(one.x * left) : 0;
            one.back_y = is_there(one.window) ? (int)lroundf(one.y * left) : 0;
        }
        if (!one.back_x && !one.back_y)
            continue;
        one.window->move_by(there ? -one.back_x : one.back_x, there ? -one.back_y : one.back_y);
        if (!there)
            one.back_x = one.back_y = 0;
        panels = panels || one.window == g_selection_panel || one.window == g_production_panel;
    }
    // The views end where the panels begin
    if (panels && !(g_panels_shown.bits & 0xc0000000)) {
        place_view_lines();
        place_views();
    }
}
