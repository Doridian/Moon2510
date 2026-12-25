// The credits: their window over the one behind them, their text read and
// scrolled up a line at a time (what ends them is in src/briefing.cpp)
#include <windows.h>
#include <string.h>
#include "credits.h"
#include "dialog.h"
#include "looks.h"
#include "names.h"
#include "stream.h"

extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" int g_has_music;             // whether there's music
extern "C" void __stdcall play_music_command(int on);
extern "C" int __stdcall show_menu_page(int page);

extern "C" const WCHAR g_line_end[];    // the end of a line
extern "C" const WCHAR DAT_00748800[];  // what a group's name starts with
extern "C" const WCHAR DAT_00751d6c[];  // and what's before a line in it

enum {
    CREDITS_TEXT = 0x82,                // the controls: the text,
    CREDITS_MOVIE = 0x488,              // and the movie behind it
    LOOK_CREDITS = 0x45,
    LOOK_CREDITS_WINDOW = 0x46
};

// The font of a look's first state, or 0
static __forceinline GameFont *font_of(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(0, &found.held);
    int font = found.held->values.first_called();
    if (font < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// The same, its state let go of by a call
static __forceinline GameFont *called_font_of(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(0, &found.held);
    int font = found.held->values.first_called();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// The same, its number read inline
static __forceinline GameFont *first_font_of(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(0, &found.held);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// One of the pieces of a look's first state, that let go of by a call
static __forceinline const RECT &called_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(0, &found.held);
    const RECT &piece = found.held->pieces[index];
    found.let_go_called();
    return piece;
}

// The same, the state looked up inline
static __forceinline const RECT &found_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    const RECT &piece = found.held->pieces[index];
    found.let_go_called();
    return piece;
}

static __forceinline void let_go_text(WideText *text)
{
    if (text) {
        text->destroy();
        deallocate(text);
    }
}

// The credits' two windows made, with the frame of the first look round where the lines are: the
// frame's, which is kept, and the lines', which is returned (0 if the first wasn't made)
extern "C" Dialog *__stdcall FUN_00625620(Dialog *background)
{
    RECT place = {0, 0, 0, 0};
    int line = font_of(g_looks[LOOK_CREDITS])->line_height;
    font_of(g_looks[LOOK_CREDITS]);
    place.left = (int)(g_screen_width * 90 * (1 / 640.0f));
    place.top = (int)(g_screen_height * 40 * (1 / 480.0f));
    place.right = place.left - (int)(g_screen_width * -0.6000000000000001);
    place.bottom = place.top - (int)(g_screen_height * -0.6) / line * line + 12;
    Look *look = g_looks[0];
    {
        RECT piece = look->freed_piece(0, 3);
        place.left += piece.left - piece.right;
    }
    {
        RECT piece = look->freed_piece(0, 4);
        place.right += piece.right - piece.left;
    }
    {
        RECT piece = look->freed_piece(0, 1);
        place.top += piece.top - piece.bottom;
    }
    {
        RECT piece = called_piece(look, 2);
        place.bottom += piece.bottom - piece.top;
    }
    Dialog *window = (Dialog *)allocate_cleared(sizeof *window);
    window = window ? window->construct_made(0x10400101, &place, look) : 0;
    if (g_credits_background)
        g_credits_background->release_reference();
    g_credits_background = window;
    if (window->set_procedure(credits_procedure, 0, 1, 0) == 1) {
        Dialog *old = g_credits_window;
        g_credits_window = background;
        if (background)
            background->references++;
        if (old)
            old->release_reference();
        window = (Dialog *)allocate_cleared(sizeof *window);
        window = window ? window->construct_made(0x10400101, &place, g_looks[LOOK_CREDITS_WINDOW]) : 0;
        window->set_procedure(credits_background_procedure, 0, 0, 0);
        return window;
    }
    return 0;
}

// Past the line at a place in the credits' text
static __forceinline void pass_line(int &at)
{
    while (g_credits_text->own_char(at) != 0 && g_credits_text->own_char(at) != '\n')
        at++;
    if (g_credits_text->own_char(at) != 0)
        at++;
}

// The window behind the credits: its text scrolled up by a timer
extern "C" int __stdcall credits_procedure(Dialog *dialog, unsigned message, int id, int param)
{
    switch (message) {
    case WM_CREATE:
        if (!make_credits_controls(dialog))
            return 0;
        g_credits_scroll = 0;
        if (g_has_music)
            play_music_command(0);
        break;
    case WM_DESTROY:
        play_music_command(1);
        ((MovieControl *)dialog->control(CREDITS_MOVIE))->movie_player.close();
        if (g_credits_window) {
            if (g_credits_window->is_window_open())
                g_credits_window->close(-1);
            if (g_credits_window)
                g_credits_window->give_up();
        }
        g_credits_window = 0;
        show_menu_page(0);
        break;
    case WM_ERASEBKGND:
        g_credits_flags |= 1;
        break;
    case WM_KEYDOWN:
    case WM_LBUTTONUP:
        if (((BYTE)param == VK_ESCAPE || message == WM_LBUTTONUP) && g_credits_flags & 1) {
            dialog->close(-1);
            if (g_credits_background) {
                if (g_credits_background->is_window_open())
                    g_credits_background->close(-1);
                if (g_credits_background)
                    g_credits_background->release_reference();
            }
            g_credits_background = 0;
            g_credits_flags &= ~1;
            if (g_credits_text) {
                let_go_text(g_credits_text);
                g_credits_text = 0;
            }
        }
        break;
    case WM_TIMER:
        if (g_credits_flags & 1) {
            g_credits_scroll += 2;
            RECT place = dialog->control(CREDITS_TEXT)->screen_place;
            place.top -= 2;
            Window *shown = dialog->control(CREDITS_TEXT);
            shown->move_by(place.left - shown->screen_place.left, place.top - shown->screen_place.top);
            int line = first_font_of(g_looks[LOOK_CREDITS])->line_height;
            if (g_credits_scroll > line) {
                g_credits_scroll = 0;
                place = dialog->shown_place_called();
                Look *look = g_looks[0];
                {
                    RECT piece = look->freed_piece(0, 3);
                    place.left += piece.right - piece.left;
                }
                {
                    RECT piece = look->freed_piece(0, 1);
                    place.top += piece.bottom - piece.top + 6;
                }
                shown = dialog->control(CREDITS_TEXT);
                shown->move_by(place.left - shown->screen_place.left,
                               place.top - shown->screen_place.top);
                if ((unsigned)g_credits_text_end < g_credits_text->buffer->length) {
                    pass_line(g_credits_text_start);
                    pass_line(g_credits_text_end);
                } else {
                    g_credits_text_start = 0;
                    RECT inside = dialog->shown_place_called();
                    {
                        RECT piece = found_piece(g_looks[0], 1);
                        inside.top += piece.bottom - piece.top;
                    }
                    {
                        RECT piece = found_piece(g_looks[0], 2);
                        inside.bottom += piece.top - piece.bottom;
                    }
                    g_credits_text_end = 0;
                    int lines = (inside.bottom - inside.top) / line + 1;
                    while (lines--) {
                        while (g_credits_text->own_char(g_credits_text_end) != 0
                               && g_credits_text->own_char(g_credits_text_end) != '\n')
                            g_credits_text_end++;
                        if (g_credits_text->own_char(g_credits_text_end) == 0)
                            break;
                        g_credits_text_end++;
                    }
                }
                WideText part;
                dialog->set_wide_text(CREDITS_TEXT,
                                      g_credits_text->middle(&part, g_credits_text_start,
                                                             g_credits_text_end - g_credits_text_start));
                part.destroy();
            }
        }
        break;
    }
    return default_dialog_procedure(dialog, message, id, param);
}

extern "C" int __stdcall make_credits_controls(Dialog *dialog)
{
    RECT place = {0, 0, 0, 0};
    place = dialog->shown_place_called();
    Look *look = g_looks[0];
    {
        RECT piece = look->freed_piece(0, 3);
        place.left += piece.right - piece.left;
    }
    {
        RECT piece = look->freed_piece(0, 4);
        place.right += piece.left - piece.right;
    }
    {
        RECT piece = look->freed_piece(0, 1);
        place.top += piece.bottom - piece.top;
    }
    {
        RECT piece = called_piece(look, 2);
        place.bottom += piece.top - piece.bottom;
    }
    MovieControl *movie = (MovieControl *)allocate_cleared(sizeof *movie);
    movie = movie ? movie->construct() : 0;
    if (!movie->make_movie("credits", 0x90010000, 0, &place, dialog, CREDITS_MOVIE))
        return 0;
    CreditsText *shown = (CreditsText *)allocate_cleared(sizeof *shown);
    if (shown) {
        shown->construct();
        set_vftable(shown, &CreditsText::vftable);
    } else
        shown = 0;
    WideText *text = (WideText *)allocate_cleared(sizeof *text);
    if (text) {
        text->buffer = 0;
        text->init();
        g_credits_text = text;
    } else
        g_credits_text = 0;
    int line = called_font_of(g_looks[LOOK_CREDITS])->line_height;
    called_font_of(g_looks[LOOK_CREDITS]);
    // As many whole lines as there's room for, and as many empty ones before the text and after it
    place.bottom = ((place.bottom - place.top - 12) / line + 1) * line + place.top;
    int lines = (place.bottom - place.top) / line;
    int i;
    for (i = 0; i < lines; i++)
        g_credits_text->append(g_line_end);
    place.top += 6;
    place.bottom += 6;
    if (add_credits_line(g_credits_text)
        && shown->make_edit(0x90800805, &place, dialog, CREDITS_TEXT, g_looks[LOOK_CREDITS])) {
        for (i = 0; i < lines; i++)
            g_credits_text->append(g_line_end);
        int end = 0;
        for (i = 0; i < lines + 1; i++) {
            while (g_credits_text->own_char(end) != 0 && g_credits_text->own_char(end) != '\n')
                end++;
            if (g_credits_text->own_char(end) == 0)
                break;
            end++;
        }
        g_credits_text_start = 0;
        g_credits_text_end = end;
        WideText part;
        dialog->set_wide_text(CREDITS_TEXT, g_credits_text->left(&part, end));
        part.destroy();
        return 1;
    }
    let_go_text(g_credits_text);
    return 0;
}

extern "C" int __stdcall add_credits_line(WideText *text)
{
    WCHAR buffer[260];
    WideText all;
    WideText name;
    WideText unused;
    int lines = 0;
    WCHAR *line;
    all.init();
    name.init();
    unused.init();
    IndexedFile file;
    file.construct_called();
    ByteText path;
    int opened = file.open(resource_name(&path, 0x1a00, "credits.txt")->buffer->text, 1);
    path.destroy();
    if (opened) {
        while (!(file.status & 1)) {
            line = next_credits_line(&file, buffer);
            if (!line)
                break;
            if (_wcsnicmp(line, L"group", 5) == 0) {
                while (_wcsnicmp(line, L"group", 5) == 0) {
                    name.assign(line + 6);
                    WideText start, whole;
                    all.append(join_wide_text_and_characters(&whole, LS_00716f50(&start, DAT_00748800, &name),
                                                             g_line_end)->buffer->text);
                    whole.destroy();
                    start.destroy();
                    lines++;
                    line = next_credits_line(&file, buffer);
                    if (!line)
                        goto failed;
                }
                if (_wcsicmp(line, L"{") != 0)
                    goto failed;
                line = next_credits_line(&file, buffer);
                if (!line)
                    goto failed;
                while (_wcsicmp(line, L"}") != 0) {
                    all.append(DAT_00751d6c);
                    all.append(line);
                    all.append(g_line_end);
                    lines++;
                    line = next_credits_line(&file, buffer);
                    if (!line)
                        break;
                }
                all.append(g_line_end);
                lines++;
            }
        }
    }
    if (all.buffer->length == 0)
        goto failed;
    text->append(all.buffer->text);
    file.destruct_called();
    unused.release();
    name.release();
    all.release();
    return 1;
failed:
    file.destruct_called();
    unused.release();
    name.release();
    all.release();
    return 0;
}
