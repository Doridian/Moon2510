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

extern "C" HINSTANCE g_instance;        // the game's module, for its resources
extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
// How big a look and a font are to be, across and down: the file's scale, by
// how the screen's size is to the one the file is for
extern "C" float g_screen_scale;
extern "C" float DAT_00a3d2dc;

// A text of the program's resources, while it's used
class ResourceText : public ByteText {
public:
    __forceinline ResourceText(unsigned id)
    {
        char text[256];
        unsigned length = LoadStringA(g_instance, id, text, 255);
        make(text, length);
    }
    __forceinline ~ResourceText() { release(); }
};

// A string, as its class's constructor and destructor have it
struct LocalText : public ByteText {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { destroy(); }
};

// --- a look -----------------------------------------------------------------------------

extern "C" void __stdcall FUN_00401000(void *elements, unsigned size, int count,
                                       void (Type_005d6b60::*constructor)());

// A state as it's made: no pieces
__forceinline Class_0073c894 *make_state()
{
    Class_0073c894 *state = (Class_0073c894 *)allocate_cleared(sizeof(Class_0073c894));
    if (state) {
        state->construct();
        state->values.field_4 = 0;
        set_vftable(&state->values, &Class_0073c890::vftable);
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
            map->field_4 = (Class_0073c89c::Entry **)allocate_cleared(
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
        ++state->references;
    if (old)
        old->less();
}

int Look::FUN_0065c130(Stream *stream)
{
    Class_0073c894 *held = 0;
    short number;
    stream->read(&field_4, 4);
    stream->read(&number, 2);
    while (stream->good() && number >= 0) {
        Class_0073c894 *state = make_state();
        if (held)
            held->release_reference();
        held = state;
        BYTE count;
        stream->read(&count, 1);
        if (count) {
            state->values.field_4 = (int *)allocate_cleared(count * sizeof(int) + sizeof(int));
            stream->read(state->values.field_4, count * sizeof(int));
            state->values.field_4[count] = -1;
        }
        for (int i = 0; i < 9; i++) {
            short value;
            stream->read(&value, 2);
            state->field_a0[i] = value;
            stream->read(&value, 2);
            state->field_10[i].left = value;
            stream->read(&value, 2);
            state->field_10[i].top = value;
            stream->read(&value, 2);
            state->field_10[i].right = value;
            stream->read(&value, 2);
            state->field_10[i].bottom = value;
        }
        set_state(&states, number, state);
        stream->read(&number, 2);
    }
    // the size: that of the pieces around the middle; a side that isn't fixed
    // has them below 0
    const RECT *left = &held_piece(0, 3);
    const RECT *right = &held_piece(0, 4);
    width = right->right + left->right - right->left - left->left;
    if (field_4 & 1) {
        const RECT *middle = &held_piece(0, 0);
        width = (int)((middle->right - middle->left + width) * g_screen_scale);
        field_4 |= 4;
    } else
        width = -width;
    const RECT *top = &held_piece(0, 1);
    const RECT *bottom = &held_piece(0, 2);
    height = bottom->bottom - bottom->top - top->top + top->bottom;
    if (field_4 & 2) {
        const RECT *middle = &held_piece(0, 0);
        height = (int)((middle->bottom - middle->top + height) * DAT_00a3d2dc);
        field_4 |= 8;
    } else
        height = -height;
    int good = stream->good();
    if (held)
        held->less();
    return good;
}

// --- a file -----------------------------------------------------------------------------

__forceinline void add_font(Class_0073c840 *fonts, GameFont *font)
{
    int last = fonts->count;
    if (last >= fonts->count)
        fonts->FUN_006696f0(last + 1, -1, 1);
    fonts->elements[last] = font;
}

// No sound
static Sound *const DAT_0073c82c = 0;

// A look as it's made: no states
__forceinline Look *make_look()
{
    Look *look = (Look *)allocate_cleared(sizeof(Look));
    if (look) {
        set_vftable(&look->states, &Class_0073c89c::vftable);
        look->states.field_4 = 0;
        look->states.field_8 = 17;
        look->states.field_c = 0;
        look->states.field_10 = 0;
        look->states.field_14 = 0;
        look->states.field_18 = 10;
        set_vftable(look, &Look::vftable);
        return look;
    }
    return 0;
}

// A file with looks read: 0 if it's bad or a texture isn't there. A sound
// that isn't is none.
// A font as it's before a file gives it anything: no character drawn yet
static __forceinline GameFont *make_font(GameFont *font)
{
    if (!font)
        return 0;
    font->field_40 = 0;
    font->field_50 = 0;
    font->field_54 = 0;
    font->field_0 = CreateCompatibleDC(0);
    set_vftable(&font->field_52074, &Class_0073ae40::vftable);
    font->field_52074.elements = 0;
    font->field_52074.grow_by = 0;
    font->field_52074.room = 0;
    font->field_52074.count = 0;
    memset(font->field_50060, 0, sizeof font->field_50060);
    return font;
}

extern "C" int __stdcall FUN_0065c660(const char *file)
{
    IndexedFile stream;
    char name[260];
    short width;
    short height;
    BYTE length;
    stream.FUN_006f5730(file, 1);
    // the size of the screen it's for, and its scale
    stream.read(&width, 2);
    stream.read(&height, 2);
    stream.read(&g_screen_scale, 4);
    stream.read(&DAT_00a3d2dc, 4);
#ifdef PORT
    g_screen_scale = (float)(int)interface_width(DAT_009dcfc8, DAT_009dcfc4) / width * g_screen_scale;
#else
    g_screen_scale = (float)(int)DAT_009dcfc8 / width * g_screen_scale;
#endif
    DAT_00a3d2dc = (float)(int)DAT_009dcfc4 / height * DAT_00a3d2dc;
    stream.read(&length, 1);
    while (length > 0) {
        stream.read(name, length);
        name[length] = 0;
        ByteText path;
        Texture *texture =
            FUN_005ece90(resource_name(&path, 0x1606, g_empty_text, name, 0)->chars());
        path.release();
        if (!texture) {
            stream.FUN_006f5910();
            return 0;
        }
        keep_texture(texture);
        int last = DAT_00a3d330.count;
        if (last >= DAT_00a3d330.count)
            DAT_00a3d330.FUN_0063b300(last + 1, -1, 1);
        hold_texture(DAT_00a3d330.elements[last], texture);
        texture->release_reference();
        stream.read(&length, 1);
    }
    stream.read(&length, 1);
    while (length > 0) {
        stream.read(name, length);
        name[length] = 0;
        ByteText path;
        Sound *sound = FUN_006762a0(resource_name(&path, 0x1608, g_empty_text, name, 0)->chars());
        path.release();
        int last = DAT_00a3d318.count;
        if (sound) {
            if (last >= DAT_00a3d318.count)
                DAT_00a3d318.FUN_00669010(last + 1, -1, 1);
            Sound *old = DAT_00a3d318.elements[last];
            DAT_00a3d318.elements[last] = sound;
            ++sound->field_4;
            if (old)
                old->release_reference();
            sound->release_reference();
        } else {
            set_size(&DAT_00a3d318, last + 1, -1, 1, (SoundSlot *)0);
            Sound *none = DAT_0073c82c;
            Sound **slot = &DAT_00a3d318.elements[DAT_00a3d318.count - 1];
            if (*slot)
                (*slot)->release_reference();
            *slot = none;
        }
        stream.read(&length, 1);
    }
    stream.read(&length, 1);
    while (length != 0xff) {
        GameFont *font = make_font((GameFont *)allocate_cleared(sizeof(GameFont)));
        if (!font) {
            stream.FUN_006f5910();
            return 0;
        }
        if (!font->load(&stream, length)) {
            font->field_52074.LS_0067dcf0();
            deallocate(font);
            stream.FUN_006f5910();
            return 0;
        }
        add_font(&DAT_00a3d300, font);
        stream.read(&length, 1);
    }
    for (;;) {
        stream.read(&length, 1);
        if (!stream.good() || length == 0xff)
            break;
        if (length >= DAT_00a3d2e8.count)
            set_size(&DAT_00a3d2e8, length + 1, -1, 1, (NoSlot *)0);
        g_looks[length] = make_look();
        g_looks[length]->FUN_0065c130(&stream);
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
