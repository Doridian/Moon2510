// WinMain and what's beside it: the main window, the loop that draws the
// frames, and the thread that runs the game's ticks.
#include <windows.h>
#include <objbase.h>
#include <stdio.h>
#include "globals.h"
#include "string.h"
#include "index.h"
#include "settings.h"
#include "renderer.h"
#include "terrain.h"
#include "mesh.h"
#include "state.h"
#include "levels.h"
#include "console.h"
#include "messages.h"
#include "screen.h"

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM a, LPARAM b);

extern "C" HINSTANCE DAT_00759ee0;
extern "C" const char *DAT_00740f14;    // the window's class
extern "C" const char LSDAT_0075ed48[]; // its title
extern "C" int DAT_00759f4c;            // where the window is
extern "C" int DAT_00759f50;

extern "C" Type_004639c0 DAT_00759f28;  // held by the ticks or a frame
extern "C" Type_004639c0 DAT_00759f00;  // set: the ticks' thread is to end
extern "C" HANDLE DAT_00759f08;         // the ticks' thread
extern "C" unsigned DAT_00759f0c;
extern "C" int DAT_00759f20;            // the ticks start from now
extern "C" int g_frame_count;           // the frames
extern "C" int DAT_00759f30;            // and the ticks there have been
extern "C" volatile __int64 DAT_00759ee8;       // the longest between two frames, or 0
extern "C" volatile __int64 DAT_00759ef0;       // the shortest
extern "C" volatile __int64 DAT_00759ef8;       // when the last frame started
extern "C" volatile __int64 DAT_00759f10;       // between two ticks
extern "C" volatile __int64 DAT_00759f18;       // when the next is
extern "C" unsigned g_turn_flags;

// The C runtime's _beginthreadex
extern "C" unsigned long __cdecl FUN_0071e60a(void *security, unsigned stack,
                                              unsigned (__stdcall *start)(void *), void *argument,
                                              unsigned flags, unsigned *id);

extern "C" int FUN_006f3070();          // the clock's rate measured
extern "C" __int64 game_clock();        // the clock
extern "C" void __stdcall LS_0066be60(HWND window);

// The game's window's class
extern "C" int RegisterWindowClass()
{
    WNDCLASSA made;
    made.style = 0;
    made.lpfnWndProc = WindowProc;
    made.cbClsExtra = 0;
    made.cbWndExtra = 0;
    made.hInstance = DAT_00759ee0;
    made.hIcon = LoadIconA(0, (LPCSTR)IDI_WINLOGO);
    made.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW);
    made.hbrBackground = CreateSolidBrush(0);
    made.lpszMenuName = 0;
    made.lpszClassName = DAT_00740f14;
    return RegisterClassA(&made) != 0;
}

// The game's window, and what its two threads tell each other by
extern "C" HWND __stdcall CreateMainWindow(int width, int height)
{
    WideText title;
    title.init();
    look_up_text(&title, LSDAT_0075ed48);
    {
        ByteText bytes;
        title.to_bytes(&bytes);
        ByteText held;
        held.copy(&bytes);
        g_hMainWindow = CreateWindowExA(0, DAT_00740f14, held.chars(),
                                        WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_CAPTION, 5, 5, width,
                                        height, 0, 0, DAT_00759ee0, 0);
        held.release();
        bytes.release();
    }
    LS_0066be60(g_hMainWindow);
    DAT_00759f28.field_0 = CreateSemaphoreA(0, 1, 1, 0);
    DAT_00759f00.field_0 = CreateEventA(0, TRUE, TRUE, 0);
    DAT_00759f24.field_0 = CreateEventA(0, TRUE, TRUE, 0);
    HWND window = g_hMainWindow;
    title.release();
    return window;
}

// The window back in its place, with a frame
extern "C" int FUN_0040a810()
{
    SetWindowLongA(g_hMainWindow, GWL_STYLE,
                   GetWindowLongA(g_hMainWindow, GWL_STYLE) | WS_CAPTION);
    ShowWindow(g_hMainWindow, SW_SHOWNORMAL);
    SetWindowPos(g_hMainWindow, 0, 5, 5, 640, GetSystemMetrics(SM_CYCAPTION) + 480, 0);
    ShowWindow(g_hMainWindow, SW_SHOWNORMAL);
    return 1;
}

// The window that large inside
extern "C" int __stdcall FUN_0040a880(int width, int height)
{
    RECT rect = {0, 0, width, height};
    AdjustWindowRect(&rect, GetWindowLongA(g_hMainWindow, GWL_STYLE), FALSE);
    if (rect.left < 0)
        rect.right -= rect.left;
    if (rect.top < 0)
        rect.bottom -= rect.top;
    rect.left = DAT_00759f4c;
    rect.top = DAT_00759f50;
    MoveWindow(g_hMainWindow, rect.left, rect.top, rect.right, rect.bottom, TRUE);
    return 1;
}

// The window over the whole screen
extern "C" int FUN_0040a910()
{
    SetWindowLongA(g_hMainWindow, GWL_STYLE,
                   GetWindowLongA(g_hMainWindow, GWL_STYLE) & ~WS_CAPTION);
    ShowWindow(g_hMainWindow, SW_SHOWMAXIMIZED);
    return 1;
}

// __stdcall: the original returns with ret 4
extern "C" void __stdcall FUN_0040a950(int show)
{
    ShowWindow(g_hMainWindow, show);
    UpdateWindow(g_hMainWindow);
    SetForegroundWindow(g_hMainWindow);
}

// --- the frames and the ticks -----------------------------------------------

extern "C" void __stdcall FUN_00657ec0(int ticks);      // the interface
extern "C" void FUN_005f9de0();                         // the camera, for a frame
extern "C" void __stdcall draw_screen(int a);            // the screen drawn
extern "C" int __stdcall FUN_00674190(int a);           // the sounds
extern "C" int __stdcall FUN_00469610(unsigned bits);   // the game's tick
extern "C" int __stdcall FUN_00699a20(int a);           // the network's
extern "C" void LS_00604e50();                          // the camera's
extern "C" void __stdcall FUN_0069edd0(__int64 interval);

static __forceinline int is_set(const Type_004639c0 &event)
{
    return WaitForSingleObject(event.field_0, 0) == WAIT_OBJECT_0;
}

static __forceinline int clock_rate()
{
    if (!DAT_00a66d74)
        FUN_006f3070();
    return DAT_00a66d74;
}

// The ticks' thread ended, unless it's the one that asks
static __forceinline int end_ticks()
{
    if (is_set(DAT_00759f00))
        return 0;
    SetEvent(DAT_00759f00.field_0);
    if (DAT_00759f0c != GetCurrentThreadId() && DAT_00759f08)
        WaitForSingleObject(DAT_00759f08, INFINITE);
    return 1;
}

#ifdef PORT
void moon_random_frame();               // port/runtime/: a frame starts,
int moon_draw_between(int left);        // and more of them before the next
void moon_show_later(bool later);       // port/platform/: what's drawn is shown
void moon_show();                       // only by this
void moon_tell_given_up();              // a save that failed
#endif

// The frames drawn until the window's quit: not faster than the shortest
// time between two, and with none between two ticks if only the ticks are
// to be drawn
extern "C" void FUN_0040a980()
{
    MSG msg;
    msg.message = WM_PAINT;
    for (;;) {
        while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT)
                break;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (msg.message == WM_QUIT)
            break;
        WaitForSingleObject(DAT_00759f28.field_0, INFINITE);
        DAT_00759ef8 = game_clock();
        FUN_00657ec0(0);
#ifdef PORT
        moon_tell_given_up();
#endif
        FUN_005f9de0();
#ifdef PORT
        moon_random_frame();
        moon_show_later(true);
#endif
        draw_screen(0);
        if (is_set(DAT_00759f00) || !is_set(DAT_00759f24))
            FUN_00674190(0);
        __int64 next = DAT_00759f18;
        g_frame_count++;
        ReleaseSemaphore(DAT_00759f28.field_0, 1, 0);
#ifdef PORT
        moon_show();
#endif
        int rate = clock_rate();
        int left = (int)(DAT_00759ef0 - game_clock() + DAT_00759ef8) / rate;
#ifdef PORT
        left = moon_draw_between(left);
#endif
        Sleep(left > 0 ? left : 0);
        if (!DAT_00759ee8 && next == DAT_00759f18) {
            do
                Sleep(0);
            while (next == DAT_00759f18);
        }
    }
    end_ticks();
}

// How long until the next tick, in milliseconds
static __forceinline int until_tick()
{
    unsigned rate = clock_rate();
    return (int)((DAT_00759f18 - game_clock()) / rate);
}

// The ticks' thread: as many as the clock asks for, though never so many
// that a frame has to wait longer than the longest time between two
extern "C" unsigned __stdcall FUN_0040ab40(void *)
{
    HANDLE on[2] = {DAT_00759f24.field_0, DAT_00759f00.field_0};
    HANDLE turn[2] = {DAT_00759f28.field_0, DAT_00759f00.field_0};
    CoInitialize(0);
    DAT_00759f18 = game_clock();
    DAT_00759f10 = (unsigned)clock_rate() * 1000 / g_ticks_a_second;
    DAT_00759f20 = 1;
    FUN_0069edd0(DAT_00759f10);
    while (WaitForMultipleObjects(2, on, FALSE, INFINITE) == WAIT_OBJECT_0) {
        if (WaitForMultipleObjects(2, turn, FALSE, INFINITE) != WAIT_OBJECT_0
            || is_set(DAT_00759f00))
            break;
        __int64 frame;
        for (;;) {
            if (DAT_00759f20 || g_game_state != 2) {
                DAT_00759f18 = game_clock();
                DAT_00759f20 = 0;
            }
            g_console.FUN_006f2600(-1);
            FUN_00699a20(0);
            FUN_00674190(0);
            LS_00604e50();
            FUN_00469610(0);
            DAT_00759f18 += DAT_00759f10;
            DAT_00759f30++;
            int left = until_tick();
            frame = DAT_00759ef8;
            if (left >= 0)
                break;
            if ((unsigned __int64)(DAT_00759ee8 + frame) < (unsigned __int64)game_clock()
                || !DAT_00759ee8 || is_set(DAT_00759f00) || !is_set(DAT_00759f24))
                break;
        }
        if (is_set(DAT_00759f00))
            break;
        ReleaseSemaphore(DAT_00759f28.field_0, 1, 0);
        int left = until_tick();
        if (left > 0 && !DAT_00759f20)
            WaitForSingleObject(DAT_00759f00.field_0, left);
        else if (is_set(DAT_00759f24))
            Sleep(0);
        if (!DAT_00759ee8 && frame == DAT_00759ef8) {
            do
                Sleep(0);
            while (frame == DAT_00759ef8);
        }
    }
    CoUninitialize();
    return 0;
}

// The ticks' thread stopped (0), or started: whether it wasn't already
extern "C" int __stdcall FUN_0040af20(int run)
{
    int stopped = is_set(DAT_00759f00);
    if (run) {
        if (stopped) {
            ResetEvent(DAT_00759f00.field_0);
            DAT_00759f08 = (HANDLE)FUN_0071e60a(0, 0, FUN_0040ab40, 0, 0, &DAT_00759f0c);
            return 1;
        }
    } else if (!stopped) {
        SetEvent(DAT_00759f00.field_0);
        if (DAT_00759f0c != GetCurrentThreadId() && DAT_00759f08)
            WaitForSingleObject(DAT_00759f08, INFINITE);
        return 1;
    }
    return 0;
}

// The game stopped, or on again: whether it wasn't already
extern "C" int __stdcall FUN_0040afc0(int pause)
{
    if (!pause) {
        if (!is_set(DAT_00759f24)) {
            SetEvent(DAT_00759f24.field_0);
            DAT_00759f20 = 1;
            return 1;
        }
    } else if (is_set(DAT_00759f24)) {
        ResetEvent(DAT_00759f24.field_0);
        DAT_00759f20 = 1;
        return 1;
    }
    return 0;
}

// Dispatches every message waiting, and returns.
extern "C" void FUN_0040b060()
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

// --- WinMain ----------------------------------------------------------------

extern "C" WideText *__stdcall FUN_00695bd0(WideText *out);                 // the player's name
                                        // on the network
extern "C" int __stdcall load_profile(const WCHAR *name, int kind);     // a player's file read,
extern "C" int __stdcall create_profile(const WCHAR *name, int kind);   // and made

// Calls one with a string's text in UTF-16
static __forceinline int with_wide(int (__stdcall *function)(const WCHAR *, int),
                                   const ByteText &name, int kind)
{
    WideText wide;
    name.to_wide(&wide);
    WideText held;
    held.copy(&wide);
    int result = function(held.chars(), kind);
    held.release();
    wide.release();
    return result;
}

// A game started by the network's lobby: its player's file read, or made
extern "C" int FUN_0040ae50()
{
    ByteText name;
    name.init();
    if (!(g_turn_flags & 0x400000)) {
        name.release();
        return 0;
    }
    {
        WideText wide;
        ByteText bytes;
        FUN_00695bd0(&wide)->to_bytes(&bytes);
        name.ref(&bytes);
        bytes.destroy();
        wide.release();
    }
    if (!with_wide(load_profile, name, 3)) {
        with_wide(create_profile, name, 3);
        with_wide(load_profile, name, 3);
    }
    name.release();
    return 1;
}

// What WinMain makes on its stack: the network's settings, what is set up
// before a game (src/setup.cpp), the input's devices and the interface's
// pictures
struct Type_0067d410 {
    Type_0067d410 *construct();         // the constructor
    void destruct();                    // the destructor
    BYTE unknown_00[0x24];
};
class Type_00463280 {
public:
    Type_00463280 *construct();
    void destruct();
};
struct Type_0066e4c0 {
    Type_0066e4c0 *FUN_0066e4c0();
    void FUN_0066e4d0();
};
struct Type_0064e5f0 {
    Type_0064e5f0 *FUN_0064e5f0();
    void FUN_0064e850();
    Vftable *field_0;
};

// A Direct3D device among the renderer's
struct Type_005c1bf0 {
    BYTE unknown_00[0x10];
    int field_10;                       // whether it's the first monitor's
};
class LSDevice : public Class_0073acdc {
public:
    Type_005c1bf0 *field_20;            // DirectDraw's driver it's on
};

extern "C" void __stdcall FUN_00700ef0(unsigned state);     // Windows' SetThreadExecutionState
extern "C" int __stdcall FUN_005c2860(const char *library); // the JPEG library loaded,
extern "C" void FUN_005c2830();                             // and freed
extern "C" int FUN_005c24c0();                              // a movie: whether they can be shown,
extern "C" int __stdcall FUN_005c25a0(const char *file);    // one shown,
extern "C" int FUN_005c2570();                              // and the window back
extern "C" int FUN_005c14b0();                              // Direct3D started,
extern "C" void FUN_005c1bf0();                             // its devices found,
extern "C" void FUN_005c1540();                             // and its objects let go of
extern "C" void FUN_005e4490();                             // Glide's found
extern "C" void __stdcall FUN_005f4bf0(HWND window);        // and OpenGL's
extern "C" int FUN_00600560();
extern "C" int FUN_005fff70();
extern "C" void FUN_005ffd60();
extern "C" int __stdcall start_renderer(int device, HWND window);   // the renderer started,
extern "C" void __stdcall stop_renderer(int a);                     // and let go of
extern "C" int FUN_005eea20();
extern "C" void FUN_005eeb40();
extern "C" void FUN_005ed700();
extern "C" void FUN_00463370();
extern "C" int __stdcall FUN_006ee3e0();
extern "C" void FUN_0040b520();
extern "C" void FUN_0040b530();
extern "C" int __cdecl FUN_0046a400();
extern "C" void __stdcall FUN_0064f0c0(int width, int height);
extern "C" void FUN_0065cf90();
extern "C" int __stdcall start_sound(unsigned frequency, int type, unsigned hardware,
                                     unsigned software);    // the sound started,
extern "C" void FUN_00672360();                             // and let go of
extern "C" void FUN_005f99d0();
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *scheme, int keep);
extern "C" ByteText *next_movie();                          // the name of a movie to show, or none
extern "C" void __stdcall set_movie(const char *name);      // set
extern "C" void LS_0066eab0();
extern "C" int FUN_00695d70();
extern "C" void LS_00401030();
extern "C" MapObject *DAT_009dcd10;         // the object the mouse is over

extern "C" const char DAT_00740f08[];   // the JPEG library
extern "C" const char DAT_00740ef0[];   // the registry's keys and values
extern "C" const char DAT_00740ed8[];
extern "C" const char DAT_00740ecc[];
extern "C" const char DAT_00740ec0[];
extern "C" const char DAT_00740eac[];
extern "C" const char DAT_00740e98[];
extern "C" const char DAT_00740e90[];
extern "C" const char DAT_00740e84[];
extern "C" const char DAT_00740e70[];   // the movies at the start, by their numbers
extern "C" const char DAT_00740ee0[];   // the console's commands to run at the start
extern "C" const char DAT_00740e6c[];   // a quote,
extern "C" const char DAT_00740e68[];   // and one with a space after it

// The object the mouse is over forgotten
static __forceinline void forget_object()
{
    if (DAT_009dcd10)
        DAT_009dcd10->give_up();
    DAT_009dcd10 = 0;
}

// Whether a renderer's device draws on the first monitor, over the whole
// screen: the movies can then be shown in it
static __forceinline int on_first(Class_0073acdc *device)
{
    if (!device->field_18)
        return 0;
    switch (device->field_c) {
    case 1:
        return !device->field_1c
            || DAT_009dcf98.elements[FUN_005ffd30(device->field_1c)].field_24 & 1;
    case 3:
        return ((LSDevice *)device)->field_20->field_10 != 0;
    }
    return 0;
}

// The settings' program started in place of this one, with this one's path
static __forceinline void run_setup()
{
    char path[0x104];
    char program[0x104];
    GetModuleFileNameA(GetModuleHandleA(0), path, sizeof(path));
    ByteText command;
    command.make(path);
    int end = strlen(path) - 1;
    while (end > 0 && path[end] != '\\')
        end--;
    path[end + 1] = 0;
    LoadStringA(0, 0x2080, program, sizeof(program));
    strcat(path, program);
    STARTUPINFOA start;
    PROCESS_INFORMATION process;
    memset(&start, 0, sizeof(start));
    start.cb = sizeof(start);
    {
        ByteText quote;
        quote.make(DAT_00740e6c);
        ByteText first;
        ByteText second;
        ByteText third;
        ByteText fourth;
        FUN_006ff6a0(&first, &quote, path);
        FUN_006ff6a0(&second, &first, DAT_00740e68);
        join_strings(&third, &second, &command);
        command.ref(FUN_006ff6a0(&fourth, &third, DAT_00740e6c));
        fourth.destroy();
        third.destroy();
        second.destroy();
        first.destroy();
        quote.release();
    }
    CreateProcessA(0, (char *)command.chars(), 0, 0, FALSE, 0, 0, 0, &start, &process);
    command.destroy();
}

extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show)
{
    SetErrorMode(SEM_FAILCRITICALERRORS);
    LS_00401030();
    FUN_00700ef0(0x80000003);
    DAT_00759ee0 = instance;
    CoInitialize(0);
    Type_0067d410 network;
    network.construct();
    FUN_005c2860(DAT_00740f08);
    FUN_00463370();
    g_console.FUN_006f1ed0((void (__stdcall *)(const WCHAR *))show_message, 0);
    FUN_006ee3e0();
    FUN_005eea20();
    RegisterWindowClass();
    FUN_005ffd60();
    Type_00463280 setup;
    setup.construct();
    int intro = 1;
    int again;                          // -1: none could be started
    do {
        ShowCursor(FALSE);
        ShowCursor(FALSE);
        FUN_0040b520();
        FUN_0046a400();
        if (g_hMainWindow)
            DestroyWindow(g_hMainWindow);
        CreateMainWindow(640, 480);
        FUN_0040a950(show);
        FUN_00619000();
        {
            Type_005f4bf0 graphics(DAT_00740ef0);
            switch (FUN_00600560()) {
            case 1:
                FUN_005f4bf0(g_hMainWindow);
                break;
            case 2:
                FUN_005e4490();
                break;
            case 3:
                FUN_005c14b0();
                FUN_005c1bf0();
                FUN_005c1540();
                break;
            }
            int device = FUN_005fff70();
            if (device == -1) {
                run_setup();
                again = -1;
                break;
            }
            Class_0073acdc *drawn = device < DAT_009dcfd0.count
                ? (Class_0073acdc *)DAT_009dcfd0.elements[device] : 0;
            int first = on_first(drawn);
            if (!first)
                FUN_0040a810();
            {
                Type_005f4bf0 sound(DAT_00740ed8);
                int frequency = sound.read_or(DAT_00740ecc, 22050);
                int type = sound.read_or(DAT_00740ec0, 1);
                int hardware = sound.read_or(DAT_00740eac, 16);
                int software = sound.read_or(DAT_00740e98, 16);
                {
                    Type_005f4bf0 settings(DAT_00740e90);
                    if (settings.read_or(DAT_00740e84, 1) && intro && !(g_turn_flags & 0x400000)) {
                        FUN_0040a910();
                        if (FUN_005c24c0()) {
                            for (int i = 0; i < 8; i++) {
                                char name[0x104];
                                sprintf(name, DAT_00740e70, i);
                                ByteText path;
                                FUN_005c25a0(find_file_path(&path, name)->chars());
                                path.destroy();
                            }
                            FUN_005c2570();
                            if (!first)
                                FUN_005c1540();
                        }
                        intro = 0;
                    }
                    int width = 0;
                    int height = 0;
                    if (device < DAT_009dcfd0.count) {
                        Class_0073ac88 *mode =
                            ((Class_0073acdc *)DAT_009dcfd0.elements[device])->field_14;
                        if (mode) {
                            width = mode->field_c;
                            height = mode->field_10;
                        }
                    }
                    FUN_0064f0c0(width, height);
                    FUN_0065cf90();
                    if (start_renderer(device, g_hMainWindow)) {
                        FUN_0040b530();
                        if (type)
                            start_sound(frequency, type - 1, hardware, software);
                        g_drawn_left = -1;
                        g_drawn_right = -2;
                        g_drawn_top = -1;
                        g_drawn_bottom = -2;
                        FUN_005f99d0();
                        FUN_0040b060();
                        g_console.run_line(DAT_00740ee0);
                        Type_0066e4c0 input;
                        input.FUN_0066e4c0();
                        FUN_0040ae50();
                        Type_0064e5f0 pictures;
                        pictures.FUN_0064e5f0();
                        FUN_0064edb0((int)DAT_009dcfc8, (int)DAT_009dcfc4, 0, 0);
                        FUN_0040a980();
                        pictures.FUN_0064e850();
                        input.FUN_0066e4d0();
                    } else {
                        FUN_0040b530();
                    }
                }
                FUN_006193b0();
                if (type)
                    FUN_00672360();
                stop_renderer(!first);
                // A movie to be shown in the game's place, which then starts
                // again
                again = 0;
                const ByteText::Buffer *movie = next_movie()->buffer;
                if (movie && movie->length && FUN_005c24c0()) {
                    if (next_movie()->chars()) {
                        ByteText path;
                        const char *found = find_file_path(&path, next_movie()->chars())->chars();
                        path.destroy();
                        if (found)
                            again = 1;
                    }
                    FUN_0040b520();
                    ByteText path;
                    FUN_005c25a0(find_file_path(&path, next_movie()->chars())->chars());
                    path.destroy();
                    FUN_005c2570();
                    set_movie(g_empty_text);
                    FUN_0040b530();
                }
                if (first)
                    FUN_005c1540();
                ShowCursor(TRUE);
                ShowCursor(TRUE);
            }
        }
        forget_object();
    } while (again);
    if (again < 0) {
        forget_object();
        setup.destruct();
        network.destruct();
        return 0;
    }
    setup.destruct();
    FUN_005eeb40();
    FUN_005f01c0();
    FUN_005ed700();
    LS_0066eab0();
    FUN_005c2830();
    FUN_00695d70();
    network.destruct();
    CoUninitialize();
    return 0;
}

// --- one of them at a time ----------------------------------------------------------------

#ifndef PORT
extern "C" const char LSDAT_0075ed84[]; // the mutex's name
extern "C" HANDLE LSDAT_0077ae20;       // the mutex

extern "C" void LS_0040b840()
{
    CloseHandle(LSDAT_0077ae20);
}

// As the program starts: it ends if another of it is running. The port lets
// more than one run
extern "C" void LS_0040b800()
{
    LSDAT_0077ae20 = CreateMutexA(0, TRUE, LSDAT_0075ed84);
    if (!LSDAT_0077ae20 || GetLastError() == ERROR_ALREADY_EXISTS)
        exit(0);
    atexit(LS_0040b840);
}
#else
extern "C" void LS_0040b800() {}
#endif
