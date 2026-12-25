// The saved games: written and read (src/saved.cpp), under numbers and names
#ifndef E2150_SAVED_H
#define E2150_SAVED_H

#include <windows.h>
#include "position.h"
#include "string.h"
#include "index.h"
#include "window.h"

// A game loaded, and saved under a file name and a title; 1 if it worked. a:
// the last game played is kept beside a numbered one, and put back with it
extern "C" int __stdcall load_game_called(const char *file, int takes_copy);
extern "C" int __stdcall save_game_called(const char *file, const WCHAR *title, int keeps_copy);

// A saved game's path by its number (999999: the last one played); and the
// title for one, from the level and the time in it
extern "C" void __stdcall saved_game_path(ByteText *out, int number);
extern "C" void __stdcall make_saved_game_title(WideText *out, int *time);

// A string let go of and cleared
static __forceinline void drop(ByteText &string)
{
    string.release();
    string.buffer = 0;
}

static __forceinline void drop(WideText &string)
{
    string.release();
    string.buffer = 0;
}

// What the index said of a file let go of: the reference out of line
static __forceinline void let_go(IndexRecord &entry)
{
    ((HeldReference *)&entry.archive_id)->let_go_called();
    entry.entry_name.release();
}

// The game saved as the last one played, titled by its level and time
static __forceinline int save_last()
{
    int time;
    ByteText file;
    file.init();
    WideText title;
    title.init();
    saved_game_path(&file, 999999);
    make_saved_game_title(&title, &time);
    int saved = save_game_called(file.buffer->text, title.buffer->text, 0);
    title.destroy();
    file.release();
    return saved;
}

extern "C" DWORD g_loaded_game_version;  // the version the game was saved by

#endif
