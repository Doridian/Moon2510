// The progress window, shown while a game is loaded or started: a title and a
// bar
#ifndef E2150_PROGRESS_H
#define E2150_PROGRESS_H

#include "widgets.h"

extern "C" Dialog *g_progress_window;
extern "C" int DAT_00767b38;
extern "C" float g_progress_done;       // how far it is, in hundredths: a float, as
extern "C" float g_progress_shares[12];   // each step adds its share of them

// Whose the window is while the scripts have it: 0x46b500 keeps it open after
// the levels are read (DAT_00788cb4) and sets the first; 0x46b520 has it go
// after any level; 0x46b530 has the briefing's window (0x51b670) go with it
extern "C" int LSDAT_00763cfc;          // -1 for none
extern "C" int LSDAT_00788cb4;
extern "C" int LSDAT_00788cb8;
extern "C" int g_keeps_briefing_picture;  // 1: the briefing's picture is kept for the dialog that follows
                                        // (src/statistics.cpp)
extern "C" int __stdcall keeps_briefing_picture();  // g_keeps_briefing_picture
extern "C" void close_briefing_progress();  // the briefing's window gone

extern "C" void __stdcall show_only_interface(int shown, Dialog *window);

static __forceinline ProgressBar *bar(Dialog *window)
{
    return (ProgressBar *)window->control(0x56c);
}

// The progress window another, or none
static __forceinline void set_progress(Dialog *window)
{
    if (g_progress_window)
        g_progress_window->release_reference();
    g_progress_window = window;
}

static __forceinline void show_progress(const WCHAR *title, int a)
{
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    set_progress(window ? window->construct_from_resource(MAKEINTRESOURCE(0x3cab), 0) : 0);
    if (g_progress_window) {
        DAT_00767b38 = a;
        ((ProgressBar *)g_progress_window->control(0x56c))->set_range(0, 100);
        g_progress_window->set_text(0x56b, title);
        show_only_interface(1, g_progress_window);
        g_progress_done = 0;
    }
}

// The same by a title still of bytes in ours (src/saved.cpp): UTF-16 there
static __forceinline void show_progress(const char *title, int a)
{
    show_progress((const WCHAR *)title, a);
}

// None of the scripts' has a say in it
static __forceinline void reset_progress()
{
    LSDAT_00763cfc = -1;
    LSDAT_00788cb4 = 0;
    LSDAT_00788cb8 = 0;
}

// Hidden, and let go of, if there's one: by Counted::release_reference's code inline, or by a
// call of it
static __forceinline void hide_progress()
{
    if (g_progress_window) {
        show_only_interface(0, 0);
        g_progress_window->close(-1);
        if (g_progress_window)
            g_progress_window->give_up();
        g_progress_window = 0;
        DAT_00767b38 = 0;
        g_progress_done = 0;
        reset_progress();
        if (g_keeps_briefing_picture) {
            g_keeps_briefing_picture = 0;
            close_briefing_progress();
        }
    }
}
static __forceinline void hide_progress_called()
{
    if (g_progress_window) {
        show_only_interface(0, 0);
        g_progress_window->close(-1);
        if (g_progress_window)
            g_progress_window->release_reference();
        g_progress_window = 0;
        DAT_00767b38 = 0;
        g_progress_done = 0;
        reset_progress();
        if (g_keeps_briefing_picture) {
            g_keeps_briefing_picture = 0;
            close_briefing_progress();
        }
    }
}

#endif
