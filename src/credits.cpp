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
extern "C" int DAT_00746398;            // whether there's music
extern "C" void __stdcall FUN_004b8930(int on);
extern "C" int __stdcall FUN_0064f300(int page);

extern "C" const WCHAR DAT_00745ccc[];  // the end of a line
extern "C" const WCHAR DAT_00748800[];  // what a group's name starts with
extern "C" const WCHAR DAT_00751d6c[];  // and what's before a line in it

enum {
    CREDITS_TEXT = 0x82,                // the controls: the text,
    CREDITS_MOVIE = 0x488,              // and the movie behind it
    LOOK_CREDITS = 0x45,
    LOOK_CREDITS_WINDOW = 0x46
};

// Lost Souls' file is 8 bytes more than the first game's (src/stream.h)
class __declspec(novtable) CreditsFile : public IndexedFile {
public:
    BYTE unknown_38[8];
};

// The font of a look's first state, or 0
static __forceinline GameFont *font_of(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(0, &found.held);
    int font = found.held->values.FUN_00494e60();
    if (font < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The same, its state let go of by a call
static __forceinline GameFont *called_font_of(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(0, &found.held);
    int font = found.held->values.FUN_00494e60();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The same, its number read inline
static __forceinline GameFont *first_font_of(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(0, &found.held);
    int font = found.held->values.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// One of the pieces of a look's first state, that let go of by a call
static __forceinline const RECT &called_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(0, &found.held);
    const RECT &piece = found.held->field_10[index];
    found.FUN_006cde90();
    return piece;
}

// The same, the state looked up inline
static __forceinline const RECT &found_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    const RECT &piece = found.held->field_10[index];
    found.FUN_006cde90();
    return piece;
}

static __forceinline void let_go_text(WideText *text)
{
    if (text) {
        text->destroy();
        deallocate(text);
    }
}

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
    window = window ? window->FUN_00626e10(0x10400101, &place, look) : 0;
    if (DAT_00a3c968)
        DAT_00a3c968->release_reference();
    DAT_00a3c968 = window;
    if (window->set_procedure(FUN_006259f0, 0, 1, 0) == 1) {
        Dialog *old = DAT_00a3c964;
        DAT_00a3c964 = background;
        if (background)
            background->references++;
        if (old)
            old->release_reference();
        window = (Dialog *)allocate_cleared(sizeof *window);
        window = window ? window->FUN_00626e10(0x10400101, &place, g_looks[LOOK_CREDITS_WINDOW]) : 0;
        window->set_procedure(FUN_00625900, 0, 0, 0);
        return window;
    }
    return 0;
}

// Past the line at a place in the credits' text
static __forceinline void pass_line(int &at)
{
    while (DAT_00a3c97c->own_char(at) != 0 && DAT_00a3c97c->own_char(at) != '\n')
        at++;
    if (DAT_00a3c97c->own_char(at) != 0)
        at++;
}

// The window behind the credits: its text scrolled up by a timer
extern "C" int __stdcall FUN_006259f0(Dialog *dialog, unsigned message, int a, int b)
{
    switch (message) {
    case WM_CREATE:
        if (!FUN_00626090(dialog))
            return 0;
        DAT_00a3c970 = 0;
        if (DAT_00746398)
            FUN_004b8930(0);
        break;
    case WM_DESTROY:
        FUN_004b8930(1);
        ((Class_0073b3c8 *)dialog->control(CREDITS_MOVIE))->field_88.FUN_00678800();
        if (DAT_00a3c964) {
            if (DAT_00a3c964->FUN_00546c50_s3())
                DAT_00a3c964->close(-1);
            if (DAT_00a3c964)
                DAT_00a3c964->give_up();
        }
        DAT_00a3c964 = 0;
        FUN_0064f300(0);
        break;
    case WM_ERASEBKGND:
        DAT_00a3c96c |= 1;
        break;
    case WM_KEYDOWN:
    case WM_LBUTTONUP:
        if (((BYTE)b == VK_ESCAPE || message == WM_LBUTTONUP) && DAT_00a3c96c & 1) {
            dialog->close(-1);
            if (DAT_00a3c968) {
                if (DAT_00a3c968->FUN_00546c50_s3())
                    DAT_00a3c968->close(-1);
                if (DAT_00a3c968)
                    DAT_00a3c968->release_reference();
            }
            DAT_00a3c968 = 0;
            DAT_00a3c96c &= ~1;
            if (DAT_00a3c97c) {
                let_go_text(DAT_00a3c97c);
                DAT_00a3c97c = 0;
            }
        }
        break;
    case WM_TIMER:
        if (DAT_00a3c96c & 1) {
            DAT_00a3c970 += 2;
            RECT place = dialog->control(CREDITS_TEXT)->screen_place;
            place.top -= 2;
            Window *shown = dialog->control(CREDITS_TEXT);
            shown->move_by(place.left - shown->screen_place.left, place.top - shown->screen_place.top);
            int line = first_font_of(g_looks[LOOK_CREDITS])->line_height;
            if (DAT_00a3c970 > line) {
                DAT_00a3c970 = 0;
                place = dialog->FUN_00629fb0();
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
                if ((unsigned)DAT_00a3c978 < DAT_00a3c97c->buffer->length) {
                    pass_line(DAT_00a3c974);
                    pass_line(DAT_00a3c978);
                } else {
                    DAT_00a3c974 = 0;
                    RECT inside = dialog->FUN_00629fb0();
                    {
                        RECT piece = found_piece(g_looks[0], 1);
                        inside.top += piece.bottom - piece.top;
                    }
                    {
                        RECT piece = found_piece(g_looks[0], 2);
                        inside.bottom += piece.top - piece.bottom;
                    }
                    DAT_00a3c978 = 0;
                    int lines = (inside.bottom - inside.top) / line + 1;
                    while (lines--) {
                        while (DAT_00a3c97c->own_char(DAT_00a3c978) != 0
                               && DAT_00a3c97c->own_char(DAT_00a3c978) != '\n')
                            DAT_00a3c978++;
                        if (DAT_00a3c97c->own_char(DAT_00a3c978) == 0)
                            break;
                        DAT_00a3c978++;
                    }
                }
                WideText part;
                dialog->FUN_0062afc0(CREDITS_TEXT,
                                     DAT_00a3c97c->middle(&part, DAT_00a3c974,
                                                          DAT_00a3c978 - DAT_00a3c974));
                part.destroy();
            }
        }
        break;
    }
    return default_dialog_procedure(dialog, message, a, b);
}

extern "C" int __stdcall FUN_00626090(Dialog *dialog)
{
    RECT place = {0, 0, 0, 0};
    place = dialog->FUN_00629fb0();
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
    Class_0073b3c8 *movie = (Class_0073b3c8 *)allocate_cleared(sizeof *movie);
    movie = movie ? movie->construct() : 0;
    if (!movie->FUN_0062c320("credits", 0x90010000, 0, &place, dialog, CREDITS_MOVIE))
        return 0;
    Class_0073b100 *shown = (Class_0073b100 *)allocate_cleared(sizeof *shown);
    if (shown) {
        shown->construct();
        set_vftable(shown, &Class_0073b100::vftable);
    } else
        shown = 0;
    WideText *text = (WideText *)allocate_cleared(sizeof *text);
    if (text) {
        text->buffer = 0;
        text->init();
        DAT_00a3c97c = text;
    } else
        DAT_00a3c97c = 0;
    int line = called_font_of(g_looks[LOOK_CREDITS])->line_height;
    called_font_of(g_looks[LOOK_CREDITS]);
    // As many whole lines as there's room for, and as many empty ones before the text and after it
    place.bottom = ((place.bottom - place.top - 12) / line + 1) * line + place.top;
    int lines = (place.bottom - place.top) / line;
    int i;
    for (i = 0; i < lines; i++)
        DAT_00a3c97c->append(DAT_00745ccc);
    place.top += 6;
    place.bottom += 6;
    if (FUN_00626590(DAT_00a3c97c)
        && shown->FUN_006357c0(0x90800805, &place, dialog, CREDITS_TEXT, g_looks[LOOK_CREDITS])) {
        for (i = 0; i < lines; i++)
            DAT_00a3c97c->append(DAT_00745ccc);
        int end = 0;
        for (i = 0; i < lines + 1; i++) {
            while (DAT_00a3c97c->own_char(end) != 0 && DAT_00a3c97c->own_char(end) != '\n')
                end++;
            if (DAT_00a3c97c->own_char(end) == 0)
                break;
            end++;
        }
        DAT_00a3c974 = 0;
        DAT_00a3c978 = end;
        WideText part;
        dialog->FUN_0062afc0(CREDITS_TEXT, DAT_00a3c97c->left(&part, end));
        part.destroy();
        return 1;
    }
    let_go_text(DAT_00a3c97c);
    return 0;
}

extern "C" int __stdcall FUN_00626590(WideText *text)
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
    CreditsFile file;
    file.FUN_006f54f0();
    ByteText path;
    int opened = file.open(resource_name(&path, 0x1a00, "credits.txt")->buffer->text, 1);
    path.destroy();
    if (opened) {
        while (!(file.status & 1)) {
            line = FUN_00626cd0(&file, buffer);
            if (!line)
                break;
            if (_wcsnicmp(line, L"group", 5) == 0) {
                while (_wcsnicmp(line, L"group", 5) == 0) {
                    name.assign(line + 6);
                    WideText start, whole;
                    all.append(LS_00716ea0(&whole, LS_00716f50(&start, DAT_00748800, &name),
                                           DAT_00745ccc)->buffer->text);
                    whole.destroy();
                    start.destroy();
                    lines++;
                    line = FUN_00626cd0(&file, buffer);
                    if (!line)
                        goto failed;
                }
                if (_wcsicmp(line, L"{") != 0)
                    goto failed;
                line = FUN_00626cd0(&file, buffer);
                if (!line)
                    goto failed;
                while (_wcsicmp(line, L"}") != 0) {
                    all.append(DAT_00751d6c);
                    all.append(line);
                    all.append(DAT_00745ccc);
                    lines++;
                    line = FUN_00626cd0(&file, buffer);
                    if (!line)
                        break;
                }
                all.append(DAT_00745ccc);
                lines++;
            }
        }
    }
    if (all.buffer->length == 0)
        goto failed;
    text->append(all.buffer->text);
    file.FUN_006f5910();
    unused.release();
    name.release();
    all.release();
    return 1;
failed:
    file.FUN_006f5910();
    unused.release();
    name.release();
    all.release();
    return 0;
}
