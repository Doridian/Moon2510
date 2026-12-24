// The progress bar as Lost Souls has it: across or upright, by its place, and
// its full part's piece cut with its value instead of drawn in a smaller place
// (it was in src/widgets.cpp).
#include <windows.h>
#include "controls.h"
#include "looks.h"
#include "mesh.h"
#include "renderer.h"

extern "C" float DAT_009dd0f0;          // Graph.S1B and S2B: how much a texture's part is moved
extern "C" float DAT_009dd0f8;          // off its edges, in 32nds of a pixel

int Class_0073b5e8::FUN_00630a10(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                                 Class_0073c898 *look)
{
    RECT whole = { 0, 0, 0, 0 };
    if (!look)
        look = DAT_00a3d2ec[17];
    Class_0073c898 *full = DAT_00a3d2ec[*look->freed_values(0, 2)];
    unsigned where = in_pixels(flags);
    if (!FUN_0062b080(bits(flags), rect, look, window, id, where))
        return 0;
    whole = field_20;
    int upright;
    if (width(field_20) > height(field_20)) {
        whole.left = width(look->freed_piece(0, 3)) + field_20.left;
        whole.right = field_20.right - width(look->freed_piece(0, 4));
        field_7c = whole.right - whole.left;
        whole.right = whole.left;
        upright = 1;
    } else {
        whole.top = height(look->freed_piece(0, 1)) + field_20.top;
        whole.bottom = field_20.bottom - height(look->freed_piece(0, 2));
        field_7c = whole.bottom - whole.top;
        whole.top = whole.bottom;
        upright = 0;
    }
    Class_0073c0b0 *part = new_part<Class_0073c0b0>();
    take(field_68, part);
    return part->LS_0063e1b0(&whole, full, this, upright, 0);
}

void Class_0073b5e8::FUN_00630c60(int low, int high)
{
    field_6c = low;
    field_70 = high;
    LS_0063e080((float)field_74 / (high - low));
}

void Class_0073b5e8::FUN_00630d40(int value)
{
    if (field_74 != value) {
        field_74 = value;
        LS_0063e080((float)value / (field_70 - field_6c));
    }
}

void Class_0073b5e8::LS_0063e080(float share)
{
    RECT place = field_68->rect();
    Class_0073c898 *look = field_68->field_1c;
    Class_0073c0b0 *part = new_part<Class_0073c0b0>();
    take(field_68, part);
    int upright;
    if (width(field_20) > height(field_20)) {
        place.right = (int)(field_7c * share + place.left);
        upright = 1;
    } else {
        place.top = (int)(place.bottom - field_7c * share);
        upright = 0;
    }
    part->LS_0063e1b0(&place, look, this, upright, share);
}

// --- its part ----------------------------------------------------------------------------

int Class_0073c0b0::LS_0063e1b0(const RECT *rect, Class_0073c898 *look, Class_0073c8d0 *control,
                                int upright, float share)
{
    RECT place = { 0, 0, 0, 0 };
    field_58 = control;
    field_5c = share;
    field_60 = upright;
    if (look->field_8 > 0 && look->field_c > 0) {
        field_1c = look;
        field_20 = *rect;
        field_30 = 0x41;
        field_8.FUN_0063b4f0(0, -1, 1);
    } else {
        place = *rect;
        FUN_00667a40(&place, look, 0);
        if (!Class_0073c8d0::FUN_0065f100(&place, look))
            return 0;
    }
    FUN_0065f2c0();
    return 1;
}

__forceinline Class_0073c8ac *copied_rectangle(const Class_0073c8ac *other)
{
    Class_0073c8ac *made = (Class_0073c8ac *)FUN_006f32e0(sizeof(Class_0073c8ac));
    return made ? made->LS_0066ec20(other) : 0;
}

__forceinline void append(Class_0073c8c0 *rectangles, Class_0073c8ac *rectangle)
{
    int last = rectangles->field_8;
    rectangles->FUN_00668e80(last + 1, -1, 1);
    rectangles->field_4[last] = rectangle;
}

// The texture of a state's middle piece, and which of its images
__forceinline Class_0073ae70 *piece_texture(Class_0073c898 *look, WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(state, &found.field_0);
    int image = found.field_0->field_a0[0];
    if (image < 0) {
        found.field_0->FUN_00462c20();
        return 0;
    }
    Class_0073ae70 *texture = DAT_00a3d330.field_4[image & 0xff];
    found.FUN_006cde90();
    return texture;
}

__forceinline int piece_image(Class_0073c898 *look, WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(state, &found.field_0);
    int image = found.field_0->field_a0[0];
    if (image < 0) {
        found.field_0->FUN_00462c20();
        return -1;
    }
    found.FUN_006cde90();
    return image >> 8;
}

int Class_0073c0b0::LS_0063e270(Class_0073c8bc *made, const Class_0073c8bc *of)
{
    if (field_1c->field_8 <= 0 || field_1c->field_c <= 0)
        return Class_0073c8d0::LS_00671830(made, of);
    int state = FUN_0049bd90_s10();
    made->field_8 = state;
    if (of) {
        for (int i = 0; i < of->field_c.field_8; i++)
            append(&made->field_c, copied_rectangle(of->field_c.field_4[i]));
        return 1;
    }
    RECT place = field_20;
    RECT piece = field_1c->freed_piece(state, 0);
    Class_0073ae70 *texture = piece_texture(field_1c, state);
    int number = piece_image(field_1c, state);
    if (field_60)
        piece.right = (int)((piece.right - piece.left) * field_5c + piece.left);
    else
        piece.bottom = (int)((piece.bottom - piece.top) * field_5c + piece.top);
    float part[4];
    part[0] = (DAT_009dd0f0 * 32.0f + piece.left) / (int)texture->field_1c.field_4[number].field_c;
    int tall = texture->field_1c.field_4[texture->FUN_00569a10(number)].field_10;
    part[2] = (DAT_009dd0f0 * 32.0f + piece.top) / tall;
    int across = place.right - place.left;
    int step = 0;
    if (across > 1)
        step = (across - piece.right + piece.left) / (across - 1);
    part[1] = (DAT_009dd0f8 * 32.0f + (step + piece.right))
              / (int)texture->field_1c.field_4[number].field_c;
    int down = place.bottom - place.top;
    step = 0;
    if (down > 1)
        step = (down - piece.bottom + piece.top) / (down - 1);
    part[3] = (DAT_009dd0f8 * 32.0f + (step + piece.bottom))
              / (int)texture->field_1c.field_4[texture->image(number)].field_10;
    Class_0073c8ac *rectangle = new_rectangle(&place);
    if (!rectangle)
        return 0;
    append(&made->field_c, rectangle);
    return rectangle->LS_0066eda0(part, texture, number, 0xffffffff, 0, 1, 0, 0, 0, 0);
}
