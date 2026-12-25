// What the tabs do with the wheel and the mouse's other buttons in Lost
// Souls: handed on to the page shown, as their first game's siblings in
// src/widgets.cpp do; and the wheel in a control with parts, to the one with
// the focus.
#include <windows.h>
#include "controls.h"

int TabControl::own_wheel_turned(int x, int y, int turned, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->wheel_turned(x, y, turned, keys);
    return 0;
}

int TabControl::own_middle_pressed(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->middle_pressed(x, y, keys);
    return 0;
}

int TabControl::own_middle_released(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->middle_released(x, y, keys);
    return 0;
}

int TabControl::own_right_pressed_anywhere(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->right_pressed_anywhere(x, y, keys);
    return 0;
}

int TabControl::own_right_double_clicked(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->right_double_clicked(x, y, keys);
    return 0;
}

int TabControl::own_middle_pressed_anywhere(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->middle_pressed_anywhere(x, y, keys);
    return 0;
}

int TabControl::own_middle_double_clicked(int x, int y, int keys)
{
    if (page_index >= 0)
        return pages.elements[page_index]->middle_double_clicked(x, y, keys);
    return 0;
}

int ComboBox::own_wheel_turned(int x, int y, int turned, int keys)
{
    if (focus_part)
        return focus_part->wheel_turned(x, y, turned, keys);
    return 0;
}
