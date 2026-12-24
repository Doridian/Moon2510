// src/input.cpp for the port: the mouse and the keyboard, told to the
// interface as the original tells them (0x6570d0), from the platform's
// events instead of DirectInput's.
#include <algorithm>
#include <vector>
#include "clock.h"
#include "error.h"
#include "window.h"
#include "windows_objects.h"
#include "../runtime/runtime.h"
#include "../../src/view.h"
#include "../../src/console.h"
#include "../../src/keys.h"
#include "../../src/settings.h"
#include "../../src/string.h"

using platform::Event;

// DirectInput's numbers for the keys the code names
enum {
    DIK_LCONTROL = 0x1d,
    DIK_LSHIFT = 0x2a,
    DIK_RSHIFT = 0x36,
    DIK_LMENU = 0x38,
    DIK_CAPITAL = 0x3a,
    DIK_NUMLOCK = 0x45,
    DIK_SCROLL = 0x46,
    DIK_RCONTROL = 0x9d,
    DIK_RMENU = 0xb8
};

extern "C" HINSTANCE g_instance;        // the program

// What an event brings: for a key, its number and the characters it gives;
// for the mouse, the place, and what the wheel turned or the button's state
struct LSType_00667b70 {
    int field_0;
    int field_4;
    int field_8;                        // a key held: when it's told again
};

extern "C" int __stdcall FUN_006570d0(unsigned message, const LSType_00667b70 *event, BYTE keys);

// Where the mouse is, in eighths of a pixel, and how far the wheel has turned
struct Type_00a3d530 {
    int field_0;
    int field_4;
    int field_8;
};

struct Type_007717d0 {
    int field_0;                        // a key
    int field_4;                        // and Windows' number for it
};

extern "C" Type_00a3d530 DAT_00a3d3c0[3];   // by button: where it was last clicked
extern "C" DWORD DAT_00a3d3e4[3];           // and when
extern "C" Type_00a3d530 DAT_00a3d3f0[3];   // where it was pressed
extern "C" DWORD DAT_00a3d414[3];           // and when
extern "C" BYTE g_mouse_buttons;        // MK_ bits: the buttons down, shift, control; 0x20
                                        // alt, 0x40 any key, 0x80 told again
extern "C" Type_00a3d530 g_mouse_position;
extern "C" int LSDAT_00a601e8;          // the console has the two variables
extern "C" int LSDAT_00a6038c;          // the mouse's buttons are the other way round
extern "C" int LSDAT_00771768;          // the wheel counts
extern "C" const float LSDAT_00771760;
extern "C" const float LSDAT_00771764;
extern "C" const Type_007717d0 LSDAT_00771770[];    // the number pad's keys
extern "C" const Type_007717d0 LSDAT_007717d0[];    // the arrows and what's above them

// The keys held down, by their numbers
static std::vector<LSType_00667b70> held_keys;
static bool made;                       // between the two calls of Type_0066e4c0
static bool active;                     // the mouse and the keyboard are ours
static bool pad_numbers;                // the number pad gives numbers

class ResourceText : public ByteText {
public:
    __forceinline ResourceText(unsigned id)
    {
        char text[256];
        unsigned length = LoadStringA(g_instance, id, text, 255);
        make(text, length);
    }
    __forceinline ~ResourceText() { release(); }
};

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// --- its statics -------------------------------------------------------------

extern "C" void FUN_0066e430() {}       // the keys held, made

#define ADDED(command)                                                          \
    if (!command->add())                                                        \
        return 0;

static __forceinline int add_settings()
{
    ADDED(Command().add_int("interface.ReverseMouse", LSDAT_00a6038c))
    ADDED(Command().add_int("interface.UseWheel", LSDAT_00771768))
    return 1;
}

extern "C" void LS_00683a00()
{
    LSDAT_00a601e8 = add_settings();
}

// --- the devices ---------------------------------------------------------------

extern "C" int __stdcall FUN_0066ea40(int on);

// The input, made with the program's other parts (0x409920): nothing of its own
struct Type_0066e4c0 {
    Type_0066e4c0 *FUN_0066e4c0();
    void FUN_0066e4d0();
};

Type_0066e4c0 *Type_0066e4c0::FUN_0066e4c0()
{
    Type_005f4bf0 settings(ResourceText(0x1f37).chars());
    pad_numbers = settings.read_or(ResourceText(0x1f39).chars(), 1) != 0;
    made = true;
    if (active)
        FUN_0066ea40(1);
    return this;
}

void Type_0066e4c0::FUN_0066e4d0()
{
    made = false;
    platform::hold_mouse(false);
}

static void set_bit(int bit, bool on)
{
    if (on)
        g_mouse_buttons |= bit;
    else
        g_mouse_buttons &= ~bit;
}

// Taken, with nothing held down, or let go of
extern "C" int __stdcall FUN_0066ea40(int on)
{
    active = on != 0;
    if (!made)
        return 0;
    platform::hold_mouse(active);
    held_keys.clear();
    if (active) {
        platform::drop_input();
        for (int key = 0; key < 256; key++)
            g_keyboard[key] = platform::key_down(key) ? 0x80 : 0;
        platform::Lights lights = platform::keyboard_lights();
        g_keyboard[DIK_NUMLOCK] |= lights.num;
        g_keyboard[DIK_CAPITAL] |= lights.caps;
        g_keyboard[DIK_SCROLL] |= lights.scroll;
        bool reversed = LSDAT_00a6038c != 0;
        g_mouse_buttons = 0;
        set_bit(MK_LBUTTON, platform::button_down(reversed));
        set_bit(MK_RBUTTON, platform::button_down(!reversed));
        set_bit(MK_MBUTTON, platform::button_down(2));
        set_bit(MK_SHIFT, (g_keyboard[DIK_LSHIFT] | g_keyboard[DIK_RSHIFT]) & 0x80);
        set_bit(MK_CONTROL, (g_keyboard[DIK_LCONTROL] | g_keyboard[DIK_RCONTROL]) & 0x80);
        set_bit(0x20, (g_keyboard[DIK_LMENU] | g_keyboard[DIK_RMENU]) & 0x80);
    }
    return 1;
}

// --- what they tell ------------------------------------------------------------

// Whether the mouse has hardly moved since
static __forceinline int is_near(const Type_00a3d530 &from, int least, int turned)
{
    return magnitude(g_mouse_position.field_0 - from.field_0) < least
        && magnitude(g_mouse_position.field_4 - from.field_4) < least
        && magnitude(g_mouse_position.field_8 - from.field_8) < turned;
}

// A button pressed or let go of, or the wheel turned (3): a click if it's let
// go of soon and where it was pressed, two in one place a double click
static void tell_button(int button, bool down, int data, DWORD time)
{
    LSType_00667b70 told;
    told.field_0 = g_mouse_position.field_0 / 8;
    told.field_4 = g_mouse_position.field_4 / 8;
    told.field_8 = data;
    if (button == 3) {
        if (LSDAT_00771768)
            FUN_006570d0(0x20a, &told, g_mouse_buttons);
        return;
    }
    if (down) {
        FUN_006570d0(WM_LBUTTONDOWN + button * 3, &told, g_mouse_buttons);
        DAT_00a3d414[button] = time;
        DAT_00a3d3f0[button] = g_mouse_position;
    } else {
        FUN_006570d0(WM_LBUTTONUP + button * 3, &told, g_mouse_buttons);
        if (time - DAT_00a3d414[button] <= 200
            && is_near(DAT_00a3d3f0[button], 16, 0xfffffff)) {
            FUN_006570d0(0x210 + button, &told, g_mouse_buttons);
            if (time - DAT_00a3d3e4[button] <= 400
                && is_near(DAT_00a3d3c0[button], 24, 0xfffffff)) {
                FUN_006570d0(WM_LBUTTONDBLCLK + button * 3, &told, g_mouse_buttons);
                DAT_00a3d3e4[button] = 0;
            } else {
                DAT_00a3d3e4[button] = time;
                DAT_00a3d3c0[button] = g_mouse_position;
            }
        }
    }
}

// Windows' number for a key, and the characters it gives above it: 0x1000000
// with alt, 0x2000000 for a character of the system's
static int windows_key(const Event &event)
{
    int key = event.key;
    unsigned number = event.windows_key;
    if (pad_numbers && g_keyboard[DIK_NUMLOCK] & 1)
        for (int i = 0; LSDAT_00771770[i].field_0; i++)
            if (LSDAT_00771770[i].field_0 == key)
                number = LSDAT_00771770[i].field_4;
    for (int i = 0; LSDAT_007717d0[i].field_0; i++)
        if (LSDAT_007717d0[i].field_0 == key)
            number = LSDAT_007717d0[i].field_4;
    if (!number)
        return 0;
    bool alt = g_keyboard[DIK_LMENU] & 0x80;
    int result = (alt ? 0x1000000 : 0) | number;
    if (!event.down)
        return result;
    int shift = 8;
    if (event.text[0]) {
        for (const char16_t *c = event.text; *c; c++) {
            int byte = platform::byte_of(*c);
            if (byte > 0)
                result |= byte << shift++;
        }
    } else {
        // What Windows makes characters of and other systems don't
        bool control = (g_keyboard[DIK_LCONTROL] | g_keyboard[DIK_RCONTROL]) & 0x80;
        bool letter = number >= 'A' && number <= 'Z';
        if (number == VK_BACK || number == '\t' || number == VK_RETURN || number == VK_ESCAPE)
            result |= number << shift;
        else if (letter && control && !alt)
            result |= (number & 0x1f) << shift;
        else if (alt && (letter || (number >= '0' && number <= '9')))
            result |= (letter ? number | 0x20 : number) << shift;
        else
            return result;
    }
    return alt ? result | 0x2000000 : result;
}

// A key pressed or let go of
static void tell_key(const Event &event)
{
    int key = event.key & 0xff;
    bool down = event.down;
    g_keyboard[key] = (BYTE)((g_keyboard[key] & 0x7f) | (down ? 0x80 : 0));
    LSType_00667b70 told;
    told.field_0 = key;
    told.field_4 = windows_key(event);
    told.field_8 = event.time + 250;
    if (key == DIK_LSHIFT || key == DIK_RSHIFT) {
        if (down)
            g_mouse_buttons |= MK_SHIFT;
        else
            g_mouse_buttons &= ~MK_SHIFT;
    }
    if (key == DIK_LCONTROL || key == DIK_RCONTROL) {
        if (down)
            g_mouse_buttons |= MK_CONTROL;
        else
            g_mouse_buttons &= ~MK_CONTROL;
    }
    if (key == DIK_LMENU || key == DIK_RMENU) {
        if (down)
            g_mouse_buttons |= 0x20;
        else
            g_mouse_buttons &= ~0x20;
    }
    if (key == DIK_CAPITAL && down)
        g_keyboard[DIK_CAPITAL] ^= 1;
    if (key == DIK_SCROLL && down)
        g_keyboard[DIK_SCROLL] ^= 1;
    if (key == DIK_NUMLOCK && down)
        g_keyboard[DIK_NUMLOCK] ^= 1;
    auto place = std::lower_bound(held_keys.begin(), held_keys.end(), told,
                                  [](const LSType_00667b70 &a, const LSType_00667b70 &b) {
                                      return a.field_0 < b.field_0;
                                  });
    size_t index = place - held_keys.begin();
    bool there = place != held_keys.end() && place->field_0 == key;
    FUN_006570d0(down ? WM_KEYDOWN : WM_KEYUP, &told, g_mouse_buttons);
    // (what's told may have let go of the devices, and all keys with them)
    if (!there || index >= held_keys.size() || held_keys[index].field_0 != key) {
        if (down && index <= held_keys.size())
            held_keys.insert(held_keys.begin() + index, told);
    } else if (down) {
        held_keys[index] = told;
    } else {
        held_keys.erase(held_keys.begin() + index);
    }
    set_bit(0x40, !held_keys.empty());
}

// How far the mouse goes on the screen, in eighths of a pixel. The original
// reads the mouse's own counts, and goes a 640th of the screen's width for
// each. The system's motions are the desktop's pixels, by the player's own
// settings there: as fast as on the desktop at the middle of the option
bool moon_mouse_counts;                 // as the original does (port/harness/)

static int moved(int by)
{
    return (int)(by * LSDAT_00771764 * (moon_mouse_counts ? LSDAT_00771760 : 8));
}

extern "C" int g_screen_width;
extern "C" int g_screen_height;

void moon_point_ahead(bool on)
{
    static Type_00a3d530 before;
    if (!on) {
        g_mouse_position = before;
        return;
    }
    before = g_mouse_position;
    // (while the right or the middle button turns a view it stays where it is)
    if (!active || !made || g_mouse_buttons & (MK_RBUTTON | MK_MBUTTON))
        return;
    int x, y;
    platform::unread_motion(&x, &y);
    int far_x = g_mouse_position.field_0 + moved(x), far_y = g_mouse_position.field_4 + moved(y);
    g_mouse_position.field_0 = std::min(std::max(far_x, 0), g_screen_width * 8);
    g_mouse_position.field_4 = std::min(std::max(far_y, 0), g_screen_height * 8);
}

// One of them told (port/harness/input.cpp gives its own)
void tell_event(const Event &event)
{
    switch (event.kind) {
    case Event::Motion:
        g_mouse_position.field_0 += moved(event.x);
        g_mouse_position.field_4 += moved(event.y);
        break;
    case Event::Wheel:
        g_mouse_position.field_8 += event.x;
        tell_button(3, false, event.x, event.time);
        break;
    case Event::Button: {
        static const int bits[3] = {MK_LBUTTON, MK_RBUTTON, MK_MBUTTON};
        int button = event.key < 2 && LSDAT_00a6038c ? 1 - event.key : event.key;
        set_bit(bits[button], event.down);
        tell_button(button, event.down, event.down ? 0x80 : 0, event.time);
        break;
    }
    case Event::Key:
        tell_key(event);
        break;
    case Event::Text:
        for (const char16_t *c = event.text; *c; c++) {
            int byte = platform::byte_of(*c);
            LSType_00667b70 told = {0, byte << 8, 0};
            if (byte > 0)
                FUN_006570d0(WM_KEYDOWN, &told, g_mouse_buttons);
        }
        break;
    default:
        break;
    }
}

extern "C" unsigned g_world_tick;

// Asked for by MOON_PACE: every ten seconds (or as many as it says) how many
// frames and ticks there were in each, the longest time between two of the
// original's frames, and where the camera is
static void tell_pace()
{
    static const char *asked = getenv("MOON_PACE");
    if (!asked)
        return;
    static const uint32_t every = atoi(asked) > 0 ? atoi(asked) * 1000 : 10000;
    static uint32_t start, last, longest, frames;
    static int between;
    static unsigned tick;
    uint32_t now = platform::clock_milliseconds();
    longest = std::max(longest, frames ? now - last : 0);
    last = now;
    frames++;
    if (now - start < every)
        return;
    float seconds = (now - start) / 1000.0f;
    const Type_005fb9b0 *camera = g_camera_records.count ? &g_camera_records.elements[0] : 0;
    platform::log_line("%.1f frames and %.1f between, %.2f ticks a second, longest %u ms, camera %.2f %.2f"
                       " far %.2f angle %.3f %.3f, mouse %d %d",
                       frames / seconds, (moon_frames_between - between) / seconds,
                       (g_world_tick - tick) / seconds, longest, camera ? camera->look_at[0] : 0,
                       camera ? camera->look_at[1] : 0, camera ? camera->field_1c : 0,
                       camera ? camera->field_3c : 0, camera ? camera->field_54 : 0,
                       g_mouse_position.field_0 / 8, g_mouse_position.field_4 / 8);
    between = moon_frames_between;
    start = now;
    tick = g_world_tick;
    longest = frames = 0;
}

// All that's come since the last time told, in the order it came; then the
// keys held
extern "C" int __stdcall FUN_0066ec40(int)
{
    tell_pace();
    Event event;
    while (active && made && platform::next_input_event(&event))
        tell_event(event);
    if (!active || !made)
        return 0;
    int now = platform::clock_milliseconds();
    for (int i = (int)held_keys.size() - 1; i >= 0; i--) {
        int late = now - held_keys[i].field_8;
        for (int count = 0; late >= 0 && count < late / 150; count++) {
            LSType_00667b70 told = held_keys[i];
            FUN_006570d0(WM_KEYDOWN, &told, g_mouse_buttons | 0x80);
            if (i >= (int)held_keys.size())     // let go of meanwhile
                return 0;
        }
        if (late >= 0)
            held_keys[i].field_8 += late / 150 * 150;
    }
    return 0;
}

// Whether the mouse has moved since a button was pressed that's down yet, and
// where it was
extern "C" int __stdcall FUN_0066f670(int bit, int *x, int *y)
{
    if (!(g_mouse_buttons & (BYTE)bit))
        return 0;
    int button = bit & MK_MBUTTON ? 2 : bit - 1;
    if (magnitude(g_mouse_position.field_0 - DAT_00a3d3f0[button].field_0) < 1
        && magnitude(g_mouse_position.field_4 - DAT_00a3d3f0[button].field_4) < 1)
        return 0;
    *x = DAT_00a3d3f0[button].field_0 / 8;
    *y = DAT_00a3d3f0[button].field_4 / 8;
    return 1;
}
