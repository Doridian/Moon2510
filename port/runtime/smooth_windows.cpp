// The windows that slide. The original's go a step in each of its 20 frames a second,
// by the table of shares that the theme's looks have (as many steps as the theme likes),
// or by a tenth of what's left. Here they go the same steps by a clock of their own, a
// little faster, and are drawn on their way from each to the next. The first is there in
// the frame of the click.
//
// A window has its place after the step it's on the way to, and is drawn as far back from
// it as is left of that way. For all but the drawing it's at its place, which it has back
// at once. In the replays' tests, and for what moves by the counted frames (the credits'
// text), the steps are the original's, and only the drawing between them is done here.
#include <algorithm>
#include <math.h>
#include <vector>
#include <windows.h>
#include "../platform/clock.h"
#include "../../src/dialogflags.h"
#include "../../src/looks.h"
#include "../../src/pages.h"
#include "../../src/views.h"
#include "../../src/window.h"
#include "smooth.h"

extern "C" void place_view_lines();
extern "C" void place_views();
extern "C" ScreenState g_panels_shown;

namespace {

// How much faster than the original's the windows and panels slide
const double SLIDE_SPEED = 1.15;
const int64_t A_STEP = (int64_t)((double)platform::CLOCK_RATE / 20 / SLIDE_SPEED);

struct Slide {
    Window *window;
    int x, y;                           // its last step
    int64_t begun;                      // when it began, or 0: with the last counted frame
    int back_x, back_y;                 // how far back it's drawn, now

    float left() const                  // how much of the way there is
    {
        if (!begun)
            return 1 - moon_counted_part();
        return 1 - (float)std::clamp((double)(moon_shown_at() - begun) / (double)A_STEP, 0.0, 1.0);
    }
};

struct Going {
    Dialog *window;
    int64_t next;                       // when its next step is
};

std::vector<Slide> steps, slides;       // those of the counted frame that's begun; all that are drawn
std::vector<Going> going;
int64_t step_begun;                     // the step's that's just made, or 0
int64_t ended;                          // when a window last stood still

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
    if (!moon_shows_between() || moon_is_between && !step_begun)
        return;
    std::vector<Slide> &all = step_begun ? slides : steps;
    for (Slide &one : all)
        if (one.window == window) {
            one.x = step_begun ? x : one.x + x;
            one.y = step_begun ? y : one.y + y;
            one.begun = step_begun;
            return;
        }
    all.push_back({window, x, y, step_begun, 0, 0});
}

void moon_windows_counted()
{
    slides.erase(std::remove_if(slides.begin(), slides.end(), [](const Slide &one) { return !one.begun; }), slides.end());
    slides.insert(slides.end(), steps.begin(), steps.end());
    steps.clear();
}

// --- by the clock ------------------------------------------------------------------------

static bool is_sliding(const Dialog *window) { return window->dialog_flags & DIALOG_SLIDING; }

static void step(Dialog *window, int64_t begun)
{
    const bool panel = window == g_selection_panel || window == g_production_panel;
    const RECT before = window->screen_place;
    step_begun = begun;
    window->step_slide_beside(0, 0, 0, 0);
    step_begun = 0;
    // The views end where the panels begin (panel_message, src/gameinterface.cpp)
    if (panel && memcmp(&before, &window->screen_place, sizeof before) != 0 && !(g_panels_shown.bits & 0xc0000000)) {
        place_view_lines();
        place_views();
    }
}

static void go_on(Dialog *window, int64_t now)
{
    if (!is_sliding(window))
        return;
    auto one = std::find_if(going.begin(), going.end(), [&](const Going &it) { return it.window == window; });
    int64_t next = now;
    if (one != going.end()) {
        if (now - one->next < 2 * A_STEP)
            next = one->next;           // (else something took long, and it goes on from now)
        going.erase(one);
    } else if (now - ended > A_STEP / 2) {
        step(window, now - A_STEP);     // (one that follows another goes all of its way)
    }
    for (; next <= now && is_sliding(window); next += A_STEP)
        step(window, next);
    if (is_sliding(window))
        going.push_back({window, next});
    else
        ended = now;
}

void moon_windows_go()
{
    const int64_t now = moon_shown_at();
    for (int i = g_shown_windows.count - 1; i >= 0; i--) {
        if (i >= g_shown_windows.count || !g_shown_windows.elements[i]->is_dialog())
            continue;
        Dialog *window = (Dialog *)g_shown_windows.elements[i];
        window->references++;           // (it may be closed by its last step)
        go_on(window, now);
        window->give_up();
    }
    going.erase(std::remove_if(going.begin(), going.end(), [](const Going &one) { return !is_there(one.window); }),
                going.end());
    slides.erase(std::remove_if(slides.begin(), slides.end(),
                                [](const Slide &one) { return one.begun && one.left() <= 0; }), slides.end());
}

void moon_windows_shift(bool there)
{
    bool panels = false;
    for (Slide &one : slides) {
        if (there) {
            const float left = one.left();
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
