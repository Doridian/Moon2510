// What the tabs do with the wheel and the mouse's other buttons in Lost
// Souls: handed on to the page shown, as their first game's siblings in
// src/widgets.cpp do; and the wheel in a control with parts, to the one with
// the focus.
#include <windows.h>
#include "controls.h"

int Class_0073b520::LS_00649810(int x, int y, int turned, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->LS_00479fa0(x, y, turned, keys);
    return 0;
}

int Class_0073b520::LS_00649a70(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->LS_0067b000_s26(x, y, keys);
    return 0;
}

int Class_0073b520::LS_00649aa0(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->LS_0067b000_s27(x, y, keys);
    return 0;
}

int Class_0073b520::LS_00649b30(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->LS_0067b000_s30(x, y, keys);
    return 0;
}

int Class_0073b520::LS_00649b60(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->LS_0067b000_s31(x, y, keys);
    return 0;
}

int Class_0073b520::LS_00649b90(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->LS_0067b000_s32(x, y, keys);
    return 0;
}

int Class_0073b520::LS_00649bd0(int x, int y, int keys)
{
    if (field_90 >= 0)
        return field_68.field_4[field_90]->LS_0067b000_s33(x, y, keys);
    return 0;
}

int Class_0073b744::LS_006487f0(int x, int y, int turned, int keys)
{
    if (field_74)
        return field_74->LS_00479fa0(x, y, turned, keys);
    return 0;
}
