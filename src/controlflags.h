// The bits of a control's flags (Control::control_flags, src/window.h). The
// low ones are every control's; the same high ones mean something else in each
// class. By what the code does with them, and by the style of a dialog's
// resource (Windows' names) that they are made of: none has a name in the game.
// For .cpp files only: see docs/STYLE.md, "Declarations".
#ifndef E2150_CONTROLFLAGS_H
#define E2150_CONTROLFLAGS_H

// Every control's
enum {
    CONTROL_DISABLED = 1,               // WS_DISABLED
    CONTROL_FOCUSED = 2,
    CONTROL_VARIANT = 0x3f00,           // which of its look's variants: a player's colour, for one
    CONTROL_STATE = 0x3fff,             // the state its look is asked for: all of those above
    CONTROL_HIDDEN = 0x4000,            // no WS_VISIBLE
    CONTROL_OPEN = 0x8000,
    CONTROL_GROUP = 0x80000000,         // WS_GROUP: the first of a group
};

// A slider's and a scroll bar's (RangeControl)
enum {
    RANGE_UPRIGHT = 0x10000,
    RANGE_NO_PAGES = 0x20000,           // pressed beside its thumb it goes one step, not a page
};

// What scrolls (ScrollControl), so a list's and an edited text's too
enum {
    SCROLL_BAR_UPRIGHT = 0x10000,       // WS_VSCROLL: a bar even with nothing to scroll
    SCROLL_BAR_ACROSS = 0x20000,        // WS_HSCROLL
    SCROLL_NO_BAR_UPRIGHT = 0x40000,    // never one, however long it is
    SCROLL_NO_BAR_ACROSS = 0x80000,
};

// A list's (ListControl)
enum {
    LIST_SELECTION = 0x300000,          // how its lines are selected:
    LIST_SELECTS_ONE = 0,
    LIST_SELECTS_NONE = 0x100000,       // LBS_NOSEL
    LIST_SELECTS_MANY = 0x200000,       // LBS_MULTIPLESEL: each turned on and off by a click
    LIST_SELECTS_RANGES = 0x300000,     // LBS_EXTENDEDSEL: with Shift and Ctrl
    LIST_SORTED = 0x400000,             // LBS_SORT
    LIST_PRESSED = 0x800000,            // the button that drags it is down
    LIST_DRAGGED = 0x1000000,           // and the mouse has moved with it
    LIST_KEEPS_FOCUS = 0x2000000,       // after a click
    LIST_MARKS = 0x4000000,             // the marks in its lines are followed (src/text.cpp)
    LIST_RIGHT = 0x8000000,             // its lines end at its right edge
    // A combo box's list (ComboList), of its own
    COMBO_LIST_PRESSED = 0x2000000,     // the line was chosen with the mouse, not with a key
};

// An edited text's (EditControl)
enum {
    EDIT_ALIGNMENT = 0x300000,
    EDIT_LEFT = 0,
    EDIT_CENTRED = 0x100000,            // ES_CENTER
    EDIT_RIGHT = 0x200000,              // ES_RIGHT
    EDIT_WRAPPED = 0x400000,            // its lines are broken to fit
    EDIT_MARKS = 0x800000,              // the marks in it are followed
    EDIT_DIGITS = 0x1000000,            // ES_NUMBER: takes nothing else
    EDIT_READ_ONLY = 0x2000000,         // ES_READONLY
    EDIT_PASSWORD = 0x4000000,          // ES_PASSWORD: shown as asterisks
    EDIT_LINES = 0x8000000,             // ES_MULTILINE: Return starts a line; can be dragged
    EDIT_FOLLOWS_ACROSS = 0x10000000,   // ES_AUTOHSCROLL: scrolls to where the caret goes
    EDIT_FOLLOWS_DOWN = 0x20000000,     // ES_AUTOVSCROLL
    EDIT_OVERWRITES = 0x80000000,       // turned by the Insert key
};

// A combo box's (ComboBox)
enum {
    COMBO_PARTS = 0x30000,              // what it has, as CBS_SIMPLE and the others say:
    COMBO_LIST = 0x10000,               // a list that's always there
    COMBO_DROPS = 0x20000,              // a text to edit and a list that drops down
    COMBO_DROPS_ONLY = 0x30000,         // and the text is only to be read
    COMBO_CAPTURED = 0x40000,           // the part with the focus keeps the mouse
    COMBO_MARKS = 0x80000,              // the marks in its lines are followed
};

// A text's (LabelledControl)
enum {
    LABEL_MARKS = 0x1000000,            // the marks in it are followed
    LABEL_WRAPPED = 0x2000000,          // its lines are broken to fit
    LABEL_TOP = 0x4000000,              // BS_TOP
    LABEL_MIDDLE = 0x8000000,           // BS_VCENTER
    LABEL_BOTTOM = 0x10000000,          // BS_BOTTOM
    LABEL_RIGHT = 0x20000000,           // BS_RIGHT
    LABEL_CENTRED = 0x40000000,         // BS_CENTER
};

// A button's (Button), and one with a mesh in it (MeshButton)
enum {
    BUTTON_PRESSED = 4,
    BUTTON_CHECKED = 8,
    BUTTON_KIND = 0x70000,              // what it is:
    BUTTON_FRAME = 0,                   // a frame around others (BS_GROUPBOX)
    BUTTON_PUSH = 0x10000,              // BS_PUSHBUTTON
    BUTTON_DEFAULT = 0x20000,           // BS_DEFPUSHBUTTON: Return presses it
    BUTTON_CHECK_BOX = 0x30000,         // BS_CHECKBOX
    BUTTON_RADIO = 0x40000,             // BS_RADIOBUTTON: one of its group is on
    BUTTON_AUTOMATIC = 0x80000,         // BS_AUTO...: turns itself on and off
    MESH_BUTTON_TURNS = 0x100000,       // its meshes turn with time
    MESH_BUTTON_NO_DEPTH = 0x200000,    // drawn without the depth test
};

// An image's and a movie's (ImageControl, MovieControl)
enum {
    IMAGE_UNFILTERED = 0x10000,         // its picture is drawn without filtering
    MOVIE_REPEATS = 0x20000,            // starts again at its end
};

#endif
