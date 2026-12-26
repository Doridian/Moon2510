// The options' page of keys: two lists side by side, the commands' names and
// the keys they have (the window's children 0x537 and 0x51b),
// and a key given to a command by pressing it. The window itself is
// src/options.cpp's.
#include <windows.h>
#include "widgets.h"
#include "string.h"
#include "keys.h"
#include "array.h"
#include "building.h"
#include "mission.h"
#include "globals.h"
#include "levels.h"
#include "state.h"
#include "pages.h"
#include "pagetools.h"
#include "interface.h"
#include "port.h"
#include "gamestate.h"

extern "C" int __stdcall is_key_without_command(int code);
extern "C" const char *__stdcall key_name(int code);
extern "C" BYTE g_window_key;           // the key pressed or released

extern "C" void __stdcall fill_key_lists(Dialog *window, Options *options);
extern "C" void __stdcall wait_for_key_of_line(ListControl *names, ListControl *keys, int line);
extern "C" void __stdcall write_keys_line(ListControl *names, ListControl *keys,
                                          Options *options, int place, int line);
extern "C" void __stdcall select_line_with_keys(ListControl *names, ListControl *keys,
                                                Options *options, int key, int shift);
extern "C" void __stdcall take_keys_from_others(ListControl *names, ListControl *keys,
                                                Options *options, int key, int shift, int place);

// The commands shown, by the lines: their places
extern "C" NumberArray g_shown_commands;
extern "C" int g_waiting_for_key;       // a line's key is waited for
extern "C" int g_keys_changed;          // the keys have been changed
extern "C" int g_key_command_place;     // the place of the command it's for, or -1
extern "C" int g_key_command_line;      // and its line
extern "C" const char g_shortcut_key_prefix_key[];
extern "C" const char g_key_none_key[];

// The word before a command's keys, asked for once
extern "C" BYTE g_format_command_keys_statics;
STATIC_TEXT(g_shortcut_prefix_text, destruct_shortcut_prefix_text)

extern "C" BYTE g_shown_commands_gone;  // bit 0: the array of them is gone
extern "C" void destruct_shown_commands()
{
    if (!(g_shown_commands_gone & 1)) {
        g_shown_commands_gone |= 1;
        set_vftable(&g_shown_commands, &NumberArrayBase::vftable);
        if (g_shown_commands.elements) {
            deallocate(g_shown_commands.elements);
            g_shown_commands.elements = 0;
        }
        set_vftable(&g_shown_commands, &ArrayRoot::vftable);
    }
}

extern "C" void make_shown_commands()
{
    g_shown_commands.elements = 0;
    g_shown_commands.grow_by = 0;
    g_shown_commands.room = 0;
    g_shown_commands.count = 0;
    set_vftable(&g_shown_commands, &NumberArray::vftable);
    atexit(destruct_shown_commands);
}

// A string formatted (the string's Format: printf's)
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...)
{
    TAKE_ARGUMENTS(format)
    out->format_list(format, ARGUMENTS_AFTER(format));
}

// A command's keys as a text: the key held with it before it, and the
// word that names them where it's asked for
extern "C" void __stdcall format_command_keys(int place, int key, int shift, WideText *out, int named)
{
    Text name;
    Text held;
    START_STATIC(g_shortcut_prefix_text, g_format_command_keys_statics, 1, destruct_shortcut_prefix_text)
    if (!g_shortcut_prefix_text.buffer->length)
        look_up_text(&g_shortcut_prefix_text, g_shortcut_key_prefix_key);
    if (!key) {
        empty_text(*out);
    } else {
        const char *text;
        if (shift && !(g_command_table[place].command_bits & 8) && (text = key_name(shift)) != 0)
            look_up_text(&held, text);
        else
            empty_text(held);
        text = key_name(key);
        if (text)
            look_up_text(&name, text);
        else
            empty_text(name);
        if (held.buffer->length) {
            if (named)
                format_wide(out, L"%s %s + %s", g_shortcut_prefix_text.chars(), held.chars(), name.chars());
            else
                format_wide(out, L"%s + %s", held.chars(), name.chars());
        } else if (named) {
            format_wide(out, L"%s %s", g_shortcut_prefix_text.chars(), name.chars());
        } else {
            out->ref(&name);
        }
    }
}

// Whether the levels are more than the first one
static __forceinline int many_levels()
{
    if (count_levels() > 1)
        return 1;
    for (int i = 1; i < 4; i++)
        if (g_levels[i])
            return 1;
    return g_campaign_script != 0;
}

// The bit of the commands shown in a game like this one
static __forceinline unsigned shown_bit(int alone, int many)
{
    return alone ? 0x40 : many ? 0x10 : 0x20;
}

#ifdef PORT
bool moon_shows_command(int place, const Options *options);  // by what's searched (port/runtime/keysearch.cpp)
#endif

// The two lists filled
extern "C" void __stdcall fill_key_lists(Dialog *window, Options *options)
{
    Text name;
    Text keys;
    ListControl *names = (ListControl *)window->control(0x537);
    ListControl *given = (ListControl *)window->control(0x51b);
    if (g_shown_commands.count > 0)
        g_shown_commands.count = 0;
    names->clear();
    given->clear();
    int alone = g_game_state == GAME_EDITOR;
    int many = many_levels();
    for (int i = 0; i < 210; i++) {
        if (!(g_command_table[i].command_bits & shown_bit(alone, many)))
            continue;
#ifdef PORT
        if (!moon_shows_command(i, options))
            continue;
#endif
        int line = g_shown_commands.count;
        if (line >= g_shown_commands.count)
            g_shown_commands.set_size_called(line + 1, -1, 1);
        g_shown_commands.elements[line] = i;
        look_up_text(&name, g_command_table[i].name_key);
        names->add_last(name.chars());
        format_command_keys(i, options->keys[i].key, options->keys[i].held_key, &keys, 0);
        given->add_last(keys.chars());
    }
    g_key_command_place = -1;
    g_key_command_line = -1;
    g_waiting_for_key = 0;
}

// The keys as they are at first
extern "C" void __stdcall restore_default_keys(Dialog *window, Options *options)
{
    ListControl *names = (ListControl *)window->control(0x537);
    ListControl *given = (ListControl *)window->control(0x51b);
    for (int i = 0; i < 210; i++) {
        options->keys[i].command_number = 1;
        options->keys[i].key = g_command_table[i].first_key;
        options->keys[i].held_key = g_command_table[i].first_held_key;
    }
    g_keys_changed = 1;
    int first = given->first_line;
    int line = given->selection();
    fill_key_lists(window, options);
    if (first != -1) {
        names->scroll_to(first);
        given->scroll_to(first);
    }
    if (line != -1) {
        names->select_line(line);
        given->select_line(line);
    }
}

// A line of the keys written again
static __forceinline void put_line(ListControl *names, ListControl *keys, int line,
                                   const WCHAR *text)
{
    keys->remove_line(line);
    keys->insert(line, text, 0);
}
static __forceinline void show_line(ListControl *names, ListControl *keys)
{
    if (names->first_line != -1)
        keys->scroll_to(names->first_line);
}

// A key pressed on the page: another line that has it, or the line that waits
// for one
extern "C" void __stdcall assign_pressed_key(Dialog *window, Options *options, int key)
{
    ListControl *names = (ListControl *)window->control(0x537);
    ListControl *keys = (ListControl *)window->control(0x51b);
    int shift = dialog_command_key();
    if (!g_waiting_for_key) {
        if (key != 0xd) {
            select_line_with_keys(names, keys, options, g_window_key, shift);
            return;
        }
        int line = names->selection();
        if (line != -1)
            wait_for_key_of_line(names, keys, line);
        return;
    }
    if (key == 0x1b) {
        write_keys_line(names, keys, options, g_key_command_place, g_key_command_line);
        g_key_command_place = -1;
        g_key_command_line = -1;
        g_waiting_for_key = 0;
        return;
    }
    if (key == 8) {
        options->keys[g_key_command_place].key = 0;
        options->keys[g_key_command_place].held_key = 0;
        if (g_waiting_for_key) {
            write_keys_line(names, keys, options, g_key_command_place, g_key_command_line);
            g_waiting_for_key = 0;
            g_key_command_place = -1;
            g_key_command_line = -1;
        }
        g_keys_changed = 1;
        return;
    }
    int pressed = g_window_key;
    if (is_key_without_command(pressed))
        return;
    if (g_command_table[g_key_command_place].command_bits & 4) {
        take_keys_from_others(names, keys, options, pressed, shift, g_key_command_place);
        options->keys[g_key_command_place].key = pressed;
        if (g_command_table[g_key_command_place].command_bits & 8)
            options->keys[g_key_command_place].held_key = 0;
        else
            options->keys[g_key_command_place].held_key = shift;
        g_keys_changed = 1;
    } else {
        int other;
        for (other = 0; other < 210; other++)
            if (g_command_table[other].command_bits & 4 && options->keys[other].key == pressed
                && (g_command_table[other].command_bits & 8 || shift == options->keys[other].held_key))
                break;
        if (other == 210)
            other = -1;
        int many = many_levels();
        if (other == -1
            || (g_command_table[g_key_command_place].command_bits & (many ? 0x10 : 0x20)
                && !(g_command_table[other].command_bits & (many ? 0x10 : 0x20)))) {
            options->keys[g_key_command_place].key = pressed;
            if (g_command_table[g_key_command_place].command_bits & 8)
                options->keys[g_key_command_place].held_key = 0;
            else
                options->keys[g_key_command_place].held_key = shift;
            g_keys_changed = 1;
        }
    }
    if (g_waiting_for_key) {
        int line = g_key_command_line;
        int place = g_key_command_place;
        {
            Text text;
            format_command_keys(place, options->keys[place].key, options->keys[place].held_key,
                                &text, 0);
            put_line(names, keys, line, text.chars());
            if (names->selection() == line)
                keys->select_line(line);
            show_line(names, keys);
        }
        g_waiting_for_key = 0;
        g_key_command_line = -1;
        g_key_command_place = -1;
    }
}

// A line's key waited for
extern "C" void __stdcall wait_for_key_of_line(ListControl *names, ListControl *keys, int line)
{
    if (line >= g_shown_commands.count)
        return;
    g_key_command_line = line;
    g_key_command_place = g_shown_commands.elements[line];
    g_waiting_for_key = 1;
    keys->remove_line(line);
    Text text;
    look_up_text(&text, g_key_none_key);
    keys->insert(line, text.chars(), 0);
    keys->select_line(line);
    show_line(names, keys);
}

// A line's keys written again as they are
extern "C" void __stdcall write_keys_line(ListControl *names, ListControl *keys,
                                          Options *options, int place, int line)
{
    Text text;
    format_command_keys(place, options->keys[place].key, options->keys[place].held_key, &text, 0);
    put_line(names, keys, line, text.chars());
    if (names->selection() == line)
        keys->select_line(line);
    show_line(names, keys);
}

// The next line whose command has these keys selected, from the selected on
// and around
extern "C" void __stdcall select_line_with_keys(ListControl *names, ListControl *keys,
                                                Options *options, int key, int shift)
{
    int selected = names->selection();
    int first = 1;
    for (int line = selected + 1; first || line < selected; line++) {
        if (line >= g_shown_commands.count) {
            line = -1;
            first = 0;
            continue;
        }
        int place = g_shown_commands.elements[line];
        if (options->keys[place].key == key
            && (g_command_table[place].command_bits & 8 || options->keys[place].held_key == shift)) {
            names->select_line(line);
            names->scroll_to_line(line);
            keys->select_line(line);
            keys->scroll_to_line(line);
        }
    }
}

// Keys taken from the other commands that have them
extern "C" void __stdcall take_keys_from_others(ListControl *names, ListControl *keys,
                                                Options *options, int key, int shift, int place)
{
    for (int line = 0; line < g_shown_commands.count; line++) {
        int other = g_shown_commands.elements[line];
        if (other == place || options->keys[other].key != key)
            continue;
        if (!(g_command_table[other].command_bits & 8) && options->keys[other].held_key != shift)
            continue;
        options->keys[other].key = 0;
        options->keys[g_shown_commands.elements[line]].held_key = 0;
        other = g_shown_commands.elements[line];
        Text text;
        format_command_keys(other, options->keys[other].key, options->keys[other].held_key,
                            &text, 0);
        put_line(names, keys, line, text.chars());
        if (names->selection() == line)
            keys->select_line(line);
        show_line(names, keys);
    }
}
