// WinMain and what's beside it. The program starts here: the main window, the
// renderer's devices, the sound, the films before the first game. Then two loops
// run until it ends: run_frames, in the window's thread, draws the frames, and
// run_ticks, in one of its own, runs the game's ticks. g_tick_mutex is held by the
// one that's at it, so a frame never sees half a tick.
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
#include "turnflags.h"

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM a, LPARAM b);

extern "C" HINSTANCE g_program_instance;
extern "C" const char *g_window_class_name;  // the window's class
extern "C" const char g_main_wnd_title_key[]; // its title
extern "C" int DAT_00759f4c;            // where the window is
extern "C" int DAT_00759f50;

extern "C" OwnedHandle g_tick_mutex;    // held by the ticks or a frame
extern "C" OwnedHandle g_tick_thread_end;  // set: the ticks' thread is to end
extern "C" HANDLE g_tick_thread;        // the ticks' thread,
extern "C" unsigned DAT_00759f0c;       // and its id
extern "C" int g_ticks_start_now;       // set: the ticks' time is counted anew from here, so
                                        // none are made up for
extern "C" int g_frame_count;           // how many frames there have been,
extern "C" int DAT_00759f30;            // and how many ticks
// By the clock (game_clock):
extern "C" volatile __int64 g_longest_frame_interval;  // the most between two frames, or 0: then
                                        // each tick has its frame and each frame its tick
extern "C" volatile __int64 g_shortest_frame_interval;  // and the least
extern "C" volatile __int64 g_last_frame_start;
extern "C" volatile __int64 g_tick_length;
extern "C" volatile __int64 g_next_tick_time;
extern "C" unsigned g_turn_flags;       // TURNS_* (src/turnflags.h)

// The C runtime's _beginthreadex
extern "C" unsigned long __cdecl FUN_0071e60a(void *security, unsigned stack,
                                              unsigned (__stdcall *start)(void *), void *argument,
                                              unsigned flags, unsigned *id);

extern "C" int measure_clock_rate();    // sets g_clock_rate, the clock's ticks a millisecond
extern "C" __int64 game_clock();
extern "C" void __stdcall LS_0066be60(HWND window);     // its messages go to the interface too

// The game's window's class
extern "C" int RegisterWindowClass()
{
    WNDCLASSA made;
    made.style = 0;
    made.lpfnWndProc = WindowProc;
    made.cbClsExtra = 0;
    made.cbWndExtra = 0;
    made.hInstance = g_program_instance;
    made.hIcon = LoadIconA(0, (LPCSTR)IDI_WINLOGO);
    made.hCursor = LoadCursorA(0, (LPCSTR)IDC_ARROW);
    made.hbrBackground = CreateSolidBrush(0);
    made.lpszMenuName = 0;
    made.lpszClassName = g_window_class_name;
    return RegisterClassA(&made) != 0;
}

// The game's window, and what its two threads tell each other by
extern "C" HWND __stdcall CreateMainWindow(int width, int height)
{
    WideText title;
    title.init();
    look_up_text(&title, g_main_wnd_title_key);
    {
        ByteText bytes;
        title.to_bytes(&bytes);
        ByteText held;
        held.copy(&bytes);
        g_hMainWindow = CreateWindowExA(0, g_window_class_name, held.chars(),
                                        WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_CAPTION, 5, 5, width,
                                        height, 0, 0, g_program_instance, 0);
        held.release();
        bytes.release();
    }
    LS_0066be60(g_hMainWindow);
    g_tick_mutex.handle = CreateSemaphoreA(0, 1, 1, 0);
    g_tick_thread_end.handle = CreateEventA(0, TRUE, TRUE, 0);
    g_not_paused_event.handle = CreateEventA(0, TRUE, TRUE, 0);
    HWND window = g_hMainWindow;
    title.release();
    return window;
}

// The window back in its place, with a frame
extern "C" int show_in_window()
{
    SetWindowLongA(g_hMainWindow, GWL_STYLE,
                   GetWindowLongA(g_hMainWindow, GWL_STYLE) | WS_CAPTION);
    ShowWindow(g_hMainWindow, SW_SHOWNORMAL);
    SetWindowPos(g_hMainWindow, 0, 5, 5, 640, GetSystemMetrics(SM_CYCAPTION) + 480, 0);
    ShowWindow(g_hMainWindow, SW_SHOWNORMAL);
    return 1;
}

// The window that large inside
extern "C" int __stdcall size_window_called(int width, int height)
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
extern "C" int show_full_screen()
{
    SetWindowLongA(g_hMainWindow, GWL_STYLE,
                   GetWindowLongA(g_hMainWindow, GWL_STYLE) & ~WS_CAPTION);
    ShowWindow(g_hMainWindow, SW_SHOWMAXIMIZED);
    return 1;
}

// The window shown before all others; show is WinMain's
extern "C" void __stdcall FUN_0040a950(int show)
{
    ShowWindow(g_hMainWindow, show);
    UpdateWindow(g_hMainWindow);
    SetForegroundWindow(g_hMainWindow);
}

// --- the frames and the ticks -----------------------------------------------

// What a frame does
extern "C" void __stdcall FUN_00657ec0(int ticks);      // the mouse and the keys move the views,
extern "C" void FUN_005f9de0();                         // pushed cameras move on,
extern "C" void __stdcall draw_screen(int a);           // and the screen is drawn
extern "C" int __stdcall play_frame_sounds(int a);      // the sounds heard: in each tick, or in a
                                                        // frame while there are none
// What a tick does
extern "C" int __stdcall FUN_00699a20(int a);           // the network's turns (src/turns.cpp),
extern "C" void LS_00604e50();                          // cameras on their way,
extern "C" int __stdcall tick_world(unsigned bits);     // and the world
extern "C" void __stdcall set_turn_length(__int64 interval);

static __forceinline int is_set(const OwnedHandle &event)
{
    return WaitForSingleObject(event.handle, 0) == WAIT_OBJECT_0;
}

static __forceinline int clock_rate()
{
    if (!g_clock_rate)
        measure_clock_rate();
    return g_clock_rate;
}

// The ticks' thread told to end, and waited for unless it's the one that asks
static __forceinline int end_ticks()
{
    if (is_set(g_tick_thread_end))
        return 0;
    SetEvent(g_tick_thread_end.handle);
    if (DAT_00759f0c != GetCurrentThreadId() && g_tick_thread)
        WaitForSingleObject(g_tick_thread, INFINITE);
    return 1;
}

#ifdef PORT
void moon_random_frame();               // port/runtime/: a frame starts,
int moon_draw_between(int left);        // and more of them before the next
void moon_show_later(bool later);       // port/platform/: what's drawn is shown
void moon_show();                       // only by this
void moon_tell_given_up();              // a save that failed
void moon_net_frame();                  // port/net/: a network game's connection
#endif

// The frames drawn until the window's quit: not faster than the shortest
// time between two, and with one for each tick if there's no longest time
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
        WaitForSingleObject(g_tick_mutex.handle, INFINITE);
        g_last_frame_start = game_clock();
        FUN_00657ec0(0);
#ifdef PORT
        moon_tell_given_up();
        moon_net_frame();
#endif
        FUN_005f9de0();
#ifdef PORT
        moon_random_frame();
        moon_show_later(true);
#endif
        draw_screen(0);
        if (is_set(g_tick_thread_end) || !is_set(g_not_paused_event))
            play_frame_sounds(0);
        __int64 next = g_next_tick_time;
        g_frame_count++;
        ReleaseSemaphore(g_tick_mutex.handle, 1, 0);
#ifdef PORT
        moon_show();
#endif
        int rate = clock_rate();
        int left = (int)(g_shortest_frame_interval - game_clock() + g_last_frame_start) / rate;
#ifdef PORT
        left = moon_draw_between(left);
#endif
        Sleep(left > 0 ? left : 0);
        if (!g_longest_frame_interval && next == g_next_tick_time) {
            do
                Sleep(0);
            while (next == g_next_tick_time);
        }
    }
    end_ticks();
}

// How long until the next tick, in milliseconds; below 0 if it's late
static __forceinline int until_tick()
{
    unsigned rate = clock_rate();
    return (int)((g_next_tick_time - game_clock()) / rate);
}

// The ticks' thread. Ticks that are late are made up for one after the other,
// though never so many that a frame has to wait longer than the longest time
// between two. While the game is paused (g_not_paused_event) there are none
extern "C" unsigned __stdcall FUN_0040ab40(void *)
{
    HANDLE on[2] = {g_not_paused_event.handle, g_tick_thread_end.handle};
    HANDLE turn[2] = {g_tick_mutex.handle, g_tick_thread_end.handle};
    CoInitialize(0);
    g_next_tick_time = game_clock();
    g_tick_length = (unsigned)clock_rate() * 1000 / g_ticks_a_second;
    g_ticks_start_now = 1;
    set_turn_length(g_tick_length);
    while (WaitForMultipleObjects(2, on, FALSE, INFINITE) == WAIT_OBJECT_0) {
        if (WaitForMultipleObjects(2, turn, FALSE, INFINITE) != WAIT_OBJECT_0
            || is_set(g_tick_thread_end))
            break;
        __int64 frame;
        for (;;) {
            if (g_ticks_start_now || g_game_state != 2) {
                g_next_tick_time = game_clock();
                g_ticks_start_now = 0;
            }
            g_console.run_due_lines(-1);
            FUN_00699a20(0);
            play_frame_sounds(0);
            LS_00604e50();
            tick_world(0);
            g_next_tick_time += g_tick_length;
            DAT_00759f30++;
            int left = until_tick();
            frame = g_last_frame_start;
            if (left >= 0)
                break;
            if ((unsigned __int64)(g_longest_frame_interval + frame) < (unsigned __int64)game_clock()
                || !g_longest_frame_interval || is_set(g_tick_thread_end) || !is_set(g_not_paused_event))
                break;
        }
        if (is_set(g_tick_thread_end))
            break;
        ReleaseSemaphore(g_tick_mutex.handle, 1, 0);
        int left = until_tick();
        if (left > 0 && !g_ticks_start_now)
            WaitForSingleObject(g_tick_thread_end.handle, left);
        else if (is_set(g_not_paused_event))
            Sleep(0);
        if (!g_longest_frame_interval && frame == g_last_frame_start) {
            do
                Sleep(0);
            while (frame == g_last_frame_start);
        }
    }
    CoUninitialize();
    return 0;
}

// The ticks' thread stopped (0), or started: 1 if it wasn't already
extern "C" int __stdcall run_tick_thread(int run)
{
    int stopped = is_set(g_tick_thread_end);
    if (run) {
        if (stopped) {
            ResetEvent(g_tick_thread_end.handle);
            g_tick_thread = (HANDLE)FUN_0071e60a(0, 0, FUN_0040ab40, 0, 0, &DAT_00759f0c);
            return 1;
        }
    } else if (!stopped) {
        SetEvent(g_tick_thread_end.handle);
        if (DAT_00759f0c != GetCurrentThreadId() && g_tick_thread)
            WaitForSingleObject(g_tick_thread, INFINITE);
        return 1;
    }
    return 0;
}

// The game paused, or on again: 1 if it wasn't already
extern "C" int __stdcall set_game_paused(int pause)
{
    if (!pause) {
        if (!is_set(g_not_paused_event)) {
            SetEvent(g_not_paused_event.handle);
            g_ticks_start_now = 1;
            return 1;
        }
    } else if (is_set(g_not_paused_event)) {
        ResetEvent(g_not_paused_event.handle);
        g_ticks_start_now = 1;
        return 1;
    }
    return 0;
}

// The window's messages that wait dealt with, and no more waited for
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

// One of the two called with a name in UTF-16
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

// Where DirectPlay's lobby has started the program: the profile of the lobby's
// player loaded, or made if there's none. Whether it has
extern "C" int FUN_0040ae50()
{
    ByteText name;
    name.init();
    if (!(g_turn_flags & TURNS_LAUNCHED)) {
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

// What WinMain makes on its stack. The network: what the turns go by set, and at
// the end the session left
struct Type_0067d410 {
    Type_0067d410 *construct();
    void destruct();
    BYTE unknown_00[0x24];
};
// What is set up before a game (src/setup.cpp)
class Type_00463280 {
public:
    Type_00463280 *construct();
    void destruct();
};
// The mouse and the keyboard
struct ProgramInput {
    ProgramInput *FUN_0066e4c0();
    void FUN_0066e4d0();
};
// The interface's globals set to nothing, and let go of at the end
struct Type_0064e5f0 {
    Type_0064e5f0 *FUN_0064e5f0();
    void FUN_0064e850();
    Vftable *field_0;
};

// A driver of DirectDraw's, and one of the renderer's devices that Direct3D gives
struct Type_005c1bf0 {
    BYTE unknown_00[0x10];
    int field_10;                       // whether it's the first monitor's
};
class LSDevice : public GraphicsDevice {
public:
    Type_005c1bf0 *field_20;            // the driver it's on
};

// GraphicsDevice::backend, and the settings' (src/rendererstart.cpp)
enum { BACKEND_OPENGL = 1, BACKEND_GLIDE = 2, BACKEND_DIRECT3D = 3 };

extern "C" void __stdcall FUN_00700ef0(unsigned state);     // Windows' SetThreadExecutionState
extern "C" int __stdcall FUN_005c2860(const char *library); // the JPEG library loaded,
extern "C" void FUN_005c2830();                             // and freed

// The films (the port has its own in port/runtime/replaced.cpp)
extern "C" int can_show_films();
extern "C" int __stdcall show_film(const char *file);
extern "C" int restore_window_after_film();
extern "C" ByteText *next_movie();                          // the name of the one to show in the
extern "C" void __stdcall set_movie(const char *name);      // game's place, or none; and set

// The devices each renderer has
extern "C" int FUN_005c14b0();                              // Direct3D started,
extern "C" void FUN_005c1bf0();                             // its devices found,
extern "C" void release_direct3d();                         // and its objects let go of
extern "C" void FUN_005e4490();                             // Glide's found
extern "C" void __stdcall FUN_005f4bf0(HWND window);        // and OpenGL's

// The renderer (src/rendererstart.cpp)
extern "C" int FUN_00600560();                              // the one that's set: BACKEND_*
extern "C" int FUN_005fff70();                              // the index of the device that's set
extern "C" void FUN_005ffd60();                             // the monitors found
extern "C" int __stdcall start_renderer(int device, HWND window);
extern "C" void __stdcall stop_renderer(int a);

// What's loaded once, and let go of
extern "C" int FUN_005eea20();                              // the meshes' textures,
extern "C" void FUN_005eeb40();
extern "C" void drop_unused_textures();
extern "C" void FUN_00463370();                             // the tables made (src/start.cpp),
extern "C" int __stdcall FUN_006ee3e0();                    // the language files read,
extern "C" void LS_0066eab0();                              // and the looks let go of

extern "C" void ignore_mouse();
extern "C" void heed_mouse();
extern "C" int __cdecl FUN_0046a400();                      // no game yet
extern "C" void __stdcall FUN_0064f0c0(int width, int height);  // the screen's size set
extern "C" void FUN_0065cf90();
extern "C" int __stdcall start_sound(unsigned frequency, int type, unsigned hardware,
                                     unsigned software);    // src/sound.cpp
extern "C" void FUN_00672360();
extern "C" void end_cameras();
extern "C" int __stdcall make_game_screen(int width, int height, const char *scheme, int keep);
extern "C" int FUN_00695d70();                              // the page to go to at the end opened
extern "C" void LS_00401030();                              // src/console_commands.cpp
extern "C" MapObject *g_object_under_mouse;  // the object the mouse is over

extern "C" const char g_ijl10_dll_name[];  // the JPEG library
// The settings' keys and values
extern "C" const char DAT_00740ef0[];
extern "C" const char g_sound_name[];
extern "C" const char g_frequency_name[];
extern "C" const char g_sound_type_name[];
extern "C" const char g_hardware_channels_name[];
extern "C" const char g_software_channels_name[];
extern "C" const char g_intro_name[];
extern "C" const char g_show_on_start_name[];
extern "C" const char DAT_00740e70[];   // the films before the first game, by their numbers
extern "C" const char DAT_00740ee0[];   // the console's first line: a file of commands
extern "C" const char DAT_00740e6c[];   // a quote,
extern "C" const char DAT_00740e68[];   // and one with a space after it

// The object the mouse is over forgotten
static __forceinline void forget_object()
{
    if (g_object_under_mouse)
        g_object_under_mouse->give_up();
    g_object_under_mouse = 0;
}

// Whether a device draws on the first monitor, over the whole screen: the films
// can then be shown there
static __forceinline int on_first(GraphicsDevice *device)
{
    if (!device->is_whole_screen)
        return 0;
    switch (device->backend) {
    case BACKEND_OPENGL:
        return !device->monitor
            || g_monitors.elements[monitor_index(device->monitor)].monitor_flags & 1;
    case BACKEND_DIRECT3D:
        return ((LSDevice *)device)->field_20->field_10 != 0;
    }
    return 0;
}

// The settings' program started, with this one's path to come back to: no device is
// what the settings say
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
        join_byte_texts(&first, &quote, path);
        join_byte_texts(&second, &first, DAT_00740e68);
        join_strings(&third, &second, &command);
        command.ref(join_byte_texts(&fourth, &third, DAT_00740e6c));
        fourth.destroy();
        third.destroy();
        second.destroy();
        first.destroy();
        quote.release();
    }
    CreateProcessA(0, (char *)command.chars(), 0, 0, FALSE, 0, 0, 0, &start, &process);
    command.destroy();
}

// The devices found that the renderer has which is set
static __forceinline void find_devices()
{
    switch (FUN_00600560()) {
    case BACKEND_OPENGL:
        FUN_005f4bf0(g_hMainWindow);
        break;
    case BACKEND_GLIDE:
        FUN_005e4490();
        break;
    case BACKEND_DIRECT3D:
        FUN_005c14b0();
        FUN_005c1bf0();
        release_direct3d();
        break;
    }
}

// The films before the first game
static __forceinline void show_intro_films()
{
    for (int i = 0; i < 8; i++) {
        char name[0x104];
        sprintf(name, DAT_00740e70, i);
        ByteText path;
        show_film(find_file_path(&path, name)->chars());
        path.destroy();
    }
}

// The game, from its first picture to its last
static __forceinline void play()
{
    g_drawn_left = -1;
    g_drawn_right = -2;
    g_drawn_top = -1;
    g_drawn_bottom = -2;
    end_cameras();
    FUN_0040b060();
    g_console.run_line(DAT_00740ee0);
    ProgramInput input;
    input.FUN_0066e4c0();
    FUN_0040ae50();
    Type_0064e5f0 pictures;
    pictures.FUN_0064e5f0();
    make_game_screen((int)g_screen_width_float, (int)g_screen_height_float, 0, 0);
    FUN_0040a980();
    pictures.FUN_0064e850();
    input.FUN_0066e4d0();
}

// The film to be shown in the game's place, which starts again after it if the
// film's file is there
static __forceinline void show_movie(int &again)
{
    if (next_movie()->chars()) {
        ByteText path;
        const char *found = find_file_path(&path, next_movie()->chars())->chars();
        path.destroy();
        if (found)
            again = 1;
    }
    ignore_mouse();
    ByteText path;
    show_film(find_file_path(&path, next_movie()->chars())->chars());
    path.destroy();
    restore_window_after_film();
    set_movie(g_empty_text);
    heed_mouse();
}

// Everything is made, then the window, the renderer and the sound; the game is
// played; and if it has asked for a film, that's shown and the window, the
// renderer and the sound are made anew for the next one
extern "C" int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show)
{
    SetErrorMode(SEM_FAILCRITICALERRORS);
    LS_00401030();
    FUN_00700ef0(0x80000003);           // the machine and its screen stay awake
    g_program_instance = instance;
    CoInitialize(0);
    Type_0067d410 network;
    network.construct();
    FUN_005c2860(g_ijl10_dll_name);
    FUN_00463370();
    g_console.start((void (__stdcall *)(const WCHAR *))show_message, 0);
    FUN_006ee3e0();
    FUN_005eea20();
    RegisterWindowClass();
    FUN_005ffd60();
    Type_00463280 setup;
    setup.construct();
    int intro = 1;                      // the films before the first game are still to come
    int again;                          // 1: the game starts again; -1: there's no device for it
    do {
        ShowCursor(FALSE);
        ShowCursor(FALSE);
        ignore_mouse();
        FUN_0046a400();
        if (g_hMainWindow)
            DestroyWindow(g_hMainWindow);
        CreateMainWindow(640, 480);
        FUN_0040a950(show);
        FUN_00619000();
        {
            SettingsKey graphics(DAT_00740ef0);
            find_devices();
            int device = FUN_005fff70();
            if (device == -1) {
                run_setup();
                again = -1;
                break;
            }
            GraphicsDevice *drawn = device < g_graphics_devices.count
                ? (GraphicsDevice *)g_graphics_devices.elements[device] : 0;
            int first = on_first(drawn);
            if (!first)
                show_in_window();
            {
                SettingsKey sound(g_sound_name);
                int frequency = sound.read_or(g_frequency_name, 22050);
                int type = sound.read_or(g_sound_type_name, 1);
                int hardware = sound.read_or(g_hardware_channels_name, 16);
                int software = sound.read_or(g_software_channels_name, 16);
                {
                    SettingsKey settings(g_intro_name);
                    if (settings.read_or(g_show_on_start_name, 1) && intro
                        && !(g_turn_flags & TURNS_LAUNCHED)) {
                        show_full_screen();
                        if (can_show_films()) {
                            show_intro_films();
                            restore_window_after_film();
                            if (!first)
                                release_direct3d();
                        }
                        intro = 0;
                    }
                    int width = 0;
                    int height = 0;
                    if (device < g_graphics_devices.count) {
                        GraphicsMode *mode =
                            ((GraphicsDevice *)g_graphics_devices.elements[device])->mode;
                        if (mode) {
                            width = mode->width;
                            height = mode->height;
                        }
                    }
                    FUN_0064f0c0(width, height);
                    FUN_0065cf90();
                    if (start_renderer(device, g_hMainWindow)) {
                        heed_mouse();
                        if (type)
                            start_sound(frequency, type - 1, hardware, software);
                        play();
                    } else {
                        heed_mouse();
                    }
                }
                FUN_006193b0();
                if (type)
                    FUN_00672360();
                stop_renderer(!first);
                again = 0;
                const ByteText::Buffer *movie = next_movie()->buffer;
                if (movie && movie->length && can_show_films()) {
                    show_movie(again);
                }
                if (first)
                    release_direct3d();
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
    free_level_meshes();
    drop_unused_textures();
    LS_0066eab0();
    FUN_005c2830();
    FUN_00695d70();
    network.destruct();
    CoUninitialize();
    return 0;
}

// --- one of them at a time ----------------------------------------------------------------

#ifndef PORT
extern "C" const char LSDAT_0075ed84[];
extern "C" HANDLE g_instance_mutex;

extern "C" void LS_0040b840()
{
    CloseHandle(g_instance_mutex);
}

// As the program starts: it ends if another of it is running. The port lets
// more than one run
extern "C" void LS_0040b800()
{
    g_instance_mutex = CreateMutexA(0, TRUE, LSDAT_0075ed84);
    if (!g_instance_mutex || GetLastError() == ERROR_ALREADY_EXISTS)
        exit(0);
    atexit(LS_0040b840);
}
#else
extern "C" void LS_0040b800() {}
#endif
