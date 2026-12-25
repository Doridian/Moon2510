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
struct InputMessage {
    int key_or_x;
    int characters_or_y;
    int repeat_time_or_wheel;           // a key held: when it's told again
};

extern "C" int __stdcall mouse_message(unsigned message, const InputMessage *event, BYTE keys);

// Where the mouse is, in eighths of a pixel, and how far the wheel has turned
struct MousePosition {
    int x;
    int y;
    int wheel;
};

struct KeyNumber {
    int key;                            // a key
    int windows_key;                    // and Windows' number for it
};

extern "C" MousePosition g_clicked_positions[3];  // by button: where it was last clicked
extern "C" DWORD g_clicked_times[3];        // and when
extern "C" MousePosition g_pressed_positions[3];  // where it was pressed
extern "C" DWORD g_pressed_times[3];        // and when
extern "C" BYTE g_mouse_buttons;        // MK_ bits: the buttons down, shift, control; 0x20
                                        // alt, 0x40 any key, 0x80 told again
extern "C" MousePosition g_mouse_position;
extern "C" int LSDAT_00a601e8;          // the console has the two variables
extern "C" int g_mouse_reversed;        // the mouse's buttons are the other way round
extern "C" int g_wheel_counts;          // the wheel counts
extern "C" const float g_mouse_scale;
extern "C" const float g_wheel_zoom_speed;
extern "C" const KeyNumber g_number_pad_keys[];     // the number pad's keys
extern "C" const KeyNumber g_arrow_keys[];          // the arrows and what's above them

// The keys held down, by their numbers
static std::vector<InputMessage> held_keys;
static bool made;                       // between the two calls of ProgramInput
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
    ADDED(Command().add_int("interface.ReverseMouse", g_mouse_reversed))
    ADDED(Command().add_int("interface.UseWheel", g_wheel_counts))
    return 1;
}

extern "C" void LS_00683a00()
{
    LSDAT_00a601e8 = add_settings();
}

// --- the devices ---------------------------------------------------------------

extern "C" int __stdcall take_input(int on);

// The input, made with the program's other parts (0x409920): nothing of its own
struct ProgramInput {
    ProgramInput *FUN_0066e4c0();
    void FUN_0066e4d0();
};

ProgramInput *ProgramInput::FUN_0066e4c0()
{
    SettingsKey settings(ResourceText(0x1f37).chars());
    pad_numbers = settings.read_or(ResourceText(0x1f39).chars(), 1) != 0;
    made = true;
    if (active)
        take_input(1);
    return this;
}

void ProgramInput::FUN_0066e4d0()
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
extern "C" int __stdcall take_input(int on)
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
        bool reversed = g_mouse_reversed != 0;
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
static __forceinline int is_near(const MousePosition &from, int least, int turned)
{
    return magnitude(g_mouse_position.x - from.x) < least
        && magnitude(g_mouse_position.y - from.y) < least
        && magnitude(g_mouse_position.wheel - from.wheel) < turned;
}

// A button pressed or let go of, or the wheel turned (3): a click if it's let
// go of soon and where it was pressed, two in one place a double click
static void tell_button(int button, bool down, int data, DWORD time)
{
    InputMessage told;
    told.key_or_x = g_mouse_position.x / 8;
    told.characters_or_y = g_mouse_position.y / 8;
    told.repeat_time_or_wheel = data;
    if (button == 3) {
        if (g_wheel_counts)
            mouse_message(0x20a, &told, g_mouse_buttons);
        return;
    }
    if (down) {
        mouse_message(WM_LBUTTONDOWN + button * 3, &told, g_mouse_buttons);
        g_pressed_times[button] = time;
        g_pressed_positions[button] = g_mouse_position;
    } else {
        mouse_message(WM_LBUTTONUP + button * 3, &told, g_mouse_buttons);
        if (time - g_pressed_times[button] <= 200
            && is_near(g_pressed_positions[button], 16, 0xfffffff)) {
            mouse_message(0x210 + button, &told, g_mouse_buttons);
            if (time - g_clicked_times[button] <= 400
                && is_near(g_clicked_positions[button], 24, 0xfffffff)) {
                mouse_message(WM_LBUTTONDBLCLK + button * 3, &told, g_mouse_buttons);
                g_clicked_times[button] = 0;
            } else {
                g_clicked_times[button] = time;
                g_clicked_positions[button] = g_mouse_position;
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
        for (int i = 0; g_number_pad_keys[i].key; i++)
            if (g_number_pad_keys[i].key == key)
                number = g_number_pad_keys[i].windows_key;
    for (int i = 0; g_arrow_keys[i].key; i++)
        if (g_arrow_keys[i].key == key)
            number = g_arrow_keys[i].windows_key;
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
    InputMessage told;
    told.key_or_x = key;
    told.characters_or_y = windows_key(event);
    told.repeat_time_or_wheel = event.time + 250;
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
                                  [](const InputMessage &a, const InputMessage &b) {
                                      return a.key_or_x < b.key_or_x;
                                  });
    size_t index = place - held_keys.begin();
    bool there = place != held_keys.end() && place->key_or_x == key;
    mouse_message(down ? WM_KEYDOWN : WM_KEYUP, &told, g_mouse_buttons);
    // (what's told may have let go of the devices, and all keys with them)
    if (!there || index >= held_keys.size() || held_keys[index].key_or_x != key) {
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
    return (int)(by * g_wheel_zoom_speed * (moon_mouse_counts ? g_mouse_scale : 8));
}

extern "C" int g_screen_width;
extern "C" int g_screen_height;

void moon_point_ahead(bool on)
{
    static MousePosition before;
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
    int far_x = g_mouse_position.x + moved(x), far_y = g_mouse_position.y + moved(y);
    g_mouse_position.x = std::min(std::max(far_x, 0), g_screen_width * 8);
    g_mouse_position.y = std::min(std::max(far_y, 0), g_screen_height * 8);
}

// One of them told (port/harness/input.cpp gives its own)
void tell_event(const Event &event)
{
    switch (event.kind) {
    case Event::Motion:
        g_mouse_position.x += moved(event.x);
        g_mouse_position.y += moved(event.y);
        break;
    case Event::Wheel:
        g_mouse_position.wheel += event.x;
        tell_button(3, false, event.x, event.time);
        break;
    case Event::Button: {
        static const int bits[3] = {MK_LBUTTON, MK_RBUTTON, MK_MBUTTON};
        int button = event.key < 2 && g_mouse_reversed ? 1 - event.key : event.key;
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
            InputMessage told = {0, byte << 8, 0};
            if (byte > 0)
                mouse_message(WM_KEYDOWN, &told, g_mouse_buttons);
        }
        break;
    default:
        break;
    }
}

// All that's come since the last time told, in the order it came; then the
// keys held
extern "C" int __stdcall tick_input(int)
{
    moon_tell_pace(g_mouse_position.x / 8, g_mouse_position.y / 8);
    Event event;
    while (active && made && platform::next_input_event(&event))
        tell_event(event);
    if (!active || !made)
        return 0;
    int now = platform::clock_milliseconds();
    for (int i = (int)held_keys.size() - 1; i >= 0; i--) {
        int late = now - held_keys[i].repeat_time_or_wheel;
        for (int count = 0; late >= 0 && count < late / 150; count++) {
            InputMessage told = held_keys[i];
            mouse_message(WM_KEYDOWN, &told, g_mouse_buttons | 0x80);
            if (i >= (int)held_keys.size())     // let go of meanwhile
                return 0;
        }
        if (late >= 0)
            held_keys[i].repeat_time_or_wheel += late / 150 * 150;
    }
    return 0;
}

// Whether the mouse has moved since a button was pressed that's down yet, and
// where it was
extern "C" int __stdcall mouse_dragged(int bit, int *x, int *y)
{
    if (!(g_mouse_buttons & (BYTE)bit))
        return 0;
    int button = bit & MK_MBUTTON ? 2 : bit - 1;
    if (magnitude(g_mouse_position.x - g_pressed_positions[button].x) < 1
        && magnitude(g_mouse_position.y - g_pressed_positions[button].y) < 1)
        return 0;
    *x = g_pressed_positions[button].x / 8;
    *y = g_pressed_positions[button].y / 8;
    return 1;
}
