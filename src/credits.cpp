// The credits: their window over the one behind them, their text read and
// scrolled up a line at a time (what ends them is in src/briefing.cpp)
#include <windows.h>
#include <string.h>
#include "credits.h"
#include "dialog.h"
#include "looks.h"
#include "names.h"
#include "stream.h"

extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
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
class __declspec(novtable) CreditsFile : public Class_0073d0b4 {
public:
    BYTE unknown_38[8];
};

// The font of a look's first state, or 0
static __forceinline Type_0065de70 *font_of(Class_0073c898 *look)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(0, &found.field_0);
    int font = found.field_0->field_8.FUN_00494e60();
    if (font < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The same, its state let go of by a call
static __forceinline Type_0065de70 *called_font_of(Class_0073c898 *look)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(0, &found.field_0);
    int font = found.field_0->field_8.FUN_00494e60();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The same, its number read inline
static __forceinline Type_0065de70 *first_font_of(Class_0073c898 *look)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(0, &found.field_0);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// One of the pieces of a look's first state, that let go of by a call
static __forceinline const RECT &called_piece(Class_0073c898 *look, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(0, &found.field_0);
    const RECT &piece = found.field_0->field_10[index];
    found.FUN_006cde90();
    return piece;
}

// The same, the state looked up inline
static __forceinline const RECT &found_piece(Class_0073c898 *look, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(0, found);
    const RECT &piece = found.field_0->field_10[index];
    found.FUN_006cde90();
    return piece;
}

static __forceinline void let_go_text(LSType_00715ff0 *text)
{
    if (text) {
        text->destroy();
        FUN_0071e2bc(text);
    }
}

extern "C" Class_0073b1bc *__stdcall FUN_00625620(Class_0073b1bc *background)
{
    RECT place = {0, 0, 0, 0};
    int line = font_of(DAT_00a3d2ec[LOOK_CREDITS])->field_52060;
    font_of(DAT_00a3d2ec[LOOK_CREDITS]);
    place.left = (int)(DAT_00a3d238 * 90 * (1 / 640.0f));
    place.top = (int)(DAT_00a3d23c * 40 * (1 / 480.0f));
    place.right = place.left - (int)(DAT_00a3d238 * -0.6000000000000001);
    place.bottom = place.top - (int)(DAT_00a3d23c * -0.6) / line * line + 12;
    Class_0073c898 *look = DAT_00a3d2ec[0];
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
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);
    window = window ? window->FUN_00626e10(0x10400101, &place, look) : 0;
    if (DAT_00a3c968)
        DAT_00a3c968->FUN_00462c20();
    DAT_00a3c968 = window;
    if (window->FUN_00629420(FUN_006259f0, 0, 1, 0) == 1) {
        Class_0073b1bc *old = DAT_00a3c964;
        DAT_00a3c964 = background;
        if (background)
            background->field_4++;
        if (old)
            old->FUN_00462c20();
        window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);
        window = window ? window->FUN_00626e10(0x10400101, &place, DAT_00a3d2ec[LOOK_CREDITS_WINDOW]) : 0;
        window->FUN_00629420(FUN_00625900, 0, 0, 0);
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
extern "C" int __stdcall FUN_006259f0(Class_0073b1bc *dialog, unsigned message, int a, int b)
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
        ((Class_0073b3c8 *)dialog->FUN_0062a140(CREDITS_MOVIE))->field_88.FUN_00678800();
        if (DAT_00a3c964) {
            if (DAT_00a3c964->FUN_00546c50_s3())
                DAT_00a3c964->FUN_006278e0(-1);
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
            dialog->FUN_006278e0(-1);
            if (DAT_00a3c968) {
                if (DAT_00a3c968->FUN_00546c50_s3())
                    DAT_00a3c968->FUN_006278e0(-1);
                if (DAT_00a3c968)
                    DAT_00a3c968->FUN_00462c20();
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
            RECT place = dialog->FUN_0062a140(CREDITS_TEXT)->field_20;
            place.top -= 2;
            Class_0073c8d0 *shown = dialog->FUN_0062a140(CREDITS_TEXT);
            shown->FUN_00667b20(place.left - shown->field_20.left, place.top - shown->field_20.top);
            int line = first_font_of(DAT_00a3d2ec[LOOK_CREDITS])->field_52060;
            if (DAT_00a3c970 > line) {
                DAT_00a3c970 = 0;
                place = dialog->FUN_00629fb0();
                Class_0073c898 *look = DAT_00a3d2ec[0];
                {
                    RECT piece = look->freed_piece(0, 3);
                    place.left += piece.right - piece.left;
                }
                {
                    RECT piece = look->freed_piece(0, 1);
                    place.top += piece.bottom - piece.top + 6;
                }
                shown = dialog->FUN_0062a140(CREDITS_TEXT);
                shown->FUN_00667b20(place.left - shown->field_20.left,
                                    place.top - shown->field_20.top);
                if ((unsigned)DAT_00a3c978 < DAT_00a3c97c->field_0->field_8) {
                    pass_line(DAT_00a3c974);
                    pass_line(DAT_00a3c978);
                } else {
                    DAT_00a3c974 = 0;
                    RECT inside = dialog->FUN_00629fb0();
                    {
                        RECT piece = found_piece(DAT_00a3d2ec[0], 1);
                        inside.top += piece.bottom - piece.top;
                    }
                    {
                        RECT piece = found_piece(DAT_00a3d2ec[0], 2);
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
                LSType_00715ff0 part;
                dialog->FUN_0062afc0(CREDITS_TEXT,
                                     DAT_00a3c97c->LS_00716c10(&part, DAT_00a3c974,
                                                               DAT_00a3c978 - DAT_00a3c974));
                part.destroy();
            }
        }
        break;
    }
    return FUN_00629760(dialog, message, a, b);
}

extern "C" int __stdcall FUN_00626090(Class_0073b1bc *dialog)
{
    RECT place = {0, 0, 0, 0};
    place = dialog->FUN_00629fb0();
    Class_0073c898 *look = DAT_00a3d2ec[0];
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
    Class_0073b3c8 *movie = (Class_0073b3c8 *)FUN_006f32e0(sizeof *movie);
    movie = movie ? movie->FUN_0062c280() : 0;
    if (!movie->FUN_0062c320("credits", 0x90010000, 0, &place, dialog, CREDITS_MOVIE))
        return 0;
    Class_0073b100 *shown = (Class_0073b100 *)FUN_006f32e0(sizeof *shown);
    if (shown) {
        shown->FUN_006356c0();
        set_vftable(shown, &Class_0073b100::vftable);
    } else
        shown = 0;
    LSType_00715ff0 *text = (LSType_00715ff0 *)FUN_006f32e0(sizeof *text);
    if (text) {
        text->field_0 = 0;
        text->init();
        DAT_00a3c97c = text;
    } else
        DAT_00a3c97c = 0;
    int line = called_font_of(DAT_00a3d2ec[LOOK_CREDITS])->field_52060;
    called_font_of(DAT_00a3d2ec[LOOK_CREDITS]);
    // As many whole lines as there's room for, and as many empty ones before the text and after it
    place.bottom = ((place.bottom - place.top - 12) / line + 1) * line + place.top;
    int lines = (place.bottom - place.top) / line;
    int i;
    for (i = 0; i < lines; i++)
        DAT_00a3c97c->append(DAT_00745ccc);
    place.top += 6;
    place.bottom += 6;
    if (FUN_00626590(DAT_00a3c97c)
        && shown->FUN_006357c0(0x90800805, &place, dialog, CREDITS_TEXT, DAT_00a3d2ec[LOOK_CREDITS])) {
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
        LSType_00715ff0 part;
        dialog->FUN_0062afc0(CREDITS_TEXT, DAT_00a3c97c->LS_00716ca0(&part, end));
        part.destroy();
        return 1;
    }
    let_go_text(DAT_00a3c97c);
    return 0;
}

extern "C" int __stdcall FUN_00626590(LSType_00715ff0 *text)
{
    WCHAR buffer[260];
    LSType_00715ff0 all;
    LSType_00715ff0 name;
    LSType_00715ff0 unused;
    int lines = 0;
    WCHAR *line;
    all.init();
    name.init();
    unused.init();
    CreditsFile file;
    file.FUN_006f54f0();
    Type_006fe590 path;
    int opened = file.FUN_006f59d0(FUN_00462c40(&path, 0x1a00, "credits.txt")->field_0->field_c, 1);
    path.destroy();
    if (opened) {
        while (!(file.field_8 & 1)) {
            line = FUN_00626cd0(&file, buffer);
            if (!line)
                break;
            if (_wcsnicmp(line, L"group", 5) == 0) {
                while (_wcsnicmp(line, L"group", 5) == 0) {
                    name.assign(line + 6);
                    LSType_00715ff0 start, whole;
                    all.append(LS_00716ea0(&whole, LS_00716f50(&start, DAT_00748800, &name),
                                           DAT_00745ccc)->field_0->field_c);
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
    if (all.field_0->field_8 == 0)
        goto failed;
    text->append(all.field_0->field_c);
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
