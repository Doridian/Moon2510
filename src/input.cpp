// The mouse and the keyboard, read through DirectInput: what's pressed is
// told to the interface as window messages (mouse_message), a key held down again
// and again.
#include <windows.h>
#include <string.h>
#define DIRECTINPUT_VERSION 0x0500
#define DirectInputCreateA declared_without_dllimport
#include <dinput.h>
#undef DirectInputCreateA
#include "console.h"
#include "counted.h"
#include "keys.h"
#include "settings.h"
#include "string.h"
#include "angles.h"

// Through the game's import table (docs/HOOK.md)
extern "C" __declspec(dllimport) HRESULT WINAPI DirectInputCreateA(HINSTANCE instance, DWORD version,
                                                                   LPDIRECTINPUTA *made, LPUNKNOWN);

extern "C" HINSTANCE g_instance;        // the program
extern "C" HINSTANCE g_program_instance;
extern "C" HWND g_game_window;          // the game's window

// What an event brings: for a key, its number and the characters it gives;
// for the mouse, the place, and what the wheel turned or the button's state
struct InputMessage {
    int key_or_x;
    int characters_or_y;
    int repeat_time_or_wheel;           // a key held: when it's told again
};

extern "C" int __stdcall mouse_message(unsigned message, const InputMessage *event, BYTE keys);

// The keys held down, by their numbers (0x18 bytes)
class HeldKeyArray {
public:
    static const Vftable vftable;

    void set_size_called(int size, int grow, int release);  // MFC's SetSize

    // Where one goes: before the first it isn't after
    __forceinline int place_of(InputMessage key) const
    {
        int from = 0, to = count;
        while (from < to) {
            int middle = (to + from) / 2;
            if (comes_first(&elements[middle], key))
                from = middle + 1;
            else
                to = middle;
        }
        return from;
    }

    __forceinline int find(InputMessage key) const
    {
        int place = place_of(key);
        if (place < count && !comes_first(&key, elements[place]))
            return place;
        return -1;
    }

    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    __forceinline void remove(InputMessage key)
    {
        int place = find(key);
        if (place >= 0)
            remove_at(place);
    }

    __forceinline void insert_at(int index, InputMessage key)
    {
        int size = count;
        if (index >= size) {
            set_size_called(index + 1, -1, 1);
        } else {
            set_size_called(size + 1, -1, 1);
            move_bytes(&elements[index + 1], &elements[index], (size - index) * sizeof *elements);
            memset(&elements[index], 0, sizeof *elements);
        }
        elements[index] = key;
    }

    __forceinline void add(InputMessage key) { insert_at(place_of(key), key); }

    __forceinline void clear()
    {
        if (elements) {
            deallocate(elements);
            elements = 0;
        }
        room = 0;
        count = 0;
    }

    const Vftable *field_0;
    InputMessage *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int field_10;                       // the step it grows by
    int (__stdcall *comes_first)(const InputMessage *a, InputMessage b);     // whether a comes first
};

// The vtable it has as it ends
class HeldKeyArrayBase {
public:
    HeldKeyArrayBase *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    const Vftable *field_0;
    InputMessage *elements;             // the elements
};

// Where the mouse is, in eighths of a pixel, and how far the wheel has turned
struct MousePosition {
    int x;
    int y;
    int wheel;
};

struct KeyLocks {
    unsigned active : 1;                // the devices are ours
    unsigned num : 1;                   // the three locks, as Windows had them
    unsigned caps : 1;
    unsigned scroll : 1;
    unsigned : 27;
    unsigned pad : 1;                   // the number pad gives numbers
};

struct KeyNumber {
    int key;                            // a key
    int windows_key;                    // and Windows' number for it
};

extern "C" BYTE g_held_keys_gone;       // bit 0: the keys held have ended
extern "C" HeldKeyArray g_held_keys;
extern "C" MousePosition g_clicked_positions[3];  // by button: where it was last clicked
extern "C" DWORD g_clicked_times[3];        // and when
extern "C" MousePosition g_pressed_positions[3];  // where it was pressed
extern "C" DWORD g_pressed_times[3];        // and when
extern "C" BYTE g_mouse_buttons;        // MK_ bits: the buttons down, shift, control; 0x20
                                        // alt, 0x40 any key, 0x80 told again
extern "C" MousePosition g_mouse_position;
extern "C" int g_mouse_capabilities;    // the mouse's axes and buttons
extern "C" LPDIRECTINPUTDEVICEA g_mouse_device;  // the mouse
extern "C" LPDIRECTINPUTDEVICEA g_keyboard_device;  // the keyboard
extern "C" KeyLocks g_key_locks;
extern "C" int g_event_times_are_good;  // the events' times are to be believed
extern "C" LPDIRECTINPUTA g_direct_input;
extern "C" int LSDAT_00a601e8;          // the console has the two variables
extern "C" int g_mouse_reversed;        // the mouse's buttons are the other way round
extern "C" int g_wheel_counts;          // the wheel counts
extern "C" const float g_mouse_scale;
extern "C" const float g_wheel_zoom_speed;
extern "C" const KeyNumber g_number_pad_keys[];     // the number pad's keys
extern "C" const KeyNumber g_arrow_keys[];          // the arrows and what's above them
// DirectInput's own: the two devices and how their states are laid out
extern "C" const GUID g_mouse_device_id;
extern "C" const GUID g_keyboard_device_id;
extern "C" const DIDATAFORMAT LSDAT_0075b9d8;
extern "C" const DIDATAFORMAT LSDAT_0075b9c0;

extern "C" int init_direct_input();
extern "C" int close_direct_input();
extern "C" int __stdcall take_input(int active);
extern "C" void __stdcall mouse_button_event(const DIDEVICEOBJECTDATA *event);
extern "C" void __stdcall keyboard_event(const DIDEVICEOBJECTDATA *event);
extern "C" int __stdcall characters_of_key(int key, BYTE pressed, int again);
extern "C" int __stdcall is_key_before(const InputMessage *a, InputMessage b);
extern "C" void destruct_held_keys();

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

// A bit set or not
#define SET(bit, on)                                                            \
    if (on)                                                                     \
        bit = 1;                                                                \
    else                                                                        \
        bit = 0;

// --- its statics -------------------------------------------------------------

extern "C" void make_held_keys()
{
    g_held_keys.elements = 0;
    g_held_keys.field_10 = 0;
    g_held_keys.room = 0;
    g_held_keys.count = 0;
    g_held_keys.comes_first = is_key_before;
    set_vftable(&g_held_keys, &HeldKeyArray::vftable);
    atexit(destruct_held_keys);
}

extern "C" void destruct_held_keys()
{
    if (!(g_held_keys_gone & 1)) {
        g_held_keys_gone |= 1;
        set_vftable(&g_held_keys, &HeldKeyArrayBase::vftable);
        if (g_held_keys.elements) {
            deallocate(g_held_keys.elements);
            g_held_keys.elements = 0;
        }
        set_vftable(&g_held_keys, &ArrayRoot::vftable);
    }
}

#define ADDED(command)                                                          \
    if (!command->add())                                                        \
        return 0;

static __forceinline int add_settings()
{
    ADDED(Command().add_int("interface.ReverseMouse", g_mouse_reversed))
    ADDED(Command().add_int("interface.UseWheel", g_wheel_counts))
    return 1;
}

extern "C" void add_input_settings()
{
    LSDAT_00a601e8 = add_settings();
}

// --- the devices ---------------------------------------------------------------

// The input, made with the program's other parts: nothing of its own
class ProgramInput {
public:
    ProgramInput *construct();
};

ProgramInput *ProgramInput::construct()
{
    init_direct_input();
    return this;
}

extern "C" void FUN_0066e4d0()
{
    close_direct_input();
}

static __forceinline void set_property(LPDIRECTINPUTDEVICEA device, REFGUID property,
                                       DIPROPDWORD &value, DWORD data)
{
    value.diph.dwSize = sizeof(DIPROPDWORD);
    value.diph.dwHeaderSize = sizeof(DIPROPHEADER);
    value.diph.dwObj = 0;
    value.diph.dwHow = DIPH_DEVICE;
    value.dwData = data;
    device->SetProperty(property, &value.diph);
}

// The devices opened; 0 if they can't be
extern "C" int init_direct_input()
{
    SettingsKey settings(ResourceText(0x1f37).chars());
    if (DirectInputCreateA(g_program_instance, 0x700, &g_direct_input, 0) < 0) {
        if (DirectInputCreateA(g_program_instance, 0x300, &g_direct_input, 0) < 0)
            return 0;
        g_event_times_are_good = 0;
    }
    int pad = settings.read_or(ResourceText(0x1f39).chars(), 1);
    SET(g_key_locks.pad, pad)
    if (g_direct_input->CreateDevice(g_mouse_device_id, &g_mouse_device, 0) < 0)
        return 0;
    if (g_direct_input->CreateDevice(g_keyboard_device_id, &g_keyboard_device, 0) < 0) {
        g_mouse_device->Release();
        g_mouse_device = 0;
        return 0;
    }
    DIPROPDWORD value;
    g_mouse_device->SetDataFormat(&LSDAT_0075b9d8);
    g_mouse_device->SetCooperativeLevel(g_game_window, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
    DIDEVCAPS has;
    if (g_event_times_are_good) {
        has.dwSize = sizeof has;
        g_mouse_device->GetCapabilities(&has);
    } else {
        DIDEVCAPS_DX3 old;
        old.dwSize = sizeof old;
        g_mouse_device->GetCapabilities((DIDEVCAPS *)&old);
        has.dwButtons = old.dwButtons;
        has.dwAxes = old.dwAxes;
    }
    g_mouse_capabilities = (has.dwAxes & 3) << 2 | has.dwButtons & 3;
    set_property(g_mouse_device, DIPROP_BUFFERSIZE, value, 256);
    value.dwData = DIPROPAXISMODE_REL;
    g_mouse_device->SetProperty(DIPROP_AXISMODE, &value.diph);
    g_keyboard_device->SetDataFormat(&LSDAT_0075b9c0);
    g_keyboard_device->SetCooperativeLevel(g_game_window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
    set_property(g_keyboard_device, DIPROP_BUFFERSIZE, value, 256);
    GetKeyboardState(g_keyboard);
    SET(g_key_locks.num, g_keyboard[VK_NUMLOCK] & 1)
    SET(g_key_locks.caps, g_keyboard[VK_CAPITAL] & 1)
    SET(g_key_locks.scroll, g_keyboard[VK_SCROLL] & 1)
    if (g_key_locks.active)
        take_input(1);
    return 1;
}

// One of the keyboard's locks put back as it was
#define PUT_BACK(was, key)                                                      \
    if (was && !(g_keyboard[key] & 1) || !was && g_keyboard[key] & 1)           \
        keybd_event(key, 0, 0, 0);

// The devices closed, and the keyboard's locks put back
extern "C" int close_direct_input()
{
    g_mouse_device->Unacquire();
    g_keyboard_device->Unacquire();
    if (g_mouse_device)
        g_mouse_device->Release();
    if (g_keyboard_device)
        g_keyboard_device->Release();
    g_keyboard_device = 0;
    g_mouse_device = 0;
    g_direct_input->Release();
    g_direct_input = 0;
    GetKeyboardState(g_keyboard);
    PUT_BACK(g_key_locks.num, VK_NUMLOCK)
    PUT_BACK(g_key_locks.caps, VK_CAPITAL)
    PUT_BACK(g_key_locks.scroll, VK_SCROLL)
    return 1;
}

static __forceinline BYTE locked(BYTE state, int on)
{
    return on ? state | 1 : state & ~1;
}

// The devices taken, and what's down now read; or let go of
extern "C" int __stdcall take_input(int active)
{
    SET(g_key_locks.active, active)
    if (!g_mouse_device || !g_keyboard_device)
        return 0;
    if (active) {
        g_mouse_device->Acquire();
        g_keyboard_device->Acquire();
        GetKeyboardState(g_keyboard);
        KeyLocks locks;
        SET(locks.num, g_keyboard[VK_NUMLOCK] & 1)
        SET(locks.caps, g_keyboard[VK_CAPITAL] & 1)
        SET(locks.scroll, g_keyboard[VK_SCROLL] & 1)
        g_held_keys.set_size_called(0, -1, 1);
        g_keyboard_device->GetDeviceState(256, g_keyboard);
        DIMOUSESTATE mouse;
        g_mouse_device->GetDeviceState(sizeof mouse, &mouse);
        g_mouse_buttons = 0;
        if (g_mouse_reversed) {
            BYTE left = mouse.rgbButtons[0];
            mouse.rgbButtons[0] = mouse.rgbButtons[1];
            mouse.rgbButtons[1] = left;
        }
        if (mouse.rgbButtons[0] & 0x80)
            g_mouse_buttons |= MK_LBUTTON;
        if (mouse.rgbButtons[1] & 0x80)
            g_mouse_buttons |= MK_RBUTTON;
        if (mouse.rgbButtons[2] & 0x80)
            g_mouse_buttons |= MK_MBUTTON;
        if ((g_keyboard[DIK_LSHIFT] | g_keyboard[DIK_RSHIFT]) & 0x80)
            g_mouse_buttons |= MK_SHIFT;
        if ((g_keyboard[DIK_LCONTROL] | g_keyboard[DIK_RCONTROL]) & 0x80)
            g_mouse_buttons |= MK_CONTROL;
        if ((g_keyboard[DIK_LMENU] | g_keyboard[DIK_RMENU]) & 0x80)
            g_mouse_buttons |= 0x20;
        g_keyboard[DIK_NUMLOCK] = locked(g_keyboard[DIK_NUMLOCK], locks.num);
        g_keyboard[DIK_CAPITAL] = locked(g_keyboard[DIK_CAPITAL], locks.caps);
        g_keyboard[DIK_SCROLL] = locked(g_keyboard[DIK_SCROLL], locks.scroll);
    } else {
        g_mouse_device->Unacquire();
        g_keyboard_device->Unacquire();
        g_held_keys.clear();
    }
    return 1;
}

// --- what they tell ------------------------------------------------------------

static __forceinline void tell_button(BYTE now, int bit, int offset)
{
    if (now ? !(g_mouse_buttons & bit) : g_mouse_buttons & bit) {
        DIDEVICEOBJECTDATA event;
        event.dwOfs = offset;
        event.dwData = now;
        event.dwTimeStamp = GetTickCount();
        mouse_button_event(&event);
    }
}

// All that's come since the last time told, in the order it came; then what
// the events have missed, and the keys held. 1 and 2: the devices don't answer
extern "C" int __stdcall tick_input(int)
{
    DWORD mouse_count = 256;
    DWORD key_count = 256;
    if (g_key_locks.active) {
        DIDEVICEOBJECTDATA mouse[256];
        DIDEVICEOBJECTDATA keys[256];
        DIMOUSESTATE buttons;
        BYTE state[256];
        HRESULT result;
        while ((result = g_mouse_device->GetDeviceData(sizeof *mouse, mouse, &mouse_count, 0))
               == DIERR_INPUTLOST)
            take_input(1);
        if (result)
            return 1;
        g_mouse_device->GetDeviceState(sizeof buttons, &buttons);
        if (g_mouse_reversed) {
            for (int i = 0; i < (int)mouse_count; i++) {
                if (mouse[i].dwOfs == DIMOFS_BUTTON0)
                    mouse[i].dwOfs = DIMOFS_BUTTON1;
                else if (mouse[i].dwOfs == DIMOFS_BUTTON1)
                    mouse[i].dwOfs = DIMOFS_BUTTON0;
            }
            BYTE left = buttons.rgbButtons[0];
            buttons.rgbButtons[0] = buttons.rgbButtons[1];
            buttons.rgbButtons[1] = left;
        }
        while ((result = g_keyboard_device->GetDeviceData(sizeof *keys, keys, &key_count, 0))
               == DIERR_INPUTLOST)
            take_input(1);
        if (result)
            return 2;
        g_keyboard_device->GetDeviceState(sizeof state, state);
        int next_mouse = 0;
        int next_key = 0;
        for (;;) {
            if (next_mouse < (int)mouse_count
                && (next_key == (int)key_count
                    || DISEQUENCE_COMPARE(mouse[next_mouse].dwSequence, <, keys[next_key].dwSequence)))
                mouse_button_event(&mouse[next_mouse++]);
            else if (next_key < (int)key_count)
                keyboard_event(&keys[next_key++]);
            else
                break;
        }
        int i;
        for (i = 0; i < 256; i++)
            if ((state[i] ^ g_keyboard[i]) & 0x80) {
                DIDEVICEOBJECTDATA event;
                event.dwOfs = i;
                event.dwData = state[i];
                event.dwTimeStamp = GetTickCount();
                event.dwSequence = (DWORD)-1;
                keyboard_event(&event);
            }
        tell_button(buttons.rgbButtons[0], MK_LBUTTON, DIMOFS_BUTTON0);
        tell_button(buttons.rgbButtons[1], MK_RBUTTON, DIMOFS_BUTTON1);
        tell_button(buttons.rgbButtons[2], MK_MBUTTON, DIMOFS_BUTTON2);
        int now = GetTickCount();
        for (i = g_held_keys.count - 1; i >= 0; i--) {
            int late = now - g_held_keys.elements[i].repeat_time_or_wheel;
            if (late >= 0) {
                if (!(state[g_held_keys.elements[i].key_or_x & 0xff] & 0x80)) {
                    g_held_keys.remove_at(i);
                } else {
                    int times = late / 150;
                    for (int count = 0; count < times; count++)
                        mouse_message(WM_KEYDOWN, &g_held_keys.elements[i], g_mouse_buttons | 0x80);
                    g_held_keys.elements[i].repeat_time_or_wheel += times * 150;
                }
            }
        }
        SetCursorPos(g_mouse_position.x / 8, g_mouse_position.y / 8);
    }
    return 0;
}

// Whether the mouse has hardly moved since
static __forceinline int is_near(const MousePosition &from, int least, int turned)
{
    return magnitude(g_mouse_position.x - from.x) < least
        && magnitude(g_mouse_position.y - from.y) < least
        && magnitude(g_mouse_position.wheel - from.wheel) < turned;
}

// The mouse moved, or a button's pressed or let go of: a click if it's let go
// of soon and where it was pressed, two in one place a double click
// How far the mouse moved, by its speed: in this order, which the last bit shows
static __forceinline int by_speed(DWORD moved)
{
    double far_by = (int)moved;
    far_by *= g_wheel_zoom_speed;
    far_by *= g_mouse_scale;
    return (int)far_by;
}

// One change that DirectInput tells of the mouse: moved, which is only kept, or the wheel turned or
// a button pressed or released, which is told on
extern "C" void __stdcall mouse_button_event(const DIDEVICEOBJECTDATA *event)
{
    int button;
    switch (event->dwOfs) {
    case DIMOFS_X:
        g_mouse_position.x += by_speed(event->dwData);
        return;
    case DIMOFS_Y:
        g_mouse_position.y += by_speed(event->dwData);
        return;
    case DIMOFS_Z:
        g_mouse_position.wheel += event->dwData;
        button = 3;
        break;
    case DIMOFS_BUTTON0:
        if (event->dwData & 0x80)
            g_mouse_buttons |= MK_LBUTTON;
        else
            g_mouse_buttons &= ~MK_LBUTTON;
        button = 0;
        break;
    case DIMOFS_BUTTON1:
        if (event->dwData & 0x80)
            g_mouse_buttons |= MK_RBUTTON;
        else
            g_mouse_buttons &= ~MK_RBUTTON;
        button = 1;
        break;
    case DIMOFS_BUTTON2:
        if (event->dwData & 0x80)
            g_mouse_buttons |= MK_MBUTTON;
        else
            g_mouse_buttons &= ~MK_MBUTTON;
        button = 2;
        break;
    default:
        return;
    }
    InputMessage told;
    told.key_or_x = g_mouse_position.x / 8;
    told.characters_or_y = g_mouse_position.y / 8;
    told.repeat_time_or_wheel = event->dwData;
    if (button == 3) {
        if (g_wheel_counts)
            mouse_message(0x20a, &told, g_mouse_buttons);
        return;
    }
    if (event->dwData & 0x80) {
        mouse_message(WM_LBUTTONDOWN + button * 3, &told, g_mouse_buttons);
        g_pressed_times[button] = event->dwTimeStamp;
        g_pressed_positions[button] = g_mouse_position;
    } else {
        mouse_message(WM_LBUTTONUP + button * 3, &told, g_mouse_buttons);
        if (event->dwTimeStamp - g_pressed_times[button] <= 200
            && is_near(g_pressed_positions[button], 16, 0xfffffff)) {
            mouse_message(0x210 + button, &told, g_mouse_buttons);
            if (event->dwTimeStamp - g_clicked_times[button] <= 400
                && is_near(g_clicked_positions[button], 24, 0xfffffff)) {
                mouse_message(WM_LBUTTONDBLCLK + button * 3, &told, g_mouse_buttons);
                g_clicked_times[button] = 0;
            } else {
                g_clicked_times[button] = event->dwTimeStamp;
                g_clicked_positions[button] = g_mouse_position;
            }
        }
    }
}

// A key pressed or let go of
extern "C" void __stdcall keyboard_event(const DIDEVICEOBJECTDATA *event)
{
    g_keyboard[event->dwOfs] = g_keyboard[event->dwOfs] & 0x7f | (BYTE)event->dwData & 0x80;
    InputMessage told;
    told.key_or_x = event->dwOfs;
    told.characters_or_y = characters_of_key(told.key_or_x, (BYTE)event->dwData, 0);
    told.repeat_time_or_wheel = (g_event_times_are_good ? event->dwTimeStamp : GetTickCount()) + 250;
    if (event->dwOfs == DIK_LSHIFT || event->dwOfs == DIK_RSHIFT) {
        if (event->dwData & 0x80)
            g_mouse_buttons |= MK_SHIFT;
        else
            g_mouse_buttons &= ~MK_SHIFT;
    }
    if (event->dwOfs == DIK_LCONTROL || event->dwOfs == DIK_RCONTROL) {
        if (event->dwData & 0x80)
            g_mouse_buttons |= MK_CONTROL;
        else
            g_mouse_buttons &= ~MK_CONTROL;
    }
    if (event->dwOfs == DIK_LMENU || event->dwOfs == DIK_RMENU) {
        if (event->dwData & 0x80)
            g_mouse_buttons |= 0x20;
        else
            g_mouse_buttons &= ~0x20;
    }
    if (event->dwOfs == DIK_CAPITAL && event->dwData & 0x80)
        g_keyboard[DIK_CAPITAL] ^= 1;
    if (event->dwOfs == DIK_SCROLL && event->dwData & 0x80)
        g_keyboard[DIK_SCROLL] ^= 1;
    if (event->dwOfs == DIK_NUMLOCK && event->dwData & 0x80)
        g_keyboard[DIK_NUMLOCK] ^= 1;
    if (event->dwData & 0x80) {
        mouse_message(WM_KEYDOWN, &told, g_mouse_buttons);
        g_held_keys.remove(told);
        g_held_keys.add(told);
    } else {
        mouse_message(WM_KEYUP, &told, g_mouse_buttons);
        g_held_keys.remove(told);
    }
    if (g_held_keys.count)
        g_mouse_buttons |= 0x40;
    else
        g_mouse_buttons &= ~0x40;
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

// Windows' number for a key, and the characters it gives above it: 0x1000000
// with alt, 0x2000000 for a character of the system's
extern "C" int __stdcall characters_of_key(int key, BYTE pressed, int again)
{
    int result = 0;
    unsigned code = (key & 0x80) << 1 | key & 0x7f;
    unsigned number = 0;
    int i;
    for (i = 0; g_arrow_keys[i].key; i++)
        if (g_arrow_keys[i].key == key) {
            number = g_arrow_keys[i].windows_key;
            goto found;
        }
    if (g_key_locks.pad && g_keyboard[DIK_NUMLOCK] & 1)
        for (i = 0; g_number_pad_keys[i].key; i++)
            if (g_number_pad_keys[i].key == key) {
                number = g_number_pad_keys[i].windows_key;
                goto found;
            }
    number = MapVirtualKeyA(code, 1);
found:
    if (number) {
        BYTE alt = g_keyboard[DIK_LMENU];
        MSG message;
        message.hwnd = g_game_window;
        result = (alt ? 0x1000000 : 0) | number;
        if (alt)
            message.message = pressed ? WM_SYSKEYDOWN : WM_SYSKEYUP;
        else
            message.message = pressed ? WM_KEYDOWN : WM_KEYUP;
        message.wParam = number;
        message.lParam = MAKELONG(1, (WORD)(alt ? KF_ALTDOWN : 0) | (WORD)(pressed ? 0 : KF_UP)
                                         | (WORD)(again || !pressed ? KF_REPEAT : 0) | (WORD)code);
        if (TranslateMessage(&message)) {
            MSG made;
            int shift = 8;
            while (PeekMessageA(&made, 0, 0, 0, PM_NOYIELD)
                   && (made.message == WM_CHAR || made.message == WM_SYSCHAR
                       || made.message == WM_DEADCHAR || made.message == WM_SYSDEADCHAR)) {
                PeekMessageA(&made, 0, 0, 0, PM_NOYIELD | PM_REMOVE);
                if (made.message == WM_CHAR || made.message == WM_SYSCHAR) {
                    result |= (made.wParam & 0xff) << shift++;
                    if (made.message == WM_SYSCHAR)
                        result |= 0x2000000;
                }
            }
        }
    }
    return result;
}

extern "C" int __stdcall is_key_before(const InputMessage *a, InputMessage b)
{
    return (a->key_or_x & 0xff) < (b.key_or_x & 0xff);
}

HeldKeyArrayBase *HeldKeyArrayBase::deleting_destructor(unsigned flags)
{
    set_vftable(this, &HeldKeyArrayBase::vftable);
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}
