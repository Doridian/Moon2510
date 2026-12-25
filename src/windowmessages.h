// What a window's procedure is told besides Windows' own messages (WM_TIMER,
// WM_KEYUP, EN_CHANGE, ...), which the windows and the controls use for what
// they mean there. By who sends them: none has a name in the game. The first
// are Windows' numbers too, but not all with Windows' meaning.
// For .cpp files only: see docs/STYLE.md, "Declarations".
#ifndef E2150_WINDOWMESSAGES_H
#define E2150_WINDOWMESSAGES_H

#ifdef PORT
// Windows' messages that port/include/windows.h hasn't got
#define WM_INITDIALOG 0x0110
#define WM_COMMAND 0x0111
#define EN_MAXTEXT 0x0501
#endif

enum {
    TOLD_USED = 0,                      // a control was: a button pressed, for one (BN_CLICKED)
    TOLD_OPENED = 1,                    // the window's controls are made (WM_CREATE)
    TOLD_CLOSED = 2,                    // it closes; the parameter is with what (WM_DESTROY)
    TOLD_COMBO_CHOSEN = 5,              // a line of a combo box chosen
    TOLD_LINE_CHOSEN = 0x11,            // a line of a list pressed or gone to
    TOLD_MOVIE_ENDED = 0x13,
    TOLD_SLID = 0x14,                   // the window is all there: slid in, or it doesn't slide
    TOLD_PRESSED_ANYWHERE = 0x210,      // the left button, wherever the mouse is (WM_PARENTNOTIFY)
    TOLD_RIGHT_PRESSED_ANYWHERE = 0x211,
    TOLD_MIDDLE_PRESSED_ANYWHERE = 0x212,
};

#endif
