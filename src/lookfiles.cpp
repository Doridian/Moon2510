// What the windows look like, read from the game's files: a file with looks
// (read_looks_file) names textures and sounds, says which of Windows' fonts are used
// and how the looks' states are cut out of the textures. The fonts are drawn
// by Windows into textures (GameFont::load, not here yet).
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

// A text of the program's resources, while it's used
class ResourceText : public ByteText {
public:
    inline ResourceText(unsigned id)
    {
        char text[256];
        unsigned length = LoadStringA(g_instance, id, text, 255);
        make(text, length);
    }
    inline ~ResourceText() { release(); }
};

// A string, as its class's constructor and destructor have it
struct LocalText : public ByteText {
    inline LocalText() { init(); }
    inline ~LocalText() { destroy(); }
};

// --- a look -----------------------------------------------------------------------------

extern "C" void call_for_elements(BYTE *elements, unsigned size, int count,
                                  void (*function)(BYTE *element));

// A state as it's made: no pieces
inline LookState *make_state()
{
    LookState *state = (LookState *)allocate_cleared(sizeof(LookState));
    if (state) {
        state->construct();
        state->values.values = 0;
        set_vftable(&state->values, &LookValues::vftable);
        call_for_elements((BYTE *)state->pieces, sizeof(RECT), 9,
                          [](BYTE *piece) { ((ClearedRect *)piece)->clear(); });
        set_vftable(state, &LookState::vftable);
        for (int i = 0; i < 9; i++) {
            state->pieces[i].right = -1;
            state->pieces[i].left = 0;
            state->piece_images[i] = -1;
        }
        return state;
    }
    return 0;
}

// MFC's SetAt: a state under its number
inline void set_state(LookStateTable *map, WORD number, LookState *state)
{
    unsigned count = map->bucket_count;
    unsigned bucket = (number >> 4) % count;
    LookStateTable::Entry *entry = 0;
    if (map->buckets)
        for (entry = map->buckets[bucket]; entry; entry = entry->next)
            if (entry->state == number)
                break;
    if (!entry) {
        if (!map->buckets) {
            map->buckets = (LookStateTable::Entry **)allocate_cleared(
                count * sizeof(LookStateTable::Entry *));
            memset(map->buckets, 0, count * sizeof(LookStateTable::Entry *));
            map->bucket_count = count;
        }
        entry = map->new_entry();
        entry->hash = bucket;
        entry->state = number;
        entry->next = map->buckets[bucket];
        map->buckets[bucket] = entry;
    }
    LookState *old = entry->look;
    entry->look = state;
    if (state)
        ++state->references;
    if (old)
        old->less();
}

int Look::read(Stream *stream)
{
    LookState *held = 0;
    short number;
    stream->read(&look_flags, 4);
    stream->read(&number, 2);
    while (stream->good() && number >= 0) {
        LookState *state = make_state();
        if (held)
            held->release_reference();
        held = state;
        BYTE count;
        stream->read(&count, 1);
        if (count) {
            state->values.values = (int *)allocate_cleared(count * sizeof(int) + sizeof(int));
            stream->read(state->values.values, count * sizeof(int));
            state->values.values[count] = -1;
        }
        for (int i = 0; i < 9; i++) {
            short value;
            stream->read(&value, 2);
            state->piece_images[i] = value;
            stream->read(&value, 2);
            state->pieces[i].left = value;
            stream->read(&value, 2);
            state->pieces[i].top = value;
            stream->read(&value, 2);
            state->pieces[i].right = value;
            stream->read(&value, 2);
            state->pieces[i].bottom = value;
        }
        set_state(&states, number, state);
        stream->read(&number, 2);
    }
    // the size: that of the pieces around the middle; a side that isn't fixed
    // has them below 0
    const RECT *left = &held_piece(0, 3);
    const RECT *right = &held_piece(0, 4);
    width = right->right + left->right - right->left - left->left;
    if (look_flags & 1) {
        const RECT *middle = &held_piece(0, 0);
        width = (int)((middle->right - middle->left + width) * g_screen_scale);
        look_flags |= 4;
    } else
        width = -width;
    const RECT *top = &held_piece(0, 1);
    const RECT *bottom = &held_piece(0, 2);
    height = bottom->bottom - bottom->top - top->top + top->bottom;
    if (look_flags & 2) {
        const RECT *middle = &held_piece(0, 0);
        height = (int)((middle->bottom - middle->top + height) * g_dialog_unit_scale);
        look_flags |= 8;
    } else
        height = -height;
    int good = stream->good();
    if (held)
        held->less();
    return good;
}

// --- a file -----------------------------------------------------------------------------

inline void add_font(GameFontArray *fonts, GameFont *font)
{
    int last = fonts->count;
    if (last >= fonts->count)
        fonts->set_size(last + 1, -1, 1);
    fonts->elements[last] = font;
}

// No sound
static Sound *const g_null_window = 0;

// A look as it's made: no states
inline Look *make_look()
{
    Look *look = (Look *)allocate_cleared(sizeof(Look));
    if (look) {
        set_vftable(&look->states, &LookStateTable::vftable);
        look->states.buckets = 0;
        look->states.bucket_count = 17;
        look->states.count = 0;
        look->states.free_entries = 0;
        look->states.blocks = 0;
        look->states.block_size = 10;
        set_vftable(look, &Look::vftable);
        return look;
    }
    return 0;
}

// A file with looks read: 0 if it's bad or a texture isn't there. A sound
// that isn't is none.
// A font as it's before a file gives it anything: no character drawn yet
static inline GameFont *make_font(GameFont *font)
{
    if (!font)
        return 0;
    font->glyph_bitmap = 0;
    font->next_glyph_x = 0;
    font->next_glyph_y = 0;
    font->device_context = CreateCompatibleDC(0);
    set_vftable(&font->textures, &TextureArray::vftable);
    font->textures.elements = 0;
    font->textures.grow_by = 0;
    font->textures.room = 0;
    font->textures.count = 0;
    memset(font->drawn_glyphs, 0, sizeof font->drawn_glyphs);
    return font;
}

extern "C" GameFont *make_font_of_size(const char *name, int height, int weight, DWORD colour, DWORD shadow)
{
    GameFont *font = make_font((GameFont *)allocate_cleared(sizeof(GameFont)));
    if (!font)
        return 0;
    font->shadow_x = font->shadow_y = 1;
    font->text_colour = colour;
    font->shadow_colour = shadow;
    if (font->make(name, height, weight, 0))
        return font;
    font->let_go();
    return 0;
}

void GameFont::let_go()
{
    textures.destruct_textures();
    deallocate(this);
}

extern "C" int read_looks_file(const char *file)
{
    IndexedFile stream;
    char name[260];
    short width;
    short height;
    BYTE length;
    stream.construct_opened(file, 1);
    // the size of the screen it's for, and its scale
    stream.read(&width, 2);
    stream.read(&height, 2);
    stream.read(&g_screen_scale, 4);
    stream.read(&g_dialog_unit_scale, 4);
    g_screen_scale = (float)(int)interface_width(g_screen_width_float, g_screen_height_float) / width
        * g_screen_scale;
    g_dialog_unit_scale = (float)(int)g_screen_height_float / height * g_dialog_unit_scale;
    stream.read(&length, 1);
    while (length > 0) {
        stream.read(name, length);
        name[length] = 0;
        ByteText path;
        Texture *texture =
            find_texture(resource_name(&path, 0x1606, g_empty_text, name, 0)->chars());
        path.release();
        if (!texture) {
            stream.destruct_called();
            return 0;
        }
        keep_texture(texture);
        int last = g_look_textures.count;
        if (last >= g_look_textures.count)
            g_look_textures.set_size(last + 1, -1, 1);
        hold_texture(g_look_textures.elements[last], texture);
        texture->release_reference();
        stream.read(&length, 1);
    }
    stream.read(&length, 1);
    while (length > 0) {
        stream.read(name, length);
        name[length] = 0;
        ByteText path;
        Sound *sound = load_sound(resource_name(&path, 0x1608, g_empty_text, name, 0)->chars());
        path.release();
        int last = g_look_sounds.count;
        if (sound) {
            if (last >= g_look_sounds.count)
                g_look_sounds.set_size(last + 1, -1, 1);
            Sound *old = g_look_sounds.elements[last];
            g_look_sounds.elements[last] = sound;
            ++sound->references;
            if (old)
                old->release_reference();
            sound->release_reference();
        } else {
            set_size(&g_look_sounds, last + 1, -1, 1, (SoundSlot *)0);
            Sound *none = g_null_window;
            Sound **slot = &g_look_sounds.elements[g_look_sounds.count - 1];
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
            stream.destruct_called();
            return 0;
        }
        if (!font->load(&stream, length)) {
            font->textures.destruct_textures();
            deallocate(font);
            stream.destruct_called();
            return 0;
        }
        add_font(&g_fonts, font);
        stream.read(&length, 1);
    }
    for (;;) {
        stream.read(&length, 1);
        if (!stream.good() || length == 0xff)
            break;
        if (length >= g_look_array.count)
            set_size(&g_look_array, length + 1, -1, 1, (NoSlot *)0);
        g_looks[length] = make_look();
        g_looks[length]->read(&stream);
    }
    int good = stream.good();
    stream.destruct_called();
    return good;
}

// --- the setting ------------------------------------------------------------------------

// The key of an old setting, to keep every file's fonts, is opened; nothing is
// read from it any more and no fonts are kept
extern "C" void open_font_setting_key()
{
    SettingsKey key(ResourceText(0x1f37).chars());
}
