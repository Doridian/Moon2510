// The input by frame (port/harness/play/input.cpp) in the native build: the two functions
// it hands DirectInput's events to, and the call of the devices' reading.
#include "../platform/window.h"
#include "windows_more.h"
#include "play/input.h"

void tell_event(const platform::Event &event);  // port/platform/game_input.cpp
extern "C" int probe_input(int a);

extern "C" int __real_tick_input(int a);
extern "C" int __wrap_tick_input(int a)
{
    static bool inside;                 // the probe calls it by the same name
    if (inside)
        return __real_tick_input(a);
    inside = true;
    int result = probe_input(a);
    inside = false;
    return result;
}

// (what the thread's keys are is asked only to set them: windows_more.h)
extern "C" BOOL GetKeyboardState(BYTE *) { return TRUE; }

extern "C" void mouse_button_event(InputEvent *from)
{
    platform::Event event = {};
    event.kind = platform::Event::Button;
    event.time = from->time;
    if (from->what == 8) {              // DIMOFS_Z
        event.kind = platform::Event::Wheel;
        event.x = (int)from->data;
        tell_event(event);
        return;
    }
    event.key = (int)from->what - 0xc;
    event.down = (from->data & 0x80) != 0;
    tell_event(event);
}

// The American keyboard's characters by DirectInput's numbers, from the 1's
static char character(unsigned key, bool shifted)
{
    static const char plain[] = "1234567890-=\0\0qwertyuiop[]\0\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
    static const char above[] = "!@#$%^&*()_+\0\0QWERTYUIOP{}\0\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
    unsigned place = key - 2;
    return place < sizeof plain ? (shifted ? above : plain)[place] : 0;
}

extern "C" void keyboard_event(InputEvent *from)
{
    static bool held[256];
    unsigned key = from->what & 0xff;
    held[key] = (from->data & 0x80) != 0;
    platform::Event event = {};
    event.kind = platform::Event::Key;
    event.time = from->time;
    event.key = (int)key;
    event.down = held[key];
    event.windows_key = platform::american_key((int)key);
    bool control = held[0x1d] || held[0x9d], alt = held[0x38] || held[0xb8];
    if (event.down && !control && !alt)
        event.text[0] = (char16_t)character(key, held[0x2a] || held[0x36]);
    tell_event(event);
}
