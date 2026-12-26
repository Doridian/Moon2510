// The input methods of Windows (IMM32), which the game's edit controls write
// in: none is ever open here. The system's own has its window, and what's
// written with it comes as text (window.h, Event::Text). What a window still
// has to know is which control has the focus.
#include "../../src/window.h"
#include "../../src/looks.h"
#include "../../src/widgets.h"

extern "C" {

// Told by each control that gets the focus
static Window *focused;

// The window's messages would go to the method first
void replace_window_procedure(HWND) {}

extern const WCHAR LSDAT_0077143c[];    // what its line says until something is written in it

// Its line and its candidates' list are made as the original has them, never
// shown: the window's children are the same then
InputMethodText *make_input_method_text(Dialog *window)
{
    InputMethodText *made = new InputMethodText();
    made->window = window;
    Look *look = g_look_array.count > 222 && g_looks[222] ? g_looks[222]
        : g_look_array.count > 6 ? g_looks[6] : 0;
    if (!look)
        return made;
    RECT place = {0, 0, 300, look->found_font(0)->line()};
    MessageText *line = (MessageText *)allocate_cleared(sizeof(MessageText));
    line = line->construct();
    made->composition_line = line;
    line->make_text(LSDAT_0077143c, 0x80800000, &place, window, 0x1231231, look);
    RECT below = {0, 21, 100, 300};
    ListControl *list = (ListControl *)allocate_cleared(sizeof(ListControl));
    list = list->construct();
    made->candidates = list;
    list->make_list(0x80800000, &below, window, 0x231231, 0);
    window->add_child(line);
    window->add_child(list);
    return made;
}

Window *tell_focus_control(Window *control)
{
    Window *before = focused;
    focused = control;
    return before;
}

}

InputMethodText *InputMethodText::deleting_destructor(unsigned flags)
{
    if (flags & 1)
        delete this;
    return this;
}

// (nobody uses what these two return)
Window *InputMethodText::set_control(Window *control)
{
    previous_control = 0;
    this->control = control;
    return 0;
}

int InputMethodText::give_up_control()
{
    previous_control = control;
    control = 0;
    return previous_control != 0;
}

int InputMethodText::choose_candidate(ListControl *, int) { return 0; }

// Within the control; its line goes along though it isn't shown, as the
// original's does
int InputMethodText::place_beside_caret()
{
    if (!control)
        return 0;
    SIZE caret = static_cast<EditControl *>(control)->caret_offset();
    RECT place = control->inner_place();
    const RECT &line = composition_line->screen_place;
    int most_x = place.right - place.left - (line.right - line.left);
    int most_y = place.bottom - place.top - (line.bottom - line.top);
    int x = caret.cx < 0 ? 0 : caret.cx > most_x ? most_x : caret.cx;
    int y = caret.cy < 0 ? 0 : caret.cy > most_y ? most_y : caret.cy;
    return composition_line->move_by(place.left + x - line.left, place.top + y - line.top);
}
