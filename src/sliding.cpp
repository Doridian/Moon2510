// The windows' sliding as Lost Souls has it: a window can start from this far
// off the edge, and go along with another (the two steps were in
// src/windows.cpp).
#include <windows.h>
#include "controls.h"

// Where a window stands in its slide: bits 24 to 31 of field_6c
const DWORD SLIDING = 0xff000000;

// What its look says of a kind, or 0 without
__forceinline const int *says(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    if (!look->states.find(0, found) || !found.held)
        return 0;
    const int *values = found.held->values.FUN_0065bfe0(kind);
    found.let_go();
    return values;
}

__forceinline const int *says_called(Look *look, int kind)
{
    HeldReference found;
    found.held = 0;
    if (!look->states.find(0, found) || !found.held)
        return 0;
    const int *values = found.held->values.FUN_0065bfe0(kind);
    found.FUN_006cde90();
    return values;
}

void Dialog::FUN_00629a10(int *x, int *y, int step, int across, int down)
{
    if (dialog_flags & 0x80000) {
        *x = 0;
        if (says(look, 3)) {
            int share = says(look, 3)[step + 1];
            if (share == 0)
                *y = field_68 - screen_place.top + down;
            else if (share == 100)
                *y = field_64 - screen_place.top;
            else
                *y = (field_64 - field_68 - down) * share / 100 - screen_place.top + field_68 + down;
        }
    } else {
        *y = 0;
        if (says(look, 3)) {
            int share = says_called(look, 3)[step + 1];
            if (share == 0)
                *x = field_68 - screen_place.left + across;
            else if (share == 100)
                *x = field_64 - screen_place.left;
            else
                *x = (field_64 - field_68 - across) * share / 100 - screen_place.left + field_68
                     + across;
        }
    }
}

void Dialog::FUN_00629c80(int *x, int *y, int across, int down)
{
    if (dialog_flags & 0x80000) {
        *x = 0;
        *y = (style & 0x10000000 ? field_64 : field_68 + down) - screen_place.top;
    } else {
        *x = (style & 0x10000000 ? field_64 : field_68 + across) - screen_place.left;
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
        close(field_4c_result);
}

// The slide over, and the window told, by message 0x14, if it's open
__forceinline void Dialog::end()
{
    dialog_flags &= ~SLIDING;
    dialog_flags &= ~0x2000;
    if (dialog_flags & 0x8000)
        message(0x14, field_4c_result, 0);
}

void Dialog::LS_006354d0(Window *beside, int at_once, int across, int down)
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
            return;
        }
        if (!(style & 0x10000000)) {
            if (dialog_flags & 0x80000) {
                x = 0;
                y = field_68 - screen_place.top;
            } else {
                x = field_68 - screen_place.left;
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
        FUN_00629a10(&x, &y, ((int)dialog_flags >> 24) - 2, across, down);
        move_by(x, y);
        dialog_flags += (style & 0x10000000 ? 1 : -1) << 24;
        return;
    }
    FUN_00629c80(&x, &y, across, down);
    if (!x && !y) {
        if (!(style & 0x10000000))
            hide();
        end();
        return;
    }
    move_by(x, y);
}

// The windows' own procedure
extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case WM_CHAR:
        break;
    case WM_TIMER:
        window->LS_006354d0(0, 0, 0, 0);
        break;
    }
    return 1;
}
