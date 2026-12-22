// The windows' looks and what they're drawn with (src/looks.h): the statics
// that hold the looks, the fonts, the sounds and the textures, a look's
// states, a window's images and the rectangles they're made of, and the root
// of all windows (Class_0073c8d0, src/window.h).
#include <windows.h>
#include "array.h"
#include "globals.h"
#include "looks.h"
#include "renderer.h"
#include "stream.h"

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

// Set while the game keeps its fonts' files (0x65cf90): the arrays then don't
// own the fonts
extern "C" int DAT_00752418;

// --- the arrays' elements -------------------------------------------------------

__forceinline void destroy_elements(Class_0073c898 **elements, int count)
{
    for (int i = count - 1; i >= 0; i--)
        if (elements[i])
            elements[i]->FUN_0065c070(1);
}

__forceinline void destroy_elements(Class_0073c8ac **elements, int count)
{
    for (int i = count - 1; i >= 0; i--)
        if (elements[i])
            elements[i]->FUN_0065dc90(1);
}

__forceinline void destroy_elements(Type_0065de70 **elements, int count)
{
    if (!DAT_00752418)
        for (int i = count - 1; i >= 0; i--)
            if (elements[i])
                FUN_0071e2bc(elements[i]);
}

__forceinline void destroy_elements(Sound **elements, int count)
{
    for (; count--; elements++)
        if (*elements)
            (*elements)->slot_4();
}

__forceinline void destroy_elements(Class_0073ae70 **elements, int count)
{
    for (; count--; elements++)
        if (*elements)
            (*elements)->FUN_005ed2c0();
}

__forceinline void destroy_elements(Class_0073c8d0 **elements, int count)
{
    for (; count--; elements++)
        if (*elements)
            (*elements)->give_up();
}

__forceinline void destroy_elements(Class_0073c8bc **elements, int count)
{
    for (; count--; elements++)
        if (*elements)
            (*elements)->less();
}

// An array made, its vtable first
template <class A>
__forceinline void make_array(A *array)
{
    set_vftable(array, &A::vftable);
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
}

#define DELETING(class_, destroy, name)                                         \
    class_ *class_::name(unsigned flags)                                        \
    {                                                                           \
        destroy(this);                                                          \
        if (flags & 1)                                                          \
            FUN_0071e2bc(this);                                                 \
        return this;                                                            \
    }

// --- the statics, made as the program starts --------------------------------------

extern "C" BYTE DAT_00a3d2a4;           // bits: those destroyed
extern "C" BYTE DAT_00a3d260;           // the same for DAT_00a3d2c4

// MFC's RemoveAll of a map, inline
template <class M>
__forceinline void destroy_map(M *map)
{
    set_vftable(map, &M::vftable);
    map->remove_all();
    set_vftable(map, &Class_0072b394::vftable);
}

template <class M>
__forceinline void construct_map(M *map)
{
    set_vftable(map, &M::vftable);
    map->field_4 = 0;
    map->field_8 = 17;
    map->field_c = 0;
    map->field_10 = 0;
    map->field_14 = 0;
    map->field_18 = 10;
}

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

#define STATIC_MAP(map, bit, make, destroy)                                     \
    void __cdecl destroy()                                                      \
    {                                                                           \
        if (!(DAT_00a3d2a4 & bit)) {                                            \
            DAT_00a3d2a4 |= bit;                                                \
            destroy_map(&map);                                                  \
        }                                                                       \
    }                                                                           \
    void __cdecl make()                                                         \
    {                                                                           \
        construct_map(&map);                                                    \
        FUN_0071e4c5(destroy);                                                  \
    }

STATIC_MAP(DAT_00a3d288, 0x10, FUN_0065bc10, FUN_0065bc50)
STATIC_MAP(DAT_00a3d268, 0x20, FUN_0065bd00, FUN_0065bd40)
STATIC_ARRAY(DAT_00a3d2c8, 0x40, FUN_0065bdf0, FUN_0065be20)
STATIC_ARRAY(DAT_00a3d2b0, 0x80, FUN_0065be90, FUN_0065bec0)

void __cdecl FUN_0065bf60()
{
    if (!(DAT_00a3d260 & 1)) {
        DAT_00a3d260 |= 1;
        if (DAT_00a3d2c4)
            DAT_00a3d2c4->give_up();
    }
}

void __cdecl FUN_0065bf40()
{
    DAT_00a3d2c4 = 0;
    FUN_0071e4c5(FUN_0065bf60);
}

// The arrays' and the maps' deleting destructors
DELETING(Class_0073c830, destroy_array, FUN_006692c0)
DELETING(Class_0073c840, destroy_array, FUN_00669330)
DELETING(Class_0073c850, destroy_array, FUN_006693b0)
DELETING(Class_0073c860, destroy_map, FUN_00669420)
DELETING(Class_0073c870, destroy_map, FUN_006694b0)
DELETING(Class_0073c8c0, destroy_array, FUN_00669540)
DELETING(Class_0073c954, destroy_array, FUN_006695b0)
DELETING(Class_0073c880, destroy_array, FUN_00669630)

Class_0073c974 *Class_0073c974::FUN_006696b0(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- a look and its states ---------------------------------------------------------

__forceinline void destroy_values(Class_0073c890 *values)
{
    set_vftable(values, &Class_0073c890::vftable);
    if (values->field_4)
        FUN_0071e2bc(values->field_4);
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
    destroy_values(&state->field_8);
    state->FUN_006ffcd0();
}

DELETING(Class_0073c894, destroy_state, FUN_0065c030)

__forceinline void destruct_states(Class_0073c894 **states, int count)
{
    for (; count--; states++)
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
        FUN_0071e2bc(states->field_4);
    states->field_4 = 0;
    states->field_c = 0;
    states->field_10 = 0;
    states->field_14->FUN_006ffe50();
    states->field_14 = 0;
    set_vftable(states, &Class_0072b394::vftable);
}

DELETING(Class_0073c89c, destroy_states, FUN_00669200)

__forceinline void destroy_look(Class_0073c898 *look)
{
    set_vftable(look, &Class_0073c898::vftable);
    destroy_states(&look->field_10);
}

DELETING(Class_0073c898, destroy_look, FUN_0065c070)

// An entry's state as it's made: none
struct StateSlot {
    StateSlot() : field_0(0) {}

    Class_0073c894 *field_0;
};

Class_0073c89c::Entry *Class_0073c89c::FUN_006698a0()
{
    if (!field_10) {
        // the entries start 8 bytes into a block
        Entry *entry = (Entry *)(FUN_006ffe20(&field_14, field_18, sizeof(Entry)) + 1);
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
        Entry *entry = (Entry *)(FUN_006ffe20(&field_14, field_18, sizeof(Entry)) + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Entry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    FUN_006ffcf0(&entry->field_8, 1);
    entry->field_c = 0;
    return entry;
}

extern "C" void __stdcall FUN_0065cf60(Class_0073c898 **looks, int count)
{
    while (--count >= 0)
        if (looks[count])
            looks[count]->FUN_0065c070(1);
}

const RECT *Class_0073c898::FUN_006634e0(WORD state, int index)
{
    return state_piece(this, state, index);
}

Class_0073ae70 *Class_0073c898::FUN_00663550(WORD state, int index)
{
    return state_texture(this, state, index);
}

int Class_0073c898::FUN_006635f0(WORD state, int index)
{
    return state_image(this, state, index);
}

// --- the fonts ------------------------------------------------------------------------

// A font's record passed over in a file with fonts: whether the file is still
// good after it
extern "C" int __stdcall FUN_0065e790(Class_0073d078 *stream, unsigned length)
{
    char name[260];
    WORD a;
    WORD b;
    BYTE c;
    BYTE d;
    BYTE e;
    DWORD f;
    DWORD g;
    stream->FUN_006f4590(name, length);
    stream->FUN_006f4590(&a, 2);
    stream->FUN_006f4590(&b, 2);
    stream->FUN_006f4590(&c, 1);
    stream->FUN_006f4590(&d, 1);
    stream->FUN_006f4590(&e, 1);
    stream->FUN_006f4590(&f, 4);
    stream->FUN_006f4590(&g, 4);
    if (!stream->good())
        return 0;
    return 1;
}

// A character of a font drawn by Windows put in a texture's first image: the
// bits that are set are this colour. The bits' rows are padded to 4 bytes and
// go up.
extern "C" int __stdcall FUN_0065e830(Class_0073ae70 *texture, const BYTE *bits, int x, int y,
                                      int width, int height, int bits_width, DWORD color)
{
    texture->field_8++;
    int at = texture->image(0, 0, 0);
    DWORD *row = &texture->field_1c.field_4[at].field_2c[(y + height - 1)
                                                         * texture->field_1c.field_4->field_c + x];
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (bits[j / 8] & 1 << (7 - j % 8))
                row[j] = color;
        }
        bits += (bits_width + 31) / 32 * 4;
        row -= texture->field_1c.field_4->field_c;
    }
    if (--texture->field_8 == 0)
        image(texture, 0, 0, 0)->FUN_0061aaf0();
    return 1;
}

// --- a window's images ------------------------------------------------------------------

Class_0073c8ac *Class_0073c8ac::FUN_0065dc90(unsigned flags)
{
    keep_vftable(this, &vftable);
    if (field_4)
        field_4->FUN_005ed2c0();
    if (flags & 1)
        FUN_00461390(this);
    return this;
}

// Added to a rectangle's edges, by the filter (0 the nearest, 1 the linear):
// the left and the top, the right and the bottom
extern "C" float DAT_009dd0dc[2];
extern "C" float DAT_009dd0e4[2];
extern "C" int DAT_00751230;
extern "C" const float DAT_0073aca0;

__forceinline void draw(float left, float right, float top, float bottom, float u_left, float u_right,
                        float v_top, float v_bottom, DWORD color, int how)
{
    float z;
    if (how & 2) {
        if (DAT_00751230) {
            DAT_009dd114(0);
            DAT_009dd064(left, right, top, bottom, u_left, u_right, v_top, v_bottom, color,
                         DAT_009dcfbc - DAT_0073aca0);
            DAT_009dd114(1);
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

void Class_0073c8ac::FUN_0065dcc0(int how)
{
    if (field_32) {
        if ((WORD)(field_32 & 0xff) < (WORD)(field_32 >> 8))
            field_32++;
        else {
            field_32 &= 0xff00;
            field_30 ^= 0x4000;
        }
    }
    if (field_4 && !(field_30 & 0x4000)) {
        field_4->FUN_005ed240(field_30 & 0x1fff, 0x1000);
        if (field_30 & 0x2000)
            DAT_009dd108();
        int linear = (WORD)~field_30 >> 15;
        DAT_009dd150(linear, 0);
        draw(field_8.left + DAT_009dd0dc[linear], field_8.right + DAT_009dd0e4[linear],
             field_8.top + DAT_009dd0dc[linear], field_8.bottom + DAT_009dd0e4[linear], field_18[0],
             field_18[1], field_18[2], field_18[3], field_28, how);
    }
}

Class_0073c8bc *Class_0073c8bc::FUN_0065ee00()
{
    FUN_006ffc90();
    make_array(&field_c);
    field_24.field_0 = 0;
    field_24.init();
    make_array(&field_28);
    make_array(&field_40);
    make_array(&field_58);
    field_6c = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0073c8bc *Class_0073c8bc::FUN_0065ee70(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_6c) {
        field_6c->FUN_0065dc90(1);
        field_6c = 0;
    }
    destroy_array(&field_58);
    array_destruct(&field_40);
    destroy_array(&field_28);
    field_24.release();
    field_24.field_0 = 0;
    destroy_array(&field_c);
    FUN_006ffcd0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// MFC's SetSize of the three arrays, out of line
struct NoSlot {
    int field_0;
};

template <class A, class S>
__forceinline void set_size(A *array, int new_size, int grow_by, int release, S *)
{
    if (grow_by != -1)
        array->field_10 = grow_by;
    if (new_size == 0 && release) {
        if (array->field_4) {
            destroy_elements(array->field_4, array->field_8);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
        return;
    }
    if (!array->field_4) {
        array->field_4 = (typename A::Element **)FUN_006f32e0(new_size * sizeof(S));
        construct_elements((S *)array->field_4, new_size);
        array->field_8 = array->field_c = new_size;
    } else if (new_size <= array->field_c) {
        if (new_size > array->field_8)
            construct_elements((S *)&array->field_4[array->field_8], new_size - array->field_8);
        else if (array->field_8 > new_size)
            destroy_elements(&array->field_4[new_size], array->field_8 - new_size);
        array->field_8 = new_size;
    } else {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int new_room = new_size < array->field_c + grow ? array->field_c + grow : new_size;
        S *data = (S *)FUN_006f32e0(new_room * sizeof(S));
        memcpy((void *)data, array->field_4, array->field_8 * sizeof(S));
        construct_elements(&data[array->field_8], new_size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = (typename A::Element **)data;
        array->field_8 = new_size;
        array->field_c = new_room;
    }
}

struct SoundSlot {
    SoundSlot() : field_0(0) {}

    Sound *field_0;
};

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

Class_0073c8d0 *Class_0073c8d0::FUN_0065efc0()
{
    FUN_006ffc90();
    construct_array(&field_8);
    field_20.left = 0;
    field_20.top = 0;
    field_20.right = 0;
    field_20.bottom = 0;
    field_30 = 0;
    field_1c = 0;
    set_vftable(this, &vftable);
    return this;
}

__forceinline void destroy_window(Class_0073c8d0 *window)
{
    set_vftable(window, &Class_0073c8d0::vftable);
    destroy_array(&window->field_8);
    window->FUN_006ffcd0();
}

DELETING(Class_0073c8d0, destroy_window, FUN_0065f000)

void Class_0073c8d0::FUN_0065f090()
{
    destroy_window(this);
}
