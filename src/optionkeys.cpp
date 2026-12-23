// The options' page of keys: two lists side by side, the commands' names and
// the keys they have (the window's children 0x537 and 0x51b),
// and a key given to a command by pressing it. The window itself is
// 0x405650's, which isn't written.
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

extern "C" int __stdcall FUN_00459260(int code);
extern "C" const char *__stdcall FUN_004592c0(int code);
extern "C" BYTE DAT_00a3d2a5;           // the key pressed or released

extern "C" void __stdcall FUN_00408730(Class_0073b1bc *window, Type_00759ea8 *options);
extern "C" void __stdcall FUN_004090d0(Class_0073b8b0 *names, Class_0073b8b0 *keys, int line);
extern "C" void __stdcall FUN_00409190(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                       Type_00759ea8 *options, int place, int line);
extern "C" void __stdcall FUN_00409260(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                       Type_00759ea8 *options, int key, int shift);
extern "C" void __stdcall FUN_00409330(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                       Type_00759ea8 *options, int key, int shift, int place);

// The commands shown, by the lines: their places
extern "C" Class_0072b6a0 DAT_00759e88;
extern "C" int DAT_00759ed4;            // a line's key is waited for
extern "C" int DAT_00759ed8;            // the keys have been changed
extern "C" int DAT_00740cc4;            // the place of the command it's for, or -1
extern "C" int DAT_00740cc8;            // and its line
extern "C" const char DAT_00740e38[];
extern "C" const char DAT_00740e54[];

// The word before a command's keys, asked for once
extern "C" BYTE DAT_00759e84;
STATIC_TEXT(DAT_00759e80, FUN_00408c70)

extern "C" BYTE DAT_00759e85;           // bit 0: the array of them is gone
extern "C" void FUN_004086e0()
{
    if (!(DAT_00759e85 & 1)) {
        DAT_00759e85 |= 1;
        set_vftable(&DAT_00759e88, &Class_0072b6b0::vftable);
        if (DAT_00759e88.field_4) {
            FUN_0071e2bc(DAT_00759e88.field_4);
            DAT_00759e88.field_4 = 0;
        }
        set_vftable(&DAT_00759e88, &Class_0072b394::vftable);
    }
}

extern "C" void FUN_004086b0()
{
    DAT_00759e88.field_4 = 0;
    DAT_00759e88.field_10 = 0;
    DAT_00759e88.field_c = 0;
    DAT_00759e88.field_8 = 0;
    set_vftable(&DAT_00759e88, &Class_0072b6a0::vftable);
    atexit(FUN_004086e0);
}

// A string formatted (the string's Format: printf's)
extern "C" void __cdecl LS_00408f00(LSType_00715ff0 *out, const WCHAR *format, ...)
{
    TAKE_ARGUMENTS(format)
    out->LS_00716140(format, ARGUMENTS_AFTER(format));
}

// A command's keys as a text: the key held with it before it, and the
// word that names them where it's asked for
extern "C" void __stdcall FUN_00408990(int place, int key, int shift, LSType_00715ff0 *out, int named)
{
    Text name;
    Text held;
    START_STATIC(DAT_00759e80, DAT_00759e84, 1, FUN_00408c70)
    if (!DAT_00759e80.field_0->field_8)
        look_up_text(&DAT_00759e80, DAT_00740e38);
    if (!key) {
        empty_text(*out);
    } else {
        const char *text;
        if (shift && !(DAT_007422a8[place].field_4 & 8) && (text = FUN_004592c0(shift)) != 0)
            look_up_text(&held, text);
        else
            empty_text(held);
        text = FUN_004592c0(key);
        if (text)
            look_up_text(&name, text);
        else
            empty_text(name);
        if (held.field_0->field_8) {
            if (named)
                LS_00408f00(out, L"%s %s + %s", DAT_00759e80.chars(), held.chars(), name.chars());
            else
                LS_00408f00(out, L"%s + %s", held.chars(), name.chars());
        } else if (named) {
            LS_00408f00(out, L"%s %s", DAT_00759e80.chars(), name.chars());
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
        if (DAT_00767aac[i])
            return 1;
    return DAT_009d0944 != 0;
}

// The bit of the commands shown in a game like this one
static __forceinline unsigned shown_bit(int alone, int many)
{
    return alone ? 0x40 : many ? 0x10 : 0x20;
}

// The two lists filled
extern "C" void __stdcall FUN_00408730(Class_0073b1bc *window, Type_00759ea8 *options)
{
    Text name;
    Text keys;
    Class_0073b8b0 *names = (Class_0073b8b0 *)window->FUN_0062a140(0x537);
    Class_0073b8b0 *given = (Class_0073b8b0 *)window->FUN_0062a140(0x51b);
    if (DAT_00759e88.field_8 > 0)
        DAT_00759e88.field_8 = 0;
    names->FUN_006350c0();
    given->FUN_006350c0();
    int alone = DAT_00745420 == 3;
    int many = many_levels();
    for (int i = 0; i < 210; i++) {
        if (!(DAT_007422a8[i].field_4 & shown_bit(alone, many)))
            continue;
        int line = DAT_00759e88.field_8;
        if (line >= DAT_00759e88.field_8)
            DAT_00759e88.FUN_006c5cd0(line + 1, -1, 1);
        DAT_00759e88.field_4[line] = i;
        look_up_text(&name, DAT_007422a8[i].field_8);
        names->add_last(name.chars());
        FUN_00408990(i, options->field_ac[i].field_4, options->field_ac[i].field_8, &keys, 0);
        given->add_last(keys.chars());
    }
    DAT_00740cc4 = -1;
    DAT_00740cc8 = -1;
    DAT_00759ed4 = 0;
}

// The keys as they are at first
extern "C" void __stdcall FUN_004088b0(Class_0073b1bc *window, Type_00759ea8 *options)
{
    Class_0073b8b0 *names = (Class_0073b8b0 *)window->FUN_0062a140(0x537);
    Class_0073b8b0 *given = (Class_0073b8b0 *)window->FUN_0062a140(0x51b);
    for (int i = 0; i < 210; i++) {
        options->field_ac[i].field_0 = 1;
        options->field_ac[i].field_4 = DAT_007422a8[i].field_c;
        options->field_ac[i].field_8 = DAT_007422a8[i].field_10;
    }
    DAT_00759ed8 = 1;
    int first = given->field_e0;
    int line = given->selection();
    FUN_00408730(window, options);
    if (first != -1) {
        names->FUN_00635320(first);
        given->FUN_00635320(first);
    }
    if (line != -1) {
        names->FUN_00634dc0(line);
        given->FUN_00634dc0(line);
    }
}

// A line of the keys written again
static __forceinline void put_line(Class_0073b8b0 *names, Class_0073b8b0 *keys, int line,
                                   const WCHAR *text)
{
    keys->FUN_006331e0(line);
    keys->insert(line, text, 0);
}
static __forceinline void show_line(Class_0073b8b0 *names, Class_0073b8b0 *keys)
{
    if (names->field_e0 != -1)
        keys->FUN_00635320(names->field_e0);
}

// A key pressed on the page: another line that has it, or the line that waits
// for one
extern "C" void __stdcall FUN_00408ca0(Class_0073b1bc *window, Type_00759ea8 *options, int key)
{
    Class_0073b8b0 *names = (Class_0073b8b0 *)window->FUN_0062a140(0x537);
    Class_0073b8b0 *keys = (Class_0073b8b0 *)window->FUN_0062a140(0x51b);
    int shift = FUN_00459290();
    if (!DAT_00759ed4) {
        if (key != 0xd) {
            FUN_00409260(names, keys, options, DAT_00a3d2a5, shift);
            return;
        }
        int line = names->selection();
        if (line != -1)
            FUN_004090d0(names, keys, line);
        return;
    }
    if (key == 0x1b) {
        FUN_00409190(names, keys, options, DAT_00740cc4, DAT_00740cc8);
        DAT_00740cc4 = -1;
        DAT_00740cc8 = -1;
        DAT_00759ed4 = 0;
        return;
    }
    if (key == 8) {
        options->field_ac[DAT_00740cc4].field_4 = 0;
        options->field_ac[DAT_00740cc4].field_8 = 0;
        if (DAT_00759ed4) {
            FUN_00409190(names, keys, options, DAT_00740cc4, DAT_00740cc8);
            DAT_00759ed4 = 0;
            DAT_00740cc4 = -1;
            DAT_00740cc8 = -1;
        }
        DAT_00759ed8 = 1;
        return;
    }
    int pressed = DAT_00a3d2a5;
    if (FUN_00459260(pressed))
        return;
    if (DAT_007422a8[DAT_00740cc4].field_4 & 4) {
        FUN_00409330(names, keys, options, pressed, shift, DAT_00740cc4);
        options->field_ac[DAT_00740cc4].field_4 = pressed;
        if (DAT_007422a8[DAT_00740cc4].field_4 & 8)
            options->field_ac[DAT_00740cc4].field_8 = 0;
        else
            options->field_ac[DAT_00740cc4].field_8 = shift;
        DAT_00759ed8 = 1;
    } else {
        int other;
        for (other = 0; other < 210; other++)
            if (DAT_007422a8[other].field_4 & 4 && options->field_ac[other].field_4 == pressed
                && (DAT_007422a8[other].field_4 & 8 || shift == options->field_ac[other].field_8))
                break;
        if (other == 210)
            other = -1;
        int many = many_levels();
        if (other == -1
            || (DAT_007422a8[DAT_00740cc4].field_4 & (many ? 0x10 : 0x20)
                && !(DAT_007422a8[other].field_4 & (many ? 0x10 : 0x20)))) {
            options->field_ac[DAT_00740cc4].field_4 = pressed;
            if (DAT_007422a8[DAT_00740cc4].field_4 & 8)
                options->field_ac[DAT_00740cc4].field_8 = 0;
            else
                options->field_ac[DAT_00740cc4].field_8 = shift;
            DAT_00759ed8 = 1;
        }
    }
    if (DAT_00759ed4) {
        int line = DAT_00740cc8;
        int place = DAT_00740cc4;
        {
            Text text;
            FUN_00408990(place, options->field_ac[place].field_4, options->field_ac[place].field_8,
                         &text, 0);
            put_line(names, keys, line, text.chars());
            if (names->selection() == line)
                keys->FUN_00634dc0(line);
            show_line(names, keys);
        }
        DAT_00759ed4 = 0;
        DAT_00740cc8 = -1;
        DAT_00740cc4 = -1;
    }
}

// A line's key waited for
extern "C" void __stdcall FUN_004090d0(Class_0073b8b0 *names, Class_0073b8b0 *keys, int line)
{
    if (line >= DAT_00759e88.field_8)
        return;
    DAT_00740cc8 = line;
    DAT_00740cc4 = DAT_00759e88.field_4[line];
    DAT_00759ed4 = 1;
    keys->FUN_006331e0(line);
    Text text;
    look_up_text(&text, DAT_00740e54);
    keys->insert(line, text.chars(), 0);
    keys->FUN_00634dc0(line);
    show_line(names, keys);
}

// A line's keys written again as they are
extern "C" void __stdcall FUN_00409190(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                       Type_00759ea8 *options, int place, int line)
{
    Text text;
    FUN_00408990(place, options->field_ac[place].field_4, options->field_ac[place].field_8, &text, 0);
    put_line(names, keys, line, text.chars());
    if (names->selection() == line)
        keys->FUN_00634dc0(line);
    show_line(names, keys);
}

// The next line whose command has these keys selected, from the selected on
// and around
extern "C" void __stdcall FUN_00409260(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                       Type_00759ea8 *options, int key, int shift)
{
    int selected = names->selection();
    int first = 1;
    for (int line = selected + 1; first || line < selected; line++) {
        if (line >= DAT_00759e88.field_8) {
            line = -1;
            first = 0;
            continue;
        }
        int place = DAT_00759e88.field_4[line];
        if (options->field_ac[place].field_4 == key
            && (DAT_007422a8[place].field_4 & 8 || options->field_ac[place].field_8 == shift)) {
            names->FUN_00634dc0(line);
            names->FUN_00633b60(line);
            keys->FUN_00634dc0(line);
            keys->FUN_00633b60(line);
        }
    }
}

// Keys taken from the other commands that have them
extern "C" void __stdcall FUN_00409330(Class_0073b8b0 *names, Class_0073b8b0 *keys,
                                       Type_00759ea8 *options, int key, int shift, int place)
{
    for (int line = 0; line < DAT_00759e88.field_8; line++) {
        int other = DAT_00759e88.field_4[line];
        if (other == place || options->field_ac[other].field_4 != key)
            continue;
        if (!(DAT_007422a8[other].field_4 & 8) && options->field_ac[other].field_8 != shift)
            continue;
        options->field_ac[other].field_4 = 0;
        options->field_ac[DAT_00759e88.field_4[line]].field_8 = 0;
        other = DAT_00759e88.field_4[line];
        Text text;
        FUN_00408990(other, options->field_ac[other].field_4, options->field_ac[other].field_8,
                     &text, 0);
        put_line(names, keys, line, text.chars());
        if (names->selection() == line)
            keys->FUN_00634dc0(line);
        show_line(names, keys);
    }
}
