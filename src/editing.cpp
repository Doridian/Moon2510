// A text to edit (Class_0073b97c, src/widgets.cpp): made, its text changed
// by the keys and the clipboard, and dragged or turned with the mouse where
// it's only to read.
#include <stdlib.h>
#include <windows.h>
#include "globals.h"
#include "widgets.h"
#include "controls.h"
#include "pages.h"

const DWORD DRAGGED = 0xc0000;          // field_90's bits 18 and 19

extern "C" int DAT_00a3d530;            // where the mouse is, in eighths of a pixel
extern "C" int DAT_00a3d534;

// One of field_64's bits set by one a dialog's resource has
static __forceinline void take_bit(unsigned &bits, unsigned style, unsigned from, unsigned to)
{
    if (style & from)
        bits |= to;
}

int Class_0073b97c::FUN_006357c0(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    unsigned bits = 0;
    if (!(flags & 0x10000000))
        bits = 0x4000;
    take_bit(bits, flags, 0x8000000, 1);
    take_bit(bits, flags, 0x20000, 0x80000000);
    field_88 = 0x7fffffff;
    take_bit(bits, flags, 2, 0x200000);
    take_bit(bits, flags, 1, 0x100000);
    take_bit(bits, flags, 0x2000, 0x1000000);
    take_bit(bits, flags, 0x800, 0x2000000);
    take_bit(bits, flags, 0x20, 0x4000000);
    take_bit(bits, flags, 4, 0x8000000);
    take_bit(bits, flags, 0x40, 0x20000000);
    take_bit(bits, flags, 0x80, 0x10000000);
    take_bit(bits, flags, 0x14, 0x40000000);
    take_bit(bits, flags, 0x200000, 0x10000);
    take_bit(bits, flags, 0x100000, 0x20000);
    take_bit(bits, flags, 0x100, 0x400000);
    take_bit(bits, flags, 0x800000, 0x800000);
    field_7c = 0;
    field_78 = bits & 0x2000000 ? -1 : 0;
    field_80 = -1;
    field_84 = 0;
    field_86 = 0;
    field_90 = 0;
    if (!look)
        look = DAT_00a3d2ec[6];
    if (!FUN_0062b080(bits, rect, look, window, id, (int)flags < 0 ? 0x10 : 0))
        return 0;
    if (bits & 0x10000)
        FUN_00631710(0, 0);
    if (bits & 0x20000)
        FUN_00631020(0, 0);
    // No more characters than fit
    if (flags & 0x400) {
        Class_0073c898 *text = DAT_00a3d2ec[field_1c->held_values(0, 2)[3]];
        RECT client = FUN_006676d0();
        field_88 = width(client) / text->found_font_first(0)->field_5c['W'].field_2;
        if (bits & 0x8000000
            && height(client) / text->found_font_first(0)->field_52060 > 1)
            field_88 *= height(client) / text->found_font(0)->field_52060;
    }
    return 1;
}

extern "C" LSType_00715ff0 DAT_00a3c980;    // a password's asterisks
extern "C" BYTE DAT_00a3c984;               // whether it's made

extern "C" void FUN_00635d50()
{
    DAT_00a3c980.destroy();
}

const WCHAR *Class_0073b97c::FUN_00635bc0()
{
    if (!(field_64 & 0x4000000))
        return field_8c.chars();
    if (!(DAT_00a3c984 & 1)) {
        DAT_00a3c984 |= 1;
        DAT_00a3c980.init();
        atexit(FUN_00635d50);
    }
    DAT_00a3c980.assign(LSDAT_0077ae2c);
    for (int i = 0; i < (int)field_8c.field_0->field_8; i++) {
        if (field_8c.chars()[i] == '\n')
            DAT_00a3c980.append((WCHAR)'\n');
        else
            DAT_00a3c980.append((WCHAR)'*');
    }
    return DAT_00a3c980.chars();
}

SIZE Class_0073b97c::LS_00644670()
{
    SIZE size;
    Text text;
    size.cy = 0;
    size.cx = 0;
    text.assign(FUN_0062b510());
    for (int i = 0; i < field_78; i++) {
        if (text.own_char(i) == '\n') {
            size.cy += field_1c->found_font(0)->line();
            size.cx = 0;
        } else {
            size.cx += field_1c->found_font_freed(0)->field_5c[text.own_char(i)].field_2;
        }
    }
    return size;
}

// --- the mouse -----------------------------------------------------------------

int Class_0073b97c::LS_00644bf0()
{
    if (!field_6c)
        return 0;
    field_6c->set(-field_48);
    return 1;
}

// How far a step goes: a line, or a pixel where the text doesn't scroll
__forceinline int Class_0073b97c::line_height()
{
    int line = 1;
    if (LS_004082b0()) {
        line = field_1c->found_font(0)->field_52060;
        field_1c->found_font_freed(0);
    }
    return line;
}

int Class_0073b97c::LS_00644ce0(int x, int y, int keys)
{
    if (!(field_64 & 0x8000000)) {
        if (field_74)
            return field_74->FUN_00667c90(x, y, keys);
        return -1;
    }
    if (keys & 0x12 && (field_64 & 3 || LS_004082b0())) {
        if (!(field_90 & 0x40000)) {
            if (field_6c) {
                int captured;
                field_90 |= 0x40000;
                field_94 = x;
                field_96 = y;
                if (FUN_0049bd90()->FUN_005463a0_s28(&captured) != this || captured != 1)
                    FUN_0049bd90()->FUN_005e4480(this, 1);
            }
        } else if (!(field_90 & 0x80000) && field_6c) {
            if (distance(field_94 - x, field_96 - y) >= DAT_00a3d2e0 * 5.0f)
                field_90 |= 0x80000;
        }
        if (field_90 & 0x80000) {
            if (field_6c && abs(y - field_96) >= DAT_00a3d2e0 * 5.0f) {
                int low, high;
                field_6c->get_range(low, high);
                int value = field_6c->at();
                int step = line_height();
                if (field_96 - y <= 0)
                    step = -step;
                int to = value + step;
                if (to < low)
                    to = low;
                if (to > high)
                    to = high;
                if (to != value) {
                    FUN_00630160_s44(to, 1);
                    field_6c->set_cleared(to);
                }
            }
            DAT_00a3d530 = field_94 * 8;
            DAT_00a3d534 = field_96 * 8;
            return 2;
        }
    } else {
        int captured;
        field_90 &= ~DRAGGED;
        if (!(keys & 1) && FUN_005463a0_s28(&captured) == this)
            FUN_0049bd90()->FUN_005e4480(this, 0);
        if (field_74)
            return field_74->FUN_00667c90(x, y, keys);
    }
    return -1;
}

int Class_0073b97c::LS_00645100(int x, int y, int turned, int keys)
{
    if (!(field_64 & 0x8000000))
        return Class_0073c8d0::LS_00479fa0(x, y, turned, keys);
    if (field_6c) {
        int low, high;
        field_6c->get_range(low, high);
        int value = field_6c->at();
        int step = line_height();
        if (turned > 0)
            step = -step;
        int to = value + step;
        if (to < low)
            to = low;
        if (to > high)
            to = high;
        if (to != value) {
            FUN_00630160_s44(to, 1);
            field_6c->set(to);
        }
    }
    return 1;
}

int Class_0073b97c::LS_00645330(int x, int y, int keys)
{
    if (!(field_64 & 0x8000000))
        return send(WM_RBUTTONDOWN, MAKELONG(x, y));
    FUN_0049bd90()->FUN_005e4480(this, 1);
    return 1;
}

// A button released: the text no longer dragged, or the window told
__forceinline int Class_0073b97c::let_go(int message, int x, int y, int keys)
{
    if (!(field_64 & 0x8000000))
        return send(message, MAKELONG(x, y));
    if (!(field_90 & 0x80000)) {
        if (!(keys & 1))
            FUN_0049bd90()->FUN_005e4480(0, 0);
        return send(message, MAKELONG(x, y));
    }
    field_90 &= ~DRAGGED;
    if (!(keys & 1))
        FUN_0049bd90()->FUN_005e4480(0, 0);
    return 1;
}

int Class_0073b97c::LS_006453b0(int x, int y, int keys)
{
    return let_go(WM_RBUTTONUP, x, y, keys);
}

int Class_0073b97c::LS_00645490(int x, int y, int keys)
{
    if (!(field_64 & 0x8000000))
        return send(WM_MBUTTONDOWN, MAKELONG(x, y));
    FUN_0049bd90()->FUN_005e4480(this, 1);
    return 1;
}

int Class_0073b97c::LS_00645510(int x, int y, int keys)
{
    return let_go(WM_MBUTTONUP, x, y, keys);
}

int Class_0073b97c::FUN_00636a50(int focus)
{
    if (!focus)
        field_90 &= ~DRAGGED;
    if (LS_004082b0())
        return 0;
    {
        HeldWindow child;
        if (!focus) {
            if (field_74) {
                child.set(field_74);
                child.field_0->FUN_005463a0_s26(0);
                Class_0073c8d0 *none = 0;
                if (field_74)
                    field_74->FUN_00462c20();
                field_74 = none;
            }
        } else if (field_74) {
            child.set(field_74);
            child.field_0->FUN_005463a0_s26(1);
        }
    }
    if (!(field_64 & 1)) {
        if (focus)
            set_bits(field_64 | 2);
        else
            set_bits(field_64 & ~2);
        FUN_0065f2c0();
        if (!(field_64 & 0x2000000)) {
            if (focus)
                ((Class_0073b1bc *)field_58)->field_8c->LS_0066c140(this);
            else
                ((Class_0073b1bc *)field_58)->field_8c->LS_0066c210();
        }
    }
    return 1;
}

// --- its text changed -----------------------------------------------------------

// Characters put in where the caret is, instead of what's selected, no more
// than it has room for. A tab becomes spaces, and so does what can't be shown
int Class_0073b97c::FUN_00636d60(const WCHAR *text)
{
    LSType_00715ff0 put;
    put.init();
    FUN_00637980();
    int at = field_78 < 0 ? 0 : field_78;
    int room = field_88 - field_8c.field_0->field_8;
    for (; room > 0 && *text; text++) {
        WCHAR c = *text;
        if (c == '\t') {
            for (int i = 0; i < (room > 8 ? 8 : room); i++) {
                put.append(L" ");
                at++;
                room--;
            }
        } else {
            if (c == '\n' && field_64 & 0x8000000 || c >= ' ')
                put.append(c);
            else
                put.append(L" ");
            at++;
            room--;
        }
    }
    LSType_00715ff0 part;
    put.append(field_8c.LS_00716d20(&part, field_8c.field_0->field_8
                                               - (field_78 < 0 ? 0 : field_78))->chars());
    part.release();
    LSType_00715ff0 start;
    field_8c.ref(field_8c.LS_00716ca0(&start, field_78 < 0 ? 0 : field_78));
    start.release();
    field_8c.append(put.chars());
    FUN_00637120(1);
    put.release();
    return at;
}

void Class_0073b97c::FUN_00637980()
{
    LSType_00715ff0 rest;
    rest.init();
    if (field_7c > field_80) {
        rest.release();
        return;
    }
    {
        LSType_00715ff0 part;
        rest.ref(field_8c.LS_00716d20(&part, field_8c.field_0->field_8 - field_80));
        part.destroy();
    }
    {
        LSType_00715ff0 part;
        field_8c.ref(field_8c.LS_00716ca0(&part, field_7c));
        part.release();
    }
    field_8c.append(rest.chars());
    field_78 = field_7c;
    field_7c = 0;
    field_80 = -1;
    rest.release();
}

// Its lines' ends without the character before each. The original's own slip:
// only the first half of each line but the last is put in
void Class_0073b97c::FUN_00637c20()
{
    LSType_00715ff0 put;
    put.init();
    OpenClipboard(g_hMainWindow);
    if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        HGLOBAL block = GetClipboardData(CF_UNICODETEXT);
        const WCHAR *text = (const WCHAR *)GlobalLock(block);
        const WCHAR *end;
        while ((end = wcschr(text, '\r')) != 0) {
            LSType_00715ff0 line;
            line.make(text, (unsigned)(end - text) / sizeof(WCHAR));
            put.append(line.chars());
            line.destroy();
            text = end + 1;
        }
        put.append(text);
        GlobalUnlock(block);
    }
    CloseClipboard();
    field_78 = FUN_00636d60(put.chars());
    FUN_00637120(1);
    FUN_0065f2c0();
    put.release();
}

Class_0073b97c *Class_0073b97c::FUN_00637e60(unsigned flags)
{
    set_vftable(this, &vftable);
    field_8c.destroy();
    set_vftable(this, &Class_0073c134::vftable);
    if (field_74)
        field_74->give_up();
    if (field_70)
        field_70->give_up();
    if (field_6c)
        field_6c->give_up();
    if (field_68)
        field_68->give_up();
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
