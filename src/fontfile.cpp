// A font made as a file with fonts has it (0x65de70), rewritten in Lost Souls
// for characters of UTF-16: Windows says how wide each is and, for that takes
// long, the widths are kept in files of the data directory's FontsCache.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "widgets.h"
#include "settings.h"
#include "stream.h"
#include "index.h"
#include "names.h"

extern "C" HINSTANCE DAT_00a6a104;      // the texts' module
extern "C" float DAT_00a3d2dc;          // the height a dialog's units are scaled by
extern "C" WCHAR *LSDAT_00a6017c;       // room for a text's characters,
extern "C" int LSDAT_00a60180;          // and for how many
extern "C" const char LSDAT_00771484[]; // the setting: whether the widths are kept
extern "C" const char LSDAT_00771494[]; // the files they are kept in,
extern "C" const char LSDAT_007714a8[]; // and a new one's name
extern "C" Class_0073d078 *__stdcall FUN_006ff0e0(Class_0073d078 *stream, Type_006fe590 *out);

enum {
    CHARACTERS = 0x10000,
    MAGIC_WIDTHS = 0x1004346,           // "FC", 0, 1
    SETTINGS_KEY = 0x1f37,              // the texts in the program: the settings' key, and
    CHARSET = 0x1f38                    // the characters' set a font is asked for with
};

// The widths from the file for this font: 0 if there's none
extern "C" int __stdcall LS_0066fb70(int *widths, short height, short weight, int italic,
                                     int charset, const char *font)
{
    Type_006fe590 name;
    name.field_0 = 0;
    name.init();
    int search = DAT_00759f58.FUN_006fcd00(LSDAT_00771494, &name);
    if (search >= 0) {
        do {
            Class_0073cfb0 stream;
            Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof *file);
            stream.FUN_006eee00(file ? file->FUN_006f5730(name.field_0->field_c, MODE_READ) : 0);
            Type_006fe590 text;
            text.field_0 = 0;
            text.init();
            int magic;
            stream.FUN_006f4590(&magic, 4);
            if (magic == MAGIC_WIDTHS) {
                short its_height;
                short its_weight;
                int its_italic;
                int its_charset;        // not compared
                char its_font[512];
                stream.FUN_006f4590(&its_height, 2);
                stream.FUN_006f4590(&its_weight, 2);
                stream.FUN_006f4590(&its_italic, 4);
                stream.FUN_006f4590(&its_charset, 4);
                FUN_006ff0e0(&stream, &text);
                strcpy(its_font, text.field_0->field_c);
                text.release();
                if (its_height == height && its_weight == weight && its_italic == italic
                    && strcmp(its_font, font) == 0) {
                    stream.FUN_006f4590(widths, CHARACTERS * sizeof *widths);
                    stream.FUN_006eeed0();
                    name.release();
                    return 1;
                }
            } else {
                text.release();
            }
            stream.FUN_006eeed0();
        } while (!DAT_00759f58.FUN_006fd0b0(search, &name));
        DAT_00759f58.FUN_006fd2d0(search);
    }
    name.release();
    return 0;
}

// And written to a new one
extern "C" void __stdcall LS_0066fd80(const int *widths, short height, short weight, int italic,
                                      int charset, const char *font)
{
    Class_0073cfb0 stream;
    Type_006fe590 name;
    Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof *file);
    Class_0073d078 *opened = 0;
    if (file) {
        DAT_00759f58.FUN_006fd3c0(&name, LSDAT_007714a8);
        opened = file->FUN_006f5730(name.field_0->field_c, MODE_WRITE);
    }
    stream.FUN_006eee00(opened);
    if (file)
        name.release();
    int magic = MAGIC_WIDTHS;
    stream.FUN_006f4990(&magic, 4);
    stream.FUN_006f4990(&height, 2);
    stream.FUN_006f4990(&weight, 2);
    stream.FUN_006f4990(&italic, 4);
    stream.FUN_006f4990(&charset, 4);
    Type_006fe590 text;
    text.make(font);
    int length = strlen(text.field_0->field_c);
    stream.FUN_006f4990(&length, 4);
    if (length)
        stream.FUN_006f4990(text.field_0->field_c, length);
    text.release();
    stream.FUN_006f4990(widths, CHARACTERS * sizeof *widths);
    stream.FUN_006eeed0();
}

// A text the program has, by its number
static __forceinline void program_text(Type_006fe590 *text, unsigned id)
{
    char own[256];
    unsigned length = LoadStringA(DAT_00a6a104, id, own, 255);
    text->FUN_006fe590(length);
    memcpy(text->field_0->field_c, own, length);
    text->field_0->field_8 = length;
    text->field_0->field_c[length] = 0;
}

// The characters' widths in a font: kept ones, or Windows' own, which are kept
extern "C" void __stdcall LS_0066f940(HDC dc, int *widths, int height, int weight, int italic,
                                      int charset, const char *font)
{
    Type_006fe590 key;
    program_text(&key, SETTINGS_KEY);
    Type_005f4bf0 settings(key.field_0->field_c);
    key.release();
    int keep = settings.read_or(LSDAT_00771484, 1);
    if (keep && LS_0066fb70(widths, height, weight, italic, charset, font))
        return;
    for (int i = 0; i < CHARACTERS - 1; i++)
        GetCharWidthW(dc, i, i, &widths[i]);
    widths[CHARACTERS - 1] = 0;
    if (keep)
        LS_0066fd80(widths, height, weight, italic, charset, font);
}

static __forceinline void white_on_black(HDC dc)
{
    SetBkColor(dc, 0);
    SetTextColor(dc, 0xffffff);
    SetBkMode(dc, OPAQUE);
    SetMapMode(dc, MM_TEXT);
}

int Type_0065de70::FUN_0065de70(Class_0073d078 *stream, int length)
{
    char font[260];
    stream->FUN_006f4590(font, length);
    font[length] = 0;
    if (LSDAT_00a60180 < 260) {
        if (LSDAT_00a6017c) {
            FUN_0071e2bc(LSDAT_00a6017c);
            LSDAT_00a6017c = 0;
        }
        LSDAT_00a6017c = (WCHAR *)FUN_006f32e0(260 * sizeof(WCHAR));
        LSDAT_00a60180 = 260;
    }
    // (nothing reads it)
    MultiByteToWideChar(0, 0, font, -1, LSDAT_00a6017c, 260);
    short weight;
    BYTE italic;
    stream->FUN_006f4590(&length, 2);   // its height, in a dialog's units
    stream->FUN_006f4590(&weight, 2);
    stream->FUN_006f4590(&italic, 1);
    stream->FUN_006f4590(&field_52064, 1);
    stream->FUN_006f4590(&field_52065, 1);
    stream->FUN_006f4590(&field_48, 4);
    stream->FUN_006f4590(&field_4c, 4);
    if (!stream->good())
        return 0;
    Type_006fe590 key;
    program_text(&key, SETTINGS_KEY);
    Type_005f4bf0 settings(key.field_0->field_c);
    key.release();
    int height = (int)((short)length * DAT_00a3d2dc);
    Type_006fe590 name;
    program_text(&name, CHARSET);
    int charset = settings.read_or(name.field_0->field_c, 1);
    name.release();
    field_4 = CreateFontA(-(short)height, 0, 0, 0, weight, italic, 0, 0, charset, 0, 0, 0, 0, font);
    SelectObject(field_0, field_4);
    GetTextMetricsA(field_0, &field_8);
    field_52070 = (BYTE)field_8.tmAscent;
    field_52071 = (BYTE)field_8.tmDescent;
    int *widths = (int *)FUN_006f32e0(CHARACTERS * sizeof(int));
    if (!widths)
        return 0;
    LS_0066f940(field_0, widths, height, weight, italic, charset, font);
    white_on_black(field_0);
    field_40 = 0;
    widths[0xf0] = widths[0x20];
    field_58 = 0;
    int all = 0;
    for (int i = 1; i < CHARACTERS; i++) {
        int width = ++widths[i];
        all += width;
        if (field_58 < width)
            field_58 = width;
        field_5c[i].field_2 = (BYTE)widths[i];
    }
    field_52068 = 0;
    field_52060 = field_8.tmHeight;
    field_5206c = (field_8.tmHeight + size(field_52065)) * (all + size(field_52064) * (CHARACTERS - 1));
    field_5c[0].field_3 = 0xffff;
    field_5c[0].field_2 = (BYTE)widths[0];
    field_50060[0] = 1;
    field_5c[1].field_2 = (BYTE)(field_58 - GetTextCharacterExtra(field_0));
    // How a character's bits are read
    field_44 = (BITMAPINFO *)FUN_006f32e0(sizeof(BITMAPINFOHEADER) + 2 * sizeof(RGBQUAD));
    white_on_black(field_0);
    SetTextAlign(field_0, 0x820);
    field_44->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    field_44->bmiHeader.biWidth = field_58;
    field_44->bmiHeader.biHeight = field_8.tmHeight;
    field_44->bmiHeader.biPlanes = 1;
    field_44->bmiHeader.biBitCount = 1;
    field_44->bmiHeader.biCompression = BI_RGB;
    FUN_0071e2bc(widths);
    return 1;
}
