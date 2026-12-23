// What the windows look like, read from the game's files: a file with looks
// (0x65c660) names textures and sounds, says which of Windows' fonts are used
// and how the looks' states are cut out of the textures. The fonts are drawn
// by Windows into textures (0x65de70, not here yet).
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

extern "C" HINSTANCE DAT_00a6a104;      // the game's module, for its resources
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
// How big a look and a font are to be, across and down: the file's scale, by
// how the screen's size is to the one the file is for
extern "C" float DAT_00a3d2e0;
extern "C" float DAT_00a3d2dc;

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

__forceinline void add_font(Class_0073c840 *fonts, Type_0065de70 *font)
{
    int last = fonts->field_8;
    if (last >= fonts->field_8)
        fonts->FUN_006696f0(last + 1, -1, 1);
    fonts->field_4[last] = font;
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

// --- the setting ------------------------------------------------------------------------

// The key the first game had its setting in, to keep every file's fonts, is
// opened; nothing is read from it any more and no fonts are kept
extern "C" void FUN_0065cf90()
{
    Type_005f4bf0 key(ResourceText(0x1f37).chars());
}
