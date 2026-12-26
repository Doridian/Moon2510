// Input by frame (port/harness/play/input.cpp).
#ifndef E2150_INPUT_H
#define E2150_INPUT_H

#include <windows.h>

struct InputFileHeader {
    char magic[4];      // "E2IN"
    DWORD version;
};

const DWORD INPUT_VERSION = 1;

// What's done as a frame begins, in the file's order. Frames are counted from
// the first world tick; a tick is one frame, and a paused game goes on
// counting.
enum InputKind {
    INPUT_NOTHING,
    INPUT_MOVE,         // the cursor put at x, y: pixels
    INPUT_BUTTON,       // a mouse button: 0 left, 1 right, 2 middle; and 1 down, 0 up
    INPUT_KEY,          // a key, by DirectInput's code; and 1 down, 0 up
    INPUT_CAMERA,       // the camera put: E2150_CAMERA's five
    INPUT_STATISTICS,   // the statistics opened, as a campaign's end does (tick_campaign)
    INPUT_WHEEL,        // the mouse's wheel turned: 120 a notch, up above 0
};

struct InputRecord {
    DWORD frame;
    DWORD kind;
    int values[5];
};

// DirectInput's DIDEVICEOBJECTDATA
struct InputEvent {
    DWORD what;         // the mouse: 8 the wheel, 0xc a button, by its number; the keyboard: the key
    DWORD data;         // 0x80: down
    DWORD time;         // milliseconds
    DWORD sequence;
};

const char *input_install();    // from E2150_INPUT_IN; a line for the log, or NULL
void input_after_tick();        // on the tick thread, after each world tick's record

#endif
