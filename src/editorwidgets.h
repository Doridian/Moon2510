// How the map editor makes the texts and buttons of its windows.
#ifndef E2150_EDITORWIDGETS_H
#define E2150_EDITORWIDGETS_H

#include "widgets.h"
#include "string.h"

// The looks of the panel's texts and buttons
enum { LOOK_LABEL = 2, LOOK_BUTTON = 3 };

const unsigned VISIBLE = 0x90000000;        // WS_POPUP and WS_VISIBLE
const unsigned FIRST = 0x20000;             // the first of a group (WS_GROUP)
const unsigned KEPT_DOWN = 0x1003, ONE_OF = 0x1009;     // the kinds of a button that stays pressed

// A text given up at the end, once the result is written
struct Local_text : WideText {
    Local_text() { init(); }
    ~Local_text() { release(); }
};

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof(Button));
    return button ? button->construct() : 0;
}

// Its window by reference: a page's field is looked up once the label is made
template <class WINDOW>
static __forceinline void make_label(const WCHAR *text, unsigned flags, const RECT &place,
                                     WINDOW *const &window)
{
    TextControl *label = (TextControl *)allocate_cleared(sizeof(TextControl));
    label = label ? label->construct() : 0;
    label->make_text(text, flags, &place, window, 0, g_looks[LOOK_LABEL]);
}

static __forceinline SIZE measure(const WideText &text, int look)
{
    return measure_text(text.buffer->text, 0, g_looks[look]->found_font(0), -1, 0);
}

// How large a button is for its text: a look's size is the button's, or if
// it's below 0 what's around the text
static __forceinline int button_size(int look, int text)
{
    return look < 0 ? text - look : look;
}

#endif
