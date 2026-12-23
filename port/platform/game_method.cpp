// The input methods of Windows (IMM32), which the game's edit controls write
// in: none is ever open here. The system's own has its window, and what's
// written with it comes as text (window.h, Event::Text). What a window still
// has to know is which control has the focus.
#include "../../src/window.h"

extern "C" {

// Told by each control that gets the focus
static Class_0073c8d0 *focused;

// The window's messages would go to the method first
void LS_0066be60(HWND) {}

LSClass_0075a268 *LS_0066c0f0(Class_0073b1bc *window)
{
    LSClass_0075a268 *made = new LSClass_0075a268();
    made->field_10 = window;
    return made;
}

Class_0073c8d0 *LS_0066c120(Class_0073c8d0 *control)
{
    Class_0073c8d0 *before = focused;
    focused = control;
    return before;
}

}

LSClass_0075a268 *LSClass_0075a268::LS_0066c040(unsigned flags)
{
    if (flags & 1)
        delete this;
    return this;
}

// (nobody uses what these two return)
Class_0073c8d0 *LSClass_0075a268::LS_0066c140(Class_0073c8d0 *control)
{
    field_18 = 0;
    field_14 = control;
    return 0;
}

int LSClass_0075a268::LS_0066c210()
{
    field_18 = field_14;
    field_14 = 0;
    return field_18 != 0;
}

int LSClass_0075a268::LS_0066c280(Class_0073b8b0 *, int) { return 0; }
int LSClass_0075a268::LS_0066cd50() { return 0; }
