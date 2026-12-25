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

int ProgressBar::FUN_00630a10(unsigned flags, const RECT *rect, Window *window, int id,
                              Look *look)
{
    RECT whole = { 0, 0, 0, 0 };
    if (!look)
        look = g_looks[17];
    Look *full = g_looks[*look->freed_values(0, 2)];
    unsigned where = in_pixels(flags);
    if (!FUN_0062b080(bits(flags), rect, look, window, id, where))
        return 0;
    whole = screen_place;
    int upright;
    if (width(screen_place) > height(screen_place)) {
        whole.left = width(look->freed_piece(0, 3)) + screen_place.left;
        whole.right = screen_place.right - width(look->freed_piece(0, 4));
        field_7c = whole.right - whole.left;
        whole.right = whole.left;
        upright = 1;
    } else {
        whole.top = height(look->freed_piece(0, 1)) + screen_place.top;
        whole.bottom = screen_place.bottom - height(look->freed_piece(0, 2));
        field_7c = whole.bottom - whole.top;
        whole.top = whole.bottom;
        upright = 0;
    }
    Class_0073c0b0 *part = new_part<Class_0073c0b0>();
    take(field_68, part);
    return part->LS_0063e1b0(&whole, full, this, upright, 0);
}

void ProgressBar::set_range(int low, int high)
{
    field_6c = low;
    field_70 = high;
    LS_0063e080((float)field_74 / (high - low));
}

void ProgressBar::set_value(int value)
{
    if (field_74 != value) {
        field_74 = value;
        LS_0063e080((float)value / (field_70 - field_6c));
    }
}

void ProgressBar::LS_0063e080(float share)
{
    RECT place = field_68->rect();
    Look *look = field_68->look;
    Class_0073c0b0 *part = new_part<Class_0073c0b0>();
    take(field_68, part);
    int upright;
    if (width(screen_place) > height(screen_place)) {
        place.right = (int)(__int64)(field_7c * share + place.left);
        upright = 1;
    } else {
        place.top = (int)(__int64)(place.bottom - field_7c * share);
        upright = 0;
    }
    part->LS_0063e1b0(&place, look, this, upright, share);
}

// --- its part ----------------------------------------------------------------------------

int Class_0073c0b0::LS_0063e1b0(const RECT *rect, Look *look, Window *control,
                                int upright, float share)
{
    RECT place = { 0, 0, 0, 0 };
    field_58 = control;
    field_5c = share;
    field_60 = upright;
    if (look->width > 0 && look->height > 0) {
        this->look = look;
        screen_place = *rect;
        window_flags = 0x41;
        images.FUN_0063b4f0(0, -1, 1);
    } else {
        place = *rect;
        FUN_00667a40(&place, look, 0);
        if (!Window::FUN_0065f100(&place, look))
            return 0;
    }
    update();
    return 1;
}

__forceinline ScreenPicture *copied_rectangle(const Class_0073c8c0 *of, int index)
{
    ScreenPicture *made = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
    return made ? made->LS_0066ec20(of->elements[index]) : 0;
}

__forceinline void append(Class_0073c8c0 *rectangles, ScreenPicture *rectangle)
{
    int last = rectangles->count;
    rectangles->FUN_00668e80(last + 1, -1, 1);
    rectangles->elements[last] = rectangle;
}

// The texture of a state's middle piece, and which of its images
__forceinline Texture *piece_texture(Look *look, WORD state)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(state, &found.held);
    int image = found.held->field_a0[0];
    if (image < 0) {
        found.held->release_reference();
        return 0;
    }
    Texture *texture = DAT_00a3d330.elements[image & 0xff];
    found.FUN_006cde90();
    return texture;
}

__forceinline int piece_image(Look *look, WORD state)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(state, &found.held);
    int image = found.held->field_a0[0];
    if (image < 0) {
        found.held->release_reference();
        return -1;
    }
    found.FUN_006cde90();
    return image >> 8;
}

int Class_0073c0b0::LS_0063e270(WindowLook *made, const WindowLook *of)
{
    if (look->width <= 0 || look->height <= 0)
        return Window::LS_00671830(made, of);
    int state = this->state();
    made->field_8 = state;
    if (of) {
        for (int i = 0; i < of->field_c.count; i++)
            append(&made->field_c, copied_rectangle(&of->field_c, i));
        return 1;
    }
    RECT place = screen_place;
    RECT piece = look->freed_piece(state, 0);
    Texture *texture = piece_texture(look, state);
    int number = piece_image(look, state);
    if (field_60)
        piece.right = (int)(__int64)((piece.right - piece.left) * field_5c + piece.left);
    else
        piece.bottom = (int)(__int64)((piece.bottom - piece.top) * field_5c + piece.top);
    float part[4];
    part[0] = (DAT_009dd0f0 * 32.0f + piece.left) / (int)texture->texture_images.elements[number].field_c;
    int tall = texture->texture_images.elements[texture->FUN_00569a10(number)].field_10;
    part[2] = (DAT_009dd0f0 * 32.0f + piece.top) / tall;
    int across = place.right - place.left;
    int step = 0;
    if (across > 1)
        step = (across - piece.right + piece.left) / (across - 1);
    part[1] = (DAT_009dd0f8 * 32.0f + (step + piece.right))
              / (int)texture->texture_images.elements[number].field_c;
    int down = place.bottom - place.top;
    step = 0;
    if (down > 1)
        step = (down - piece.bottom + piece.top) / (down - 1);
    part[3] = (DAT_009dd0f8 * 32.0f + (step + piece.bottom))
              / (int)texture->texture_images.elements[texture->image(number)].field_10;
    ScreenPicture *rectangle = new_rectangle(&place);
    if (!rectangle)
        return 0;
    append(&made->field_c, rectangle);
    return rectangle->LS_0066eda0(part, texture, number, 0xffffffff, 0, 1, 0, 0, 0, 0);
}
