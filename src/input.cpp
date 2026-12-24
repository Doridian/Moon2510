// The mouse and the keyboard, read through DirectInput: what's pressed is
// told to the interface as window messages (0x6570d0), a key held down again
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

// Through the game's import table (docs/HOOK.md)
extern "C" __declspec(dllimport) HRESULT WINAPI DirectInputCreateA(HINSTANCE instance, DWORD version,
                                                                   LPDIRECTINPUTA *made, LPUNKNOWN);

extern "C" HINSTANCE g_instance;        // the program
extern "C" HINSTANCE DAT_00759ee0;
extern "C" HWND DAT_00759f34;           // the game's window

// What an event brings: for a key, its number and the characters it gives;
// for the mouse, the place, and what the wheel turned or the button's state
struct LSType_00667b70 {
    int field_0;
    int field_4;
    int field_8;                        // a key held: when it's told again
};

extern "C" int __stdcall FUN_006570d0(unsigned message, const LSType_00667b70 *event, BYTE keys);

// The keys held down, by their numbers (0x18 bytes)
class Class_0073cb60 {
public:
    static const Vftable vftable;

    void FUN_004bd970(int size, int grow, int release);     // MFC's SetSize

    // Where one goes: before the first it isn't after
    __forceinline int place_of(LSType_00667b70 key) const
    {
        int from = 0, to = field_8;
        while (from < to) {
            int middle = (to + from) / 2;
            if (field_14(&field_4[middle], key))
                from = middle + 1;
            else
                to = middle;
        }
        return from;
    }

    __forceinline int find(LSType_00667b70 key) const
    {
        int place = place_of(key);
        if (place < field_8 && !field_14(&key, field_4[place]))
            return place;
        return -1;
    }

    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    __forceinline void remove(LSType_00667b70 key)
    {
        int place = find(key);
        if (place >= 0)
            remove_at(place);
    }

    __forceinline void insert_at(int index, LSType_00667b70 key)
    {
        int size = field_8;
        if (index >= size) {
            FUN_004bd970(index + 1, -1, 1);
        } else {
            FUN_004bd970(size + 1, -1, 1);
            FUN_0071eb10(&field_4[index + 1], &field_4[index], (size - index) * sizeof *field_4);
            memset(&field_4[index], 0, sizeof *field_4);
        }
        field_4[index] = key;
    }

    __forceinline void add(LSType_00667b70 key) { insert_at(place_of(key), key); }

    __forceinline void clear()
    {
        if (field_4) {
            deallocate(field_4);
            field_4 = 0;
        }
        field_c = 0;
        field_8 = 0;
    }

    const Vftable *field_0;
    LSType_00667b70 *field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
    int (__stdcall *field_14)(const LSType_00667b70 *a, LSType_00667b70 b);  // whether a comes first
};

// The vtable it has as it ends
class Class_0073cb70 {
public:
    Class_0073cb70 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    const Vftable *field_0;
    LSType_00667b70 *field_4;           // the elements
};

// Where the mouse is, in eighths of a pixel, and how far the wheel has turned
struct Type_00a3d530 {
    int field_0;
    int field_4;
    int field_8;
};

struct Type_00a3d548 {
    unsigned active : 1;                // the devices are ours
    unsigned num : 1;                   // the three locks, as Windows had them
    unsigned caps : 1;
    unsigned scroll : 1;
    unsigned : 27;
    unsigned pad : 1;                   // the number pad gives numbers
};

struct Type_007717d0 {
    int field_0;                        // a key
    int field_4;                        // and Windows' number for it
};

extern "C" BYTE DAT_00a3d3a0;           // bit 0: the keys held have ended
extern "C" Class_0073cb60 DAT_00a3d3a8;
extern "C" Type_00a3d530 DAT_00a3d3c0[3];   // by button: where it was last clicked
extern "C" DWORD DAT_00a3d3e4[3];           // and when
extern "C" Type_00a3d530 DAT_00a3d3f0[3];   // where it was pressed
extern "C" DWORD DAT_00a3d414[3];           // and when
extern "C" BYTE g_mouse_buttons;        // MK_ bits: the buttons down, shift, control; 0x20
                                        // alt, 0x40 any key, 0x80 told again
extern "C" Type_00a3d530 g_mouse_position;
extern "C" int DAT_00a3d53c;            // the mouse's axes and buttons
extern "C" LPDIRECTINPUTDEVICEA DAT_00a3d540;   // the mouse
extern "C" LPDIRECTINPUTDEVICEA DAT_00a3d544;   // the keyboard
extern "C" Type_00a3d548 DAT_00a3d548;
extern "C" int DAT_007525a8;            // the events' times are to be believed
extern "C" LPDIRECTINPUTA LSDAT_00a60384;
extern "C" int LSDAT_00a601e8;          // the console has the two variables
extern "C" int LSDAT_00a6038c;          // the mouse's buttons are the other way round
extern "C" int LSDAT_00771768;          // the wheel counts
extern "C" const float LSDAT_00771760;
extern "C" const float LSDAT_00771764;
extern "C" const Type_007717d0 LSDAT_00771770[];    // the number pad's keys
extern "C" const Type_007717d0 LSDAT_007717d0[];    // the arrows and what's above them
// DirectInput's own: the two devices and how their states are laid out
extern "C" const GUID DAT_0072b4e8;
extern "C" const GUID DAT_0072b4d8;
extern "C" const DIDATAFORMAT LSDAT_0075b9d8;
extern "C" const DIDATAFORMAT LSDAT_0075b9c0;

extern "C" int init_direct_input();
extern "C" int FUN_0066e960();
extern "C" int __stdcall FUN_0066ea40(int active);
extern "C" void __stdcall FUN_0066ef40(const DIDEVICEOBJECTDATA *event);
extern "C" void __stdcall FUN_0066f240(const DIDEVICEOBJECTDATA *event);
extern "C" int __stdcall FUN_0066f700(int key, BYTE pressed, int again);
extern "C" int __stdcall FUN_0066f8e0(const LSType_00667b70 *a, LSType_00667b70 b);
extern "C" void FUN_0066e470();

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

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// --- its statics -------------------------------------------------------------

extern "C" void FUN_0066e430()
{
    DAT_00a3d3a8.field_4 = 0;
    DAT_00a3d3a8.field_10 = 0;
    DAT_00a3d3a8.field_c = 0;
    DAT_00a3d3a8.field_8 = 0;
    DAT_00a3d3a8.field_14 = FUN_0066f8e0;
    set_vftable(&DAT_00a3d3a8, &Class_0073cb60::vftable);
    atexit(FUN_0066e470);
}

extern "C" void FUN_0066e470()
{
    if (!(DAT_00a3d3a0 & 1)) {
        DAT_00a3d3a0 |= 1;
        set_vftable(&DAT_00a3d3a8, &Class_0073cb70::vftable);
        if (DAT_00a3d3a8.field_4) {
            deallocate(DAT_00a3d3a8.field_4);
            DAT_00a3d3a8.field_4 = 0;
        }
        set_vftable(&DAT_00a3d3a8, &ArrayRoot::vftable);
    }
}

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

// The input, made with the program's other parts (0x409920): nothing of its own
class Type_0066e4c0 {
public:
    Type_0066e4c0 *FUN_0066e4c0();
};

Type_0066e4c0 *Type_0066e4c0::FUN_0066e4c0()
{
    init_direct_input();
    return this;
}

extern "C" void FUN_0066e4d0()
{
    FUN_0066e960();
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
    Type_005f4bf0 settings(ResourceText(0x1f37).chars());
    if (DirectInputCreateA(DAT_00759ee0, 0x700, &LSDAT_00a60384, 0) < 0) {
        if (DirectInputCreateA(DAT_00759ee0, 0x300, &LSDAT_00a60384, 0) < 0)
            return 0;
        DAT_007525a8 = 0;
    }
    int pad = settings.read_or(ResourceText(0x1f39).chars(), 1);
    SET(DAT_00a3d548.pad, pad)
    if (LSDAT_00a60384->CreateDevice(DAT_0072b4e8, &DAT_00a3d540, 0) < 0)
        return 0;
    if (LSDAT_00a60384->CreateDevice(DAT_0072b4d8, &DAT_00a3d544, 0) < 0) {
        DAT_00a3d540->Release();
        DAT_00a3d540 = 0;
        return 0;
    }
    DIPROPDWORD value;
    DAT_00a3d540->SetDataFormat(&LSDAT_0075b9d8);
    DAT_00a3d540->SetCooperativeLevel(DAT_00759f34, DISCL_EXCLUSIVE | DISCL_FOREGROUND);
    DIDEVCAPS has;
    if (DAT_007525a8) {
        has.dwSize = sizeof has;
        DAT_00a3d540->GetCapabilities(&has);
    } else {
        DIDEVCAPS_DX3 old;
        old.dwSize = sizeof old;
        DAT_00a3d540->GetCapabilities((DIDEVCAPS *)&old);
        has.dwButtons = old.dwButtons;
        has.dwAxes = old.dwAxes;
    }
    DAT_00a3d53c = (has.dwAxes & 3) << 2 | has.dwButtons & 3;
    set_property(DAT_00a3d540, DIPROP_BUFFERSIZE, value, 256);
    value.dwData = DIPROPAXISMODE_REL;
    DAT_00a3d540->SetProperty(DIPROP_AXISMODE, &value.diph);
    DAT_00a3d544->SetDataFormat(&LSDAT_0075b9c0);
    DAT_00a3d544->SetCooperativeLevel(DAT_00759f34, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND);
    set_property(DAT_00a3d544, DIPROP_BUFFERSIZE, value, 256);
    GetKeyboardState(g_keyboard);
    SET(DAT_00a3d548.num, g_keyboard[VK_NUMLOCK] & 1)
    SET(DAT_00a3d548.caps, g_keyboard[VK_CAPITAL] & 1)
    SET(DAT_00a3d548.scroll, g_keyboard[VK_SCROLL] & 1)
    if (DAT_00a3d548.active)
        FUN_0066ea40(1);
    return 1;
}

// One of the keyboard's locks put back as it was
#define PUT_BACK(was, key)                                                      \
    if (was && !(g_keyboard[key] & 1) || !was && g_keyboard[key] & 1)           \
        keybd_event(key, 0, 0, 0);

// The devices closed, and the keyboard's locks put back
extern "C" int FUN_0066e960()
{
    DAT_00a3d540->Unacquire();
    DAT_00a3d544->Unacquire();
    if (DAT_00a3d540)
        DAT_00a3d540->Release();
    if (DAT_00a3d544)
        DAT_00a3d544->Release();
    DAT_00a3d544 = 0;
    DAT_00a3d540 = 0;
    LSDAT_00a60384->Release();
    LSDAT_00a60384 = 0;
    GetKeyboardState(g_keyboard);
    PUT_BACK(DAT_00a3d548.num, VK_NUMLOCK)
    PUT_BACK(DAT_00a3d548.caps, VK_CAPITAL)
    PUT_BACK(DAT_00a3d548.scroll, VK_SCROLL)
    return 1;
}

static __forceinline BYTE locked(BYTE state, int on)
{
    return on ? state | 1 : state & ~1;
}

// The devices taken, and what's down now read; or let go of
extern "C" int __stdcall FUN_0066ea40(int active)
{
    SET(DAT_00a3d548.active, active)
    if (!DAT_00a3d540 || !DAT_00a3d544)
        return 0;
    if (active) {
        DAT_00a3d540->Acquire();
        DAT_00a3d544->Acquire();
        GetKeyboardState(g_keyboard);
        Type_00a3d548 locks;
        SET(locks.num, g_keyboard[VK_NUMLOCK] & 1)
        SET(locks.caps, g_keyboard[VK_CAPITAL] & 1)
        SET(locks.scroll, g_keyboard[VK_SCROLL] & 1)
        DAT_00a3d3a8.FUN_004bd970(0, -1, 1);
        DAT_00a3d544->GetDeviceState(256, g_keyboard);
        DIMOUSESTATE mouse;
        DAT_00a3d540->GetDeviceState(sizeof mouse, &mouse);
        g_mouse_buttons = 0;
        if (LSDAT_00a6038c) {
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
        DAT_00a3d540->Unacquire();
        DAT_00a3d544->Unacquire();
        DAT_00a3d3a8.clear();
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
        FUN_0066ef40(&event);
    }
}

// All that's come since the last time told, in the order it came; then what
// the events have missed, and the keys held. 1 and 2: the devices don't answer
extern "C" int __stdcall FUN_0066ec40(int)
{
    DWORD mouse_count = 256;
    DWORD key_count = 256;
    if (DAT_00a3d548.active) {
        DIDEVICEOBJECTDATA mouse[256];
        DIDEVICEOBJECTDATA keys[256];
        DIMOUSESTATE buttons;
        BYTE state[256];
        HRESULT result;
        while ((result = DAT_00a3d540->GetDeviceData(sizeof *mouse, mouse, &mouse_count, 0))
               == DIERR_INPUTLOST)
            FUN_0066ea40(1);
        if (result)
            return 1;
        DAT_00a3d540->GetDeviceState(sizeof buttons, &buttons);
        if (LSDAT_00a6038c) {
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
        while ((result = DAT_00a3d544->GetDeviceData(sizeof *keys, keys, &key_count, 0))
               == DIERR_INPUTLOST)
            FUN_0066ea40(1);
        if (result)
            return 2;
        DAT_00a3d544->GetDeviceState(sizeof state, state);
        int next_mouse = 0;
        int next_key = 0;
        for (;;) {
            if (next_mouse < (int)mouse_count
                && (next_key == (int)key_count
                    || DISEQUENCE_COMPARE(mouse[next_mouse].dwSequence, <, keys[next_key].dwSequence)))
                FUN_0066ef40(&mouse[next_mouse++]);
            else if (next_key < (int)key_count)
                FUN_0066f240(&keys[next_key++]);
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
                FUN_0066f240(&event);
            }
        tell_button(buttons.rgbButtons[0], MK_LBUTTON, DIMOFS_BUTTON0);
        tell_button(buttons.rgbButtons[1], MK_RBUTTON, DIMOFS_BUTTON1);
        tell_button(buttons.rgbButtons[2], MK_MBUTTON, DIMOFS_BUTTON2);
        int now = GetTickCount();
        for (i = DAT_00a3d3a8.field_8 - 1; i >= 0; i--) {
            int late = now - DAT_00a3d3a8.field_4[i].field_8;
            if (late >= 0) {
                if (!(state[DAT_00a3d3a8.field_4[i].field_0 & 0xff] & 0x80)) {
                    DAT_00a3d3a8.remove_at(i);
                } else {
                    int times = late / 150;
                    for (int count = 0; count < times; count++)
                        FUN_006570d0(WM_KEYDOWN, &DAT_00a3d3a8.field_4[i], g_mouse_buttons | 0x80);
                    DAT_00a3d3a8.field_4[i].field_8 += times * 150;
                }
            }
        }
        SetCursorPos(g_mouse_position.field_0 / 8, g_mouse_position.field_4 / 8);
    }
    return 0;
}

// Whether the mouse has hardly moved since
static __forceinline int is_near(const Type_00a3d530 &from, int least, int turned)
{
    return magnitude(g_mouse_position.field_0 - from.field_0) < least
        && magnitude(g_mouse_position.field_4 - from.field_4) < least
        && magnitude(g_mouse_position.field_8 - from.field_8) < turned;
}

// The mouse moved, or a button's pressed or let go of: a click if it's let go
// of soon and where it was pressed, two in one place a double click
// How far the mouse moved, by its speed: in this order, which the last bit shows
static __forceinline int by_speed(DWORD moved)
{
    double far_by = (int)moved;
    far_by *= LSDAT_00771764;
    far_by *= LSDAT_00771760;
    return (int)far_by;
}

extern "C" void __stdcall FUN_0066ef40(const DIDEVICEOBJECTDATA *event)
{
    int button;
    switch (event->dwOfs) {
    case DIMOFS_X:
        g_mouse_position.field_0 += by_speed(event->dwData);
        return;
    case DIMOFS_Y:
        g_mouse_position.field_4 += by_speed(event->dwData);
        return;
    case DIMOFS_Z:
        g_mouse_position.field_8 += event->dwData;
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
    LSType_00667b70 told;
    told.field_0 = g_mouse_position.field_0 / 8;
    told.field_4 = g_mouse_position.field_4 / 8;
    told.field_8 = event->dwData;
    if (button == 3) {
        if (LSDAT_00771768)
            FUN_006570d0(0x20a, &told, g_mouse_buttons);
        return;
    }
    if (event->dwData & 0x80) {
        FUN_006570d0(WM_LBUTTONDOWN + button * 3, &told, g_mouse_buttons);
        DAT_00a3d414[button] = event->dwTimeStamp;
        DAT_00a3d3f0[button] = g_mouse_position;
    } else {
        FUN_006570d0(WM_LBUTTONUP + button * 3, &told, g_mouse_buttons);
        if (event->dwTimeStamp - DAT_00a3d414[button] <= 200
            && is_near(DAT_00a3d3f0[button], 16, 0xfffffff)) {
            FUN_006570d0(0x210 + button, &told, g_mouse_buttons);
            if (event->dwTimeStamp - DAT_00a3d3e4[button] <= 400
                && is_near(DAT_00a3d3c0[button], 24, 0xfffffff)) {
                FUN_006570d0(WM_LBUTTONDBLCLK + button * 3, &told, g_mouse_buttons);
                DAT_00a3d3e4[button] = 0;
            } else {
                DAT_00a3d3e4[button] = event->dwTimeStamp;
                DAT_00a3d3c0[button] = g_mouse_position;
            }
        }
    }
}

// A key pressed or let go of
extern "C" void __stdcall FUN_0066f240(const DIDEVICEOBJECTDATA *event)
{
    g_keyboard[event->dwOfs] = g_keyboard[event->dwOfs] & 0x7f | (BYTE)event->dwData & 0x80;
    LSType_00667b70 told;
    told.field_0 = event->dwOfs;
    told.field_4 = FUN_0066f700(told.field_0, (BYTE)event->dwData, 0);
    told.field_8 = (DAT_007525a8 ? event->dwTimeStamp : GetTickCount()) + 250;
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
        FUN_006570d0(WM_KEYDOWN, &told, g_mouse_buttons);
        DAT_00a3d3a8.remove(told);
        DAT_00a3d3a8.add(told);
    } else {
        FUN_006570d0(WM_KEYUP, &told, g_mouse_buttons);
        DAT_00a3d3a8.remove(told);
    }
    if (DAT_00a3d3a8.field_8)
        g_mouse_buttons |= 0x40;
    else
        g_mouse_buttons &= ~0x40;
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

// Windows' number for a key, and the characters it gives above it: 0x1000000
// with alt, 0x2000000 for a character of the system's
extern "C" int __stdcall FUN_0066f700(int key, BYTE pressed, int again)
{
    int result = 0;
    unsigned code = (key & 0x80) << 1 | key & 0x7f;
    unsigned number = 0;
    int i;
    for (i = 0; LSDAT_007717d0[i].field_0; i++)
        if (LSDAT_007717d0[i].field_0 == key) {
            number = LSDAT_007717d0[i].field_4;
            goto found;
        }
    if (DAT_00a3d548.pad && g_keyboard[DIK_NUMLOCK] & 1)
        for (i = 0; LSDAT_00771770[i].field_0; i++)
            if (LSDAT_00771770[i].field_0 == key) {
                number = LSDAT_00771770[i].field_4;
                goto found;
            }
    number = MapVirtualKeyA(code, 1);
found:
    if (number) {
        BYTE alt = g_keyboard[DIK_LMENU];
        MSG message;
        message.hwnd = DAT_00759f34;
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

extern "C" int __stdcall FUN_0066f8e0(const LSType_00667b70 *a, LSType_00667b70 b)
{
    return (a->field_0 & 0xff) < (b.field_0 & 0xff);
}

Class_0073cb70 *Class_0073cb70::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_0073cb70::vftable);
    if (field_4) {
        deallocate(field_4);
        field_4 = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}
