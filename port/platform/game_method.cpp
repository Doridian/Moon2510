// The input methods of Windows (IMM32), which the game's edit controls write
// in: none is ever open here. The system's own has its window, and what's
// written with it comes as text (window.h, Event::Text). What a window still
// has to know is which control has the focus.
#include "../../src/window.h"
#include "../../src/looks.h"
#include "../../src/widgets.h"

extern "C" {

// Told by each control that gets the focus
static Class_0073c8d0 *focused;

// The window's messages would go to the method first
void LS_0066be60(HWND) {}

extern const WCHAR LSDAT_0077143c[];    // what its line says until something is written in it

// Its line and its candidates' list are made as the original has them, never
// shown: the window's children are the same then
LSClass_0075a268 *LS_0066c0f0(Class_0073b1bc *window)
{
    LSClass_0075a268 *made = new LSClass_0075a268();
    made->field_10 = window;
    Class_0073c898 *look = DAT_00a3d2e8.field_8 > 222 && DAT_00a3d2ec[222] ? DAT_00a3d2ec[222]
        : DAT_00a3d2e8.field_8 > 6 ? DAT_00a3d2ec[6] : 0;
    if (!look)
        return made;
    RECT place = {0, 0, 300, look->found_font(0)->line()};
    Class_0073bcb0 *line = (Class_0073bcb0 *)FUN_006f32e0(sizeof(Class_0073bcb0));
    line = line->FUN_0062bdb0();
    made->field_c = line;
    line->FUN_0062baf0(LSDAT_0077143c, 0x80800000, &place, window, 0x1231231, look);
    RECT below = {0, 21, 100, 300};
    Class_0073b8b0 *list = (Class_0073b8b0 *)FUN_006f32e0(sizeof(Class_0073b8b0));
    list = list->FUN_006321b0();
    made->field_8 = list;
    list->FUN_006323a0(0x80800000, &below, window, 0x231231, 0);
    window->FUN_00629220(line);
    window->FUN_00629220(list);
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
