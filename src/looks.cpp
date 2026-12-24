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

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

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

extern "C" BYTE DAT_00a3d2a4;           // bits: those destroyed

#define STATIC_ARRAY(array, bit, make, destroy)                                 \
    void __cdecl destroy()                                                      \
    {                                                                           \
        if (!(DAT_00a3d2a4 & bit)) {                                            \
            DAT_00a3d2a4 |= bit;                                                \
            destroy_array(&array);                                              \
        }                                                                       \
    }                                                                           \
    void __cdecl make()                                                         \
    {                                                                           \
        make_array(&array);                                                     \
        FUN_0071e4c5(destroy);                                                  \
    }

STATIC_ARRAY(DAT_00a3d2e8, 1, FUN_0065b970, FUN_0065b9a0)
STATIC_ARRAY(DAT_00a3d300, 2, FUN_0065ba20, FUN_0065ba50)
STATIC_ARRAY(DAT_00a3d318, 4, FUN_0065bad0, FUN_0065bb00)
STATIC_ARRAY(DAT_00a3d330, 8, FUN_0065bb70, FUN_0065bba0)

STATIC_ARRAY(DAT_00a3d2b0, 0x10, FUN_0065be90, FUN_0065bec0)

void __cdecl FUN_0065bf60()
{
    if (!(DAT_00a3d2a4 & 0x20)) {
        DAT_00a3d2a4 |= 0x20;
        if (DAT_00a3d2c4)
            DAT_00a3d2c4->give_up();
    }
}

void __cdecl FUN_0065bf40()
{
    DAT_00a3d2c4 = 0;
    FUN_0071e4c5(FUN_0065bf60);
}

// The arrays' deleting destructors
DELETING(Class_0073c830, destroy_array, FUN_006692c0)
DELETING(Class_0073c840, destroy_array, deleting_destructor)
DELETING(Class_0073c850, destroy_array, deleting_destructor)
DELETING(Class_0073c8c0, destroy_array, deleting_destructor)
DELETING(Class_0073c954, destroy_array, deleting_destructor)
DELETING(Class_0073c880, destroy_array, deleting_destructor)

Class_0073c974 *Class_0073c974::FUN_006696b0(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

// Rectangles deleted, from the last on: what MFC's arrays call of theirs
// (and of the looks', whose code is the same)
extern "C" void __stdcall LS_0067a880(ScreenPicture **rectangles, int count)
{
    while (--count >= 0) {
        ScreenPicture *rectangle = rectangles[count];
        if (rectangle)
            rectangle->deleting_destructor(1);
    }
}

Type_006775f0 *Type_006775f0::deleting_destructor(unsigned flags)
{
    if (field_0)
        field_0->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a look and its states ---------------------------------------------------------

__forceinline void destroy_values(Class_0073c890 *values)
{
    set_vftable(values, &Class_0073c890::vftable);
    if (values->field_4)
        deallocate(values->field_4);
}

DELETING(Class_0073c890, destroy_values, FUN_0065bfa0)

const int *Class_0073c890::FUN_0065bfe0(int kind)
{
    int at = 2;
    if (field_4) {
        while ((int)((unsigned)field_4[at] >> 16) < kind)
            at += (field_4[at] & 0xffff) + 1;
        if ((int)((unsigned)field_4[at] >> 16) == kind)
            return &field_4[at + 1];
    }
    return 0;
}

__forceinline void destroy_state(Class_0073c894 *state)
{
    set_vftable(state, &Class_0073c894::vftable);
    destroy_values(&state->values);
    state->destruct();
}

DELETING(Class_0073c894, destroy_state, FUN_0065c030)

__forceinline void destruct_states(Class_0073c894 **states, int count)
{
    for (; count; count--, states++)
        if (*states)
            (*states)->less();
}

__forceinline void destroy_states(Class_0073c89c *states)
{
    set_vftable(states, &Class_0073c89c::vftable);
    if (states->field_4)
        for (unsigned i = 0; i < states->field_8; i++)
            for (Class_0073c89c::Entry *entry = states->field_4[i]; entry; entry = entry->field_0)
                destruct_states(&entry->field_c, 1);
    if (states->field_4)
        deallocate(states->field_4);
    states->field_4 = 0;
    states->field_c = 0;
    states->field_10 = 0;
    states->field_14->free_chain();
    states->field_14 = 0;
    set_vftable(states, &ArrayRoot::vftable);
}

DELETING(Class_0073c89c, destroy_states, FUN_00669200)

__forceinline void destroy_look(Look *look)
{
    set_vftable(look, &Look::vftable);
    destroy_states(&look->states);
}

DELETING(Look, destroy_look, deleting_destructor)

// An entry's state as it's made: none
struct StateSlot {
    StateSlot() : field_0(0) {}

    Class_0073c894 *field_0;
};

Class_0073c89c *Class_0073c89c::construct(int block)
{
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    set_vftable(this, &Class_0073c89c::vftable);
    field_8 = 17;
    field_18 = block;
    return this;
}

Class_0073c89c::Entry *Class_0073c89c::FUN_006698a0()
{
    if (!field_10) {
        // the entries start 8 bytes into a block
        Entry *entry = (Entry *)(add_pool_block(&field_14, field_18, sizeof(Entry)) + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    entry->field_8 = 0;
    construct_elements((StateSlot *)&entry->field_c, 1);
    return entry;
}

Class_0073c860::Entry *Class_0073c860::FUN_00669920()
{
    if (!field_10) {
        Entry *entry = (Entry *)(add_pool_block(&field_14, field_18, sizeof(Entry)) + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    construct_strings(&entry->field_8, 1);
    entry->field_c = 0;
    return entry;
}

extern "C" void __stdcall FUN_0065cf60(Look **looks, int count)
{
    while (--count >= 0)
        if (looks[count])
            looks[count]->deleting_destructor(1);
}

Texture *Look::FUN_00663550(WORD state, int index)
{
    return state_texture(this, state, index);
}

int Look::FUN_006635f0(WORD state, int index)
{
    return state_image(this, state, index);
}

// --- the fonts ------------------------------------------------------------------------

// A character of a font drawn by Windows put in a texture's first image: the
// bits that are set are this colour. The bits' rows are padded to 4 bytes and
// go up.
int GameFont::FUN_0065e830(Texture *texture, const BYTE *bits, int x, int y, int width,
                           int height, int bits_width, DWORD color)
{
    texture->field_8++;
    int at = texture->image(0, 0, 0);
    DWORD *row = &texture->texture_images.elements[at].field_2c[(y + height - 1)
                                                         * texture->texture_images.elements->field_c + x];
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (bits[j / 8] & 1 << (7 - j % 8))
                row[j] = color;
        }
        bits += (bits_width + 31) / 32 * 4;
        row -= texture->texture_images.elements->field_c;
    }
    if (--texture->field_8 == 0)
        image(texture, 0, 0, 0)->FUN_0061aaf0();
    return 1;
}

// The textures let go of: its destructor
void Class_0073ae40::LS_0067dcf0()
{
    destroy_array(this);
}

// --- a window's images ------------------------------------------------------------------

static Texture *const LSDAT_0075a25c = 0;           // no texture

__forceinline void ScreenPicture::let_go()
{
    if (field_50)
        field_50->release_reference();
    field_50 = 0;
}

// What's drawn of it in a window that scrolls: all of it at first
__forceinline void ScreenPicture::whole()
{
    field_54 = screen_rect.top;
    field_58 = screen_rect.bottom;
}

__forceinline void ScreenPicture::init()
{
    field_4 = 0;
    screen_rect.left = screen_rect.top = screen_rect.right = screen_rect.bottom = 0;
    field_50 = 0;
    set_vftable(this, &vftable);
}

__forceinline void ScreenPicture::start()
{
    whole();
    field_28 = 0;
    field_2c = 0;
    field_40 = 0;
    let_go();
    field_44 = 0;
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
    hold_texture(field_4, LSDAT_0075a25c);
    field_30 = 0;
    field_38 = 0;
    field_3a = 0;
    texture_part[0] = texture_part[1] = texture_part[2] = texture_part[3] = 0;
    start();
    return this;
}

ScreenPicture *ScreenPicture::LS_0066ec20(const ScreenPicture *other)
{
    init();
    screen_rect = other->screen_rect;
    hold_texture(field_4, other->field_4);
    field_30 = other->field_30;
    field_38 = other->field_38;
    field_3a = other->field_3a;
    texture_part[0] = other->texture_part[0];
    texture_part[1] = other->texture_part[1];
    texture_part[2] = other->texture_part[2];
    texture_part[3] = other->texture_part[3];
    start();
    return this;
}

ScreenPicture *ScreenPicture::LS_0066ece0(const ScreenPicture *other, DWORD color)
{
    init();
    screen_rect = other->screen_rect;
    hold_texture(field_4, other->field_4);
    field_30 = color;
    field_38 = other->field_38;
    field_3a = other->field_3a;
    texture_part[0] = other->texture_part[0];
    texture_part[1] = other->texture_part[1];
    texture_part[2] = other->texture_part[2];
    texture_part[3] = other->texture_part[3];
    start();
    return this;
}

int ScreenPicture::LS_0066eda0(const float *part, Texture *texture, WORD image, DWORD color,
                               WORD blinks, int filtered, int by_alpha, WORD shown, WORD hidden,
                               DWORD from)
{
    texture_part[0] = part[0];
    texture_part[1] = part[1];
    texture_part[2] = part[2];
    texture_part[3] = part[3];
    hold_texture(field_4, texture);
    field_30 = color;
    field_38 = (WORD)((image & 0x1fff) | (filtered ? 0 : 0x8000) | (by_alpha ? 0x2000 : 0));
    field_3c = shown;
    field_3a = (WORD)(blinks * 2);
    field_3e = field_3a ? (WORD)((shown + (hidden ? hidden : blinks)) % field_3a) : 0;
    whole();
    field_40 = from;
    let_go();
    field_44 = 0;
    return 1;
}

ScreenPicture *ScreenPicture::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_50)
        field_50->release_reference();
    if (field_4)
        field_4->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

// Added to a rectangle's edges, by the filter (0 the nearest, 1 the linear):
// the left and the top, the right and the bottom
extern "C" float DAT_009dd0dc[2];
extern "C" float DAT_009dd0e4[2];
extern "C" int DAT_00751230;
extern "C" DWORD g_frame_count;         // the tick
extern "C" const float DAT_0073aca0;

__forceinline void draw(float left, float right, float top, float bottom, float u_left, float u_right,
                        float v_top, float v_bottom, DWORD color, int how)
{
    float z;
    if (how & 2) {
        if (DAT_00751230) {
            g_test_depth(0);
            DAT_009dd064(left, right, top, bottom, u_left, u_right, v_top, v_bottom, color,
                         DAT_009dcfbc - DAT_0073aca0);
            g_test_depth(1);
            return;
        }
        DAT_009dd130(0);
        DAT_009dd064(left, right, top, bottom, u_left, u_right, v_top, v_bottom, color,
                     DAT_009dcfbc - DAT_0073aca0);
    } else {
        if (DAT_00751230)
            z = how & 1 ? 0.0005f : 0.001f;
        else
            z = how & 1 ? 0.0005f : 0.5f;
        DAT_009dd064(left, right, top, bottom, u_left, u_right, v_top, v_bottom, color, z);
    }
}

// Hidden or shown, as it blinks
__forceinline void ScreenPicture::blink(DWORD now)
{
    if (field_3a) {
        int moment = (int)(now % field_3a);
        if (field_3c < field_3e && moment >= field_3c && moment < field_3e)
            field_38 &= ~0x4000;
        else if (field_3c > field_3e && (moment >= field_3c || moment < field_3e))
            field_38 &= ~0x4000;
        else
            field_38 |= 0x4000;
    }
}

// Its texture's image made the current one, and the next one if it's time
__forceinline void ScreenPicture::step(DWORD now, int always_back)
{
    if (!(field_44 & 0x10000000))
        field_4->use(field_38 & 0x1fff, 0x1000);
    else {
        field_4->use(field_44 >> 16 & 0xfff, 0x1000);
        if ((now - field_48) % (field_44 & 0xffff) == (field_44 & 0xffff) - 1) {
            if ((field_44 >> 16 & 0xfff) == (DWORD)field_4->texture_images.count)
                field_4c = (BYTE)(field_44 & 0x40000000 ? -1 : field_44 >> 29 & 1);
            if ((field_44 >> 16 & 0xfff) == 0)
                field_4c = (BYTE)(always_back || field_44 & 0x40000000 ? (field_4c != -1 ? -1 : 1)
                                                                       : 1);
            field_44 = (field_44 & 0xf000ffff) | ((field_44 & 0xffff0000) + (field_4c << 16) & 0xfff0000);
        }
    }
}

void ScreenPicture::LS_0066ee90(int how)
{
    DWORD now = g_frame_count;
    if (now < field_40)
        return;
    blink(now);
    if (field_4 && !(field_38 & 0x4000)) {
        step(now, 0);
        if (field_38 & 0x2000)
            g_blend_alpha();
        int linear = (WORD)~field_38 >> 15;
        DAT_009dd150(linear, 0);
        draw(screen_rect.left + DAT_009dd0dc[linear], screen_rect.right + DAT_009dd0e4[linear],
             screen_rect.top + DAT_009dd0dc[linear], screen_rect.bottom + DAT_009dd0e4[linear], texture_part[0],
             texture_part[1], texture_part[2], texture_part[3], field_30, how);
    }
}

int ScreenPicture::LS_0066f130(int down, int how)
{
    DWORD now = g_frame_count;
    if (now < field_40)
        return 0;
    if (field_54 < field_58) {
        blink(now);
        if (field_4 && !(field_38 & 0x4000)) {
            step(now, 1);
            if (field_38 & 0x2000)
                g_blend_alpha();
            int linear = (WORD)~field_38 >> 15;
            DAT_009dd150(linear, 0);
            draw(screen_rect.left + DAT_009dd0dc[linear], screen_rect.right + DAT_009dd0e4[linear],
                 field_54 + down + DAT_009dd0dc[linear], field_58 + down + DAT_009dd0e4[linear],
                 texture_part[0], texture_part[1], field_28 + texture_part[2], texture_part[3] - field_2c, field_30,
                 how);
        }
    }
    return 1;
}

WindowLook *WindowLook::construct()
{
    Counted::construct();
    make_array(&field_c);
    field_24.buffer = 0;
    field_24.init();
    make_array(&field_2c);
    make_array(&field_44);
    make_array(&glyphs);
    make_array(&characters);
    make_array(&field_84);
    field_58 = 0;
    set_vftable(this, &vftable);
    return this;
}

DELETING(WindowLook, destroy_image, FUN_0065ee70)

void WindowLook::destruct()
{
    set_vftable(this, &vftable);
    if (field_58) {
        field_58->deleting_destructor(1);
        field_58 = 0;
    }
    destroy_array(&field_84);
    destroy_array(&characters);
    destroy_array(&glyphs);
    destroy_array(&field_44);
    array_destruct(&field_2c);
    field_24.release();
    field_24.buffer = 0;
    destroy_array(&field_c);
    Counted::destruct();
}

// MFC's SetSize of the three arrays, out of line
void Class_0073c8c0::FUN_00668e80(int size, int grow, int release)
{
    set_size(this, size, grow, release, (NoSlot *)0);
}

void Class_0073c850::FUN_00669010(int size, int grow, int release)
{
    set_size(this, size, grow, release, (SoundSlot *)0);
}

void Class_0073c840::FUN_006696f0(int size, int grow, int release)
{
    set_size(this, size, grow, release, (NoSlot *)0);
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
    field_34 = 0;
    field_3c = 0;
    text_scroll = 0;
    set_vftable(this, &vftable);
    field_44 = -1;
    field_40 = -1;
    return this;
}

__forceinline void destroy_window(Window *window)
{
    set_vftable(window, &Window::vftable);
    destroy_array(&window->images);
    window->Counted::destruct();
}

DELETING(Window, destroy_window, FUN_0065f000)

void Window::destruct()
{
    destroy_window(this);
}

// What a window does where its class has nothing of its own: closed at once,
// and nothing more to do as the mouse is set
int Window::FUN_00546c50()
{
    return 1;
}

void Window::FUN_005e4480(Window *, int)
{
}
