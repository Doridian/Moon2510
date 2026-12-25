// A font made as a file with fonts has it (GameFont::load), rewritten in Lost Souls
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

extern "C" HINSTANCE g_instance;        // the texts' module
extern "C" float g_dialog_unit_scale;   // the height a dialog's units are scaled by
extern "C" WCHAR *g_text_characters_room;  // room for a text's characters,
extern "C" int g_text_room_length;      // and for how many
extern "C" const char g_use_fonts_cache_name[]; // the setting: whether the widths are kept
extern "C" const char LSDAT_00771494[]; // the files they are kept in,
extern "C" const char LSDAT_007714a8[]; // and a new one's name
extern "C" Stream *__stdcall read_string(Stream *stream, ByteText *out);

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
    ByteText name;
    name.buffer = 0;
    name.init();
    int search = g_index.find_first(LSDAT_00771494, &name);
    if (search >= 0) {
        do {
            ObjectStream stream;
            IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof *file);
            stream.construct_on(file ? file->construct_opened(name.buffer->text, MODE_READ) : 0);
            ByteText text;
            text.buffer = 0;
            text.init();
            int magic;
            stream.read(&magic, 4);
            if (magic == MAGIC_WIDTHS) {
                short its_height;
                short its_weight;
                int its_italic;
                int its_charset;        // not compared
                char its_font[512];
                stream.read(&its_height, 2);
                stream.read(&its_weight, 2);
                stream.read(&its_italic, 4);
                stream.read(&its_charset, 4);
                read_string(&stream, &text);
                strcpy(its_font, text.buffer->text);
                text.release();
                if (its_height == height && its_weight == weight && its_italic == italic
                    && strcmp(its_font, font) == 0) {
                    stream.read(widths, CHARACTERS * sizeof *widths);
                    stream.destruct_called();
                    name.release();
                    return 1;
                }
            } else {
                text.release();
            }
            stream.destruct_called();
        } while (!g_index.find_next(search, &name));
        g_index.find_close(search);
    }
    name.release();
    return 0;
}

// And written to a new one
extern "C" void __stdcall LS_0066fd80(const int *widths, short height, short weight, int italic,
                                      int charset, const char *font)
{
    ObjectStream stream;
    ByteText name;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof *file);
    Stream *opened = 0;
    if (file) {
        g_index.next_numbered_name(&name, LSDAT_007714a8);
        opened = file->construct_opened(name.buffer->text, MODE_WRITE);
    }
    stream.construct_on(opened);
    if (file)
        name.release();
    int magic = MAGIC_WIDTHS;
    stream.write(&magic, 4);
    stream.write(&height, 2);
    stream.write(&weight, 2);
    stream.write(&italic, 4);
    stream.write(&charset, 4);
    ByteText text;
    text.make(font);
    int length = strlen(text.buffer->text);
    stream.write(&length, 4);
    if (length)
        stream.write(text.buffer->text, length);
    text.release();
    stream.write(widths, CHARACTERS * sizeof *widths);
    stream.destruct_called();
}

// A text the program has, by its number
static __forceinline void program_text(ByteText *text, unsigned id)
{
    char own[256];
    unsigned length = LoadStringA(g_instance, id, own, 255);
    text->make_buffer(length);
    memcpy(text->buffer->text, own, length);
    text->buffer->length = length;
    text->buffer->text[length] = 0;
}

// The characters' widths in a font: kept ones, or Windows' own, which are kept
extern "C" void __stdcall LS_0066f940(HDC dc, int *widths, int height, int weight, int italic,
                                      int charset, const char *font)
{
    ByteText key;
    program_text(&key, SETTINGS_KEY);
    SettingsKey settings(key.buffer->text);
    key.release();
    int keep = settings.read_or(g_use_fonts_cache_name, 1);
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

int GameFont::load(Stream *stream, int length)
{
    char font[260];
    stream->read(font, length);
    font[length] = 0;
    if (g_text_room_length < 260) {
        if (g_text_characters_room) {
            deallocate(g_text_characters_room);
            g_text_characters_room = 0;
        }
        g_text_characters_room = (WCHAR *)allocate_cleared(260 * sizeof(WCHAR));
        g_text_room_length = 260;
    }
    // (nothing reads it)
    MultiByteToWideChar(0, 0, font, -1, g_text_characters_room, 260);
    short weight;
    BYTE italic;
    stream->read(&length, 2);           // its height, in a dialog's units
    stream->read(&weight, 2);
    stream->read(&italic, 1);
    stream->read(&shadow_x, 1);
    stream->read(&shadow_y, 1);
    stream->read(&text_colour, 4);
    stream->read(&shadow_colour, 4);
    if (!stream->good())
        return 0;
    ByteText key;
    program_text(&key, SETTINGS_KEY);
    SettingsKey settings(key.buffer->text);
    key.release();
    int height = (int)((short)length * g_dialog_unit_scale);
    ByteText name;
    program_text(&name, CHARSET);
    int charset = settings.read_or(name.buffer->text, 1);
    name.release();
    windows_font = CreateFontA(-(short)height, 0, 0, 0, weight, italic, 0, 0, charset, 0, 0, 0, 0, font);
    SelectObject(device_context, windows_font);
    GetTextMetricsA(device_context, &text_metrics);
    ascent = (BYTE)text_metrics.tmAscent;
    descent = (BYTE)text_metrics.tmDescent;
    int *widths = (int *)allocate_cleared(CHARACTERS * sizeof(int));
    if (!widths)
        return 0;
    LS_0066f940(device_context, widths, height, weight, italic, charset, font);
    white_on_black(device_context);
    glyph_bitmap = 0;
    widths[0xf0] = widths[0x20];
    widest_glyph = 0;
    int all = 0;
    for (int i = 1; i < CHARACTERS; i++) {
        int width = ++widths[i];
        all += width;
        if (widest_glyph < width)
            widest_glyph = width;
        glyphs[i].glyph_width = (BYTE)widths[i];
    }
    last_texture = 0;
    line_height = text_metrics.tmHeight;
    glyphs_area = (text_metrics.tmHeight + size(shadow_y)) * (all + size(shadow_x) * (CHARACTERS - 1));
    glyphs[0].texture_index = 0xffff;
    glyphs[0].glyph_width = (BYTE)widths[0];
    drawn_glyphs[0] = 1;
    glyphs[1].glyph_width = (BYTE)(widest_glyph - GetTextCharacterExtra(device_context));
    // How a character's bits are read
    bitmap_format = (BITMAPINFO *)allocate_cleared(sizeof(BITMAPINFOHEADER) + 2 * sizeof(RGBQUAD));
    white_on_black(device_context);
    SetTextAlign(device_context, 0x820);
    bitmap_format->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmap_format->bmiHeader.biWidth = widest_glyph;
    bitmap_format->bmiHeader.biHeight = text_metrics.tmHeight;
    bitmap_format->bmiHeader.biPlanes = 1;
    bitmap_format->bmiHeader.biBitCount = 1;
    bitmap_format->bmiHeader.biCompression = BI_RGB;
    deallocate(widths);
    return 1;
}
