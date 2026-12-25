// The part of Windows' GDI that src/ draws its texts' characters with: a
// memory context, pictures of one bit a pixel, and a font (font.h). A colour
// is a dot that's set, or black, one that isn't.
#include "windows_objects.h"
#include "error.h"
#include "font.h"
#include <stdlib.h>
#include <string.h>

using namespace platform;

namespace {

// What SelectObject takes; none is ever let go of but with its context, as
// src/ deletes none
struct Drawing {
    enum Kind { BITMAP, FONT, BRUSH };
    explicit Drawing(Kind kind) : kind(kind) {}
    Kind kind;
    Picture picture;                    // BITMAP
    Font *font = 0;                     // FONT: null with no file for it,
    int height = 0;                     // which has boxes of this height then
    int page = 0;                       // and the code page of its characters in bytes
    bool set = false;                   // BRUSH: whether it isn't black
};

struct Context {
    Context()
    {
        static Drawing bitmap(Drawing::BITMAP), font(Drawing::FONT), brush(Drawing::BRUSH);
        if (!bitmap.picture.width) {
            bitmap.picture = Picture(1, 1);
            font.height = 16;
        }
        chosen[Drawing::BITMAP] = &bitmap;
        chosen[Drawing::FONT] = &font;
        chosen[Drawing::BRUSH] = &brush;
    }
    Picture &picture() { return chosen[Drawing::BITMAP]->picture; }
    const Drawing &font() const { return *chosen[Drawing::FONT]; }

    Drawing *chosen[3];
    COLORREF text = 0;
    COLORREF behind = 0xffffff;
    int mode = OPAQUE;
};

Context *context_of(HDC dc) { return (Context *)dc; }

int box_width(const Drawing &font) { return font.height / 2 + 1; }

int width_of(const Drawing &font, char16_t c) { return font.font ? font.font->advance(c) : box_width(font); }

void fill(Picture *picture, int left, int top, int right, int bottom, bool set)
{
    left = left < 0 ? 0 : left;
    top = top < 0 ? 0 : top;
    right = right > picture->width ? picture->width : right;
    bottom = bottom > picture->height ? picture->height : bottom;
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++)
            picture->set(x, y, set);
}

void draw_text(Context *context, int x, int y, const char16_t *text, int length)
{
    const Drawing &font = context->font();
    int height = font.font ? font.font->metrics().height : font.height;
    Picture &picture = context->picture();
    for (int i = 0; i < length; i++) {
        int width = width_of(font, text[i]);
        if (context->mode == OPAQUE)
            fill(&picture, x, y, x + width, y + height, context->behind != 0);
        // The dots a character sets take the text's colour; black ones on
        // black, which is all src/ hasn't got, aren't drawn
        if (context->text) {
            if (font.font)
                font.font->draw(text[i], &picture, x, y);
            else if (text[i] != ' ') {
                fill(&picture, x + 1, y + height / 5, x + width - 1, y + height * 4 / 5, true);
                fill(&picture, x + 2, y + height / 5 + 1, x + width - 2, y + height * 4 / 5 - 1, false);
            }
        }
        x += width;
    }
}

}

extern "C" {

HDC CreateCompatibleDC(HDC) { return (HDC)new Context; }

BOOL DeleteDC(HDC dc)
{
    delete context_of(dc);
    return TRUE;
}

// --- what's drawn with --------------------------------------------------------------

// Rows of whole 16 bits, in and out
HBITMAP CreateBitmap(int width, int height, UINT planes, UINT bits, const void *data)
{
    if (width <= 0 || height <= 0 || width > 0x4000 || height > 0x4000 || planes != 1 || bits != 1)
        return 0;
    Drawing *made = new Drawing(Drawing::BITMAP);
    made->picture = Picture(width, height);
    if (data)
        for (int y = 0; y < height; y++)
            memcpy(&made->picture.bits[(size_t)y * made->picture.across],
                   (const BYTE *)data + (size_t)y * ((width + 15) / 16 * 2), made->picture.across);
    return (HBITMAP)made;
}

LONG GetBitmapBits(HBITMAP bitmap, LONG size, void *bits)
{
    const Picture &picture = ((Drawing *)bitmap)->picture;
    int across = (picture.width + 15) / 16 * 2;
    LONG done = 0;
    for (int y = 0; y < picture.height && done + across <= size; y++, done += across) {
        BYTE *row = (BYTE *)bits + done;
        memset(row, 0, across);
        memcpy(row, &picture.bits[(size_t)y * picture.across], picture.across);
    }
    return done;
}

HBRUSH CreateSolidBrush(COLORREF color)
{
    Drawing *made = new Drawing(Drawing::BRUSH);
    made->set = color != 0;
    return (HBRUSH)made;
}

HFONT CreateFontA(int height, int width, int, int, int weight, DWORD italic, DWORD, DWORD,
                  DWORD charset, DWORD, DWORD, DWORD, DWORD, LPCSTR face)
{
    Drawing *made = new Drawing(Drawing::FONT);
    made->font = make_font({face ? face : "", height, width, weight >= 600, italic != 0});
    made->height = height < 0 ? -height * 9 / 8 : height ? height : 16;
    made->page = charset == EASTEUROPE_CHARSET ? 1250 : 0;
    static bool told;
    if (!made->font && !told) {
        told = true;
        log_line("could not load a font: %s", last_error());
        ask("Moon2510", "No font was found, so text will be shown as boxes.\n\n"
                        "Install Arial or Liberation Sans, or copy the font files to the \"fonts\" folder"
                        " next to moon2510.ini, then restart the game.");
    }
    return (HFONT)made;
}

HGDIOBJ SelectObject(HDC dc, HGDIOBJ object)
{
    if (!dc || !object)
        return 0;
    Drawing *given = (Drawing *)object;
    Drawing *&place = context_of(dc)->chosen[given->kind];
    Drawing *before = place;
    place = given;
    return before;
}

COLORREF SetTextColor(HDC dc, COLORREF color)
{
    COLORREF before = context_of(dc)->text;
    context_of(dc)->text = color;
    return before;
}

COLORREF SetBkColor(HDC dc, COLORREF color)
{
    COLORREF before = context_of(dc)->behind;
    context_of(dc)->behind = color;
    return before;
}

int SetBkMode(HDC dc, int mode)
{
    int before = context_of(dc)->mode;
    context_of(dc)->mode = mode;
    return before;
}

// Pixels, and a text's upper left corner at the place given: all that src/ sets
int SetMapMode(HDC, int) { return MM_TEXT; }
UINT SetTextAlign(HDC, UINT) { return 0; }
int GetTextCharacterExtra(HDC) { return 0; }

// --- drawn ------------------------------------------------------------------------------

BOOL SetPixelV(HDC dc, int x, int y, COLORREF color)
{
    context_of(dc)->picture().set(x, y, color != 0);
    return TRUE;
}

int FillRect(HDC dc, const RECT *place, HBRUSH brush)
{
    fill(&context_of(dc)->picture(), place->left, place->top, place->right, place->bottom,
         brush && ((Drawing *)brush)->set);
    return 1;
}

// Only made black, which needs no other context
BOOL BitBlt(HDC dc, int x, int y, int width, int height, HDC, int, int, DWORD how)
{
    if (how != BLACKNESS)
        return FALSE;
    fill(&context_of(dc)->picture(), x, y, x + width, y + height, false);
    return TRUE;
}

BOOL TextOutW(HDC dc, int x, int y, LPCWSTR text, int length)
{
    draw_text(context_of(dc), x, y, (const char16_t *)text, length);
    return TRUE;
}

BOOL TextOutA(HDC dc, int x, int y, LPCSTR text, int length)
{
    std::u16string wide;
    for (int i = 0; i < length; i++)
        wide += wide_of((unsigned char)text[i], context_of(dc)->font().page);
    draw_text(context_of(dc), x, y, wide.data(), length);
    return TRUE;
}

// --- measured, and read back -------------------------------------------------------------

BOOL GetTextMetricsA(HDC dc, TEXTMETRICA *metrics)
{
    const Drawing &font = context_of(dc)->font();
    memset(metrics, 0, sizeof *metrics);
    if (font.font) {
        const FontMetrics &from = font.font->metrics();
        metrics->tmHeight = from.height;
        metrics->tmAscent = from.ascent;
        metrics->tmDescent = from.descent;
        metrics->tmInternalLeading = from.internal_leading;
        metrics->tmExternalLeading = from.external_leading;
        metrics->tmAveCharWidth = from.average_width;
        metrics->tmMaxCharWidth = from.widest;
        metrics->tmWeight = from.weight;
    } else {
        metrics->tmHeight = font.height;
        metrics->tmAscent = font.height * 4 / 5;
        metrics->tmDescent = font.height - metrics->tmAscent;
        metrics->tmAveCharWidth = metrics->tmMaxCharWidth = box_width(font);
    }
    return TRUE;
}

BOOL GetCharWidthW(HDC dc, UINT first, UINT last, int *widths)
{
    for (; first <= last; first++)
        *widths++ = width_of(context_of(dc)->font(), (char16_t)first);
    return TRUE;
}

// One bit a pixel, from the last row up, in rows of whole 32 bits
int GetDIBits(HDC, HBITMAP bitmap, UINT first, UINT lines, void *bits, BITMAPINFO *info, UINT)
{
    const Picture &picture = ((Drawing *)bitmap)->picture;
    const BITMAPINFOHEADER &header = info->bmiHeader;
    if (header.biBitCount != 1 || header.biHeight <= 0 || header.biWidth <= 0 || !bits)
        return 0;
    size_t across = (header.biWidth + 31) / 32 * 4;
    int done = 0;
    for (UINT line = first; line < first + lines && line < (UINT)header.biHeight; line++, done++) {
        BYTE *row = (BYTE *)bits + (line - first) * across;
        memset(row, 0, across);
        int y = picture.height - 1 - (int)line;
        for (int x = 0; x < header.biWidth; x++)
            if (picture.get(x, y))
                row[x / 8] |= 0x80 >> x % 8;
    }
    info->bmiColors[0] = {0, 0, 0, 0};
    info->bmiColors[1] = {0xff, 0xff, 0xff, 0};
    return done;
}

// --- the window's context: only its pixels' format and brightness are asked for ---------

HDC GetDC(HWND)
{
    static Context window;
    return (HDC)&window;
}

int ReleaseDC(HWND, HDC) { return 1; }
BOOL SetPixelFormat(HDC, int, const PIXELFORMATDESCRIPTOR *) { return TRUE; }     // the window has one

// Nobody can change a whole screen's colours any more. The brightness the
// player has set is for the port's renderer to draw with
BOOL SetDeviceGammaRamp(HDC, void *)
{
    static bool told;
    if (!told)
        log_line("the brightness setting has no effect on this system");
    told = true;
    return FALSE;
}

}
