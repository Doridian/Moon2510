// The texts' characters, as the game asks Windows for them. What they look
// like is the font's; here it's that they are where they should be
#include "test.h"
#include "around.h"
#include "../font.h"
#include "../windows_objects.h"
#include <memory>
#include <string.h>

using namespace platform;

// The same font as Windows has it. The game places its texts by these numbers. (The widths of Windows' own
// Arial are left out: they're by its hinting, ours aren't, docs/PORT.md, "The text")
static void compare_with_system(const FontWanted &wanted)
{
    std::unique_ptr<Font> font(make_font(wanted));
    FontMetrics theirs;
    std::vector<int> widths(0x80);
    if (!font || !system_font(wanted, &theirs, &widths))
        return;
    const FontMetrics &ours = font->metrics();
    if (ours.height == theirs.height && ours.ascent == theirs.ascent && ours.descent == theirs.descent)
        return;
    auto said = [](const FontMetrics &one) {
        return std::to_string(one.height) + " (" + std::to_string(one.ascent) + " and " + std::to_string(one.descent) + ")";
    };
    failed(__FILE__, __LINE__, (wanted.face + (wanted.bold ? " bold " : " ") + std::to_string(wanted.height) + " is " + said(ours)
                                + " high, and " + said(theirs) + " in Windows").c_str());
}

void test_font()
{

    std::unique_ptr<Font> font(make_font({"Arial", -12, 0, false, false}));
    if (!font) {
        printf("no font here: its tests are left out\n");
        return;
    }
    const FontMetrics &sizes = font->metrics();
    CHECK(sizes.height == sizes.ascent + sizes.descent && sizes.height >= 12);
    CHECK(font->advance('M') > font->advance('i') && font->advance('0') == font->advance('9'));
    // As wide in both, whoever's the font: what Arial is
    CHECK(font->advance('0') == 7 && font->advance('i') == 3 && font->advance('W') == 11);

    // An H stands on the line, and is as wide as it says
    Picture picture(40, 40);
    font->draw('H', &picture, 10, 10);
    int left = 40, right = 0, top = 40, bottom = 0;
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < 40; x++)
            if (picture.get(x, y)) {
                left = x < left ? x : left;
                right = x > right ? x : right;
                top = y < top ? y : top;
                bottom = y > bottom ? y : bottom;
            }
    CHECK(left >= 10 && right < 10 + font->advance('H') && bottom == 10 + sizes.ascent - 1);
    CHECK(bottom - top + 1 == 9);
    // Over the edges
    font->draw('H', &picture, -5, -5);
    font->draw('H', &picture, 38, 38);

    // The game's texts are 10 to 16 high, enlarged as the screen is
    for (bool bold : {false, true}) {
        for (int height = 10; height <= 72; height++)
            compare_with_system({"Arial", -height, 0, bold, false});
        compare_with_system({"Arial", 30, 0, bold, false});
    }
    std::unique_ptr<Font> line(make_font({"Arial", 30, 0, true, false}));
    CHECK(line);
#ifdef __APPLE__
    const int highest = 32;     // Arial's own table of heights, which Liberation Sans hasn't
#else
    const int highest = 31;
#endif
    if (line)
        CHECK_BETWEEN(line->metrics().height, 29, highest);
    std::unique_ptr<Font> fixed(make_font({"FIXEDSYS", -16, -8, false, false}));
    CHECK(!fixed || (fixed->advance('i') == 8 && fixed->advance('W') == 8));
}

void test_gdi()
{
    HDC dc = CreateCompatibleDC(0);
    HBITMAP bitmap = CreateBitmap(20, 16, 1, 1, 0);
    HFONT font = CreateFontA(-12, 0, 0, 0, 400, 0, 0, 0, 1, 0, 0, 0, 0, "Arial");
    CHECK(dc && bitmap && font && !CreateBitmap(20, 16, 1, 8, 0));
    HGDIOBJ before = SelectObject(dc, bitmap);
    CHECK(before && SelectObject(dc, font) && SelectObject(dc, bitmap) == bitmap);
    CHECK(SetTextColor(dc, 0xffffff) == 0 && SetBkColor(dc, 0) == 0xffffff);
    TEXTMETRICA metrics;
    int widths[2];
    CHECK(GetTextMetricsA(dc, &metrics) && metrics.tmHeight == metrics.tmAscent + metrics.tmDescent);
    CHECK(GetCharWidthW(dc, 'H', 'I', widths) && widths[0] > 0 && widths[1] > 0);

    // A dot, read back both ways: from the first row, and from the last
    BYTE rows[16 * 4];
    struct {
        BITMAPINFOHEADER header;
        RGBQUAD colors[2];
    } info = {};
    info.header.biSize = sizeof info.header;
    info.header.biWidth = 20;
    info.header.biHeight = 16;
    info.header.biPlanes = info.header.biBitCount = 1;
    CHECK(SetPixelV(dc, 17, 2, 0xffffff) && GetBitmapBits(bitmap, sizeof rows, rows) == 64);
    CHECK(rows[2 * 4 + 2] == 0x40);
    CHECK(GetDIBits(dc, bitmap, 0, 16, rows, (BITMAPINFO *)&info, DIB_RGB_COLORS) == 16);
    CHECK(rows[13 * 4 + 2] == 0x40 && info.colors[1].rgbRed == 0xff && !info.colors[0].rgbRed);
    CHECK(BitBlt(dc, 0, 0, 20, 16, dc, 0, 0, BLACKNESS) && GetBitmapBits(bitmap, 64, rows) == 64);
    CHECK(!rows[2 * 4 + 2]);

    // A text's characters are one after the other
    CHECK(TextOutW(dc, 0, 0, L"I", 1) && GetBitmapBits(bitmap, 64, rows) == 64);
    bool any = false;
    for (BYTE byte : rows)
        any = any || byte;
    CHECK(any);
    CHECK(TextOutA(dc, 0, 0, "HI", 2));
    RECT all = {0, 0, 20, 16};
    CHECK(FillRect(dc, &all, CreateSolidBrush(0)) && GetBitmapBits(bitmap, 64, rows) == 64);
    for (BYTE byte : rows)
        any = any && !byte;
    CHECK(any);
    CHECK(DeleteDC(dc));
}
