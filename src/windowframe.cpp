// A window's frame made for its state: the nine pieces of its look put
// around its place (src/window.h, src/looks.h).
#include <windows.h>
#include "globals.h"
#include "looks.h"
#include "mesh.h"
#include "renderer.h"
#include "widgets.h"

// A state's pieces
enum {
    MIDDLE, TOP, BOTTOM, LEFT, RIGHT, TOP_LEFT, TOP_RIGHT, BOTTOM_LEFT, BOTTOM_RIGHT
};

// How the frame goes: the same four bits across and down for the middle, then
// which pieces are drawn with the one beside them, whose image goes on in
// theirs
enum {
    WRAPS = 1,                          // the middle is all of its texture's width
    REPEATED = 2,                       // it's put there as often as it goes
    STRETCHED = 4,                      // it's stretched, by the look's bit 2
    CUT = 8,                            // it's larger than the place
    WRAPS_DOWN = 0x10, REPEATED_DOWN = 0x20, STRETCHED_DOWN = 0x40, CUT_DOWN = 0x80,
    WITH_LEFT = 0x100, WITH_RIGHT = 0x200, WITH_TOP = 0x400, WITH_BOTTOM = 0x800,
    WITH_TOP_LEFT = 0x1000, WITH_BOTTOM_LEFT = 0x2000, WITH_TOP_RIGHT = 0x4000,
    WITH_BOTTOM_RIGHT = 0x8000
};

// A state's piece, looked up by a call and let go of by one
static __forceinline const RECT &called(Look *look, WORD state, int index)
{
    return look->freed_piece(state, index);
}

static __forceinline Texture *called_texture(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(state, &found.held);
    int image = found.held->piece_images[index];
    if (image < 0) {
        found.held->release_reference();
        return 0;
    }
    Texture *texture = g_look_textures.elements[image & 0xff];
    found.let_go_called();
    return texture;
}

static __forceinline int called_image(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(state, &found.held);
    int image = found.held->piece_images[index];
    if (image < 0) {
        found.held->release_reference();
        return -1;
    }
    found.let_go_called();
    return image >> 8;
}

// Whether a piece is of the image given
static __forceinline int is_of(Look *look, WORD state, int index, Texture *texture, int number)
{
    return called_texture(look, state, index) == texture
        && called_image(look, state, index) == number;
}

// Where in it a piece that's cut starts, by add_piece's flags
static __forceinline unsigned starts(Look *look)
{
    int bits = look->look_flags;
    return (bits >> 6 & 3) << 4 | bits >> 4 & 3;
}

// A look like another's: its pictures copied
static __forceinline void copy_look(WindowLook *made, const WindowLook *of)
{
    for (int i = 0; i < of->pieces.count; i++) {
        ScreenPicture *copy = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
        copy = copy ? copy->construct_like(of->pieces.elements[i]) : 0;
        int last = made->pieces.count;
        made->pieces.set_size(last + 1, -1, 1);
        made->pieces.elements[last] = copy;
    }
}

// The sides and the corners the middle's image goes on in: those are drawn with it
static __forceinline void find_sides_with_middle(Window *window, int state, unsigned &bits,
                                                 int left, int top, int right, int bottom,
                                                 Texture *texture, int number)
{
    if (!left || (!(bits & STRETCHED) && is_of(window->look, state, LEFT, texture, number)
        && called(window->look, state, LEFT).right == called(window->look, state, MIDDLE).left))
        bits |= WITH_LEFT;
    if (!right || (!(bits & (STRETCHED | CUT)) && is_of(window->look, state, RIGHT, texture, number)
                   && called(window->look, state, RIGHT).left
                       == called(window->look, state, MIDDLE).right))
        bits |= WITH_RIGHT;
    if (!top || (!(bits & STRETCHED_DOWN) && is_of(window->look, state, TOP, texture, number)
        && called(window->look, state, TOP).bottom == called(window->look, state, MIDDLE).top
        && (!left || !(bits & WITH_LEFT)
        || (is_of(window->look, state, TOP_LEFT, texture, number)
        && called(window->look, state, TOP_LEFT).right == called(window->look, state, MIDDLE).left
        && called(window->look, state, TOP_LEFT).bottom == called(window->look, state,
        MIDDLE).top)) && (!right || !(bits & WITH_RIGHT)
        || (is_of(window->look, state, TOP_RIGHT, texture, number)
        && called(window->look, state, TOP_RIGHT).left == called(window->look, state, MIDDLE).right
        && called(window->look, state, TOP_RIGHT).bottom == called(window->look, state,
        MIDDLE).top))))
        bits |= WITH_TOP | (bits & WITH_LEFT) << 4 | (bits & WITH_RIGHT) << 5;
    // Of the lower corners it's the bottoms that are compared, with the middle's
    // top, as of the upper ones: the original's own slip
    if (!bottom || (!(bits & (STRETCHED_DOWN | CUT_DOWN))
                    && is_of(window->look, state, BOTTOM, texture, number)
                    && called(window->look, state, BOTTOM).top
                        == called(window->look, state, MIDDLE).bottom
                    && (!left || !(bits & WITH_LEFT)
                        || (is_of(window->look, state, BOTTOM_LEFT, texture, number)
                            && called(window->look, state, BOTTOM_LEFT).right
                                == called(window->look, state, MIDDLE).left
                            && called(window->look, state, BOTTOM_LEFT).bottom
                                == called(window->look, state, MIDDLE).top))
                    && (!right || !(bits & WITH_RIGHT)
                        || (is_of(window->look, state, BOTTOM_RIGHT, texture, number)
                            && called(window->look, state, BOTTOM_RIGHT).left
                                == called(window->look, state, MIDDLE).right
                            && called(window->look, state, BOTTOM_RIGHT).bottom
                                == called(window->look, state, MIDDLE).top))))
        bits |= WITH_BOTTOM | (bits & WITH_LEFT) << 5 | (bits & WITH_RIGHT) << 6;
}

// How the middle fills its place: stretched, cut off, or put side by side, by its
// texture's own wrapping where the piece is as wide as that
static __forceinline void choose_filling(Window *window, const RECT &place, unsigned &bits,
                                         int across, int down)
{
    if (place.right - place.left != across && across) {
        if (window->look->look_flags & 4)
            bits = STRETCHED;
        else if (place.right - place.left < across)
            bits = CUT;
        else if (window->look->held_piece(0, MIDDLE).left == 0
                 && window->look->held_piece(0, MIDDLE).right
                     == state_texture(window->look, 0, MIDDLE)->texture_images.elements->width)
            bits = WRAPS;
        else
            bits = REPEATED;
    }
    if (place.bottom - place.top != down && down) {
        if (window->look->look_flags & 8) {
            bits |= STRETCHED_DOWN;
        } else if (place.bottom - place.top < down) {
            bits |= CUT_DOWN;
        } else {
            int wraps = 0;
            if (window->look->held_piece(0, MIDDLE).top == 0) {
                int whole = window->look->held_piece(0, MIDDLE).bottom;
                Texture *texture = called_texture(window->look, 0, MIDDLE);
                wraps = whole
                    == texture->texture_images.elements[texture->image_index(0)].height;
            }
            bits |= wraps ? WRAPS_DOWN : REPEATED_DOWN;
        }
    }

}

// One of the two sides, with the corners above and below it that its image goes on in
static __forceinline void put_side(Window *window, WindowLook *made, int state, unsigned &bits,
                                   int left, int top, int right, int bottom, int side, int upper,
                                   unsigned with_upper, int lower, unsigned with_lower)
{
    RECT place = {0, 0, 0, 0};
    RECT from = {0, 0, 0, 0};
    Texture *texture = called_texture(window->look, state, side);
    int number = called_image(window->look, state, side);
    if (!top || (is_of(window->look, state, upper, texture, number) && !(bits & STRETCHED_DOWN)
        && called(window->look, state, upper).left == called(window->look, state, side).left
        && called(window->look, state, upper).bottom == called(window->look, state, side).top)) {
        bits |= with_upper;
        place.top = window->screen_place.top;
        from.top = called(window->look, state, upper).top;
    } else {
        place.top = window->screen_place.top + top;
        from.top = called(window->look, state, side).top;
    }
    if (!bottom || (is_of(window->look, state, lower, texture, number) && !(bits & STRETCHED_DOWN)
        && called(window->look, state, lower).left == called(window->look, state, side).left
        && called(window->look, state, lower).top == called(window->look, state, side).bottom)) {
        bits |= with_lower;
        place.bottom = window->screen_place.bottom;
        from.bottom = called(window->look, state, lower).bottom;
    } else {
        place.bottom = window->screen_place.bottom - bottom;
        from.bottom = called(window->look, state, side).bottom;
    }
    if (side == LEFT) {
        place.left = window->screen_place.left;
        place.right = place.left + left;
    } else {
        place.right = window->screen_place.right;
        place.left = place.right - right;
    }
    from.left = called(window->look, state, side).left;
    from.right = called(window->look, state, side).right;
    if (!(bits & REPEATED_DOWN))
        window->add_piece(&made->pieces, &place, &from, texture, number,
                          starts(window->look) | bits & STRETCHED_DOWN);
    else
        window->add_piece_down(&made->pieces, &place, &from, texture, number,
                               window->screen_place.top - place.top + top,
                               place.bottom - window->screen_place.bottom + bottom,
                               starts(window->look) | bits & (STRETCHED | STRETCHED_DOWN));
}

// The top or the bottom, with the corners its image goes on in that aren't drawn yet
static __forceinline void put_edge(Window *window, WindowLook *made, int state, unsigned &bits,
                                   int left, int top, int right, int bottom, int edge, int first,
                                   unsigned with_first, int last, unsigned with_last)
{
    RECT place = {0, 0, 0, 0};
    RECT from = {0, 0, 0, 0};
    Texture *texture = window->look->state_texture(state, edge);
    int number = window->look->state_image(state, edge);
    if (!(bits & with_first)
        && (!left || (window->look->state_texture(state, first) == texture
                      && window->look->state_image(state, first) == number && !(bits & STRETCHED)
                      && window->look->state_piece_rect(state, first)->top
                          == window->look->state_piece_rect(state, edge)->top
                      && window->look->state_piece_rect(state, first)->right
                          == window->look->state_piece_rect(state, edge)->left))) {
        place.left = window->screen_place.left;
        bits |= with_first;
        from.left = window->look->state_piece_rect(state, first)->left;
    } else {
        place.left = window->screen_place.left + left;
        from.left = window->look->state_piece_rect(state, edge)->left;
    }
    if (!(bits & with_last)
        && (!right || (window->look->state_texture(state, last) == texture
                      && window->look->state_image(state, last) == number && !(bits & STRETCHED)
                      && window->look->state_piece_rect(state, last)->top
                          == window->look->state_piece_rect(state, edge)->top
                      && window->look->state_piece_rect(state, last)->left
                          == window->look->state_piece_rect(state, edge)->right))) {
        place.right = window->screen_place.right;
        bits |= with_last;
        from.right = window->look->state_piece_rect(state, last)->right;
    } else {
        place.right = window->screen_place.right - right;
        from.right = window->look->state_piece_rect(state, edge)->right;
    }
    if (edge == TOP) {
        place.top = window->screen_place.top;
        place.bottom = place.top + top;
    } else {
        place.bottom = window->screen_place.bottom;
        place.top = place.bottom - bottom;
    }
    from.top = window->look->state_piece_rect(state, edge)->top;
    from.bottom = window->look->state_piece_rect(state, edge)->bottom;
    if (!(bits & REPEATED))
        window->add_piece(&made->pieces, &place, &from, texture, number,
                          starts(window->look) | bits & STRETCHED);
    else
        window->add_piece_across(&made->pieces, &place, &from, texture, number,
                                 window->screen_place.left - place.left + left,
                                 place.right - window->screen_place.right + right,
                                 starts(window->look) | bits & (STRETCHED | STRETCHED_DOWN));
}

// A row of the middle put side by side, with what the two sides go on in
static __forceinline void put_row(Window *window, WindowLook *made, int state, RECT &place,
                                  RECT &from, unsigned bits, int left, int right,
                                  Texture *texture, int number)
{
    if (bits & WITH_LEFT) {
        place.left = window->screen_place.left;
        from.left = called(window->look, state, LEFT).left;
    } else {
        from.left = called(window->look, state, MIDDLE).left;
    }
    if (bits & WITH_RIGHT) {
        place.right = window->screen_place.right;
        from.right = called(window->look, state, RIGHT).right;
    } else {
        from.right = called(window->look, state, MIDDLE).right;
    }
    window->add_piece_across(&made->pieces, &place, &from, texture, number,
                             window->screen_place.left - place.left + left,
                             place.right - window->screen_place.right + right,
                             starts(window->look) | bits & (STRETCHED | STRETCHED_DOWN));
}

// The middle, with the sides it goes with: stretched, or once and again across and
// down
static __forceinline void put_middle(Window *window, WindowLook *made, int state, RECT &place,
                                     unsigned bits, int down, int left, int top, int right,
                                     int bottom, Texture *texture, int number)
{
    RECT from = {0, 0, 0, 0};
    if (!(bits & REPEATED) && !(bits & REPEATED_DOWN)) {
        if (bits & WITH_LEFT) {
            place.left -= left;
            from.left = called(window->look, state, LEFT).left;
        } else {
            from.left = called(window->look, state, MIDDLE).left;
        }
        if (bits & WITH_RIGHT) {
            place.right += right;
            from.right = called(window->look, state, RIGHT).right;
        } else {
            from.right = called(window->look, state, MIDDLE).right;
        }
        if (bits & WITH_TOP) {
            place.top -= top;
            from.top = called(window->look, state, TOP).top;
        } else {
            from.top = called(window->look, state, MIDDLE).top;
        }
        if (bits & WITH_BOTTOM) {
            place.bottom += bottom;
            from.bottom = called(window->look, state, BOTTOM).bottom;
        } else {
            from.bottom = called(window->look, state, MIDDLE).bottom;
        }
        window->add_piece(&made->pieces, &place, &from, texture, number,
                     starts(window->look) | bits & (STRETCHED | STRETCHED_DOWN));
    } else if (!(bits & REPEATED)) {
        from.left = called(window->look, state, MIDDLE).left;
        from.right = called(window->look, state, MIDDLE).right;
        if (bits & WITH_TOP) {
            place.top -= top;
            from.top = called(window->look, state, TOP).top;
        } else {
            from.top = called(window->look, state, MIDDLE).top;
        }
        if (bits & WITH_BOTTOM) {
            place.bottom = window->screen_place.bottom;
            from.bottom = called(window->look, state, BOTTOM).bottom;
        } else {
            from.bottom = called(window->look, state, MIDDLE).bottom;
        }
        window->add_piece_down(&made->pieces, &place, &from, texture, number,
                     window->screen_place.top - place.top + top,
                         place.bottom - window->screen_place.bottom + bottom,
                     starts(window->look) | bits & (STRETCHED | STRETCHED_DOWN));
    } else if (!(bits & REPEATED_DOWN)) {
        from.top = called(window->look, state, MIDDLE).top;
        from.bottom = called(window->look, state, MIDDLE).bottom;
        if (bits & WITH_LEFT) {
            place.left -= left;
            from.left = called(window->look, state, LEFT).left;
        } else {
            from.left = called(window->look, state, MIDDLE).left;
        }
        if (bits & WITH_RIGHT) {
            place.right = window->screen_place.right;
            from.right = called(window->look, state, RIGHT).right;
        } else {
            from.right = called(window->look, state, MIDDLE).right;
        }
        window->add_piece_across(&made->pieces, &place, &from, texture, number,
                     window->screen_place.left - place.left + left,
                         place.right - window->screen_place.right + right,
                     starts(window->look) | bits & (STRETCHED | STRETCHED_DOWN));
    } else {
        // Row after row: the first with the top's, the last with the bottom's
        if (bits & WITH_TOP) {
            place.top -= top;
            from.top = called(window->look, state, TOP).top;
        } else {
            from.top = called(window->look, state, MIDDLE).top;
        }
        from.bottom = called(window->look, state, MIDDLE).bottom;
        place.bottom = from.bottom - from.top + place.top;
        put_row(window, made, state, place, from, bits, left, right, texture, number);
        from.top = called(window->look, state, MIDDLE).top;
        while (place.bottom + down <= window->screen_place.bottom - bottom) {
            place.top = place.bottom;
            place.bottom += down;
            put_row(window, made, state, place, from, bits, left, right, texture, number);
        }
        place.top = place.bottom;
        if (bits & WITH_BOTTOM) {
            place.bottom = window->screen_place.bottom;
            from.bottom = called(window->look, state, BOTTOM).bottom;
            from.top = from.bottom - place.bottom + place.top;
        } else {
            place.bottom = window->screen_place.bottom - bottom;
            from.bottom = from.top - place.top + place.bottom;
        }
        put_row(window, made, state, place, from, bits, left, right, texture, number);
    }
}

// The corners that weren't drawn with anything else
static __forceinline void put_corners(Window *window, WindowLook *made, int state, unsigned bits,
                                      int left, int top, int right, int bottom)
{
    if (!(bits & WITH_TOP_LEFT)) {
        RECT corner = {window->screen_place.left, window->screen_place.top,
            window->screen_place.left + left, window->screen_place.top + top};
        window->add_state_piece(&made->pieces, &corner, state, TOP_LEFT);
    }
    if (!(bits & WITH_TOP_RIGHT)) {
        RECT corner = {window->screen_place.right - right, window->screen_place.top,
            window->screen_place.right, window->screen_place.top + top};
        window->add_state_piece(&made->pieces, &corner, state, TOP_RIGHT);
    }
    if (!(bits & WITH_BOTTOM_LEFT)) {
        RECT corner = {window->screen_place.left, window->screen_place.bottom - bottom,
            window->screen_place.left + left,
                       window->screen_place.bottom};
        window->add_state_piece(&made->pieces, &corner, state, BOTTOM_LEFT);
    }
    if (!(bits & WITH_BOTTOM_RIGHT)) {
        RECT corner = {window->screen_place.right - right, window->screen_place.bottom - bottom,
            window->screen_place.right,
                       window->screen_place.bottom};
        window->add_state_piece(&made->pieces, &corner, state, BOTTOM_RIGHT);
    }
}

#ifdef PORT
// The arrow of a button that's longer than its look, once in its middle rather than
// again and again along it; before and after it the ground, by its
// first line of pixels. Only where the player's pictures are: the original's look as they did
static bool put_one_arrow(Window *window, WindowLook *made, int state, const RECT &place, unsigned bits)
{
    const int LONGEST = 12;             // what's repeated is a pattern if it's longer
    RECT whole = called(window->look, state, MIDDLE);
    int across = whole.right - whole.left, down = whole.bottom - whole.top;
    unsigned filling = bits & 0xff;
    bool lying = (filling & ~STRETCHED_DOWN) == REPEATED && across <= LONGEST && down > across;
    if (!lying && !((filling & ~STRETCHED) == REPEATED_DOWN && down <= LONGEST && across > down))
        return false;
    Texture *texture = called_texture(window->look, state, MIDDLE);
    int number = called_image(window->look, state, MIDDLE);
    if (number < 0 || !texture->texture_images.elements[number].larger)
        return false;
    int length = lying ? place.right - place.left : place.bottom - place.top;
    int size = lying ? across * (place.bottom - place.top) / down : down * (place.right - place.left) / across;
    if (length < size * 3 / 2)
        size = length;
    // (add_piece itself gives a stretched part of no width one line)
    int before = (length - size) / 2;
    const int ends[4] = {0, before, before + size, length};
    for (int i = 0; i < 3; i++) {
        RECT part = place, from = whole;
        if (lying) {
            part.left = place.left + ends[i];
            part.right = place.left + ends[i + 1];
            if (i != 1)
                from.right = from.left;
        } else {
            part.top = place.top + ends[i];
            part.bottom = place.top + ends[i + 1];
            if (i != 1)
                from.bottom = from.top;
        }
        if (ends[i] < ends[i + 1])
            window->add_piece(&made->pieces, &part, &from, texture, number,
                              starts(window->look) | STRETCHED | STRETCHED_DOWN);
    }
    return true;
}
#endif

int Window::make_frame_images(WindowLook *made, const WindowLook *of)
{
    int state = this->state();
    RECT place = {0, 0, 0, 0};
    RECT from = {0, 0, 0, 0};
    unsigned bits = 0;
    made->state = state;
    if (of) {
        copy_look(made, of);
        return 1;
    }

    const RECT &middle = look->held_piece((WORD)state, MIDDLE);
    int across = middle.right - middle.left;
    const RECT &middle_down = look->held_piece((WORD)state, MIDDLE);
    int down = middle_down.bottom - middle_down.top;
    const RECT &left_piece = look->held_piece((WORD)state, LEFT);
    int left = left_piece.right - left_piece.left;
    const RECT &top_piece = look->held_piece((WORD)state, TOP);
    int top = top_piece.bottom - top_piece.top;
    const RECT &right_piece = look->held_piece((WORD)state, RIGHT);
    int right = right_piece.right - right_piece.left;
    const RECT &bottom_piece = look->held_piece((WORD)state, BOTTOM);
    int bottom = bottom_piece.bottom - bottom_piece.top;
    place.left = screen_place.left + left;
    place.right = screen_place.right - right;
    place.top = screen_place.top + top;
    place.bottom = screen_place.bottom - bottom;

    choose_filling(this, place, bits, across, down);
    Texture *texture = called_texture(look, state, MIDDLE);
    int number = called_image(look, state, MIDDLE);
    find_sides_with_middle(this, state, bits, left, top, right, bottom, texture, number);
#ifdef PORT
    if (across && down && put_one_arrow(this, made, state, place, bits)) {
        // The sides beside it are drawn by themselves
        bits &= ~(WITH_LEFT | WITH_RIGHT | WITH_TOP | WITH_BOTTOM);
        bits |= (left ? 0 : WITH_LEFT) | (right ? 0 : WITH_RIGHT) | (top ? 0 : WITH_TOP) | (bottom ? 0 : WITH_BOTTOM);
    } else
#endif
    if (across && down)
        put_middle(this, made, state, place, bits, down, left, top, right, bottom, texture, number);
    if (!(bits & WITH_LEFT))
        put_side(this, made, state, bits, left, top, right, bottom, LEFT, TOP_LEFT, WITH_TOP_LEFT,
                 BOTTOM_LEFT, WITH_BOTTOM_LEFT);
    if (!(bits & WITH_RIGHT))
        put_side(this, made, state, bits, left, top, right, bottom, RIGHT, TOP_RIGHT,
                 WITH_TOP_RIGHT, BOTTOM_RIGHT, WITH_BOTTOM_RIGHT);
    if (!(bits & WITH_TOP))
        put_edge(this, made, state, bits, left, top, right, bottom, TOP, TOP_LEFT, WITH_TOP_LEFT,
                 TOP_RIGHT, WITH_TOP_RIGHT);
    if (!(bits & WITH_BOTTOM))
        put_edge(this, made, state, bits, left, top, right, bottom, BOTTOM, BOTTOM_LEFT,
                 WITH_BOTTOM_LEFT, BOTTOM_RIGHT, WITH_BOTTOM_RIGHT);
    put_corners(this, made, state, bits, left, top, right, bottom);
    return 1;
}
