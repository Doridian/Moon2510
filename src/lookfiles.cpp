// What the windows look like, read from the game's files: a file with looks
// (0x65c660) names textures and sounds, says which of Windows' fonts are used
// and how the looks' states are cut out of the textures. The fonts are drawn
// by Windows into textures (0x65de70, not here yet). Where the setting asks for it
// (DAT_00752418), every file's fonts are made at the start and kept.
#include <windows.h>
#include "array.h"
#include "globals.h"
#include "keeptextures.h"
#include "lookarrays.h"
#include "looks.h"
#include "names.h"
#include "renderer.h"
#include "settings.h"
#include "stream.h"
#include "wide.h"

// Set while the game keeps its fonts' files (0x65cf90): the first game's
// arrays then don't own the fonts
extern "C" int DAT_00752418;

extern "C" HINSTANCE DAT_00a6a104;      // the game's module, for its resources
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
// How big a look and a font are to be, across and down: the file's scale, by
// how the screen's size is to the one the file is for
extern "C" float DAT_00a3d2e0;
extern "C" float DAT_00a3d2dc;

extern "C" void FUN_0065d190();
extern "C" int __stdcall FUN_0065e790(Class_0073d078 *stream, unsigned length);   // src/looks.cpp

// A text of the program's resources, while it's used
class ResourceText : public Type_006fe590 {
public:
    __forceinline ResourceText(unsigned id)
    {
        char text[256];
        unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
        make(text, length);
    }
    __forceinline ~ResourceText() { release(); }
};

// A string, as its class's constructor and destructor have it
struct LocalText : public Type_006fe590 {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { destroy(); }
};

// --- a look -----------------------------------------------------------------------------

extern "C" void __stdcall FUN_00401000(void *elements, unsigned size, int count,
                                       void (Type_005d6b60::*constructor)());

// A state as it's made: no pieces
__forceinline Class_0073c894 *make_state()
{
    Class_0073c894 *state = (Class_0073c894 *)FUN_006f32e0(sizeof(Class_0073c894));
    if (state) {
        state->FUN_006ffc90();
        state->field_8.field_4 = 0;
        set_vftable(&state->field_8, &Class_0073c890::vftable);
        FUN_00401000(state->field_10, sizeof(RECT), 9, &Type_005d6b60::FUN_005d6b60);
        set_vftable(state, &Class_0073c894::vftable);
        for (int i = 0; i < 9; i++) {
            state->field_10[i].right = -1;
            state->field_10[i].left = 0;
            state->field_a0[i] = -1;
        }
        return state;
    }
    return 0;
}

// MFC's SetAt: a state under its number
__forceinline void set_state(Class_0073c89c *map, WORD number, Class_0073c894 *state)
{
    unsigned count = map->field_8;
    unsigned bucket = (number >> 4) % count;
    Class_0073c89c::Entry *entry = 0;
    if (map->field_4)
        for (entry = map->field_4[bucket]; entry; entry = entry->field_0)
            if (entry->field_8 == number)
                break;
    if (!entry) {
        if (!map->field_4) {
            map->field_4 = (Class_0073c89c::Entry **)FUN_006f32e0(
                count * sizeof(Class_0073c89c::Entry *));
            memset(map->field_4, 0, count * sizeof(Class_0073c89c::Entry *));
            map->field_8 = count;
        }
        entry = map->FUN_006698a0();
        entry->field_4 = bucket;
        entry->field_8 = number;
        entry->field_0 = map->field_4[bucket];
        map->field_4[bucket] = entry;
    }
    Class_0073c894 *old = entry->field_c;
    entry->field_c = state;
    if (state)
        ++state->field_4;
    if (old)
        old->less();
}

int Class_0073c898::FUN_0065c130(Class_0073d078 *stream)
{
    Class_0073c894 *held = 0;
    short number;
    stream->FUN_006f4590(&field_4, 4);
    stream->FUN_006f4590(&number, 2);
    while (stream->good() && number >= 0) {
        Class_0073c894 *state = make_state();
        if (held)
            held->FUN_00462c20();
        held = state;
        BYTE count;
        stream->FUN_006f4590(&count, 1);
        if (count) {
            state->field_8.field_4 = (int *)FUN_006f32e0(count * sizeof(int) + sizeof(int));
            stream->FUN_006f4590(state->field_8.field_4, count * sizeof(int));
            state->field_8.field_4[count] = -1;
        }
        for (int i = 0; i < 9; i++) {
            short value;
            stream->FUN_006f4590(&value, 2);
            state->field_a0[i] = value;
            stream->FUN_006f4590(&value, 2);
            state->field_10[i].left = value;
            stream->FUN_006f4590(&value, 2);
            state->field_10[i].top = value;
            stream->FUN_006f4590(&value, 2);
            state->field_10[i].right = value;
            stream->FUN_006f4590(&value, 2);
            state->field_10[i].bottom = value;
        }
        set_state(&field_10, number, state);
        stream->FUN_006f4590(&number, 2);
    }
    // the size: that of the pieces around the middle; a side that isn't fixed
    // has them below 0
    const RECT *left = &held_piece(0, 3);
    const RECT *right = &held_piece(0, 4);
    field_8 = right->right + left->right - right->left - left->left;
    if (field_4 & 1) {
        const RECT *middle = &held_piece(0, 0);
        field_8 = (int)((middle->right - middle->left + field_8) * DAT_00a3d2e0);
        field_4 |= 4;
    } else
        field_8 = -field_8;
    const RECT *top = &held_piece(0, 1);
    const RECT *bottom = &held_piece(0, 2);
    field_c = bottom->bottom - bottom->top - top->top + top->bottom;
    if (field_4 & 2) {
        const RECT *middle = &held_piece(0, 0);
        field_c = (int)((middle->bottom - middle->top + field_c) * DAT_00a3d2dc);
        field_4 |= 8;
    } else
        field_c = -field_c;
    int good = stream->good();
    if (held)
        held->less();
    return good;
}

// --- a file -----------------------------------------------------------------------------

// MFC's Copy, of arrays of plain elements and of textures
__forceinline void copy_fonts(Class_0073c840 *to, const Class_0073c840 *from)
{
    to->FUN_006696f0(from->field_8, -1, 1);
    Type_0065de70 **target = to->field_4;
    Type_0065de70 **source = from->field_4;
    for (int count = from->field_8; count; count--)
        *target++ = *source++;
}

__forceinline void copy_textures(Class_0073ae40 *to, const Class_0073ae40 *from)
{
    to->FUN_0063b300(from->field_8, -1, 1);
    Class_0073ae70 **target = to->field_4;
    Class_0073ae70 **source = from->field_4;
    for (int count = from->field_8; count; count--)
        hold_texture(*target++, *source++);
}

__forceinline void add_font(Class_0073c840 *fonts, Type_0065de70 *font)
{
    int last = fonts->field_8;
    if (last >= fonts->field_8)
        fonts->FUN_006696f0(last + 1, -1, 1);
    fonts->field_4[last] = font;
}

template <class A>
static __forceinline A *new_array(A *)
{
    A *array = (A *)FUN_006f32e0(sizeof(A));
    if (array) {
        set_vftable(array, &A::vftable);
        array->field_4 = 0;
        array->field_10 = 0;
        array->field_c = 0;
        array->field_8 = 0;
        return array;
    }
    return 0;
}

// A file's fonts made and kept, with their textures, under its name
extern "C" int __stdcall FUN_0065d500(const char *file)
{
    Class_0073d0b4 stream;
    char name[260];
    short width;
    short height;
    BYTE length;
    stream.FUN_006f5730(file, 1);
    // the size of the screen it's for, and its scale
    stream.FUN_006f4590(&width, 2);
    stream.FUN_006f4590(&height, 2);
    stream.FUN_006f4590(&DAT_00a3d2e0, 4);
    stream.FUN_006f4590(&DAT_00a3d2dc, 4);
    DAT_00a3d2e0 = (float)DAT_00a3d238 / width * DAT_00a3d2e0;
    DAT_00a3d2dc = (float)DAT_00a3d23c / height * DAT_00a3d2dc;
    // the textures' names, and the sounds'
    stream.FUN_006f4590(&length, 1);
    while (length > 0) {
        stream.FUN_006f4590(name, length);
        stream.FUN_006f4590(&length, 1);
    }
    stream.FUN_006f4590(&length, 1);
    while (length > 0) {
        stream.FUN_006f4590(name, length);
        stream.FUN_006f4590(&length, 1);
    }
    stream.FUN_006f4590(&length, 1);
    Class_0073c840 *fonts = new_array((Class_0073c840 *)0);
    while (length != 0xff) {
        Type_0065de70 *font = (Type_0065de70 *)FUN_006f32e0(sizeof(Type_0065de70));
        if (!font || !font->FUN_0065de70(&stream, length)) {
            stream.FUN_006f5910();
            return 0;
        }
        add_font(fonts, font);
        stream.FUN_006f4590(&length, 1);
    }
    DAT_00a3d288.at(file) = fonts;
    Class_0073ae40 *textures = new_array((Class_0073ae40 *)0);
    copy_textures(textures, &DAT_00a3d2c8);
    DAT_00a3d268.at(file) = textures;
    if (DAT_00a3d2c8.field_4) {
        destroy_elements(DAT_00a3d2c8.field_4, DAT_00a3d2c8.field_8);
        FUN_0071e2bc(DAT_00a3d2c8.field_4);
        DAT_00a3d2c8.field_4 = 0;
    }
    DAT_00a3d2c8.field_c = 0;
    DAT_00a3d2c8.field_8 = 0;
    int good = stream.good();
    stream.FUN_006f5910();
    return good;
}


// No sound
static Sound *const DAT_0073c82c = 0;

// A look as it's made: no states
__forceinline Class_0073c898 *make_look()
{
    Class_0073c898 *look = (Class_0073c898 *)FUN_006f32e0(sizeof(Class_0073c898));
    if (look) {
        set_vftable(&look->field_10, &Class_0073c89c::vftable);
        look->field_10.field_4 = 0;
        look->field_10.field_8 = 17;
        look->field_10.field_c = 0;
        look->field_10.field_10 = 0;
        look->field_10.field_14 = 0;
        look->field_10.field_18 = 10;
        set_vftable(look, &Class_0073c898::vftable);
        return look;
    }
    return 0;
}

// A file with looks read: 0 if it's bad or a texture isn't there. A sound
// that isn't is none.
// A font as it's before a file gives it anything: no character drawn yet
static __forceinline Type_0065de70 *make_font(Type_0065de70 *font)
{
    if (!font)
        return 0;
    font->field_40 = 0;
    font->field_50 = 0;
    font->field_54 = 0;
    font->field_0 = CreateCompatibleDC(0);
    set_vftable(&font->field_52074, &Class_0073ae40::vftable);
    font->field_52074.field_4 = 0;
    font->field_52074.field_10 = 0;
    font->field_52074.field_c = 0;
    font->field_52074.field_8 = 0;
    memset(font->field_50060, 0, sizeof font->field_50060);
    return font;
}

extern "C" int __stdcall FUN_0065c660(const char *file)
{
    Class_0073d0b4 stream;
    char name[260];
    short width;
    short height;
    BYTE length;
    stream.FUN_006f5730(file, 1);
    // the size of the screen it's for, and its scale
    stream.FUN_006f4590(&width, 2);
    stream.FUN_006f4590(&height, 2);
    stream.FUN_006f4590(&DAT_00a3d2e0, 4);
    stream.FUN_006f4590(&DAT_00a3d2dc, 4);
#ifdef PORT
    DAT_00a3d2e0 = (float)(int)interface_width(DAT_009dcfc8, DAT_009dcfc4) / width * DAT_00a3d2e0;
#else
    DAT_00a3d2e0 = (float)(int)DAT_009dcfc8 / width * DAT_00a3d2e0;
#endif
    DAT_00a3d2dc = (float)(int)DAT_009dcfc4 / height * DAT_00a3d2dc;
    stream.FUN_006f4590(&length, 1);
    while (length > 0) {
        stream.FUN_006f4590(name, length);
        name[length] = 0;
        Type_006fe590 path;
        Class_0073ae70 *texture =
            FUN_005ece90(FUN_00462c40(&path, 0x1606, DAT_00759e7c, name, 0)->chars());
        path.release();
        if (!texture) {
            stream.FUN_006f5910();
            return 0;
        }
        keep_texture(texture);
        int last = DAT_00a3d330.field_8;
        if (last >= DAT_00a3d330.field_8)
            DAT_00a3d330.FUN_0063b300(last + 1, -1, 1);
        hold_texture(DAT_00a3d330.field_4[last], texture);
        texture->FUN_005ed2c0();
        stream.FUN_006f4590(&length, 1);
    }
    stream.FUN_006f4590(&length, 1);
    while (length > 0) {
        stream.FUN_006f4590(name, length);
        name[length] = 0;
        Type_006fe590 path;
        Sound *sound = FUN_006762a0(FUN_00462c40(&path, 0x1608, DAT_00759e7c, name, 0)->chars());
        path.release();
        int last = DAT_00a3d318.field_8;
        if (sound) {
            if (last >= DAT_00a3d318.field_8)
                DAT_00a3d318.FUN_00669010(last + 1, -1, 1);
            Sound *old = DAT_00a3d318.field_4[last];
            DAT_00a3d318.field_4[last] = sound;
            ++sound->field_4;
            if (old)
                old->FUN_00676180();
            sound->FUN_00676180();
        } else {
            set_size(&DAT_00a3d318, last + 1, -1, 1, (SoundSlot *)0);
            Sound *none = DAT_0073c82c;
            Sound **slot = &DAT_00a3d318.field_4[DAT_00a3d318.field_8 - 1];
            if (*slot)
                (*slot)->FUN_00676180();
            *slot = none;
        }
        stream.FUN_006f4590(&length, 1);
    }
    stream.FUN_006f4590(&length, 1);
    while (length != 0xff) {
        Type_0065de70 *font = make_font((Type_0065de70 *)FUN_006f32e0(sizeof(Type_0065de70)));
        if (!font) {
            stream.FUN_006f5910();
            return 0;
        }
        if (!font->FUN_0065de70(&stream, length)) {
            font->field_52074.LS_0067dcf0();
            FUN_0071e2bc(font);
            stream.FUN_006f5910();
            return 0;
        }
        add_font(&DAT_00a3d300, font);
        stream.FUN_006f4590(&length, 1);
    }
    for (;;) {
        stream.FUN_006f4590(&length, 1);
        if (!stream.good() || length == 0xff)
            break;
        if (length >= DAT_00a3d2e8.field_8)
            set_size(&DAT_00a3d2e8, length + 1, -1, 1, (NoSlot *)0);
        DAT_00a3d2ec[length] = make_look();
        DAT_00a3d2ec[length]->FUN_0065c130(&stream);
    }
    int good = stream.good();
    stream.FUN_006f5910();
    return good;
}

// The index's searches for the names like a pattern. (Declared in the index's
// class itself they cost 0x546400, in src/objectmap.cpp, its match.)
struct IndexSearch : public Type_006f6940 {
    int FUN_006fcd00(const char *pattern, Type_006fe590 *found);    // begun: its number, or below
                                                                    // 0 with none
    int FUN_006fd0b0(int search, Type_006fe590 *found);     // the next; not 0 after the last
    int FUN_006fd2d0(int search);                           // ended
};

__forceinline IndexSearch &index_search() { return (IndexSearch &)DAT_00759f58; }

// --- the fonts kept -------------------------------------------------------------------

// The setting read, 1 without one, and the fonts made
extern "C" void FUN_0065cf90()
{
    if (DAT_00752418 != -1)
        return;
    Type_005f4bf0 key(ResourceText(0x1f37).chars());
    DAT_00752418 = key.read_or(ResourceText(0x1f3a).chars(), 1);
    if (DAT_00752418)
        FUN_0065d190();
}

__forceinline void assign_resource(Type_006fe590 &out, unsigned id)
{
    char text[256];
    unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
    if (!out.field_0)
        out.FUN_006fe590(length);
    else if (out.field_0->field_0 > 1 || out.field_0->field_4 < length)
        out.FUN_006fe660(out.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = out.field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

// The value the index has for a file, or 0
__forceinline int value_of(const char *file)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) {
        if (entry.field_14)
            entry.field_14->FUN_00462c20();
        entry.field_c.destroy();
        return 0;
    }
    int value = entry.field_10;
    entry.FUN_00408670();
    return value;
}

// Every file with looks there is: its first line names the file, whose value
// in the index has to be a file with looks'
extern "C" void FUN_0065d190()
{
    LocalText found;
    LocalText pattern;
    LocalText file;
    char line[260];
    DAT_00a3d288.remove_all();
    DAT_00a3d268.remove_all();
    assign_resource(pattern, 0x160d);
    const char *like = pattern.chars();
    int search = index_search().FUN_006fcd00(like, &found);
    if (search < 0)
        return;
    do {
        Class_0073d0b4 stream;
        stream.FUN_006f5730(found.chars(), 1);
        stream.FUN_006f4370(line, sizeof line, 4, 0);
        Type_006fe590 made;
        file.ref(FUN_00462c40(&made, 0x1602, DAT_00759e7c, line));
        made.destroy();
        if (value_of(file.chars()) == 0x1004449)
            FUN_0065d500(file.chars());
        stream.FUN_006f5910();
    } while (!index_search().FUN_006fd0b0(search, &found));
    index_search().FUN_006fd2d0(search);
}

// Another deleting destructor of a kept array: slot 3
struct Deleted {
    virtual void slot_0();
    virtual void slot_1();
    virtual void slot_2();
    virtual Deleted *slot_3(unsigned flags);
};

// All of a map's arrays deleted, and its entries
template <class M>
static __forceinline void delete_all(M *map, Type_006fe590 &name)
{
    typename M::Entry *position = map->first();
    while (position) {
        typename M::Value *value;
        map->next(position, name, value);
        if (value)
            ((Deleted *)value)->slot_3(1);
    }
    map->remove_all();
}

// The fonts kept let go of, as the game ends
extern "C" void FUN_0065da50()
{
    Type_006fe590 name;
    name.init();
    DAT_00752418 = 0;
    delete_all(&DAT_00a3d288, name);
    delete_all(&DAT_00a3d268, name);
    name.release();
}
