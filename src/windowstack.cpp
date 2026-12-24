// The windows shown (DAT_00a3d2b0, src/looks.h), the last the topmost, and
// the one with the keys (DAT_00a3d2c4): what the frame, the mouse and the keys
// are handed to. And the root's own: placed, moved, its borders, where a point
// is in its text.
#include <windows.h>
#include "array.h"
#include "globals.h"
#include "looks.h"
#include "renderer.h"

// The null window the slots are cleared with
static Window *const DAT_0073c82c = 0;

__forceinline void let_go_window(Window *&slot)
{
    if (slot)
        slot->give_up();
}

__forceinline void clear_slot(Window *&slot)
{
    Window *none = DAT_0073c82c;
    let_go_window(slot);
    slot = none;
}

// The same with it let go of by a call
__forceinline void clear_slot_called(Window *&slot)
{
    Window *none = DAT_0073c82c;
    if (slot)
        slot->release_reference();
    slot = none;
}

// A window held by a local, as HeldWindow (src/window.h) with what's held read
// back from it
struct KeptWindow {
    __forceinline KeptWindow() : field_0(0) {}
    __forceinline KeptWindow(Window *window)
    {
        field_0 = window;
        if (field_0)
            ++field_0->references;
    }
    __forceinline Window *set(Window *window)
    {
        Window *old = field_0;
        field_0 = window;
        if (field_0)
            ++field_0->references;
        if (old)
            old->give_up();
        return window;
    }
    __forceinline ~KeptWindow() { let_go_window(field_0); }
    __forceinline Window *operator->() { return field_0; }

    Window *field_0;
};

// --- a window's place ---------------------------------------------------------------

__forceinline int width(const RECT &rect)
{
    return rect.right - rect.left;
}

__forceinline int height(const RECT &rect)
{
    return rect.bottom - rect.top;
}

// A state's piece, the state looked up inline and let go of by a call
__forceinline const RECT &piece_of(Class_0073c89c *states, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    states->find(state, found);
    const RECT &piece = found.held->field_10[index];
    if (found.held)
        found.held->release_reference();
    return piece;
}

int Window::FUN_0065f100(const RECT *rect, Look *look)
{
    if (!look) {
        this->look = 0;
        screen_place = *rect;
        window_flags = 1;
        images.FUN_0063b4f0(0, -1, 1);
        return 1;
    }
    RECT inside = *rect;
    inside.left += width(look->freed_piece(0, 3));
    inside.right -= width(look->freed_piece(0, 4));
    inside.top += height(look->freed_piece(0, 1));
    inside.bottom -= height(look->freed_piece(0, 2));
    if (width(inside) < 0 || height(inside) < 0)
        return 0;
    if (look->width > 0 && look->width != width(*rect))
        return 0;
    if (look->height > 0 && look->height != height(*rect))
        return 0;
    this->look = look;
    screen_place = *rect;
    window_flags = 0x41;
    images.FUN_0063b4f0(0, -1, 1);
    return 1;
}

RECT Window::inner_place()
{
    RECT inside;
    inside.left = screen_place.left + width(piece_of(&look->states, 0, 3));
    inside.right = screen_place.right - width(piece_of(&look->states, 0, 4));
    inside.top = height(piece_of(&look->states, 0, 1)) + screen_place.top;
    inside.bottom = screen_place.bottom - height(piece_of(&look->states, 0, 2));
    return inside;
}

void Window::place_inside_frame(RECT *rect)
{
    rect->left = screen_place.left + width(piece_of(&look->states, 0, 3));
    rect->right = screen_place.right - width(piece_of(&look->states, 0, 4));
    rect->top = screen_place.top + height(piece_of(&look->states, 0, 1));
    rect->bottom = screen_place.bottom - height(piece_of(&look->states, 0, 2));
}

void Window::FUN_006679c0(RECT *rect)
{
    place_inside_frame(rect);
    rect->right -= rect->left;
    rect->bottom -= rect->top;
    rect->left = rect->top = 0;
}

int Window::contains(int x, int y)
{
    if (holds(x, y) && images.count && !(window_flags & 0x80))
        return 1;
    return 0;
}

extern "C" int __stdcall FUN_00667a40(RECT *rect, Look *look, unsigned where)
{
    RECT before = *rect;
    int across = width(before);
    int down = height(before);
    if (look) {
        if (look->width > 0)
            across = look->width;
        if (look->height > 0)
            down = look->height;
    }
    if (!(where & 0xc))
        rect->left = (rect->right - across + rect->left) / 2;
    if (where & 8)
        rect->left = rect->right - across;
    else
        rect->right = rect->left + across;
    if (!(where & 3))
        rect->top = (rect->bottom - down + rect->top) / 2;
    if (where & 2)
        rect->top = rect->bottom - down;
    else
        rect->bottom = rect->top + down;
    return rect->left == before.left && rect->right == before.right && rect->top == before.top
        && rect->bottom == before.bottom;
}

__forceinline void move_rectangle(ScreenPicture *rectangle, int x, int y)
{
    OffsetRect(&rectangle->screen_rect, x, y);
    rectangle->field_54 += y;
    rectangle->field_58 += y;
}

int Window::move_by(int x, int y)
{
    int i;
    for (i = 0; i < images.count; i++) {
        int j;
        for (j = 0; j < images.elements[i]->field_c.count; j++)
            move_rectangle(images.elements[i]->field_c.elements[j], x, y);
        for (j = 0; j < images.elements[i]->field_44.count; j++)
            move_rectangle(images.elements[i]->field_44.elements[j], x, y);
        for (j = 0; j < images.elements[i]->characters.count; j++)
            move_rectangle(images.elements[i]->characters.elements[j], x, y);
        if (images.elements[i]->field_58)
            move_rectangle(images.elements[i]->field_58, x, y);
        images.elements[i]->field_28 += y;
    }
    OffsetRect(&screen_place, x, y);
    FUN_00630160_s25(x, y);
    Window *child;
    for (i = 0; (child = FUN_005463a0(i)) != 0; i++)
        child->move_by(x, y);
    return 1;
}

Window *Window::FUN_00667ca0(int x, int y)
{
    return contains(x, y) ? this : 0;
}

// The font of a state, or 0
__forceinline GameFont *image_font(Look *look, WORD state)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(state, &found.held);
    int font = found.held->values.FUN_00494e60();
    GameFont *made = 0;
    if (font >= 0)
        made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The character of its text at a point, or -1
int Window::FUN_006661e0(int x, int y)
{
    if (!(window_flags & 0x80) && images.count != 0 && images.elements[0]->field_2c.count != 0
        && holds(x, y)) {
        GameFont *font = image_font(look, images.elements[0]->field_8);
        int line = (y - images.elements[0]->field_28) / font->line_height;
        if (line < images.elements[0]->field_2c.count) {
            DWORD ends = images.elements[0]->field_2c.elements[line];
            if (!(ends & 0x80000000)) {
                int first = line ? images.elements[0]->field_2c.elements[line - 1] & 0x3ff : line;
                if (x < images.elements[0]->characters.elements[first]->screen_rect.left)
                    return ends >> 10 & 0x3ff;
                int i;
                for (i = first; i < (int)(ends & 0x3ff); i++)
                    if (x >= images.elements[0]->characters.elements[i]->screen_rect.left
                        && x < images.elements[0]->characters.elements[i]->screen_rect.right)
                        return (ends >> 10 & 0x3ff) - first + i;
                return (ends >> 10 & 0x3ff) - first + i - 1;
            }
        }
    }
    return -1;
}

// --- pieces repeated along an edge -----------------------------------------------------

// state_image and state_texture (src/looks.h), the state let go of by calls
__forceinline int piece_image(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(state, found);
    int image = found.held->field_a0[index];
    if (image < 0) {
        if (found.held)
            found.held->release_reference();
        return -1;
    }
    int number = image >> 8;
    found.let_go();
    return number;
}

__forceinline Texture *piece_texture(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(state, found);
    int image = found.held->field_a0[index];
    if (image < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    Texture *texture = DAT_00a3d330.elements[image & 0xff];
    if (found.held)
        found.held->release_reference();
    return texture;
}

// A state's piece put in an image's rectangles
void Window::FUN_00663690(Class_0073c8c0 *out, const RECT *rect, WORD state, int index)
{
    int number = piece_image(look, state, index);
    Texture *texture = piece_texture(look, state, index);
    FUN_00666320(out, rect, state_piece(look, state, index), texture, number, 0);
}

// A piece repeated down a place: its first part once, its middle as often as
// it goes, and its last at the end
void Window::FUN_006668e0(Class_0073c8c0 *out, const RECT *rect, const RECT *piece,
                          Texture *texture, int number, int first, int last,
                          BYTE flags)
{
    RECT to = *rect;
    RECT from = *piece;
    if (first) {
        from.bottom = piece->bottom - last;
        to.bottom = to.top - from.top + from.bottom;
        FUN_00666320(out, &to, &from, texture, number, flags);
        to.top = to.bottom;
    }
    from.top = piece->top + first;
    from.bottom = piece->bottom - last;
    while (height(*piece) + to.top <= rect->bottom - last) {
        to.bottom = to.top - from.top + from.bottom;
        FUN_00666320(out, &to, &from, texture, number, flags);
        to.top = to.bottom;
    }
    to.bottom = rect->bottom;
    if (last) {
        from.bottom = piece->bottom;
        from.top = to.top - to.bottom + from.bottom;
    }
    FUN_00666320(out, &to, &from, texture, number, flags);
}

// The same across
void Window::FUN_00666a10(Class_0073c8c0 *out, const RECT *rect, const RECT *piece,
                          Texture *texture, int number, int first, int last,
                          BYTE flags)
{
    RECT to = *rect;
    RECT from = *piece;
    if (first) {
        from.right = piece->right - last;
        to.right = to.left - from.left + from.right;
        FUN_00666320(out, &to, &from, texture, number, flags);
        to.left = to.right;
    }
    from.left = piece->left + first;
    from.right = piece->right - last;
    while (width(*piece) + to.left <= rect->right - last) {
        to.right = to.left - from.left + from.right;
        FUN_00666320(out, &to, &from, texture, number, flags);
        to.left = to.right;
    }
    to.right = rect->right;
    if (last) {
        from.right = piece->right;
        from.left = to.left - to.right + from.right;
    }
    FUN_00666320(out, &to, &from, texture, number, flags);
}

// --- the windows shown --------------------------------------------------------------------

extern "C" int FUN_00667cc0()
{
    clear_slot(DAT_00a3d2c4);
    return 1;
}

extern "C" WCHAR *LSDAT_00a6017c;
extern "C" int LSDAT_00a60180;
extern "C" void *LSDAT_00a60184;
extern "C" int LSDAT_00a60188;

// All taken from the screen, and the looks, the fonts, the sounds and the
// textures given back
extern "C" int FUN_00667d00()
{
    int i = DAT_00a3d2b0.count - 1;
    while (i >= 0)
        FUN_00668980(DAT_00a3d2b0.at(i--));
    DAT_00a3d2b0.FUN_0063b4f0(0, -1, 1);
    clear_slot(DAT_00a3d2c4);
    DAT_00a3d2e8.FUN_00668e80(0, -1, 1);
    DAT_00a3d318.FUN_00669010(0, -1, 1);
    DAT_00a3d330.FUN_0063b300(0, -1, 1);
    DAT_00a3d300.FUN_006696f0(0, -1, 1);
    // what the fonts were drawn with
    if (LSDAT_00a60184) {
        deallocate(LSDAT_00a60184);
        LSDAT_00a60188 = 0;
    }
    LSDAT_00a60184 = 0;
    if (LSDAT_00a6017c) {
        deallocate(LSDAT_00a6017c);
        LSDAT_00a60180 = 0;
    }
    LSDAT_00a6017c = 0;
    return 1;
}

extern "C" BYTE DAT_00a3c98d;           // the angle of the meshes in the buttons, on every frame
extern "C" int DAT_009dcd9c;

extern "C" void FUN_0062f3f0()
{
    DAT_00a3c98d += 0x16;
    DAT_009dcd9c = DAT_00a3c98d;
}

extern "C" DWORD DAT_00a3d344;
extern "C" DWORD DAT_009db8b4;
extern "C" int DAT_009dd098;

// The windows drawn, a layer (slot 8) at a time from the lowest: from the last
// one that covers all below it (slot 9)
extern "C" void FUN_00667f40()
{
    int more = 1;
    int i;
    int start;
    unsigned layer;
    unsigned first = start = layer = 0;
    FUN_0062f3f0();
    DAT_009db8b4 = DAT_00a3d344;
    DAT_009dd098 = 0;
    __try {
        while (more) {
            more = 0;
            for (i = 0; i < DAT_00a3d2b0.size(); i++) {
                if ((unsigned)DAT_00a3d2b0.at(i)->FUN_0049bd90_s8() == layer) {
                    if (DAT_00a3d2b0.at(i)->FUN_0049bd90_s9()) {
                        start = i;
                        first = layer;
                    }
                } else if ((unsigned)DAT_00a3d2b0.at(i)->FUN_0049bd90_s8() > layer)
                    more = 1;
            }
            layer++;
        }
        i = start;
        layer = first;
        more = 1;
        while (more) {
            more = 0;
            for (; i < DAT_00a3d2b0.size(); i++) {
                if ((unsigned)DAT_00a3d2b0.at(i)->FUN_0049bd90_s8() == layer)
                    DAT_00a3d2b0.at(i)->FUN_00667640(0);
                else if ((unsigned)DAT_00a3d2b0.at(i)->FUN_0049bd90_s8() > layer)
                    more = 1;
            }
            layer++;
            i = 0;
        }
    } __except (1) {
    }
    DAT_009dd150(1, 0);
}

extern "C" DWORD g_frame_count;         // the ticks

// Every frame, from the topmost
extern "C" int __stdcall FUN_00668090(int a)
{
    KeptWindow window;
    for (int i = DAT_00a3d2b0.count - 1; i >= 0; i--) {
        if (i >= DAT_00a3d2b0.count)
            continue;
        window.set(DAT_00a3d2b0.elements[i]);
        window->FUN_005463a0_s27(g_frame_count);
    }
    return 0;
}

// The topmost at a point, or 0
extern "C" Window *__stdcall FUN_00668100(int x, int y)
{
    for (int i = DAT_00a3d2b0.count - 1; i >= 0; i--)
        if (DAT_00a3d2b0.elements[i]->contains(x, y))
            return DAT_00a3d2b0.elements[i];
    return 0;
}

// The same, its child there if it has one
extern "C" Window *__stdcall FUN_00668150(int x, int y)
{
    for (int i = DAT_00a3d2b0.count - 1; i >= 0; i--)
        if (DAT_00a3d2b0.elements[i]->contains(x, y)) {
            Window *child = DAT_00a3d2b0.elements[i]->FUN_00667ca0(x, y);
            return child ? child : DAT_00a3d2b0.elements[i];
        }
    return 0;
}

// The keys given to a window, or to none; mouse: whether it has that too
extern "C" void __stdcall FUN_006681b0(Window *window, int mouse)
{
    KeptWindow held;
    if (DAT_00a3d2c4 == window) {
        DAT_00a3d2a8 = mouse;
        return;
    }
    if (DAT_00a3d2c4) {
        held.set(DAT_00a3d2c4);
        held->set_focus(0);
    }
    assign_window(DAT_00a3d2c4, window);
    DAT_00a3d2a8 = mouse;
    if (window) {
        held.set(window);
        window->set_focus(1);
    }
}

// The one the mouse is told to: the one with the keys if it has it, or the
// topmost at the point
__forceinline Window *topmost(int x, int y)
{
    for (int i = DAT_00a3d2b0.count - 1; i >= 0; i--)
        if (DAT_00a3d2b0.elements[i]->contains(x, y))
            return DAT_00a3d2b0.elements[i];
    return 0;
}

// The mouse moved: the cursor there, 0x24 over none and 0x25 for a window that
// says 0x10f
extern "C" int __stdcall FUN_00668260(int x, int y, int keys)
{
    KeptWindow window(DAT_00a3d2c4);
    if ((window.field_0 && DAT_00a3d2a8) || window.set(topmost(x, y))) {
        int cursor = window->FUN_00667c90(x, y, keys);
        if (cursor == 0x10f) {
            if (g_interface)
                return 0x25;
        } else if (cursor != -1)
            return cursor;
        return 0;
    }
    return 0x24;
}

// A window's own for the mouse's buttons: nothing done, and -1 for it
extern "C" int __stdcall LS_0067b000(int x, int y, int keys)
{
    return -1;
}

// Its buttons
#define MOUSE(name, slot)                                                       \
    extern "C" int __stdcall name(int x, int y, int keys)                       \
    {                                                                           \
        KeptWindow window(DAT_00a3d2c4);                                        \
        if ((window.field_0 && DAT_00a3d2a8) || window.set(topmost(x, y)))      \
            return window->slot(x, y, keys);                            \
        return 0;                                                               \
    }

MOUSE(FUN_00668340, FUN_00667c90_s17)
MOUSE(FUN_00668400, FUN_00667c90_s18)
MOUSE(FUN_006684c0, FUN_00667c90_s19)
MOUSE(FUN_00668580, FUN_00667c90_s20)
MOUSE(FUN_00668640, FUN_00667c90_s21)
MOUSE(FUN_00668700, FUN_00667c90_s22)
MOUSE(LS_0067ba20, LS_0067b000_s26)     // the middle one pressed
MOUSE(LS_0067bad0, LS_0067b000_s27)     // and released
MOUSE(LS_0067bce0, LS_0067b000_s30)     // the right one pressed anywhere
MOUSE(LS_0067bd90, LS_0067b000_s31)     // and its double click
MOUSE(LS_0067be40, LS_0067b000_s32)     // the middle one's
MOUSE(LS_0067bef0, LS_0067b000_s33)     // and its double click

// Its wheel turned
extern "C" int __stdcall LS_0067b6a0(int x, int y, int turned, int keys)
{
    KeptWindow window(DAT_00a3d2c4);
    if ((window.field_0 && DAT_00a3d2a8) || window.set(topmost(x, y)))
        return window->LS_00479fa0(x, y, turned, keys);
    return 0;
}

// A key, pressed or released: to the one with the keys, or without one to those
// that aren't hidden until one takes it
#define KEY(name, slot)                                                         \
    extern "C" int __stdcall name(int key, int b)                               \
    {                                                                           \
        KeptWindow window(DAT_00a3d2c4);                                        \
        if (window.field_0)                                                     \
            return window->slot(key, b);                                \
        for (int i = DAT_00a3d2b0.count - 1; i >= 0; i--) {                     \
            if (DAT_00a3d2b0.elements[i]->state() >= 0) {                       \
                window.set(DAT_00a3d2b0.elements[i]);                           \
                if (window->slot(key, b))                               \
                    return 1;                                                   \
            }                                                                   \
        }                                                                       \
        return 0;                                                               \
    }

KEY(FUN_006687c0, FUN_00630160)
KEY(FUN_006688a0, FUN_00630160_s24)

// The windows' array, a window's place in it, and one put there
__forceinline int find_shown(Window *window)
{
    int i;
    for (i = DAT_00a3d2b0.count - 1; i >= 0; i--)
        if (DAT_00a3d2b0.elements[i] == window)
            break;
    return i;
}

// One taken from them, and the keys given to the topmost left, if it's open,
// over its own middle and wants them (its text's bit 16)
extern "C" void __stdcall FUN_00668980(Window *window)
{
    int i;
    for (i = DAT_00a3d2b0.count - 1; i >= 0; i--)
        if (DAT_00a3d2b0.elements[i] == window)
            break;
    if (i < 0)
        return;
    if (!DAT_00a3d2b0.elements[i]->FUN_00546c50())
        clear_slot_called(DAT_00a3d2b0.elements[i]);
    DAT_00a3d2b0.remove_at_deleting(i);
    if (window == DAT_00a3d2c4)
        clear_slot_called(DAT_00a3d2c4);
    if (DAT_00a3d2b0.count - 1 >= 0) {
        if (DAT_00a3d2b0.elements[DAT_00a3d2b0.count - 1]->FUN_00546c50_s3()) {
            Window *last = DAT_00a3d2b0.elements[DAT_00a3d2b0.count - 1];
            if (last->contains((last->screen_place.right + last->screen_place.left) / 2,
                               (last->screen_place.bottom + last->screen_place.top) / 2)
                && DAT_00a3d2b0.elements[DAT_00a3d2b0.count - 1]->FUN_0049bd90_s12() & 0x10000) {
                assign_window(DAT_00a3d2c4, DAT_00a3d2b0.elements[DAT_00a3d2b0.count - 1]);
                DAT_00a3d2a8 = 1;
            }
        }
    }
}

// One moved right above another, if there is one
extern "C" void __stdcall FUN_00668b20(Window *window, Window *other)
{
    if (!window)
        return;
    KeptWindow held(window);
    if (!other)
        return;
    DAT_00a3d2b0.remove_at(find_shown(window));
    DAT_00a3d2b0.insert_at_inline(find_shown(other) + 1, window);
}

// And right below it
extern "C" void __stdcall put_below(Window *window, Window *other)
{
    if (!window)
        return;
    KeptWindow held(window);
    if (!other)
        return;
    DAT_00a3d2b0.remove_at(find_shown(window));
    DAT_00a3d2b0.insert_at_inline(find_shown(other), window);
}
