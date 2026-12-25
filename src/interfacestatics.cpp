// The game's interface's objects (src/gameinterface.cpp) that are there from
// the program's start to its end: made by functions the C runtime calls
// first, in this order, each of which has it call the one that ends it.
#include <windows.h>
#include <stdlib.h>
#include "counted.h"
#include "string.h"
#include "mesh.h"
#include "window.h"
#include "pages.h"
#include "messages.h"
#include "view.h"
#include "resize.h"

// Those already ended, by bit
extern "C" BYTE g_ended_windows;
extern "C" BYTE g_ended_window_statics;

extern "C" ByteText g_scheme_name;          // the scheme's name
// The windows that no header has: the map's,
extern "C" Counted *g_map_window;
extern "C" Counted *g_first_view_line;      // the lines between the views
extern "C" Counted *g_second_view_line;
extern "C" Counted *DAT_00a3d20c;           // a window of its own
extern "C" Counted *g_main_menu_window;     // the main menu's page
extern "C" Counted *g_main_menu_dialog;     // the dialog on it
extern "C" WideText g_last_message;         // the last message
extern "C" Position g_left_pressed_tile;    // where the mouse's buttons were pressed: the left
extern "C" Position DAT_00a3d1d2;           // the middle
extern "C" Position g_right_pressed_tile;   // and the right
extern "C" HANDLE g_messages_semaphore;
extern "C" RECT g_compass_place;            // the compass' place
extern "C" Texture *g_compass_texture;      // the compass' texture

extern "C" void destruct_scheme_name()
{
    if (!(g_ended_windows & 1)) {
        g_ended_windows |= 1;
        g_scheme_name.release();
        g_scheme_name.buffer = 0;
    }
}

extern "C" void construct_scheme_name()
{
    g_scheme_name.init();
    atexit(destruct_scheme_name);
}

// A window held, or 0
#define WINDOW(window, ended_ones, bit, made, ended)                            \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(ended_ones & bit)) {                                              \
            ended_ones |= bit;                                                  \
            Counted *held = window;                                             \
            if (held && --held->references == 0)                                \
                held->deleting_destructor(1);                                   \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        window = 0;                                                             \
        atexit(ended);                                                          \
    }

WINDOW(g_map_window, g_ended_windows, 2, clear_map_window, release_map_window)
WINDOW(g_top_bar, g_ended_windows, 4, clear_top_bar, release_top_bar)
WINDOW(g_selection_panel, g_ended_windows, 8, clear_selection_panel, release_selection_panel)
WINDOW(g_production_panel, g_ended_windows, 0x10, clear_production_panel, release_production_panel)
WINDOW(g_first_view_line, g_ended_windows, 0x20, clear_first_view_line, release_first_view_line)
WINDOW(g_second_view_line, g_ended_windows, 0x40, clear_second_view_line, release_second_view_line)
WINDOW(g_text_panel, g_ended_windows, 0x80, clear_text_panel, release_text_panel)
WINDOW(DAT_00a3d20c, g_ended_window_statics, 1, clear_unused_window, release_unused_window)
WINDOW(g_main_menu_window, g_ended_window_statics, 2, clear_main_menu_window, release_main_menu_window)
WINDOW(g_main_menu_dialog, g_ended_window_statics, 4, clear_main_menu_dialog, release_main_menu_dialog)

#define ARRAY(array, type, bit, made, ended)                                    \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(g_ended_window_statics & bit)) {                                  \
            g_ended_window_statics |= bit;                                      \
            destruct_array(&array, &type::vftable, (Counted **)0);              \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        set_vftable(&array, &type::vftable);                                    \
        array.elements = 0;                                                     \
        array.grow_by = 0;                                                      \
        array.room = 0;                                                         \
        array.count = 0;                                                        \
        atexit(ended);                                                          \
    }

ARRAY(g_message_texts, MessageTextArray, 8, construct_message_texts, destruct_message_texts)  // the messages

extern "C" void destruct_last_message()
{
    if (!(g_ended_window_statics & 0x10)) {
        g_ended_window_statics |= 0x10;
        g_last_message.release();
        g_last_message.buffer = 0;
    }
}

extern "C" void construct_last_message()
{
    g_last_message.init();
    atexit(destruct_last_message);
}

#define POSITION(position, made)                                                \
    extern "C" void made()                                                      \
    {                                                                           \
        position.x = 0;                                                         \
        position.y = 0;                                                         \
        position.z = 0;                                                         \
    }

POSITION(g_left_pressed_tile, clear_left_pressed_tile)
POSITION(DAT_00a3d1d2, clear_middle_pressed_tile)
POSITION(g_right_pressed_tile, clear_right_pressed_tile)

extern "C" void close_messages_semaphore()
{
    if (!(g_ended_window_statics & 0x20)) {
        g_ended_window_statics |= 0x20;
        if (g_messages_semaphore) {
            HANDLE handle = g_messages_semaphore;
            g_messages_semaphore = 0;
            CloseHandle(handle);
        }
    }
}

extern "C" void clear_messages_semaphore()
{
    g_messages_semaphore = 0;
    atexit(close_messages_semaphore);
}

extern "C" void clear_compass_place()
{
    g_compass_place.left = 0;
    g_compass_place.top = 0;
    g_compass_place.right = 0;
    g_compass_place.bottom = 0;
}

extern "C" void release_compass_texture()
{
    if (!(g_ended_window_statics & 0x40)) {
        g_ended_window_statics |= 0x40;
        if (g_compass_texture)
            g_compass_texture->release_reference();
    }
}

extern "C" void clear_compass_texture()
{
    g_compass_texture = 0;
    atexit(release_compass_texture);
}

ARRAY(g_cameras, CameraArray, 0x80, construct_cameras, destruct_cameras)  // the cameras
