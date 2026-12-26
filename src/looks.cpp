// The windows' looks and what they're drawn with (src/looks.h): the statics
// that hold the looks, the fonts, the sounds and the textures, a look's
// states, a window's images and the rectangles they're made of, and the root
// of all windows (Window, src/window.h).
#include <windows.h>
#include "array.h"
#include "globals.h"
#include "looks.h"
#include "lookarrays.h"
#include "renderer.h"
#include "stream.h"

extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit

// --- the arrays' elements -------------------------------------------------------

__forceinline void destroy_elements(Window **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->give_up();
}

__forceinline void destroy_elements(WindowLook **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->less();
}

// An array made, its vtable first
template <class A>
__forceinline void make_array(A *array)
{
    set_vftable(array, &A::vftable);
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
}

#define DELETING(class_, destroy, name)                                         \
    class_ *class_::name(unsigned flags)                                        \
    {                                                                           \
        destroy(this);                                                          \
        if (flags & 1)                                                          \
            deallocate(this);                                                   \
        return this;                                                            \
    }

__forceinline void destroy_image(WindowLook *image) { image->destruct(); }

// --- the statics, made as the program starts --------------------------------------

extern "C" BYTE g_ended_look_statics;   // bits: those destroyed

#define STATIC_ARRAY(array, bit, make, destroy)                                 \
    void __cdecl destroy()                                                      \
    {                                                                           \
        if (!(g_ended_look_statics & bit)) {                                    \
            g_ended_look_statics |= bit;                                        \
            destroy_array(&array);                                              \
        }                                                                       \
    }                                                                           \
    void __cdecl make()                                                         \
    {                                                                           \
        make_array(&array);                                                     \
        register_exit(destroy);                                                 \
    }

STATIC_ARRAY(g_look_array, 1, construct_look_array, destruct_look_array)
STATIC_ARRAY(g_fonts, 2, construct_fonts, destruct_fonts)
STATIC_ARRAY(g_look_sounds, 4, construct_look_sounds, destruct_look_sounds)
STATIC_ARRAY(g_look_textures, 8, construct_look_textures, destruct_look_textures)

STATIC_ARRAY(g_shown_windows, 0x10, construct_shown_windows, destruct_shown_windows)

void __cdecl release_focus_window()
{
    if (!(g_ended_look_statics & 0x20)) {
        g_ended_look_statics |= 0x20;
        if (g_focus_window)
            g_focus_window->give_up();
    }
}

void __cdecl clear_first_focus_window()
{
    g_focus_window = 0;
    register_exit(release_focus_window);
}

// The arrays' deleting destructors
DELETING(LookArray, destroy_array, deleting_destructor)
DELETING(GameFontArray, destroy_array, deleting_destructor)
DELETING(SoundArray, destroy_array, deleting_destructor)
DELETING(ScreenPictureArray, destroy_array, deleting_destructor)
DELETING(WindowLookArray, destroy_array, deleting_destructor)
DELETING(ShownWindowArray, destroy_array, deleting_destructor)

TextLineArray *TextLineArray::own_deleting_destructor(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// Rectangles deleted, from the last on: what MFC's arrays call of theirs
// (and of the looks', whose code is the same)
extern "C" void __stdcall delete_screen_pictures(ScreenPicture **rectangles, int count)
{
    while (--count >= 0) {
        ScreenPicture *rectangle = rectangles[count];
        if (rectangle)
            rectangle->deleting_destructor(1);
    }
}

PackSound *PackSound::deleting_destructor(unsigned flags)
{
    if (sound)
        sound->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a look and its states ---------------------------------------------------------

__forceinline void destroy_values(LookValues *values)
{
    set_vftable(values, &LookValues::vftable);
    if (values->values)
        deallocate(values->values);
}

DELETING(LookValues, destroy_values, own_deleting_destructor)

const int *LookValues::of_kind(int kind)
{
    int at = 2;
    if (values) {
        while ((int)((unsigned)values[at] >> 16) < kind)
            at += (values[at] & 0xffff) + 1;
        if ((int)((unsigned)values[at] >> 16) == kind)
            return &values[at + 1];
    }
    return 0;
}

__forceinline void destroy_state(LookState *state)
{
    set_vftable(state, &LookState::vftable);
    destroy_values(&state->values);
    state->destruct();
}

DELETING(LookState, destroy_state, own_deleting_destructor)

__forceinline void destruct_states(LookState **states, int count)
{
    for (; count; count--, states++)
        if (*states)
            (*states)->less();
}

__forceinline void destroy_states(LookStateTable *states)
{
    set_vftable(states, &LookStateTable::vftable);
    if (states->buckets)
        for (unsigned i = 0; i < states->bucket_count; i++)
            for (LookStateTable::Entry *entry = states->buckets[i]; entry; entry = entry->next)
                destruct_states(&entry->look, 1);
    if (states->buckets)
        deallocate(states->buckets);
    states->buckets = 0;
    states->count = 0;
    states->free_entries = 0;
    states->blocks->free_chain();
    states->blocks = 0;
    set_vftable(states, &ArrayRoot::vftable);
}

DELETING(LookStateTable, destroy_states, own_deleting_destructor)

__forceinline void destroy_look(Look *look)
{
    set_vftable(look, &Look::vftable);
    destroy_states(&look->states);
}

DELETING(Look, destroy_look, deleting_destructor)

// An entry's state as it's made: none
struct StateSlot {
    StateSlot() : field_0(0) {}

    LookState *field_0;
};

LookStateTable *LookStateTable::construct(int block)
{
    buckets = 0;
    count = 0;
    free_entries = 0;
    blocks = 0;
    set_vftable(this, &LookStateTable::vftable);
    bucket_count = 17;
    block_size = block;
    return this;
}

LookStateTable::Entry *LookStateTable::new_entry()
{
    if (!free_entries) {
        // the entries start 8 bytes into a block
        Entry *entry = (Entry *)(add_pool_block(&blocks, block_size, sizeof(Entry)) + 1);
        entry += block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    Entry *entry = free_entries;
    free_entries = entry->next;
    count++;
    entry->state = 0;
    construct_elements((StateSlot *)&entry->look, 1);
    return entry;
}

GameFontMap::Entry *GameFontMap::new_entry_called()
{
    if (!free_entries) {
        Entry *entry = (Entry *)(add_pool_block(&blocks, block_size, sizeof(Entry)) + 1);
        entry += block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    Entry *entry = free_entries;
    free_entries = entry->next;
    count++;
    construct_strings(&entry->name, 1);
    entry->value = 0;
    return entry;
}

extern "C" void __stdcall delete_looks(Look **looks, int count)
{
    while (--count >= 0)
        if (looks[count])
            looks[count]->deleting_destructor(1);
}

Texture *Look::state_texture(WORD state, int index)
{
    return ::state_texture(this, state, index);
}

int Look::state_image(WORD state, int index)
{
    return ::state_image(this, state, index);
}

// --- the fonts ------------------------------------------------------------------------

// A character of a font drawn by Windows put in a texture's first image: the
// bits that are set are this colour. The bits' rows are padded to 4 bytes and
// go up.
int GameFont::put_glyph(Texture *texture, const BYTE *bits, int x, int y, int width,
                        int height, int bits_width, DWORD color)
{
    texture->writers++;
    int at = texture->image(0, 0, 0);
    DWORD *row = &texture->texture_images.elements[at].pixels[(y + height - 1)
                                                         * texture->texture_images.elements->width + x];
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (bits[j / 8] & 1 << (7 - j % 8))
                row[j] = color;
        }
        bits += (bits_width + 31) / 32 * 4;
        row -= texture->texture_images.elements->width;
    }
    if (--texture->writers == 0)
        image(texture, 0, 0, 0)->forget_upload();
    return 1;
}

// The textures let go of: its destructor
void TextureArray::destruct_textures()
{
    destroy_array(this);
}

// --- a window's images ------------------------------------------------------------------

static Texture *const g_null_texture_looks = 0;     // no texture

__forceinline void ScreenPicture::let_go()
{
    if (sound)
        sound->release_reference();
    sound = 0;
}

// What's drawn of it in a window that scrolls: all of it at first
__forceinline void ScreenPicture::whole()
{
    drawn_top = screen_rect.top;
    drawn_bottom = screen_rect.bottom;
}

__forceinline void ScreenPicture::init()
{
    texture = 0;
    screen_rect.left = screen_rect.top = screen_rect.right = screen_rect.bottom = 0;
    sound = 0;
    set_vftable(this, &vftable);
}

__forceinline void ScreenPicture::start()
{
    whole();
    cut_top = 0;
    cut_bottom = 0;
    first_moment = 0;
    let_go();
    animation = 0;
}

// A texture held besides who gave it
static __forceinline void hold_texture(Texture *&slot, Texture *texture)
{
    Texture *before = slot;
    slot = texture;
    if (texture)
        texture->references++;
    if (before)
        before->release_reference();
}

ScreenPicture *ScreenPicture::construct(const RECT *place)
{
    init();
    screen_rect = *place;
    hold_texture(texture, g_null_texture_looks);
    colour = 0;
    picture_flags = 0;
    blink_period = 0;
    texture_part[0] = texture_part[1] = texture_part[2] = texture_part[3] = 0;
    start();
    return this;
}

ScreenPicture *ScreenPicture::construct_like(const ScreenPicture *other)
{
    init();
    screen_rect = other->screen_rect;
    hold_texture(texture, other->texture);
    colour = other->colour;
    picture_flags = other->picture_flags;
    blink_period = other->blink_period;
    texture_part[0] = other->texture_part[0];
    texture_part[1] = other->texture_part[1];
    texture_part[2] = other->texture_part[2];
    texture_part[3] = other->texture_part[3];
    start();
    return this;
}

ScreenPicture *ScreenPicture::construct_coloured(const ScreenPicture *other, DWORD color)
{
    init();
    screen_rect = other->screen_rect;
    hold_texture(texture, other->texture);
    colour = color;
    picture_flags = other->picture_flags;
    blink_period = other->blink_period;
    texture_part[0] = other->texture_part[0];
    texture_part[1] = other->texture_part[1];
    texture_part[2] = other->texture_part[2];
    texture_part[3] = other->texture_part[3];
    start();
    return this;
}

int ScreenPicture::make_picture(const float *part, Texture *texture, WORD image, DWORD color,
                                WORD blinks, int filtered, int by_alpha, WORD shown, WORD hidden,
                                DWORD from)
{
    texture_part[0] = part[0];
    texture_part[1] = part[1];
    texture_part[2] = part[2];
    texture_part[3] = part[3];
    hold_texture(this->texture, texture);
    colour = color;
    picture_flags = (WORD)((image & 0x1fff) | (filtered ? 0 : 0x8000) | (by_alpha ? 0x2000 : 0));
    shown_from = shown;
    blink_period = (WORD)(blinks * 2);
    hidden_from = blink_period ? (WORD)((shown + (hidden ? hidden : blinks)) % blink_period) : 0;
    whole();
    first_moment = from;
    let_go();
    animation = 0;
    return 1;
}

ScreenPicture *ScreenPicture::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (sound)
        sound->release_reference();
    if (texture)
        texture->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int g_nearer_is_smaller;
extern "C" DWORD g_frame_count;         // the tick
// Whether it's a frame that the pictures go on by: the port draws others between
#ifdef PORT
extern bool moon_is_between;
#define IS_COUNTED !moon_is_between
#else
#define IS_COUNTED 1
#endif
extern "C" const float g_behind_all_depth;

__forceinline void draw(float left, float right, float top, float bottom, float u_left, float u_right,
                        float v_top, float v_bottom, DWORD color, int how)
{
    float z;
    if (how & 2) {
        if (g_nearer_is_smaller) {
            g_test_depth(0);
            g_draw_rectangle(left, right, top, bottom, u_left, u_right, v_top, v_bottom, color,
                             g_depth_far - g_behind_all_depth);
            g_test_depth(1);
            return;
        }
        g_set_textured(0);
        g_draw_rectangle(left, right, top, bottom, u_left, u_right, v_top, v_bottom, color,
                         g_depth_far - g_behind_all_depth);
    } else {
        if (g_nearer_is_smaller)
            z = how & 1 ? 0.0005f : 0.001f;
        else
            z = how & 1 ? 0.0005f : 0.5f;
        g_draw_rectangle(left, right, top, bottom, u_left, u_right, v_top, v_bottom, color, z);
    }
}

// Hidden or shown, as it blinks
__forceinline void ScreenPicture::blink(DWORD now)
{
    if (blink_period) {
        int moment = (int)(now % blink_period);
        if (shown_from < hidden_from && moment >= shown_from && moment < hidden_from)
            picture_flags &= ~0x4000;
        else if (shown_from > hidden_from && (moment >= shown_from || moment < hidden_from))
            picture_flags &= ~0x4000;
        else
            picture_flags |= 0x4000;
    }
}

// Its texture's image made the current one, and the next one if it's time
__forceinline void ScreenPicture::step(DWORD now, int always_back)
{
    if (!(animation & 0x10000000))
        texture->use(picture_flags & 0x1fff, 0x1000);
    else {
        texture->use(animation >> 16 & 0xfff, 0x1000);
        if ((now - animation_start) % (animation & 0xffff) == (animation & 0xffff) - 1 && IS_COUNTED) {
            if ((animation >> 16 & 0xfff) == (DWORD)texture->texture_images.count)
                animation_step = (BYTE)(animation & 0x40000000 ? -1 : animation >> 29 & 1);
            if ((animation >> 16 & 0xfff) == 0)
                animation_step = (BYTE)(always_back || animation & 0x40000000
                                        ? (animation_step != -1 ? -1 : 1)
                                                                       : 1);
            animation = (animation & 0xf000ffff)
                | ((animation & 0xffff0000) + (animation_step << 16) & 0xfff0000);
        }
    }
}

void ScreenPicture::draw(int how)
{
    DWORD now = g_frame_count;
    if (now < first_moment)
        return;
    blink(now);
    if (texture && !(picture_flags & 0x4000)) {
        step(now, 0);
        if (picture_flags & 0x2000)
            g_blend_alpha();
        int linear = (WORD)~picture_flags >> 15;
        g_set_texture_filter(linear, 0);
        ::draw(screen_rect.left + g_picture_edge_offset[linear], screen_rect.right
               + g_picture_far_edge_offset[linear],
               screen_rect.top + g_picture_edge_offset[linear], screen_rect.bottom + g_picture_far_edge_offset[linear], texture_part[0],
               texture_part[1], texture_part[2], texture_part[3], colour, how);
    }
}

int ScreenPicture::draw_scrolled(int down, int how)
{
    DWORD now = g_frame_count;
    if (now < first_moment)
        return 0;
    if (drawn_top < drawn_bottom) {
        blink(now);
        if (texture && !(picture_flags & 0x4000)) {
            step(now, 1);
            if (picture_flags & 0x2000)
                g_blend_alpha();
            int linear = (WORD)~picture_flags >> 15;
            g_set_texture_filter(linear, 0);
            ::draw(screen_rect.left + g_picture_edge_offset[linear], screen_rect.right
                   + g_picture_far_edge_offset[linear],
                   drawn_top + down + g_picture_edge_offset[linear], drawn_bottom + down
                   + g_picture_far_edge_offset[linear],
                   texture_part[0], texture_part[1], cut_top + texture_part[2], texture_part[3] - cut_bottom, colour,
                   how);
        }
    }
    return 1;
}

WindowLook *WindowLook::construct()
{
    Counted::construct();
    make_array(&pieces);
    text.buffer = 0;
    text.init();
    make_array(&line_lengths);
    make_array(&selection_pictures);
    make_array(&glyphs);
    make_array(&characters);
    make_array(&mark_textures);
    caret = 0;
    set_vftable(this, &vftable);
    return this;
}

DELETING(WindowLook, destroy_image, own_deleting_destructor)

void WindowLook::destruct()
{
    set_vftable(this, &vftable);
    if (caret) {
        caret->deleting_destructor(1);
        caret = 0;
    }
    destroy_array(&mark_textures);
    destroy_array(&characters);
    destroy_array(&glyphs);
    destroy_array(&selection_pictures);
    array_destruct(&line_lengths);
    text.release();
    text.buffer = 0;
    destroy_array(&pieces);
    Counted::destruct();
}

// MFC's SetSize of the three arrays, out of line
void ScreenPictureArray::set_size(int size, int grow, int release)
{
    ::set_size(this, size, grow, release, (NoSlot *)0);
}

void SoundArray::set_size(int size, int grow, int release)
{
    ::set_size(this, size, grow, release, (SoundSlot *)0);
}

void GameFontArray::set_size(int size, int grow, int release)
{
    ::set_size(this, size, grow, release, (NoSlot *)0);
}

// --- the root of the windows ---------------------------------------------------------------

Window *Window::construct()
{
    Counted::construct();
    construct_array(&images);
    screen_place.left = 0;
    screen_place.top = 0;
    screen_place.right = 0;
    screen_place.bottom = 0;
    window_flags = 0;
    look = 0;
    text_scrolls = 0;
    scrolling_state = 0;
    text_scroll = 0;
    set_vftable(this, &vftable);
    end_shown_line = -1;
    first_shown_line = -1;
    return this;
}

__forceinline void destroy_window(Window *window)
{
    set_vftable(window, &Window::vftable);
    destroy_array(&window->images);
    window->Counted::destruct();
}

DELETING(Window, destroy_window, own_deleting_destructor)

void Window::destruct()
{
    destroy_window(this);
}

// What a window does where its class has nothing of its own: closed at once,
// and nothing more to do as the mouse is set
int Window::close_window()
{
    return 1;
}

void Window::set_focus_child(Window *, int)
{
}
