// The bits of a dialog's flags (Dialog::dialog_flags, src/window.h). By what the
// code does with them: none has a name in the game.
// For .cpp files only: see docs/STYLE.md, "Declarations".
#ifndef E2150_DIALOGFLAGS_H
#define E2150_DIALOGFLAGS_H

enum {
    DIALOG_STATE = 0x1fff,              // the state its look is asked for
    DIALOG_HIDDEN = 0x4000,
    DIALOG_OPEN = 0x8000,
    DIALOG_MODAL = 0x10000,             // it keeps the keys and the mouse while it's open
    DIALOG_PAUSED_GAME = 0x20000,       // the game was paused for it, and goes on as it closes
    DIALOG_SLIDES = 0x40000,            // in and out, if its look says how far at a time
    DIALOG_UPRIGHT = 0x80000,           // up and down, not across
    DIALOG_HIDES_VIEWS = 0x200000,      // the views aren't drawn while it's all there
    DIALOG_CAPTURED = 0x400000,         // the child with the focus keeps the mouse
    DIALOG_UNFOCUSED = 0x800000,        // a press or a key that nothing in it took; nobody asks
    DIALOG_SLIDING = 0xff000000,        // where it stands in its slide, 0 when it doesn't
};

#endif
