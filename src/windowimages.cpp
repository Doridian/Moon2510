// A window's images made: which of those it keeps is right for its state, its
// text and its caret, or another (its slot 4), what's selected of its text and
// the caret, and one piece of a texture put in a place.
#include <windows.h>
#include <stdlib.h>
#include "globals.h"
#include "lookarrays.h"
#include "looks.h"
#include "mesh.h"
#include "renderer.h"
#include "textlayout.h"
#include "widgets.h"

// Added to the edges of a rectangle's part of a texture: the left and the
// top, and the right and the bottom
extern "C" float DAT_009dd0f0;
extern "C" float DAT_009dd0f8;

// One of a piece's sizes in a place that's smaller: where it starts, by the
// flags' two bits: 1 its middle, 2 anywhere, 3 its end
static __forceinline int piece_start(int start, int end, int size, int how)
{
    int whole = end - start;
    switch (how) {
    case 1:
        return start + (end - size % whole - start) % whole / 2;
    case 2:
        return start + rand() * ((end - size % whole - start) % whole) / 0x7fff;
    case 3:
        return start + (end - size % whole - start) % whole;
    }
    return start;
}

int Class_0073c8d0::FUN_00666320(Class_0073c8c0 *out, const RECT *rect, const RECT *piece,
                                 Class_0073ae70 *texture, int number, BYTE flags)
{
    RECT part = *piece;
    if (!(flags & 4)) {
        part.left = piece_start(piece->left, piece->right, rect->right - rect->left, flags & 3);
        part.right = rect->right - rect->left + part.left;
    }
    if (!(flags & 0x40)) {
        part.top = piece_start(piece->top, piece->bottom, rect->bottom - rect->top, flags >> 4 & 3);
        part.bottom = rect->bottom - rect->top + part.top;
    }
    float shown[4];
    float across = (float)texture->field_1c.field_4[number].field_c;
    int width = rect->right - rect->left;
    int height = rect->bottom - rect->top;
    shown[0] = (part.left + DAT_009dd0f0 * 32.0f) / across;
    shown[2] = (part.top + DAT_009dd0f0 * 32.0f)
        / texture->field_1c.field_4[texture->FUN_00569a10(number)].field_10;
    float right = (float)part.right;
    if (width > 1)
        right += (width - part.right + part.left) / (width - 1);
    shown[1] = (right + DAT_009dd0f8 * 32.0f) / across;
    float bottom = (float)part.bottom;
    if (height > 1)
        bottom += (height - part.bottom + part.top) / (height - 1);
    shown[3] = (bottom + DAT_009dd0f8 * 32.0f)
        / (int)texture->field_1c.field_4[texture->image((unsigned)number >> 24 & 0xf,
                                                   (unsigned)number >> 12 & texture->field_10,
                                                   texture->field_c & number)].field_10;
    Class_0073c8ac *made = new_rectangle(rect);
    if (!made)
        return 0;
    int last = out->field_8;
    set_size(out, last + 1, -1, 1, (NoSlot *)0);
    out->field_4[last] = made;
    return made->LS_0066eda0(shown, texture, (WORD)number, 0xffffffff, 0, 1, 0, 0, 0, 0);
}

// The caret and what's selected, of an edited text. The caret's character and
// the first and the last selected are the low, the next and the third ten bits
// of the window's slot 13, all ones for none
int Class_0073c8d0::FUN_006643a0(Class_0073c8bc *made, const Class_0073c8bc *of)
{
    RECT place = FUN_006676d0();
    RECT at;
    at.left = at.top = at.right = at.bottom = 0;
    unsigned chosen = FUN_0049bd90_s13();
    int state = FUN_0049bd90_s10();
    int i;
    if (of && chosen == (unsigned)of->field_40) {
        for (i = 0; i < of->field_44.field_8; i++) {
            Class_0073c8ac *copy = (Class_0073c8ac *)FUN_006f32e0(sizeof(Class_0073c8ac));
            // Of the text's characters, though it's the selected parts that are counted
            copy = copy ? copy->LS_0066ec20(of->field_70.field_4[i]) : 0;
            int last = made->field_44.field_8;
            made->field_44.FUN_00668e80(last + 1, -1, 1);
            made->field_44.field_4[last] = copy;
            const RECT &now = field_1c->piece((WORD)state, 1);
            const RECT &then = field_1c->piece((WORD)of->field_8, 1);
            const RECT &now_side = field_1c->piece((WORD)state, 3);
            const RECT &then_side = field_1c->piece((WORD)of->field_8, 3);
            int by = then.top - then.bottom - now.top + now.bottom;
            Class_0073c8ac *moved = made->field_44.field_4[i];
            OffsetRect(&moved->field_8,
                       now_side.right - then_side.right - now_side.left + then_side.left, by);
            moved->field_58 += by;
            moved->field_54 += by;
        }
        if ((chosen & 0x3ff) == 0x3ff)
            return 1;
        Class_0073c8ac *copy = (Class_0073c8ac *)FUN_006f32e0(sizeof(Class_0073c8ac));
        made->field_58 = copy ? copy->LS_0066ec20(of->field_58) : 0;
        const RECT &now = field_1c->piece((WORD)state, 1);
        const RECT &then = field_1c->piece((WORD)of->field_8, 1);
        Type_0065de70 *font = field_1c->called_font_first((WORD)FUN_0049bd90_s10());
        const RECT &now_side = field_1c->piece((WORD)state, 3);
        const RECT &then_side = field_1c->piece((WORD)of->field_8, 3);
        int by = font->field_52071 - then.bottom - now.top + then.top + now.bottom;
        Class_0073c8ac *caret = made->field_58;
        OffsetRect(&caret->field_8,
                   now_side.right - then_side.right - now_side.left + then_side.left, by);
        caret->field_54 += by;
        caret->field_58 += by;
        return 1;
    }

    made->field_40 = chosen;
    made->field_44.FUN_00668e80(0, -1, 1);
    made->field_58 = 0;
    DWORD color = field_1c->called_values((WORD)state, 0)
        ? *field_1c->called_values((WORD)state, 0) : 0xffffffff;
    int caret = chosen & 0x3ff;
    int first = chosen >> 10 & 0x3ff;
    int last = chosen >> 20 & 0x3ff;
    Type_0065de70 *font = field_1c->called_font_first((WORD)state);
    int before = 0;                     // the characters of the lines above
    for (i = 0; i < made->field_2c.field_8; i++) {
        int line = made->field_2c.field_4[i];
        if (line < 0)
            continue;
        int start = line >> 10 & 0x3ff;
        int end = line >> 20 & 0x3ff;
        if (caret != 0x3ff
            && ((start < caret && end >= caret) || (caret == start && line & 0x40000000))) {
            at = made->field_70.field_4[before - start + caret]->field_8;
            Class_0073c8ac *shown = font->FUN_0065e970(
                '|', at.left - (font->field_52064 < 0 ? font->field_52064 : 0),
                font->field_52060 * i + made->field_28, &place, color, 10, 0, 0, 0);
            if (shown)
                made->field_58 = shown;
        }
        if (first <= last || last == 0x3ff || first == 0x3ff) {
            if (first == 0x3ff || first <= start)
                at = made->field_70.field_4[before]->field_8;
            else if (first <= end)
                at = made->field_70.field_4[before - start + first]->field_8;
            else
                at.top = at.bottom = 0;
            if (end < last)
                at.right = made->field_70.field_4[(line & 0x3ff) - 1]->field_8.left;
            else if (start < last)
                at.right = made->field_70.field_4[before - start + last]->field_8.left;
            else
                at.top = at.bottom = 0;
            const int *values = field_1c->held_values(0, 1);
            Class_0073c898 *look = DAT_00a3d2ec[*values];
            if (at.bottom != at.top) {
                const RECT *whole = state_piece(look, 0, 0);
                if (whole->right != whole->left) {
                    int number = state_image(look, 0, 0);
                    Class_0073ae70 *texture = state_texture(look, 0, 0);
                    FUN_00666320(&made->field_44, &at, state_piece(look, 0, 0), texture, number, 0);
                }
            }
        }
        before = line & 0x3ff;
    }
    return 1;
}

void Class_0073c8d0::FUN_0065f2c0()
{
    LocalText text;
    int same_state = -1;
    int same_text = -1;
    if (!(field_30 & 1))
        return;
    int state = FUN_0049bd90_s10();
    if (state < 0) {
        field_30 = field_30 & ~0x40 | 0x80;
        return;
    }
    if (!field_1c) {
        field_30 &= ~0xc0;
        return;
    }
    text.assign(FUN_0049bd90_s11() ? FUN_0049bd90_s11() : L"");
    unsigned flags = FUN_0049bd90_s12();
    int chosen = FUN_0049bd90_s13();
    int i;
    for (i = 0; i < field_8.field_8; i++) {
        Class_0073c8bc *image = field_8.field_4[i];
        if ((int)image->field_8 == state) {
            if (image->field_24.is(text.chars()) && field_8.field_4[i]->field_20 == flags
                && field_8.field_4[i]->field_40 == chosen)
                break;
            if (same_state < 0)
                same_state = i;
        } else if (same_text < 0 && image->field_24.is(text.chars())
                   && field_1c->called_font_first((WORD)field_8.field_4[i]->field_8)
                       == field_1c->called_font_first((WORD)state)) {
            const RECT &then = field_1c->freed_piece((WORD)field_8.field_4[i]->field_8, 0);
            const RECT &now = field_1c->freed_piece((WORD)state, 0);
            if (then.right - then.left == now.right - now.left) {
                const RECT &then_high = field_1c->freed_piece((WORD)field_8.field_4[i]->field_8, 0);
                const RECT &now_high = field_1c->freed_piece((WORD)state, 0);
                if (then_high.bottom - then_high.top == now_high.bottom - now_high.top
                    && flags == field_8.field_4[i]->field_20)
                    same_text = i;
            }
        }
    }
    if (i < field_8.field_8) {
        // It has it: put first
        if (i) {
            Class_0073c8bc *image = field_8.field_4[i];
            field_8.insert_at(0, image, 1);
            field_8.remove_at_called(i + 1);
        }
    } else {
        Class_0073c8bc *made = (Class_0073c8bc *)FUN_006f32e0(sizeof(Class_0073c8bc));
        if (!made || !(made = made->FUN_0065ee00()))
            return;
        LS_00671830(made, same_state < 0 ? 0 : field_8.field_4[same_state]);
        if (text.field_0 && text.field_0->field_8 || flags & 0x100) {
            if (same_text < 0)
                LS_006745b0(made, 0);
            else
                LS_006745b0(made, field_8.field_4[same_text]);
        }
        if (flags & 0x100)
            FUN_006643a0(made, same_text < 0 ? 0 : field_8.field_4[same_text]);
        field_8.insert_at(0, made, 1);
        if (--made->field_4 == 0)
            made->FUN_006ffca0(1);
        if (field_8.field_8 > 4)
            field_8.remove_at(4);
    }
    field_30 &= ~0xc0;
    Class_0073c8d0 *child;
    for (i = 0; (child = FUN_005463a0(i)) != 0; i++)
        child->FUN_0065f2c0();
}
