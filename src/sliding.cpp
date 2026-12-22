// The windows' sliding as Lost Souls has it: a window can start from this far
// off the edge, and go along with another (the two steps were in
// src/windows.cpp).
#include <windows.h>
#include "controls.h"

// Where a window stands in its slide: bits 24 to 31 of field_6c
const DWORD SLIDING = 0xff000000;

// What its look says of a kind, or 0 without
__forceinline const int *says(Class_0073c898 *look, int kind)
{
    Type_006cde90 found;
    found.field_0 = 0;
    if (!look->field_10.find(0, found) || !found.field_0)
        return 0;
    const int *values = found.field_0->field_8.FUN_0065bfe0(kind);
    found.let_go();
    return values;
}

__forceinline const int *says_called(Class_0073c898 *look, int kind)
{
    Type_006cde90 found;
    found.field_0 = 0;
    if (!look->field_10.find(0, found) || !found.field_0)
        return 0;
    const int *values = found.field_0->field_8.FUN_0065bfe0(kind);
    found.FUN_006cde90();
    return values;
}

void Class_0073b1bc::FUN_00629a10(int *x, int *y, int step, int across, int down)
{
    if (field_6c & 0x80000) {
        *x = 0;
        if (says(field_1c, 3)) {
            int share = says(field_1c, 3)[step + 1];
            if (share == 0)
                *y = field_68 - field_20.top + down;
            else if (share == 100)
                *y = field_64 - field_20.top;
            else
                *y = (field_64 - field_68 - down) * share / 100 - field_20.top + field_68 + down;
        }
    } else {
        *y = 0;
        if (says(field_1c, 3)) {
            int share = says_called(field_1c, 3)[step + 1];
            if (share == 0)
                *x = field_68 - field_20.left + across;
            else if (share == 100)
                *x = field_64 - field_20.left;
            else
                *x = (field_64 - field_68 - across) * share / 100 - field_20.left + field_68
                     + across;
        }
    }
}

void Class_0073b1bc::FUN_00629c80(int *x, int *y, int across, int down)
{
    if (field_6c & 0x80000) {
        *x = 0;
        *y = (field_5c & 0x10000000 ? field_64 : field_68 + down) - field_20.top;
    } else {
        *x = (field_5c & 0x10000000 ? field_64 : field_68 + across) - field_20.left;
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
__forceinline void Class_0073b1bc::hide()
{
    field_6c |= 0x4000;
    if (field_6c & 0x40000)
        FUN_0065f2c0();
    else
        FUN_006278e0(field_4c_result);
}

// The slide over, and the window told, by message 0x14, if it's open
__forceinline void Class_0073b1bc::end()
{
    field_6c &= ~SLIDING;
    field_6c &= ~0x2000;
    if (field_6c & 0x8000)
        FUN_0062aff0(0x14, field_4c_result, 0);
}

void Class_0073b1bc::LS_006354d0(Class_0073c8d0 *beside, int at_once, int across, int down)
{
    if (!(field_6c & SLIDING))
        return;
    int x;
    int y;
    if (beside) {
        if (field_6c & 0x80000) {
            x = 0;
            y = beside->field_20.bottom - field_20.bottom;
        } else {
            x = beside->field_20.right - field_20.right;
            y = 0;
        }
        if (x || y) {
            FUN_00667b20(x, y);
            return;
        }
        if (!(field_5c & 0x10000000)) {
            if (field_6c & 0x80000) {
                x = 0;
                y = field_68 - field_20.top;
            } else {
                x = field_68 - field_20.left;
                y = 0;
            }
            FUN_00667b20(x, y);
            hide();
        }
        end();
        return;
    }
    if (says_called(field_1c, 3) && !at_once) {
        if ((field_6c & SLIDING) == 0x1000000 && !(field_5c & 0x10000000)
            || (field_6c & SLIDING) == (DWORD)(says_called(field_1c, 3)[0] + 3 << 24)
                && field_5c & 0x10000000) {
            if (!(field_5c & 0x10000000))
                hide();
            end();
            return;
        }
        FUN_00629a10(&x, &y, ((int)field_6c >> 24) - 2, across, down);
        FUN_00667b20(x, y);
        field_6c += (field_5c & 0x10000000 ? 1 : -1) << 24;
        return;
    }
    FUN_00629c80(&x, &y, across, down);
    if (!x && !y) {
        if (!(field_5c & 0x10000000))
            hide();
        end();
        return;
    }
    FUN_00667b20(x, y);
}

// The windows' own procedure
extern "C" int __stdcall FUN_00629760(Class_0073b1bc *window, unsigned message, int id, int param)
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
