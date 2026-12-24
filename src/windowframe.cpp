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
    look->states.FUN_004961e0(state, &found.held);
    int image = found.held->field_a0[index];
    if (image < 0) {
        found.held->release_reference();
        return 0;
    }
    Texture *texture = DAT_00a3d330.elements[image & 0xff];
    found.FUN_006cde90();
    return texture;
}

static __forceinline int called_image(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(state, &found.held);
    int image = found.held->field_a0[index];
    if (image < 0) {
        found.held->release_reference();
        return -1;
    }
    found.FUN_006cde90();
    return image >> 8;
}

// Whether a piece is of the image given
static __forceinline int is_of(Look *look, WORD state, int index,
                               Texture *texture, int number)
{
    return called_texture(look, state, index) == texture
        && called_image(look, state, index) == number;
}

// Where in it a piece that's cut starts, by FUN_00666320's flags
static __forceinline unsigned starts(Look *look)
{
    int bits = look->field_4;
    return (bits >> 6 & 3) << 4 | bits >> 4 & 3;
}

int Window::LS_00671830(WindowLook *made, const WindowLook *of)
{
    int state = this->state();
    RECT place = {0, 0, 0, 0};
    RECT from = {0, 0, 0, 0};
    unsigned bits = 0;
    made->field_8 = state;
    if (of) {
        for (int i = 0; i < of->field_c.count; i++) {
            ScreenPicture *copy = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
            copy = copy ? copy->LS_0066ec20(of->field_c.elements[i]) : 0;
            int last = made->field_c.count;
            made->field_c.FUN_00668e80(last + 1, -1, 1);
            made->field_c.elements[last] = copy;
        }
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

    if (place.right - place.left != across && across) {
        if (look->field_4 & 4)
            bits = STRETCHED;
        else if (place.right - place.left < across)
            bits = CUT;
        else if (look->held_piece(0, MIDDLE).left == 0
                 && look->held_piece(0, MIDDLE).right
                     == state_texture(look, 0, MIDDLE)->texture_images.elements->field_c)
            bits = WRAPS;
        else
            bits = REPEATED;
    }
    if (place.bottom - place.top != down && down) {
        if (look->field_4 & 8) {
            bits |= STRETCHED_DOWN;
        } else if (place.bottom - place.top < down) {
            bits |= CUT_DOWN;
        } else {
            int wraps = 0;
            if (look->held_piece(0, MIDDLE).top == 0) {
                int whole = look->held_piece(0, MIDDLE).bottom;
                Texture *texture = called_texture(look, 0, MIDDLE);
                wraps = whole == texture->texture_images.elements[texture->FUN_00569a10(0)].field_10;
            }
            bits |= wraps ? WRAPS_DOWN : REPEATED_DOWN;
        }
    }

    // The sides and the corners the middle's image goes on in
    Texture *texture = called_texture(look, state, MIDDLE);
    int number = called_image(look, state, MIDDLE);
    if (!left || (!(bits & STRETCHED) && is_of(look, state, LEFT, texture, number)
                  && called(look, state, LEFT).right == called(look, state, MIDDLE).left))
        bits |= WITH_LEFT;
    if (!right || (!(bits & (STRETCHED | CUT)) && is_of(look, state, RIGHT, texture, number)
                   && called(look, state, RIGHT).left
                       == called(look, state, MIDDLE).right))
        bits |= WITH_RIGHT;
    if (!top || (!(bits & STRETCHED_DOWN) && is_of(look, state, TOP, texture, number)
                 && called(look, state, TOP).bottom == called(look, state, MIDDLE).top
                 && (!left || !(bits & WITH_LEFT)
                     || (is_of(look, state, TOP_LEFT, texture, number)
                         && called(look, state, TOP_LEFT).right
                             == called(look, state, MIDDLE).left
                         && called(look, state, TOP_LEFT).bottom
                             == called(look, state, MIDDLE).top))
                 && (!right || !(bits & WITH_RIGHT)
                     || (is_of(look, state, TOP_RIGHT, texture, number)
                         && called(look, state, TOP_RIGHT).left
                             == called(look, state, MIDDLE).right
                         && called(look, state, TOP_RIGHT).bottom
                             == called(look, state, MIDDLE).top))))
        bits |= WITH_TOP | (bits & WITH_LEFT) << 4 | (bits & WITH_RIGHT) << 5;
    // Of the lower corners it's the bottoms that are compared, with the middle's
    // top, as of the upper ones: the original's own slip
    if (!bottom || (!(bits & (STRETCHED_DOWN | CUT_DOWN))
                    && is_of(look, state, BOTTOM, texture, number)
                    && called(look, state, BOTTOM).top
                        == called(look, state, MIDDLE).bottom
                    && (!left || !(bits & WITH_LEFT)
                        || (is_of(look, state, BOTTOM_LEFT, texture, number)
                            && called(look, state, BOTTOM_LEFT).right
                                == called(look, state, MIDDLE).left
                            && called(look, state, BOTTOM_LEFT).bottom
                                == called(look, state, MIDDLE).top))
                    && (!right || !(bits & WITH_RIGHT)
                        || (is_of(look, state, BOTTOM_RIGHT, texture, number)
                            && called(look, state, BOTTOM_RIGHT).left
                                == called(look, state, MIDDLE).right
                            && called(look, state, BOTTOM_RIGHT).bottom
                                == called(look, state, MIDDLE).top))))
        bits |= WITH_BOTTOM | (bits & WITH_LEFT) << 5 | (bits & WITH_RIGHT) << 6;

    if (across && down) {
        if (!(bits & REPEATED) && !(bits & REPEATED_DOWN)) {
            if (bits & WITH_LEFT) {
                place.left -= left;
                from.left = called(look, state, LEFT).left;
            } else {
                from.left = called(look, state, MIDDLE).left;
            }
            if (bits & WITH_RIGHT) {
                place.right += right;
                from.right = called(look, state, RIGHT).right;
            } else {
                from.right = called(look, state, MIDDLE).right;
            }
            if (bits & WITH_TOP) {
                place.top -= top;
                from.top = called(look, state, TOP).top;
            } else {
                from.top = called(look, state, MIDDLE).top;
            }
            if (bits & WITH_BOTTOM) {
                place.bottom += bottom;
                from.bottom = called(look, state, BOTTOM).bottom;
            } else {
                from.bottom = called(look, state, MIDDLE).bottom;
            }
            FUN_00666320(&made->field_c, &place, &from, texture, number,
                         starts(look) | bits & (STRETCHED | STRETCHED_DOWN));
        } else if (!(bits & REPEATED)) {
            from.left = called(look, state, MIDDLE).left;
            from.right = called(look, state, MIDDLE).right;
            if (bits & WITH_TOP) {
                place.top -= top;
                from.top = called(look, state, TOP).top;
            } else {
                from.top = called(look, state, MIDDLE).top;
            }
            if (bits & WITH_BOTTOM) {
                place.bottom = screen_place.bottom;
                from.bottom = called(look, state, BOTTOM).bottom;
            } else {
                from.bottom = called(look, state, MIDDLE).bottom;
            }
            FUN_006668e0(&made->field_c, &place, &from, texture, number,
                         screen_place.top - place.top + top, place.bottom - screen_place.bottom + bottom,
                         starts(look) | bits & (STRETCHED | STRETCHED_DOWN));
        } else if (!(bits & REPEATED_DOWN)) {
            from.top = called(look, state, MIDDLE).top;
            from.bottom = called(look, state, MIDDLE).bottom;
            if (bits & WITH_LEFT) {
                place.left -= left;
                from.left = called(look, state, LEFT).left;
            } else {
                from.left = called(look, state, MIDDLE).left;
            }
            if (bits & WITH_RIGHT) {
                place.right = screen_place.right;
                from.right = called(look, state, RIGHT).right;
            } else {
                from.right = called(look, state, MIDDLE).right;
            }
            FUN_00666a10(&made->field_c, &place, &from, texture, number,
                         screen_place.left - place.left + left, place.right - screen_place.right + right,
                         starts(look) | bits & (STRETCHED | STRETCHED_DOWN));
        } else {
            // Row after row: the first with the top's, the last with the bottom's
#define PUT_ROW()                                                                                  \
    if (bits & WITH_LEFT) {                                                                        \
        place.left = screen_place.left;                                                            \
        from.left = called(look, state, LEFT).left;                                                \
    } else {                                                                                       \
        from.left = called(look, state, MIDDLE).left;                                              \
    }                                                                                              \
    if (bits & WITH_RIGHT) {                                                                       \
        place.right = screen_place.right;                                                          \
        from.right = called(look, state, RIGHT).right;                                             \
    } else {                                                                                       \
        from.right = called(look, state, MIDDLE).right;                                            \
    }                                                                                              \
    FUN_00666a10(&made->field_c, &place, &from, texture, number,                                   \
                 screen_place.left - place.left + left, place.right - screen_place.right + right,  \
                 starts(look) | bits & (STRETCHED | STRETCHED_DOWN))
            if (bits & WITH_TOP) {
                place.top -= top;
                from.top = called(look, state, TOP).top;
            } else {
                from.top = called(look, state, MIDDLE).top;
            }
            from.bottom = called(look, state, MIDDLE).bottom;
            place.bottom = from.bottom - from.top + place.top;
            PUT_ROW();
            from.top = called(look, state, MIDDLE).top;
            while (place.bottom + down <= screen_place.bottom - bottom) {
                place.top = place.bottom;
                place.bottom += down;
                PUT_ROW();
            }
            place.top = place.bottom;
            if (bits & WITH_BOTTOM) {
                place.bottom = screen_place.bottom;
                from.bottom = called(look, state, BOTTOM).bottom;
                from.top = from.bottom - place.bottom + place.top;
            } else {
                place.bottom = screen_place.bottom - bottom;
                from.bottom = from.top - place.top + place.bottom;
            }
            PUT_ROW();
#undef PUT_ROW
        }
    }

    // A side down, with the corners its image goes on in
#define PUT_SIDE(SIDE, UPPER, WITH_UPPER, LOWER, WITH_LOWER, PLACED)                               \
    texture = called_texture(look, state, SIDE);                                                   \
    number = called_image(look, state, SIDE);                                                      \
    if (!top || (is_of(look, state, UPPER, texture, number) && !(bits & STRETCHED_DOWN)            \
                 && called(look, state, UPPER).left == called(look, state, SIDE).left              \
                 && called(look, state, UPPER).bottom == called(look, state, SIDE).top)) {         \
        bits |= WITH_UPPER;                                                                        \
        place.top = screen_place.top;                                                              \
        from.top = called(look, state, UPPER).top;                                                 \
    } else {                                                                                       \
        place.top = screen_place.top + top;                                                        \
        from.top = called(look, state, SIDE).top;                                                  \
    }                                                                                              \
    if (!bottom || (is_of(look, state, LOWER, texture, number) && !(bits & STRETCHED_DOWN)         \
                    && called(look, state, LOWER).left == called(look, state, SIDE).left           \
                    && called(look, state, LOWER).top                                              \
                        == called(look, state, SIDE).bottom)) {                                    \
        bits |= WITH_LOWER;                                                                        \
        place.bottom = screen_place.bottom;                                                        \
        from.bottom = called(look, state, LOWER).bottom;                                           \
    } else {                                                                                       \
        place.bottom = screen_place.bottom - bottom;                                               \
        from.bottom = called(look, state, SIDE).bottom;                                            \
    }                                                                                              \
    PLACED;                                                                                        \
    from.left = called(look, state, SIDE).left;                                                    \
    from.right = called(look, state, SIDE).right;                                                  \
    if (!(bits & REPEATED_DOWN))                                                                   \
        FUN_00666320(&made->field_c, &place, &from, texture, number,                               \
                     starts(look) | bits & STRETCHED_DOWN);                                        \
    else                                                                                           \
        FUN_006668e0(&made->field_c, &place, &from, texture, number,                               \
                     screen_place.top - place.top + top, place.bottom - screen_place.bottom + bottom, \
                     starts(look) | bits & (STRETCHED | STRETCHED_DOWN))
    if (!(bits & WITH_LEFT)) {
        PUT_SIDE(LEFT, TOP_LEFT, WITH_TOP_LEFT, BOTTOM_LEFT, WITH_BOTTOM_LEFT,
                 (place.left = screen_place.left, place.right = place.left + left));
    }
    if (!(bits & WITH_RIGHT)) {
        PUT_SIDE(RIGHT, TOP_RIGHT, WITH_TOP_RIGHT, BOTTOM_RIGHT, WITH_BOTTOM_RIGHT,
                 (place.right = screen_place.right, place.left = place.right - right));
    }
#undef PUT_SIDE

    // And one across, with those that aren't drawn yet
#define PUT_EDGE(EDGE, FIRST, WITH_FIRST, LAST, WITH_LAST, PLACED)                                 \
    texture = look->FUN_00663550(state, EDGE);                                                     \
    number = look->FUN_006635f0(state, EDGE);                                                      \
    if (!(bits & WITH_FIRST)                                                                       \
        && (!left || (look->FUN_00663550(state, FIRST) == texture                                  \
                      && look->FUN_006635f0(state, FIRST) == number && !(bits & STRETCHED)         \
                      && corner(state, FIRST)->top == corner(state, EDGE)->top                     \
                      && corner(state, FIRST)->right == corner(state, EDGE)->left))) {             \
        place.left = screen_place.left;                                                            \
        bits |= WITH_FIRST;                                                                        \
        from.left = corner(state, FIRST)->left;                                                    \
    } else {                                                                                       \
        place.left = screen_place.left + left;                                                     \
        from.left = corner(state, EDGE)->left;                                                     \
    }                                                                                              \
    if (!(bits & WITH_LAST)                                                                        \
        && (!right || (look->FUN_00663550(state, LAST) == texture                                  \
                       && look->FUN_006635f0(state, LAST) == number && !(bits & STRETCHED)         \
                       && corner(state, LAST)->top == corner(state, EDGE)->top                     \
                       && corner(state, LAST)->left == corner(state, EDGE)->right))) {             \
        place.right = screen_place.right;                                                          \
        bits |= WITH_LAST;                                                                         \
        from.right = corner(state, LAST)->right;                                                   \
    } else {                                                                                       \
        place.right = screen_place.right - right;                                                  \
        from.right = corner(state, EDGE)->right;                                                   \
    }                                                                                              \
    PLACED;                                                                                        \
    from.top = corner(state, EDGE)->top;                                                           \
    from.bottom = corner(state, EDGE)->bottom;                                                     \
    if (!(bits & REPEATED))                                                                        \
        FUN_00666320(&made->field_c, &place, &from, texture, number,                               \
                     starts(look) | bits & STRETCHED);                                             \
    else                                                                                           \
        FUN_00666a10(&made->field_c, &place, &from, texture, number,                               \
                     screen_place.left - place.left + left, place.right - screen_place.right + right, \
                     starts(look) | bits & (STRETCHED | STRETCHED_DOWN))
#define corner(state, index) look->FUN_006634e0(state, index)
    if (!(bits & WITH_TOP)) {
        PUT_EDGE(TOP, TOP_LEFT, WITH_TOP_LEFT, TOP_RIGHT, WITH_TOP_RIGHT,
                 (place.top = screen_place.top, place.bottom = place.top + top));
    }
    if (!(bits & WITH_BOTTOM)) {
        PUT_EDGE(BOTTOM, BOTTOM_LEFT, WITH_BOTTOM_LEFT, BOTTOM_RIGHT, WITH_BOTTOM_RIGHT,
                 (place.bottom = screen_place.bottom, place.top = place.bottom - bottom));
    }
#undef corner
#undef PUT_EDGE

    if (!(bits & WITH_TOP_LEFT)) {
        RECT corner = {screen_place.left, screen_place.top, screen_place.left + left, screen_place.top + top};
        FUN_00663690(&made->field_c, &corner, state, TOP_LEFT);
    }
    if (!(bits & WITH_TOP_RIGHT)) {
        RECT corner = {screen_place.right - right, screen_place.top, screen_place.right, screen_place.top + top};
        FUN_00663690(&made->field_c, &corner, state, TOP_RIGHT);
    }
    if (!(bits & WITH_BOTTOM_LEFT)) {
        RECT corner = {screen_place.left, screen_place.bottom - bottom, screen_place.left + left,
                       screen_place.bottom};
        FUN_00663690(&made->field_c, &corner, state, BOTTOM_LEFT);
    }
    if (!(bits & WITH_BOTTOM_RIGHT)) {
        RECT corner = {screen_place.right - right, screen_place.bottom - bottom, screen_place.right,
                       screen_place.bottom};
        FUN_00663690(&made->field_c, &corner, state, BOTTOM_RIGHT);
    }
    return 1;
}
