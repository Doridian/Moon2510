// A window's images made: which of those it keeps is right for its state, its
// text and its caret, or another, what's selected of its text and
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
extern "C" float g_texture_edge_near;
extern "C" float g_texture_edge_far;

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

#ifdef PORT
// port/render/larger.h
extern "C" void moon_larger_repeats(const TextureImage *image, int *across, int *down);

// How often a size goes into a distance, from the left of 0 on as well
static int times_in(int distance, int size)
{
    return distance >= 0 ? distance / size : -((size - 1 - distance) / size);
}

// A piece as wide or as high as its image, of which the player's picture has
// many: across, which of them goes by the place on the screen, so that those
// put side by side run on and windows beside each other don't begin alike. Down,
// it goes by the place in the window: a ground may have an upper edge
static void run_on(const TextureImage &image, const RECT &window, const RECT &place, const RECT &piece,
                   float *shown)
{
    int across, down;
    moon_larger_repeats(&image, &across, &down);
    int width = (int)image.width, height = (int)image.height;
    if (across > 1 && piece.left == 0 && piece.right == width) {
        int first = (times_in(place.left, width) % across + across) % across;
        shown[0] += first;
        shown[1] += first;
    }
    if (down > 1 && piece.top == 0 && piece.bottom == height) {
        int first = (times_in(place.top - window.top, height) % down + down) % down;
        shown[2] += first;
        shown[3] += first;
    }
}
#endif

int Window::add_piece(ScreenPictureArray *out, const RECT *rect, const RECT *piece,
                      Texture *texture, int number, BYTE flags)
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
    float across = (float)texture->texture_images.elements[number].width;
    int width = rect->right - rect->left;
    int height = rect->bottom - rect->top;
    shown[0] = (part.left + g_texture_edge_near * 32.0f) / across;
    shown[2] = (part.top + g_texture_edge_near * 32.0f)
        / texture->texture_images.elements[texture->image_index(number)].height;
    float right = (float)part.right;
    if (width > 1)
        right += (width - part.right + part.left) / (width - 1);
    shown[1] = (right + g_texture_edge_far * 32.0f) / across;
    float bottom = (float)part.bottom;
    if (height > 1)
        bottom += (height - part.bottom + part.top) / (height - 1);
    shown[3] = (bottom + g_texture_edge_far * 32.0f)
        / (int)texture->texture_images.elements[texture->image((unsigned)number >> 24 & 0xf,
                                                   (unsigned)number >> 12 & texture->second_mask,
                                                   texture->third_mask & number)].height;
#ifdef PORT
    run_on(texture->texture_images.elements[number], screen_place, *rect, *piece, shown);
#endif
    ScreenPicture *made = new_rectangle(rect);
    if (!made)
        return 0;
    int last = out->count;
    set_size(out, last + 1, -1, 1, (NoSlot *)0);
    out->elements[last] = made;
    return made->make_picture(shown, texture, (WORD)number, 0xffffffff, 0, 1, 0, 0, 0, 0);
}

// A line of a text as it's looked at: where its characters end, and its first and
// last in the text; each looked up when it's asked for
static __forceinline int line_at(const WindowLook *look, int line)
{
    return look->line_lengths.elements[line];
}

static __forceinline int line_start(const WindowLook *look, int line)
{
    return line_at(look, line) >> 10 & 0x3ff;
}

static __forceinline int line_end(const WindowLook *look, int line)
{
    return line_at(look, line) >> 20 & 0x3ff;
}

// The caret and what's selected, of an edited text. The caret's character and
// the first and the last selected are the low, the next and the third ten bits
// of the window's caret_and_selection, all ones for none
int Window::make_caret_and_selection(WindowLook *made, const WindowLook *of)
{
    RECT place = inner_place();
    RECT at;
    at.left = at.top = at.right = at.bottom = 0;
    unsigned chosen = caret_and_selection();
    int state = this->state();
    int i;
    if (of && chosen == (unsigned)of->caret_and_selection) {
        for (i = 0; i < of->selection_pictures.count; i++) {
            ScreenPicture *copy = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
            // Of the text's characters, though it's the selected parts that are counted
            copy = copy ? copy->construct_like(of->characters.elements[i]) : 0;
            int last = made->selection_pictures.count;
            made->selection_pictures.set_size(last + 1, -1, 1);
            made->selection_pictures.elements[last] = copy;
            const RECT &now = look->piece((WORD)state, 1);
            const RECT &then = look->piece((WORD)of->state, 1);
            const RECT &now_side = look->piece((WORD)state, 3);
            const RECT &then_side = look->piece((WORD)of->state, 3);
            int by = then.top - then.bottom - now.top + now.bottom;
            ScreenPicture *moved = made->selection_pictures.elements[i];
            OffsetRect(&moved->screen_rect,
                       now_side.right - then_side.right - now_side.left + then_side.left, by);
            moved->drawn_bottom += by;
            moved->drawn_top += by;
        }
        if ((chosen & 0x3ff) == 0x3ff)
            return 1;
        ScreenPicture *copy = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
        made->caret = copy ? copy->construct_like(of->caret) : 0;
        const RECT &now = look->piece((WORD)state, 1);
        const RECT &then = look->piece((WORD)of->state, 1);
        Look *own = look;
        GameFont *font = own->called_font_first((WORD)this->state());
        const RECT &now_side = look->piece((WORD)state, 3);
        const RECT &then_side = look->piece((WORD)of->state, 3);
        int by = font->descent - then.bottom - now.top + then.top + now.bottom;
        ScreenPicture *caret = made->caret;
        OffsetRect(&caret->screen_rect,
                   now_side.right - then_side.right - now_side.left + then_side.left, by);
        caret->drawn_top += by;
        caret->drawn_bottom += by;
        return 1;
    }

    made->caret_and_selection = chosen;
    made->selection_pictures.set_size(0, -1, 1);
    made->caret = 0;
    DWORD color = look->called_values((WORD)state, 0)
        ? *look->called_values((WORD)state, 0) : 0xffffffff;
    int caret = chosen & 0x3ff;
    int first = chosen >> 10 & 0x3ff;
    int last = chosen >> 20 & 0x3ff;
    GameFont *font = look->called_font_first((WORD)state);
    int before = 0;                     // the characters of the lines above
    for (i = 0; i < made->line_lengths.count; i++) {
        if (line_at(made, i) < 0)
            continue;
        if (caret != 0x3ff
            && ((line_start(made, i) < caret && line_end(made, i) >= caret)
                || (caret == line_start(made, i) && line_at(made, i) & 0x40000000))) {
            at = made->characters.elements[before - line_start(made, i) + caret]->screen_rect;
            ScreenPicture *shown = font->draw_character(
                '|', at.left - (font->shadow_x < 0 ? font->shadow_x : 0),
                font->line_height * i + made->text_top, &place, color, 10, 0, 0, 0);
            if (shown)
                made->caret = shown;
        }
        if (first <= last || last == 0x3ff || first == 0x3ff) {
            if (first == 0x3ff || first <= line_start(made, i))
                at = made->characters.elements[before]->screen_rect;
            else if (first <= line_end(made, i))
                at = made->characters.elements[before - line_start(made, i) + first]->screen_rect;
            else
                at.top = at.bottom = 0;
            if (line_end(made, i) < last)
                at.right =
                    made->characters.elements[(line_at(made, i) & 0x3ff) - 1]->screen_rect.left;
            else if (line_start(made, i) < last)
                at.right = made->characters.elements[before - line_start(made, i) + last]
                               ->screen_rect.left;
            else
                at.top = at.bottom = 0;
            const int *values = look->held_values(0, 1);
            Look *look = g_looks[*values];
            if (at.bottom != at.top) {
                const RECT *whole = state_piece(look, 0, 0);
                if (whole->right != whole->left) {
                    int number = state_image(look, 0, 0);
                    Texture *texture = state_texture(look, 0, 0);
                    add_piece(&made->selection_pictures, &at, state_piece(look, 0, 0), texture, number, 0);
                }
            }
        }
        before = line_at(made, i) & 0x3ff;
    }
    return 1;
}

void Window::update()
{
    LocalText text;
    int same_state = -1;
    int same_text = -1;
    if (!(window_flags & 1))
        return;
    int state = this->state();
    if (state < 0) {
        window_flags = window_flags & ~0x40 | 0x80;
        return;
    }
    if (!look) {
        window_flags &= ~0xc0;
        return;
    }
    text.assign(shown_text() ? shown_text() : L"");
    unsigned flags = text_flags();
    int chosen = caret_and_selection();
    int i;
    for (i = 0; i < images.count; i++) {
        WindowLook *image = images.elements[i];
        if ((int)image->state == state) {
            if (image->text.is(text.chars()) && images.elements[i]->text_flags == flags
                && images.elements[i]->caret_and_selection == chosen)
                break;
            if (same_state < 0)
                same_state = i;
        } else if (same_text < 0 && image->text.is(text.chars())
                   && look->called_font_first((WORD)images.elements[i]->state)
                       == look->called_font_first((WORD)state)) {
            const RECT &then = look->freed_piece((WORD)images.elements[i]->state, 0);
            const RECT &now = look->freed_piece((WORD)state, 0);
            if (then.right - then.left == now.right - now.left) {
                const RECT &then_high = look->freed_piece((WORD)images.elements[i]->state, 0);
                const RECT &now_high = look->freed_piece((WORD)state, 0);
                if (then_high.bottom - then_high.top == now_high.bottom - now_high.top
                    && flags == images.elements[i]->text_flags)
                    same_text = i;
            }
        }
    }
    if (i < images.count) {
        // It has it: put first
        if (i) {
            WindowLook *image = images.elements[i];
            images.insert_at(0, image, 1);
            images.remove_at_called(i + 1);
        }
    } else {
        WindowLook *made = (WindowLook *)allocate_cleared(sizeof(WindowLook));
        if (!made || !(made = made->construct()))
            return;
        make_frame_images(made, same_state < 0 ? 0 : images.elements[same_state]);
        if (text.buffer && text.buffer->length || flags & 0x100) {
            if (same_text < 0)
                make_text_images(made, 0);
            else
                make_text_images(made, images.elements[same_text]);
        }
        if (flags & 0x100)
            make_caret_and_selection(made, same_text < 0 ? 0 : images.elements[same_text]);
        images.insert_at(0, made, 1);
        if (--made->references == 0)
            made->deleting_destructor(1);
        if (images.count > 4)
            images.remove_at(4);
    }
    window_flags &= ~0xc0;
    Window *child;
    for (i = 0; (child = child_window(i)) != 0; i++)
        child->update();
}
