// The progress bar as Lost Souls has it: across or upright, by its place, and
// its full part's piece cut with its value instead of drawn in a smaller place
// (it was in src/widgets.cpp).
#include <windows.h>
#include "controls.h"
#include "looks.h"
#include "mesh.h"
#include "renderer.h"

extern "C" float g_texture_edge_near;   // Graph.S1B and S2B: how much a texture's part is moved
extern "C" float g_texture_edge_far;    // off its edges, in 32nds of a pixel

int ProgressBar::make_progress_bar(unsigned flags, const RECT *rect, Window *window, int id,
                                   Look *look)
{
    RECT whole = { 0, 0, 0, 0 };
    if (!look)
        look = g_looks[17];
    Look *full = g_looks[*look->freed_values(0, 2)];
    unsigned where = in_pixels(flags);
    if (!make(bits(flags), rect, look, window, id, where))
        return 0;
    whole = screen_place;
    int upright;
    if (width(screen_place) > height(screen_place)) {
        whole.left = width(look->freed_piece(0, 3)) + screen_place.left;
        whole.right = screen_place.right - width(look->freed_piece(0, 4));
        bar_length = whole.right - whole.left;
        whole.right = whole.left;
        upright = 1;
    } else {
        whole.top = height(look->freed_piece(0, 1)) + screen_place.top;
        whole.bottom = screen_place.bottom - height(look->freed_piece(0, 2));
        bar_length = whole.bottom - whole.top;
        whole.top = whole.bottom;
        upright = 0;
    }
    ProgressThumb *part = new_part<ProgressThumb>();
    take(full_part, part);
    return part->make_progress_thumb(&whole, full, this, upright, 0);
}

void ProgressBar::set_range(int low, int high)
{
    lowest = low;
    highest = high;
    show_share((float)value / (high - low));
}

void ProgressBar::set_value(int value)
{
    if (this->value != value) {
        this->value = value;
        show_share((float)value / (highest - lowest));
    }
}

void ProgressBar::show_share(float share)
{
    RECT place = full_part->rect();
    Look *look = full_part->look;
    ProgressThumb *part = new_part<ProgressThumb>();
    take(full_part, part);
    int upright;
    if (width(screen_place) > height(screen_place)) {
        place.right = (int)(__int64)(bar_length * share + place.left);
        upright = 1;
    } else {
        place.top = (int)(__int64)(place.bottom - bar_length * share);
        upright = 0;
    }
    part->make_progress_thumb(&place, look, this, upright, share);
}

// --- its part ----------------------------------------------------------------------------

int ProgressThumb::make_progress_thumb(const RECT *rect, Look *look, Window *control,
                                       int upright, float share)
{
    RECT place = { 0, 0, 0, 0 };
    this->control = control;
    shown_share = share;
    is_upright = upright;
    if (look->width > 0 && look->height > 0) {
        this->look = look;
        screen_place = *rect;
        window_flags = 0x41;
        images.set_size_called(0, -1, 1);
    } else {
        place = *rect;
        cut_to_look_size(&place, look, 0);
        if (!Window::open_window(&place, look))
            return 0;
    }
    update();
    return 1;
}

__forceinline ScreenPicture *copied_rectangle(const ScreenPictureArray *of, int index)
{
    ScreenPicture *made = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
    return made ? made->construct_like(of->elements[index]) : 0;
}

__forceinline void append(ScreenPictureArray *rectangles, ScreenPicture *rectangle)
{
    int last = rectangles->count;
    rectangles->set_size(last + 1, -1, 1);
    rectangles->elements[last] = rectangle;
}

// The texture of a state's middle piece, and which of its images
__forceinline Texture *piece_texture(Look *look, WORD state)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(state, &found.held);
    int image = found.held->piece_images[0];
    if (image < 0) {
        found.held->release_reference();
        return 0;
    }
    Texture *texture = g_look_textures.elements[image & 0xff];
    found.let_go_called();
    return texture;
}

__forceinline int piece_image(Look *look, WORD state)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(state, &found.held);
    int image = found.held->piece_images[0];
    if (image < 0) {
        found.held->release_reference();
        return -1;
    }
    found.let_go_called();
    return image >> 8;
}

int ProgressThumb::own_make_frame_images(WindowLook *made, const WindowLook *of)
{
    if (look->width <= 0 || look->height <= 0)
        return Window::make_frame_images(made, of);
    int state = this->state();
    made->state = state;
    if (of) {
        for (int i = 0; i < of->pieces.count; i++)
            append(&made->pieces, copied_rectangle(&of->pieces, i));
        return 1;
    }
    RECT place = screen_place;
    RECT piece = look->freed_piece(state, 0);
    Texture *texture = piece_texture(look, state);
    int number = piece_image(look, state);
    if (is_upright)
        piece.right = (int)(__int64)((piece.right - piece.left) * shown_share + piece.left);
    else
        piece.bottom = (int)(__int64)((piece.bottom - piece.top) * shown_share + piece.top);
    float part[4];
    part[0] = (g_texture_edge_near * 32.0f + piece.left)
        / (int)texture->texture_images.elements[number].width;
    int tall = texture->texture_images.elements[texture->image_index(number)].height;
    part[2] = (g_texture_edge_near * 32.0f + piece.top) / tall;
    int across = place.right - place.left;
    int step = 0;
    if (across > 1)
        step = (across - piece.right + piece.left) / (across - 1);
    part[1] = (g_texture_edge_far * 32.0f + (step + piece.right))
              / (int)texture->texture_images.elements[number].width;
    int down = place.bottom - place.top;
    step = 0;
    if (down > 1)
        step = (down - piece.bottom + piece.top) / (down - 1);
    part[3] = (g_texture_edge_far * 32.0f + (step + piece.bottom))
              / (int)texture->texture_images.elements[texture->image(number)].height;
    ScreenPicture *rectangle = new_rectangle(&place);
    if (!rectangle)
        return 0;
    append(&made->pieces, rectangle);
    return rectangle->make_picture(part, texture, number, 0xffffffff, 0, 1, 0, 0, 0, 0);
}
