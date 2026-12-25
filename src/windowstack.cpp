// The windows shown (g_shown_windows, src/looks.h), the last the topmost, and
// the one with the keys (g_focus_window): what the frame, the mouse and the keys
// are handed to. And the root's own: placed, moved, its borders, where a point
// is in its text.
#include <windows.h>
#include "array.h"
#include "globals.h"
#include "looks.h"
#include "renderer.h"

// The null window the slots are cleared with
static Window *const g_null_window = 0;

__forceinline void let_go_window(Window *&slot)
{
    if (slot)
        slot->give_up();
}

__forceinline void clear_slot(Window *&slot)
{
    Window *none = g_null_window;
    let_go_window(slot);
    slot = none;
}

// The same with it let go of by a call
__forceinline void clear_slot_called(Window *&slot)
{
    Window *none = g_null_window;
    if (slot)
        slot->release_reference();
    slot = none;
}

// A window held by a local, as HeldWindow (src/window.h) with what's held read
// back from it
struct KeptWindow {
    __forceinline KeptWindow() : window(0) {}
    __forceinline KeptWindow(Window *window)
    {
        this->window = window;
        if (this->window)
            ++this->window->references;
    }
    __forceinline Window *set(Window *window)
    {
        Window *old = this->window;
        this->window = window;
        if (this->window)
            ++this->window->references;
        if (old)
            old->give_up();
        return window;
    }
    __forceinline ~KeptWindow() { let_go_window(window); }
    __forceinline Window *operator->() { return window; }

    Window *window;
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
__forceinline const RECT &piece_of(LookStateTable *states, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    states->find(state, found);
    const RECT &piece = found.held->pieces[index];
    if (found.held)
        found.held->release_reference();
    return piece;
}

int Window::open_window(const RECT *rect, Look *look)
{
    if (!look) {
        this->look = 0;
        screen_place = *rect;
        window_flags = 1;
        images.set_size_called(0, -1, 1);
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
    images.set_size_called(0, -1, 1);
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

void Window::get_inner_size(RECT *rect)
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

extern "C" int __stdcall cut_to_look_size(RECT *rect, Look *look, unsigned where)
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
    rectangle->drawn_top += y;
    rectangle->drawn_bottom += y;
}

int Window::move_by(int x, int y)
{
    int i;
    for (i = 0; i < images.count; i++) {
        int j;
        for (j = 0; j < images.elements[i]->pieces.count; j++)
            move_rectangle(images.elements[i]->pieces.elements[j], x, y);
        for (j = 0; j < images.elements[i]->selection_pictures.count; j++)
            move_rectangle(images.elements[i]->selection_pictures.elements[j], x, y);
        for (j = 0; j < images.elements[i]->characters.count; j++)
            move_rectangle(images.elements[i]->characters.elements[j], x, y);
        if (images.elements[i]->caret)
            move_rectangle(images.elements[i]->caret, x, y);
        images.elements[i]->text_top += y;
    }
    OffsetRect(&screen_place, x, y);
    was_moved(x, y);
    Window *child;
    for (i = 0; (child = child_window(i)) != 0; i++)
        child->move_by(x, y);
    return 1;
}

Window *Window::window_at(int x, int y)
{
    return contains(x, y) ? this : 0;
}

// The font of a state, or 0
__forceinline GameFont *image_font(Look *look, WORD state)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(state, &found.held);
    int font = found.held->values.first_called();
    GameFont *made = 0;
    if (font >= 0)
        made = g_font_list[font];
    found.let_go_called();
    return made;
}

// The character of its text at a point, or -1
int Window::character_at(int x, int y)
{
    if (!(window_flags & 0x80) && images.count != 0 && images.elements[0]->line_lengths.count != 0
        && holds(x, y)) {
        GameFont *font = image_font(look, images.elements[0]->state);
        int line = (y - images.elements[0]->text_top) / font->line_height;
        if (line < images.elements[0]->line_lengths.count) {
            DWORD ends = images.elements[0]->line_lengths.elements[line];
            if (!(ends & 0x80000000)) {
                int first = line ? images.elements[0]->line_lengths.elements[line - 1] & 0x3ff : line;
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
    int image = found.held->piece_images[index];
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
    int image = found.held->piece_images[index];
    if (image < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    Texture *texture = g_look_textures.elements[image & 0xff];
    if (found.held)
        found.held->release_reference();
    return texture;
}

// A state's piece put in an image's rectangles
void Window::add_state_piece(ScreenPictureArray *out, const RECT *rect, WORD state, int index)
{
    int number = piece_image(look, state, index);
    Texture *texture = piece_texture(look, state, index);
    add_piece(out, rect, state_piece(look, state, index), texture, number, 0);
}

// A piece repeated down a place: its first part once, its middle as often as
// it goes, and its last at the end
void Window::add_piece_down(ScreenPictureArray *out, const RECT *rect, const RECT *piece,
                            Texture *texture, int number, int first, int last,
                            BYTE flags)
{
    RECT to = *rect;
    RECT from = *piece;
    if (first) {
        from.bottom = piece->bottom - last;
        to.bottom = to.top - from.top + from.bottom;
        add_piece(out, &to, &from, texture, number, flags);
        to.top = to.bottom;
    }
    from.top = piece->top + first;
    from.bottom = piece->bottom - last;
    while (height(*piece) + to.top <= rect->bottom - last) {
        to.bottom = to.top - from.top + from.bottom;
        add_piece(out, &to, &from, texture, number, flags);
        to.top = to.bottom;
    }
    to.bottom = rect->bottom;
    if (last) {
        from.bottom = piece->bottom;
        from.top = to.top - to.bottom + from.bottom;
    }
    add_piece(out, &to, &from, texture, number, flags);
}

// The same across
void Window::add_piece_across(ScreenPictureArray *out, const RECT *rect, const RECT *piece,
                              Texture *texture, int number, int first, int last,
                              BYTE flags)
{
    RECT to = *rect;
    RECT from = *piece;
    if (first) {
        from.right = piece->right - last;
        to.right = to.left - from.left + from.right;
        add_piece(out, &to, &from, texture, number, flags);
        to.left = to.right;
    }
    from.left = piece->left + first;
    from.right = piece->right - last;
    while (width(*piece) + to.left <= rect->right - last) {
        to.right = to.left - from.left + from.right;
        add_piece(out, &to, &from, texture, number, flags);
        to.left = to.right;
    }
    to.right = rect->right;
    if (last) {
        from.right = piece->right;
        from.left = to.left - to.right + from.right;
    }
    add_piece(out, &to, &from, texture, number, flags);
}

// --- the windows shown --------------------------------------------------------------------

extern "C" int clear_focus_window()
{
    clear_slot(g_focus_window);
    return 1;
}

extern "C" WCHAR *g_text_characters_room;
extern "C" int g_text_room_length;
extern "C" void *LSDAT_00a60184;
extern "C" int LSDAT_00a60188;

// All taken from the screen, and the looks, the fonts, the sounds and the
// textures given back
extern "C" int close_all_windows()
{
    int i = g_shown_windows.count - 1;
    while (i >= 0)
        remove_shown_window(g_shown_windows.at(i--));
    g_shown_windows.set_size_called(0, -1, 1);
    clear_slot(g_focus_window);
    g_look_array.set_size(0, -1, 1);
    g_look_sounds.set_size(0, -1, 1);
    g_look_textures.set_size(0, -1, 1);
    g_fonts.set_size(0, -1, 1);
    // what the fonts were drawn with
    if (LSDAT_00a60184) {
        deallocate(LSDAT_00a60184);
        LSDAT_00a60188 = 0;
    }
    LSDAT_00a60184 = 0;
    if (g_text_characters_room) {
        deallocate(g_text_characters_room);
        g_text_room_length = 0;
    }
    g_text_characters_room = 0;
    return 1;
}

extern "C" BYTE g_interface_mesh_angle;  // the angle of the meshes in the buttons, on every frame
extern "C" int g_view_turn;

extern "C" void turn_interface_meshes()
{
    g_interface_mesh_angle += 0x16;
    g_view_turn = g_interface_mesh_angle;
}

extern "C" DWORD g_flash_colour;
extern "C" DWORD g_flash_frame;
extern "C" int g_image_over_view;

// The windows drawn, a layer (slot 8) at a time from the lowest: from the last
// one that covers all below it (slot 9)
extern "C" void draw_shown_windows()
{
    int more = 1;
    int i;
    int start;
    unsigned layer;
    unsigned first = start = layer = 0;
    turn_interface_meshes();
    g_flash_frame = g_flash_colour;
    g_image_over_view = 0;
    __try {
        while (more) {
            more = 0;
            for (i = 0; i < g_shown_windows.size(); i++) {
                if ((unsigned)g_shown_windows.at(i)->layer() == layer) {
                    if (g_shown_windows.at(i)->covers_all_below()) {
                        start = i;
                        first = layer;
                    }
                } else if ((unsigned)g_shown_windows.at(i)->layer() > layer)
                    more = 1;
            }
            layer++;
        }
        i = start;
        layer = first;
        more = 1;
        while (more) {
            more = 0;
            for (; i < g_shown_windows.size(); i++) {
                if ((unsigned)g_shown_windows.at(i)->layer() == layer)
                    g_shown_windows.at(i)->draw_window(0);
                else if ((unsigned)g_shown_windows.at(i)->layer() > layer)
                    more = 1;
            }
            layer++;
            i = 0;
        }
    } __except (1) {
    }
    g_set_texture_filter(1, 0);
}

extern "C" DWORD g_frame_count;         // the ticks

// Every frame, from the topmost
extern "C" int __stdcall tick_windows(int unused)
{
    KeptWindow window;
    for (int i = g_shown_windows.count - 1; i >= 0; i--) {
        if (i >= g_shown_windows.count)
            continue;
        window.set(g_shown_windows.elements[i]);
        window->frame_passed(g_frame_count);
    }
    return 0;
}

// The topmost at a point, or 0
extern "C" Window *__stdcall window_at(int x, int y)
{
    for (int i = g_shown_windows.count - 1; i >= 0; i--)
        if (g_shown_windows.elements[i]->contains(x, y))
            return g_shown_windows.elements[i];
    return 0;
}

// The same, its child there if it has one
extern "C" Window *__stdcall child_window_at(int x, int y)
{
    for (int i = g_shown_windows.count - 1; i >= 0; i--)
        if (g_shown_windows.elements[i]->contains(x, y)) {
            Window *child = g_shown_windows.elements[i]->window_at(x, y);
            return child ? child : g_shown_windows.elements[i];
        }
    return 0;
}

// The keys given to a window, or to none; mouse: whether it has that too
extern "C" void __stdcall give_keys_to(Window *window, int mouse)
{
    KeptWindow held;
    if (g_focus_window == window) {
        g_focus_has_mouse = mouse;
        return;
    }
    if (g_focus_window) {
        held.set(g_focus_window);
        held->set_focus(0);
    }
    assign_window(g_focus_window, window);
    g_focus_has_mouse = mouse;
    if (window) {
        held.set(window);
        window->set_focus(1);
    }
}

// The one the mouse is told to: the one with the keys if it has it, or the
// topmost at the point
__forceinline Window *topmost(int x, int y)
{
    for (int i = g_shown_windows.count - 1; i >= 0; i--)
        if (g_shown_windows.elements[i]->contains(x, y))
            return g_shown_windows.elements[i];
    return 0;
}

// The mouse moved: the cursor there, 0x24 over none and 0x25 for a window that
// says 0x10f
extern "C" int __stdcall mouse_moved_to(int x, int y, int keys)
{
    KeptWindow window(g_focus_window);
    if ((window.window && g_focus_has_mouse) || window.set(topmost(x, y))) {
        int cursor = window->mouse_moved(x, y, keys);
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
extern "C" int __stdcall pass_mouse_by(int x, int y, int keys)
{
    return -1;
}

// Its buttons
#define MOUSE(name, slot)                                                       \
    extern "C" int __stdcall name(int x, int y, int keys)                       \
    {                                                                           \
        KeptWindow window(g_focus_window);                                      \
        if ((window.window && g_focus_has_mouse) || window.set(topmost(x, y)))  \
            return window->slot(x, y, keys);                            \
        return 0;                                                               \
    }

MOUSE(send_left_press, left_pressed)
MOUSE(send_left_release, left_released)
MOUSE(send_right_press, right_pressed)
MOUSE(send_right_release, right_released)
MOUSE(send_press_anywhere, pressed_anywhere)
MOUSE(send_double_click, double_clicked)
MOUSE(send_middle_press, middle_pressed)  // the middle one pressed
MOUSE(send_middle_release, middle_released)  // and released
MOUSE(send_right_press_anywhere, right_pressed_anywhere)  // the right one pressed anywhere
MOUSE(send_right_double_click, right_double_clicked)  // and its double click
MOUSE(send_middle_press_anywhere, middle_pressed_anywhere)  // the middle one's
MOUSE(send_middle_double_click, middle_double_clicked)  // and its double click

// Its wheel turned
extern "C" int __stdcall wheel_turned_at(int x, int y, int turned, int keys)
{
    KeptWindow window(g_focus_window);
    if ((window.window && g_focus_has_mouse) || window.set(topmost(x, y)))
        return window->wheel_turned(x, y, turned, keys);
    return 0;
}

// A key, pressed or released: to the one with the keys, or without one to those
// that aren't hidden until one takes it
#define KEY(name, slot)                                                         \
    extern "C" int __stdcall name(int key, int keys)                            \
    {                                                                           \
        KeptWindow window(g_focus_window);                                      \
        if (window.window)                                                      \
            return window->slot(key, keys);                             \
        for (int i = g_shown_windows.count - 1; i >= 0; i--) {                  \
            if (g_shown_windows.elements[i]->state() >= 0) {                    \
                window.set(g_shown_windows.elements[i]);                        \
                if (window->slot(key, keys))                            \
                    return 1;                                                   \
            }                                                                   \
        }                                                                       \
        return 0;                                                               \
    }

KEY(press_window_key, key_pressed)
KEY(release_window_key, key_released)

// The windows' array, a window's place in it, and one put there
__forceinline int find_shown(Window *window)
{
    int i;
    for (i = g_shown_windows.count - 1; i >= 0; i--)
        if (g_shown_windows.elements[i] == window)
            break;
    return i;
}

// One taken from them, and the keys given to the topmost left, if it's open,
// over its own middle and takes them (0x10000 of its text_flags)
extern "C" void __stdcall remove_shown_window(Window *window)
{
    int i;
    for (i = g_shown_windows.count - 1; i >= 0; i--)
        if (g_shown_windows.elements[i] == window)
            break;
    if (i < 0)
        return;
    if (!g_shown_windows.elements[i]->close_window())
        clear_slot_called(g_shown_windows.elements[i]);
    g_shown_windows.remove_at_deleting(i);
    if (window == g_focus_window)
        clear_slot_called(g_focus_window);
    if (g_shown_windows.count - 1 >= 0) {
        if (g_shown_windows.elements[g_shown_windows.count - 1]->is_window_open()) {
            Window *last = g_shown_windows.elements[g_shown_windows.count - 1];
            if (last->contains((last->screen_place.right + last->screen_place.left) / 2,
                               (last->screen_place.bottom + last->screen_place.top) / 2)
                && g_shown_windows.elements[g_shown_windows.count - 1]->text_flags() & 0x10000) {
                assign_window(g_focus_window, g_shown_windows.elements[g_shown_windows.count - 1]);
                g_focus_has_mouse = 1;
            }
        }
    }
}

// One moved right above another, if there is one
extern "C" void __stdcall put_window_above(Window *window, Window *other)
{
    if (!window)
        return;
    KeptWindow held(window);
    if (!other)
        return;
    g_shown_windows.remove_at(find_shown(window));
    g_shown_windows.insert_at_inline(find_shown(other) + 1, window);
}

// And right below it
extern "C" void __stdcall put_below(Window *window, Window *other)
{
    if (!window)
        return;
    KeptWindow held(window);
    if (!other)
        return;
    g_shown_windows.remove_at(find_shown(window));
    g_shown_windows.insert_at_inline(find_shown(other), window);
}
