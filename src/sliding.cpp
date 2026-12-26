// The windows' sliding: a window can start from this far
// off the edge, and go along with another.
#include <windows.h>
#include "controls.h"

// Told of each step but the last jump away: the port draws what's between two
#ifdef PORT
#include "../port/runtime/smooth.h"
#define SLID(x, y) moon_window_slid(this, x, y)
#else
#define SLID(x, y) ((void)0)
#endif

// Where a window stands in its slide: bits 24 to 31 of field_6c
const DWORD SLIDING = 0xff000000;

// What its look says of a kind, or 0 without
__forceinline const int *says(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    if (!look->states.find(0, found) || !found.held)
        return 0;
    const int *values = found.held->values.of_kind(kind);
    found.let_go();
    return values;
}

__forceinline const int *says_called(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    if (!look->states.find(0, found) || !found.held)
        return 0;
    const int *values = found.held->values.of_kind(kind);
    found.let_go_called();
    return values;
}

void Dialog::slide_step(int *x, int *y, int step, int across, int down)
{
    if (dialog_flags & 0x80000) {
        *x = 0;
        if (says(look, 3)) {
            int share = says(look, 3)[step + 1];
            if (share == 0)
                *y = slide_start - screen_place.top + down;
            else if (share == 100)
                *y = slide_end - screen_place.top;
            else
                *y = (slide_end - slide_start - down) * share / 100 - screen_place.top + slide_start + down;
        }
    } else {
        *y = 0;
        if (says(look, 3)) {
            int share = says_called(look, 3)[step + 1];
            if (share == 0)
                *x = slide_start - screen_place.left + across;
            else if (share == 100)
                *x = slide_end - screen_place.left;
            else
                *x = (slide_end - slide_start - across) * share / 100 - screen_place.left + slide_start
                     + across;
        }
    }
}

void Dialog::soft_slide_step(int *x, int *y, int across, int down)
{
    if (dialog_flags & 0x80000) {
        *x = 0;
        *y = (style & 0x10000000 ? slide_end : slide_start + down) - screen_place.top;
    } else {
        *x = (style & 0x10000000 ? slide_end : slide_start + across) - screen_place.left;
        *y = 0;
    }
    int to_x = *x;
    *x = to_x / 10;
    int to_y = *y;
    *y = to_y / 10;
    if (to_x < 0)
        --*x;
    if (to_x > 0)
        ++*x;
    if (to_y < 0)
        --*y;
    if (to_y > 0)
        ++*y;
}

// Slid out: hidden, or closed when it doesn't slide any more
__forceinline void Dialog::hide()
{
    dialog_flags |= 0x4000;
    if (dialog_flags & 0x40000)
        update();
    else
        close(result);
}

// The slide over, and the window told, by message 0x14, if it's open
__forceinline void Dialog::end()
{
    dialog_flags &= ~SLIDING;
    dialog_flags &= ~0x2000;
    if (dialog_flags & 0x8000)
        message(0x14, result, 0);
}

void Dialog::step_slide_beside(Window *beside, int at_once, int across, int down)
{
    if (!(dialog_flags & SLIDING))
        return;
    int x;
    int y;
    if (beside) {
        if (dialog_flags & 0x80000) {
            x = 0;
            y = beside->screen_place.bottom - screen_place.bottom;
        } else {
            x = beside->screen_place.right - screen_place.right;
            y = 0;
        }
        if (x || y) {
            move_by(x, y);
            SLID(x, y);
            return;
        }
        if (!(style & 0x10000000)) {
            if (dialog_flags & 0x80000) {
                x = 0;
                y = slide_start - screen_place.top;
            } else {
                x = slide_start - screen_place.left;
                y = 0;
            }
            move_by(x, y);
            hide();
        }
        end();
        return;
    }
    if (says_called(look, 3) && !at_once) {
        if ((dialog_flags & SLIDING) == 0x1000000 && !(style & 0x10000000)
            || (dialog_flags & SLIDING) == (DWORD)(says_called(look, 3)[0] + 3 << 24)
                && style & 0x10000000) {
            if (!(style & 0x10000000))
                hide();
            end();
            return;
        }
        slide_step(&x, &y, ((int)dialog_flags >> 24) - 2, across, down);
        move_by(x, y);
        SLID(x, y);
        dialog_flags += (style & 0x10000000 ? 1 : -1) << 24;
        return;
    }
    soft_slide_step(&x, &y, across, down);
    if (!x && !y) {
        if (!(style & 0x10000000))
            hide();
        end();
        return;
    }
    move_by(x, y);
    SLID(x, y);
}

// The windows' own procedure
extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case WM_CHAR:
        break;
    case WM_TIMER:
#ifdef PORT
        if (moon_is_smooth())
            break;                      // the port slides them by the clock
#endif
        window->step_slide_beside(0, 0, 0, 0);
        break;
    }
    return 1;
}
