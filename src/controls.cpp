// The controls' base and the simple ones (src/window.h, src/widgets.h): what
// every control does with the mouse and the keys, texts, images, movies and
// buttons.
#include <windows.h>
#include <ctype.h>
#include "controls.h"
#include "globals.h"
#include "interface.h"
#include "names.h"
#include "renderer.h"
#include "keeptextures.h"

extern "C" Type_006fe590 *__stdcall FUN_006f5fb0(Type_006fe590 *out, const char *name);

// --- controls ----------------------------------------------------------------------------

Class_0073c8d0 *Class_0073badc::FUN_0062b010()
{
    construct_control(this);
    keep_vftable(this, &vftable);
    return this;
}

Class_0073badc *Class_0073badc::FUN_0062b030(unsigned flags)
{
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073badc::FUN_0062b080(unsigned flags, const RECT *rect, Class_0073c898 *look,
                                 Class_0073c8d0 *window, int id, unsigned where)
{
    field_60 = id;
    field_58 = window;
    field_64 = flags;
    RECT place = *rect;
    if (!(where & 0x10)) {
        to_pixels(place);
        OffsetRect(&place, window->FUN_006676d0().left, window->FUN_006676d0().top);
    }
    FUN_00667a40(&place, look, where & 0x1f);
    Class_0073c8d0::FUN_0065f100(&place, look);
    field_64 |= 0x8000;
    ((Class_0073b1bc *)window)->FUN_00629220(this);
    if (!(flags & 0x4000))
        FUN_0065f2c0();
    return 1;
}

__forceinline void close_control(Class_0073badc *control)
{
    int captured;
    control->field_64 &= ~0x8000;
    if (control->field_5c) {
        if (control->field_5c->FUN_00546c50_s3())
            control->field_5c->FUN_0063aa60();
        clear_slot(control->field_5c);
    }
    if (control->FUN_0049bd90()->FUN_005463a0_s28(&captured) == control)
        control->FUN_0049bd90()->FUN_005e4480(0, 0);
    ((Class_0073b1bc *)control->field_58)->FUN_00629300(control);
}

void Class_0073badc::FUN_0062b190()
{
    close_control(this);
}

int Class_0073badc::FUN_0062b210()
{
    return field_64 & 0x8000;
}

unsigned Class_0073badc::FUN_0062b220(int enable)
{
    unsigned was = field_64 & 1;
    set_bits(!enable ? field_64 | 1 : field_64 & ~1);
    return was;
}

__forceinline int key_of(const WCHAR *text)
{
    for (int i = 0; i < (int)lstrlenW(text) - 1; i++)
        if (text[i] == '&')
            return tolower(text[i + 1]);
    return -1;
}

extern "C" int __stdcall FUN_0062b2c0(const WCHAR *text)
{
    return key_of(text);
}

int Class_0073badc::FUN_0062b320()
{
    return field_60;
}

int Class_0073badc::FUN_0062b330()
{
    return field_64 & 0x4000 ? -1 : field_64 & 0x3fff;
}

void Class_0073badc::FUN_0062b350(unsigned bits, int set)
{
    set_bits(set ? bits | field_64 : ~bits & field_64);
}

unsigned Class_0073badc::FUN_0062b3e0(int show)
{
    if (field_30 == -1)
        return 0;
    DWORD bits = field_64;
    if (!show) {
        if (bits & 0x4000)
            goto same;
        field_64 = bits | 0x4000;
        if (field_5c)
            field_5c->turn(0);
    } else {
        if (!(bits & 0x4000))
            goto same;
        field_64 = bits & ~0x4000;
        if (field_5c)
            field_5c->turn(1);
    }
    FUN_0065f2c0();
    return field_64 & 0x4000;
same:
    return ~bits >> 14 & 1;
}

void Class_0073badc::FUN_0062b4b0(Class_0073c668 *tip)
{
    if (tip)
        assign_window(field_5c, tip);
    else
        clear_slot(field_5c);
}

const WCHAR *Class_0073badc::FUN_0062b510()
{
    return LSDAT_0077ae2c;
}

int Class_0073badc::FUN_0062b520(int x, int y, int keys)
{
    return send(WM_LBUTTONDOWN, MAKELPARAM(x, y));
}

int Class_0073badc::FUN_0062b580(int x, int y, int keys)
{
    return send(WM_LBUTTONUP, MAKELPARAM(x, y));
}

int Class_0073badc::FUN_0062b5e0(int x, int y, int keys)
{
    return send(WM_RBUTTONDOWN, MAKELPARAM(x, y));
}

int Class_0073badc::FUN_0062b640(int x, int y, int keys)
{
    return send(WM_RBUTTONUP, MAKELPARAM(x, y));
}

int Class_0073badc::FUN_0062b6a0(int x, int y, int keys)
{
    return send(0x210, MAKELPARAM(x, y));
}

int Class_0073badc::FUN_0062b700(int x, int y, int keys)
{
    return send(WM_LBUTTONDBLCLK, MAKELPARAM(x, y));
}

int Class_0073badc::FUN_0062b760(int key, int b)
{
    return send(WM_KEYDOWN, key);
}

int Class_0073badc::FUN_0062b7a0(int key, int b)
{
    return send(WM_KEYUP, key);
}

int Class_0073badc::FUN_0062b7e0(int a)
{
    FUN_0049bd90()->FUN_005e4480(this, a);
    return 1;
}

Class_0073badc *Class_0073badc::FUN_0062b810(int id)
{
    return field_60 == id ? this : 0;
}

void Class_0073badc::FUN_0062b830(LSType_00715ff0 *out)
{
    out->assign(FUN_0062b510());
}

void Class_0073badc::FUN_0062b8a0(const WCHAR *text)
{
    FUN_005463a0_s37(text);
}

void Class_0073badc::FUN_0062b8c0(const LSType_00715ff0 *text)
{
    FUN_005463a0_s37(text->field_0->field_c);
}

unsigned Class_0073badc::FUN_0062b8e0(unsigned style)
{
    return bits(style);
}

Class_0073c8d0 *Class_0073badc::FUN_0062bd70(int x, int y)
{
    if (FUN_00667a00(x, y) && !(field_64 & 0x4000))
        return this;
    return 0;
}

Class_0073bb84 *Class_0073bb84::FUN_0062b910(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0065f090();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- texts -------------------------------------------------------------------------------

__forceinline void Class_0073ba34::construct_text()
{
    construct_control(this);
    keep_vftable(this, &Class_0073badc::vftable);
    field_68.field_0 = 0;
    field_68.init();
}

// 0x62b940, inline
__forceinline int Class_0073ba34::set_and_make(const WCHAR *text, unsigned flags, const RECT *rect,
                                               Class_0073c898 *look, Class_0073c8d0 *window,
                                               int id, unsigned where)
{
    field_68.assign(text);
    return FUN_0062b080(flags, rect, look, window, id, where);
}

int Class_0073ba34::FUN_0062b940(const WCHAR *text, unsigned flags, const RECT *rect,
                                 Class_0073c898 *look, Class_0073c8d0 *window, int id,
                                 unsigned where)
{
    field_68.assign(text);
    return FUN_0062b080(flags, rect, look, window, id, where);
}

// How a text is set, of slot 12's bits: 4 and 8 where across, 1 and 2 where
// down, 0x10 and 0x40 as field_64's bits 25 and 24 have it
__forceinline unsigned set_as(DWORD bits)
{
    unsigned as = 0;
    if (!(bits & 0x40000000))
        as = bits & 0x20000000 ? 8 : 4;
    if (bits & 0x10000000)
        as |= 2;
    else if (!(bits & 0x8000000))
        as |= 1;
    if (bits & 0x2000000)
        as |= 0x10;
    return as;
}

unsigned Class_0073ba34::FUN_0062b9d0()
{
    return field_64 >> 18 & 0x40 | set_as(field_64);
}

int Class_0073ba34::FUN_0062ba20(const WCHAR *text)
{
    field_68.assign(text);
    FUN_0065f2c0();
    return 1;
}

const WCHAR *Class_0073ba34::FUN_0062baa0()
{
    return field_68.field_0->field_c;
}

Class_0073ba34 *Class_0073ba34::FUN_0062bd00(unsigned flags)
{
    keep_vftable(this, &vftable);
    field_68.release();
    field_68.field_0 = 0;
    destroy_control(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073b310 *Class_0073b310::FUN_0062bab0()
{
    construct_text();
    set_vftable(this, &vftable);
    return this;
}

__forceinline unsigned text_bits(unsigned style)
{
    unsigned bits = style & 0x200 ? 0x8000000 : 0x4000000;
    if ((style & 0xc) != 0xc) {
        if ((style & 2) == 2)
            bits |= 0x20000000;
        else if ((style & 1) == 1)
            bits |= 0x40000000;
        else
            bits |= 0x2000000;
    }
    return bits;
}

int Class_0073b310::FUN_0062baf0(const WCHAR *text, unsigned flags, const RECT *rect,
                                 Class_0073c8d0 *window, int id, Class_0073c898 *look)
{
    unsigned own = bits(flags);
    unsigned kind = flags & 0x1f;
    if (kind != SS_LEFT && kind != SS_CENTER && kind != SS_RIGHT && kind != SS_LEFTNOWORDWRAP)
        return 0;
    if (flags & 0x800000)
        own |= 0x1000000;
    if (!look)
        look = DAT_00a3d2ec[2];
    unsigned where = in_pixels(flags);
    own |= text_bits(flags);
    field_68.assign(text);
    return FUN_0062b080(own, rect, look, window, id, where);
}

unsigned Class_0073ba34::FUN_0062bc60(unsigned style)
{
    return text_bits(style);
}

Class_0073bc08 *Class_0073bc08::FUN_0062bcc0()
{
    construct_text();
    set_vftable(this, &vftable);
    return this;
}

int Class_0073bc08::FUN_0062bda0(int x, int y, int keys)
{
    return 0x10f;
}

Class_0073bcb0 *Class_0073bcb0::FUN_0062bdb0()
{
    construct_text();
    set_vftable(this, &vftable);
    return this;
}

unsigned Class_0073bcb0::FUN_0062bdf0()
{
    return (field_64 & 0x1000000 | 0x800000) >> 18 | set_as(field_64);
}

// --- images ------------------------------------------------------------------------------

__forceinline void destroy_image(Class_0073b474 *image)
{
    keep_vftable(image, &Class_0073b474::vftable);
    if (image->field_84)
        image->field_84->FUN_005ed2c0();
    destroy_control(image);
}

Class_0073b474 *Class_0073b474::FUN_0062be40()
{
    construct_control(this);
    field_84 = 0;
    keep_vftable(this, &vftable);
    return this;
}

Class_0073b474 *Class_0073b474::FUN_0062be60(unsigned flags)
{
    destroy_image(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073b474::FUN_0062bec0(const WCHAR *file, unsigned flags, int a, const RECT *rect,
                                 Class_0073c8d0 *window, int id)
{
    Type_0063ac90 texture;
    if (file && *file) {
        if (!wcschr(file, '\\') && !wcschr(file, '.')) {
            Type_006fe590 path;
            LSType_00715ff0 name;
            Type_006fe590 bytes;
            name.make(file);
            name.LS_00717cd0(&bytes);
            {
                Type_006fe590 held;
                held.copy(&bytes);
                set_texture(texture.field_0,
                            FUN_005ece90(FUN_00462c40(&path, 0x1606, DAT_00759e7c, held.field_0)->chars()));
                path.release();
                held.release();
            }
            bytes.release();
            name.release();
        } else {
            LSType_00715ff0 name;
            Type_006fe590 bytes;
            name.make(file);
            name.LS_00717cd0(&bytes);
            {
                Type_006fe590 held;
                held.copy(&bytes);
                set_texture(texture.field_0, FUN_005ece90(held.chars()));
                held.release();
            }
            bytes.release();
            name.release();
        }
        if (texture.field_0)
            keep_texture(texture.field_0);
    }
    return FUN_0062c020(texture, flags, a, rect, window, id);
}

int Class_0073b474::FUN_0062c020(Type_0063ac90 texture, unsigned flags, unsigned colour,
                                 const RECT *rect, Class_0073c8d0 *window, int id)
{
    hold_texture(field_84, texture.field_0);
    if (field_84 != 0 && field_84->field_1c.field_8 != 1) {
        field_78.field_0 = flags >> 4 & 0xf;
        field_78.field_4 = flags & 0xf;
        field_78.field_8 = flags >> 8 & 0xf;
        if (field_78.field_8 == 0)
            field_78.field_8 = 1;
    } else {
        field_78.field_0 = field_78.field_4 = field_78.field_8 = 1;
    }
    float whole = (float)(flags & 0x8000000 ? 0x10 : 0xff);
    field_68.field_0 = (float)(colour >> 24) / whole;
    field_68.field_4 = (float)(colour >> 8 & 0xff) / whole;
    field_68.field_8 = (float)(colour >> 16 & 0xff) / whole;
    field_68.field_c = (float)(colour & 0xff) / whole;
    if (!FUN_0062b080(flags >> 3 & 0x10000 | bits(flags), rect, 0, window, id, in_pixels(flags)))
        return 0;
    if (field_84)
        return FUN_0062c260();
    return 1;
}

void Class_0073b474::FUN_0062c1b0(Class_0073ae70 *texture, const ImageColour *colour, const ImageParts *parts)
{
    if (texture)
        hold_texture(field_84, texture);
    else {
        Class_0073ae70 *none = 0;
        set_texture(field_84, none);
    }
    if (colour) {
        field_68 = *colour;
    }
    if (field_84->field_1c.field_8 != 1) {
        if (parts)
            field_78 = *parts;
        else
            field_78.field_0 = field_78.field_4 = field_78.field_8 = 1;
    }
    FUN_0062c260();
}

int Class_0073b474::FUN_0062c260()
{
    return FUN_00666b40(field_84, &field_68, &field_78, ~field_64 >> 16 & 1, 0);
}

// --- movies ------------------------------------------------------------------------------

Class_0073b3c8 *Class_0073b3c8::FUN_0062c280()
{
    construct_control(this);
    field_84 = 0;
    set_vftable(this, &Class_0073b474::vftable);
    field_88.FUN_00677620();
    keep_vftable(this, &vftable);
    return this;
}

Class_0073b3c8 *Class_0073b3c8::FUN_0062c2b0(unsigned flags)
{
    set_vftable(this, &vftable);
    field_88.FUN_00677640();
    destroy_image(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073b3c8::FUN_0062c320(const char *file, unsigned flags, unsigned colour,
                                 const RECT *rect, Class_0073c8d0 *window, int id)
{
    Type_006fe590 bytes;
    LSType_00715ff0 none;
    bytes.make(DAT_00759e7c);
    bytes.LS_00717dd0(&none);
    int made;
    {
        LSType_00715ff0 held;
        held.copy(&none);
        made = FUN_0062bec0(held.chars(), flags & ~0x8010000, colour ? colour : 0xffbf, rect, window, id);
        held.release();
    }
    none.release();
    bytes.release();
    if (!made)
        return 0;
    FUN_0062c1b0(FUN_005ecb00(256, 256, 1, 0, 0), 0, 0);
    field_84->field_1c.field_4[field_84->image(0, 0, 0)].FUN_0061ac90(0);
    if (flags & 0x10000)
        field_64 |= 0x20000;
    if (file && *file) {
        Type_006fe590 name;
        Type_006fe590 path;
        int opened = field_88.FUN_00677800(
            FUN_006f5fb0(&path, FUN_00462c40(&name, 0x1701, DAT_00759e7c, file)->chars())->chars());
        path.release();
        path.field_0 = 0;
        name.release();
        if (!opened || !field_88.FUN_00678720(flags & 0x8000000 ? 0 : 1))
            return 0;
    }
    return 1;
}

void Class_0073b3c8::FUN_0062c490(int a)
{
    if (!field_88.FUN_006776f0(field_84)) {
        if (field_64 & 0x20000) {
            if (!field_88.FUN_00678720(1))
                send(0x13, 0);
            else
                field_88.FUN_006787b0(0);
        }
        if (!(field_64 & 0x20000) || !field_88.FUN_006776f0(field_84))
            send(0x13, 0);
    }
    Class_0073c8d0::FUN_00667640(a);
}

// --- buttons -----------------------------------------------------------------------------

Class_0073b264 *Class_0073b264::FUN_0062c570()
{
    construct_text();
    field_6c = 0;
    field_70[0] = 0;
    field_70[1] = 0;
    field_70[2] = 0;
    field_70[3] = 0;
    set_vftable(this, &vftable);
    return this;
}

// The place a dialog's resource has, in the window: in pixels
__forceinline void place_in(RECT &place, unsigned style, Class_0073c8d0 *window)
{
    if (!(style & 0x80000000)) {
        to_pixels(place);
        OffsetRect(&place, window->FUN_006676d0().left, window->FUN_006676d0().top);
    }
}

// A part of the button's made and placed
__forceinline void place_part(Class_0073b264 *button, int index, const RECT &place,
                              Class_0073c898 *look)
{
    Class_0073bb84 *part = new_part<Class_0073bb84>();
    if (button->field_70[index])
        button->field_70[index]->FUN_00462c20();
    button->field_70[index] = part;
    part->field_58 = button;
    part->Class_0073c8d0::FUN_0065f100(&place, look);
}

int Class_0073b264::FUN_0062c660(const WCHAR *text, unsigned style, const RECT *rect,
                                 Class_0073c8d0 *window, int id, Class_0073c898 *look)
{
    unsigned own = bits(style);
    int apart = 0;                      // whether its text is a control of its own
    Class_0073c898 *text_look = 0;
    RECT place = { 0, 0, 0, 0 };
    unsigned kind = style & 0xf;
    if (kind == BS_CHECKBOX)
        own |= 0x30000;
    else if (kind == BS_AUTOCHECKBOX)
        own |= 0xb0000;
    else if (kind == BS_RADIOBUTTON)
        own |= 0x40000;
    else if (kind == BS_AUTORADIOBUTTON)
        own |= 0xc0000;
    else if (kind == BS_PUSHBUTTON)
        own |= 0x10000;
    else if (kind == BS_DEFPUSHBUTTON)
        own |= 0x20000;
    // An icon's: the text is its look's number
    if (style & BS_ICON)
        look = DAT_00a3d2ec[wcstol(text, 0, 0)];
    if (style & BS_PUSHLIKE && !look)
        look = DAT_00a3d2ec[3];
    if (!look) {
        switch ((int)(own & 0x70000)) {
        case 0:
            look = DAT_00a3d2ec[7];
            break;
        case 0x40000:
            look = DAT_00a3d2ec[5];
            break;
        case 0x30000:
            look = DAT_00a3d2ec[4];
            break;
        case 0x10000:
        case 0x20000:
            look = DAT_00a3d2ec[3];
            goto known;
        default:
            return 0;
        }
        apart = 1;
        text_look = DAT_00a3d2ec[*look->freed_values(0, 2)];
    }
known:
    if (!(own & 0x70000)) {
        // A frame around others, which its text is in the top of
        SIZE size;
        field_80 = -1;
        place = *rect;
        place_in(place, style, window);
        if (text_look && text) {
            size = FUN_00665980(text, 0x20, text_look->found_font_called(0), -1, 0);
        } else {
            size.cx = 0;
            size.cy = 0;
        }
        Class_0073c898 *edge = DAT_00a3d2ec[look->freed_values(0, 2)[1]];
        int half = size.cy / 2;
        place.top += half;
        place.top += edge->field_c;
        if (!set_and_make(LSDAT_0077ae2c, own, &place, look, window, id, 0x10))
            return 0;
        place.top += -(size.cy / 2) - edge->field_c;
        place.bottom = place.top + size.cy;
        if ((style & 0x300) == 0x300)
            place.left = (place.right - size.cx + place.left) / 2;
        else if (style & 0x200)
            place.left = -width(look->freed_piece(0, 4)) * 2 - size.cx + place.right;
        else
            place.left += width(look->freed_piece(0, 3)) * 2;
        place.right = size.cx + place.left;
        if (text && *text && text_look) {
            Class_0073ba34 *label = (Class_0073ba34 *)FUN_006f32e0(sizeof(Class_0073ba34));
            if (label) {
                label->FUN_0062b010();
                label->field_68.field_0 = 0;
                label->field_68.init();
                set_vftable(label, &Class_0073ba34::vftable);
            } else
                label = 0;
            assign_window_called(field_6c, (Class_0073b264 *)label);
            field_6c->set_and_make(text, bits(style) | 0x40000000, &place, text_look, window, 0,
                                   0x10);
            ((Class_0073b1bc *)window)->FUN_00629300(field_6c);
            field_68.assign(LSDAT_0077ae2c);
        }
        // Its top, on both sides of the text
        place.top += half;
        place.bottom = edge->field_c + place.top;
        int index = 2;
        place.left = FUN_006676d0().left;
        place.right = field_6c ? field_6c->field_20.left : FUN_006676d0().right;
        if (place.right != place.left) {
            index = 3;
            place_part(this, 2, place, edge);
        }
        if (field_6c) {
            place.left = field_6c->field_20.right;
            place.right = FUN_006676d0().right;
            if (place.right != place.left)
                place_part(this, index, place, edge);
        }
        // And its corners
        Class_0073c898 *corner = DAT_00a3d2ec[look->freed_values(0, 2)[2]];
        place.left = field_20.left;
        place.right = corner->field_8 + place.left;
        place_part(this, 0, place, corner);
        corner = DAT_00a3d2ec[look->held_values(0, 2)[3]];
        place.right = field_20.right;
        place.left = place.right - corner->field_8;
        Class_0073bb84 *part = new_part<Class_0073bb84>();
        take(field_70[1], part);
        part->field_58 = this;
        part->Class_0073c8d0::FUN_0065f100(&place, corner);
    } else {
        field_80 = key_of(text);
        const WCHAR *words = apart || style & BS_ICON ? LSDAT_0077ae2c : text;
        unsigned where = in_pixels(style);
        if (!set_and_make(words, own | 0x48000000, rect, look, window, id,
                          (style & BS_LEFTTEXT ? 8 : 4) | where))
            return 0;
        if (apart && text && *text) {
            place = *rect;
            place_in(place, style, window);
            if (style & BS_LEFTTEXT)
                place.right = field_20.left - 1;
            else
                place.left = field_20.right + 1;
            if (place.right - place.left > 0) {
                // The same variable: what it has at the end is no longer the button's
                if ((style & 0x300) == 0x300)
                    own = 0x40000000;
                else
                    own = (style & 0x300) == 0x200 ? 0x20000000 : 0;
                unsigned down = style & 0xc00;
                if (down == 0x400)
                    own |= 0x4000000;
                else if (down == 0x800)
                    own |= 0x10000000;
                else if (down == 0xc00)
                    own |= 0x8000000;
                Class_0073ba34 *label = (Class_0073ba34 *)FUN_006f32e0(sizeof(Class_0073ba34));
                if (label) {
                    label->construct_text();
                    set_vftable(label, &Class_0073ba34::vftable);
                } else
                    label = 0;
                assign_window(field_6c, label);
                field_6c->set_and_make(text, own, &place, text_look, window, 0, 0x10);
                Class_0073b1bc *in = (Class_0073b1bc *)window;
                in->FUN_00629300(field_6c);
                // Moved as far as the window has to slide
                field_6c->FUN_00667b20(in->field_20.left - in->shown_place().left,
                                       in->field_20.top - in->shown_place().top);
            }
            field_68.assign(LSDAT_0077ae2c);
        }
    }
    if (field_6c) {
        field_6c->change_bits(0x3fff, 0);
        field_6c->change_bits(field_64 & 0x3fff, 1);
    }
    if (!(own & 0x70000))
        FUN_0065f2c0();
    return 1;
}

void Class_0073b264::FUN_0062c5c0()
{
    clear_slot(field_6c);
    close_control(this);
}

int Class_0073b264::FUN_0062d460()
{
    return field_64 & 8;
}

void Class_0073b264::FUN_0062d470(int pressed)
{
    change_both(8, pressed);
}

int Class_0073b264::FUN_0062d580()
{
    return (field_64 & 0x70000) == 0x40000;
}

int Class_0073b264::FUN_0062d5a0(const WCHAR *text)
{
    field_80 = field_64 & 0x70000 ? key_of(text) : -1;
    if (field_6c) {
        field_6c->FUN_005463a0_s37(text);
        return 1;
    }
    field_68.assign(text);
    FUN_0065f2c0();
    return 1;
}

// The text of the button in it, a copy; its own without one
STATIC_TEXT(DAT_00a3c988, FUN_0062d750)
extern "C" BYTE DAT_00a3c98c;           // whether it's made

const WCHAR *Class_0073b264::FUN_0062d690()
{
    START_STATIC(DAT_00a3c988, DAT_00a3c98c, 1, FUN_0062d750)
    if (field_6c) {
        DAT_00a3c988.assign(field_6c->FUN_0062b510());
        return DAT_00a3c988.chars();
    }
    return field_68.chars();
}

int Class_0073b264::FUN_0062d780(int x, int y)
{
    RECT whole = { 0, 0, 0, 0 };
    if (field_64 & 1 || !(field_64 & 0x70000))
        return 0;
    if ((int)(field_64 & 0x70000) < 0x30000 || !field_6c)
        return Class_0073c8d0::FUN_00667a00(x, y);
    // Its text's place and its own
    whole = field_6c->rect();
    if (field_20.left < whole.left)
        whole.left = field_20.left;
    if (field_20.right > whole.right)
        whole.right = field_20.right;
    POINT point = { x, y };
    return PtInRect(&whole, point);
}

int Class_0073b264::FUN_0062d820(int x, int y, int keys)
{
    if (!(field_64 & 4)) {
        change_both(4, 1);
        field_1c->play_let_go(FUN_0049bd90_s10());
        FUN_0049bd90()->FUN_005e4480(this, 1);
    }
    return 1;
}

int Class_0073b264::FUN_0062d9c0(int x, int y, int keys)
{
    int id = field_60;
    change_both_called(4, 0);
    FUN_0049bd90()->FUN_005e4480(0, 0);
    if (FUN_00667a00(x, y)) {
        if (field_64 & 0x80000) {
            if ((field_64 & 0x70000) == 0x30000) {
                if (field_6c)
                    field_6c->change_bits_called(8, ~field_64 & 8);
                change_bits_called(8, ~field_64 & 8);
            } else if ((field_64 & 0x70000) == 0x40000) {
                if (field_64 & 8)
                    return 1;
                // The others of its group turned off
                int index;
                Class_0073b1bc *window = (Class_0073b1bc *)field_58;
                Class_0073badc *other = ((Class_0073b1bc *)field_58)->FUN_0062adb0(this, &index);
                do {
                    if (other->FUN_0049bd90_s39() == FUN_0049bd90_s39()) {
                        if (((Class_0073b264 *)other)->field_6c)
                            ((Class_0073b264 *)other)->field_6c->FUN_0062b350(8, 0);
                        other->FUN_0062b350(8, 0);
                    }
                    if (++index >= window->field_78.field_8)
                        break;
                    other = (Class_0073badc *)window->field_78.field_4[index];
                    if (other->field_64 & 0x80000000)
                        break;
                } while (other);
                if (field_6c)
                    field_6c->change_bits_called(8, 1);
                FUN_0062b350(8, 1);
            }
        }
        if (id != -1) {
            Type_006756a0 *sound = field_1c->FUN_0062dc70(FUN_0049bd90_s10());
            if (sound)
                FUN_006756a0(sound);
            FUN_0062e230(0, 0);
        }
    }
    return 1;
}

Type_006756a0 *Class_0073c898::FUN_0062dc70(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int sound = found.field_0->field_8.field_4 ? found.field_0->field_8.field_4[1] : -1;
    if (sound < 0) {
        found.let_go();
        return 0;
    }
    Type_006756a0 *made = DAT_00a3d31c[sound];
    found.let_go();
    return made;
}

int Class_0073b264::FUN_0062dd10(int x, int y, int keys)
{
    int captured;
    if (FUN_0049bd90()->FUN_005463a0_s28(&captured) != this || !captured)
        return -1;
    if (FUN_00667a00(x, y))
        change_both(4, 1);
    else
        change_both(4, 0);
    return -1;
}

int Class_0073b264::FUN_0062df00(int key, int b)
{
    return FUN_005463a0_s35(key);
}

int Class_0073b264::FUN_0062df20(int key, int b)
{
    return FUN_00667c90_s18((field_20.right + field_20.left) / 2,
                            (field_20.bottom + field_20.top) / 2, 0);
}

int Class_0073b264::FUN_0062df50(int key)
{
    if (field_64 & 0x4001
        || (field_80 == -1 || key != field_80) && (!(field_64 & 0x20000) || key != VK_RETURN))
        return 0;
    if (!(field_64 & 4)) {
        change_both(4, 1);
        field_1c->play_let_go(FUN_0049bd90_s10());
        FUN_0049bd90()->FUN_005e4480(this, 0);
    }
    return 1;
}

Class_0073c8d0 *Class_0073b264::FUN_0062e120(int index)
{
    if (field_6c) {
        if (index == 0)
            return field_6c;
        index--;
    }
    return field_70[index] && index < 4 ? field_70[index] : 0;
}
