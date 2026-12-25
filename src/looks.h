// The windows' looks (Look, src/window.h), the fonts, sounds and
// textures they name, and what a window is drawn as: its images
// (WindowLook), each a list of rectangles (ScreenPicture).
#ifndef E2150_LOOKS_H
#define E2150_LOOKS_H

#include <string.h>
#include "sound.h"
#include "collection.h"
#include "building.h"
#include "widgets.h"

// The room for a rectangle's 0x34 bytes, given back to where 0x461250 has it
// from
extern "C" void __stdcall FUN_00461390(void *block);

// A rectangle of a texture on the screen (0x5c bytes; vtable 0x73c8ac, one
// slot). Its moments are ticks (g_frame_count).
class ScreenPicture {
public:
    virtual ScreenPicture *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    ScreenPicture *construct(const RECT *place);        // the constructor, with nothing in it,
    ScreenPicture *construct_like(const ScreenPicture *other);  // of another's place and texture,
    ScreenPicture *construct_coloured(const ScreenPicture *other, DWORD color);  // and in this colour
    // Its texture's part, the texture and which of its images; blinks: how
    // many moments it's shown, and as many not, from shown to hidden; from:
    // the moment it's first drawn
    int make_picture(const float *part, Texture *texture, WORD image, DWORD color,
                     WORD blinks, int filtered, int by_alpha, WORD shown, WORD hidden, DWORD from);

    void draw(int how);                 // drawn; bits 1 and 2: g_test_depth's test and the depth
    // Drawn in a window that scrolls, this much further down: 0 before its moment
    int draw_scrolled(int down, int how);

    __forceinline void init();
    __forceinline void let_go();
    __forceinline void whole();
    __forceinline void start();
    __forceinline void blink(DWORD now);
    __forceinline void step(DWORD now, int always_back);

    Texture *texture;                   // the texture, or 0
    RECT screen_rect;                   // where it is on the screen
    float texture_part[4];              // the texture's part: left, right, top, bottom
    float cut_top;                      // what's cut off that at the top
    float cut_bottom;                   // and at the bottom
    DWORD colour;                       // its colour
    BYTE unknown_34[0x38 - 0x34];
    WORD picture_flags;                 // bits; 0 to 12: which of the texture's images, 13: blended
                                        // by its alpha, 14: not drawn, 15: the nearest filter, not
                                        // the linear one
    WORD blink_period;                  // blinking: every how many moments it starts again; or 0
    WORD shown_from;                    // the moment of those it's shown from
    WORD hidden_from;                   // and the one it's hidden from
    DWORD first_moment;                 // the moment it's first drawn
    DWORD animation;                    // its texture's images one after the other; bits 0 to 15:
                                        // how many moments each, 16 to 27: which, 28: at all,
                                        // 29 and 30: which way after the last
    DWORD animation_start;              // the moment they began
    BYTE animation_step;                // the step to the next
    BYTE unknown_4d[0x50 - 0x4d];
    Sound *sound;                       // played once it's drawn, or 0
    int drawn_top;                      // its top and its bottom, as they're drawn in a window
    int drawn_bottom;                   // that scrolls
};

__forceinline ScreenPicture *new_rectangle(const RECT *place)
{
    ScreenPicture *made = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
    return made ? made->construct(place) : 0;
}

// A window's image's rectangles
class ScreenPictureArray : public OwnedArray<ScreenPicture> {
public:
    virtual ScreenPictureArray *deleting_destructor(unsigned flags);  // the deleting destructor

    void set_size(int size, int grow, int release);         // MFC's SetSize

    static const Vftable vftable;
};

// The looks: their array (g_looks its elements)
class LookArray : public OwnedArray<Look> {
public:
    virtual LookArray *FUN_006692c0(unsigned flags);       // the deleting destructor

    void set_size(int size, int grow, int release);         // MFC's SetSize, ScreenPictureArray's too

    static const Vftable vftable;
};

// The fonts'
class GameFontArray : public OwnedArray<GameFont> {
public:
    virtual GameFontArray *deleting_destructor(unsigned flags);   // the deleting destructor

    void set_size(int size, int grow, int release);         // MFC's SetSize

    static const Vftable vftable;
};

// The sounds'
class SoundArray : public OwnedArray<Sound> {
public:
    virtual SoundArray *deleting_destructor(unsigned flags);      // the deleting destructor

    void set_size(int size, int grow, int release);         // MFC's SetSize

    static const Vftable vftable;
};

// The lines of a text, as they're laid out (src/text.cpp)
class TextLineArray {
public:
    struct Line {
        int width;                      // its width
        int first_character;            // its first character's place in the text
        int character_count;            // how many, with the one it's broken at
        int height;                     // its height
    };

    TextLineArray *FUN_006696b0(unsigned flags);
    void set_size(int size, int grow, int release);         // MFC's SetSize, MoneyTransferArray's

    static const Vftable vftable;

    BYTE unknown_00[4];                 // its vtable
    Line *elements;                     // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What the game reads once and keeps for each file with fonts, by its name
// (0x65d500): an array of its fonts, and one of their textures. MFC's CMap
// by a text
template <class T, class V>
class NameMap {
public:
    typedef V Value;
    struct Entry {
        Entry *next;                    // the next in its bucket, or free
        unsigned bucket;                // the bucket's number
        ByteText name;                  // the name
        V *value;
    };

    // MFC's GetStartPosition and GetNextAssoc: -1 stands for the first entry
    __forceinline Entry *first() const { return count == 0 ? 0 : (Entry *)-1; }
    __forceinline void next(Entry *&position, ByteText &name, V *&value) const
    {
        Entry *entry = position;
        if (entry == (Entry *)-1)
            for (unsigned i = 0; i < bucket_count; i++)
                if ((entry = buckets[i]) != 0)
                    break;
        Entry *after;
        if ((after = entry->field_0) == 0)
            for (unsigned i = entry->field_4 + 1; i < bucket_count; i++)
                if ((after = buckets[i]) != 0)
                    break;
        position = after;
        name.ref(&entry->field_8);
        value = entry->field_c;
    }

    // MFC's Lookup: what's under a name, or 0
    __forceinline V *lookup(const char *name) const
    {
        Entry *found = entry(name, hash_ignoring_case(name) % bucket_count);
        return found ? found->field_c : 0;
    }
    // MFC's GetAssocAt, the bucket known
    __forceinline Entry *entry(const char *name, unsigned bucket) const
    {
        if (!buckets)
            return 0;
        for (Entry *entry = buckets[bucket]; entry; entry = entry->next)
            if (is_same_text(&entry->name, &name))
                return entry;
        return 0;
    }
    // MFC's NewAssoc
    __forceinline Entry *make_entry()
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
        construct_strings(&entry->name, 1);
        entry->value = 0;
        return entry;
    }
    // MFC's operator []: what's under a name, made with nothing if it isn't
    // there
    __forceinline V *&at(const char *name)
    {
        unsigned bucket = hash_ignoring_case(name) % bucket_count;
        Entry *found = entry(name, bucket);
        if (!found) {
            if (!buckets) {
                unsigned count = bucket_count;
                buckets = (Entry **)allocate_cleared(count * sizeof(Entry *));
                memset(buckets, 0, count * sizeof(Entry *));
                bucket_count = count;
            }
            found = ((T *)this)->new_entry();
            found->bucket = bucket;
            found->name.assign(name);
            found->next = buckets[bucket];
            buckets[bucket] = found;
        }
        return found->value;
    }

    // MFC's RemoveAll
    __forceinline void remove_all()
    {
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (Entry *entry = buckets[i]; entry; entry = entry->next)
                    destruct_strings(&entry->name, 1);
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
    }

    BYTE unknown_0[4];                  // its vtable
    Entry **buckets;                    // the buckets, or 0
    unsigned bucket_count;              // how many: 17
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // how many a block has: 10
};

class GameFontMap : public NameMap<GameFontMap, GameFontArray> {
public:
    Entry *new_entry_called();          // a new entry, of no bucket yet (MFC's NewAssoc)
    __forceinline Entry *new_entry() { return new_entry_called(); }

    static const Vftable vftable;
};

// The numbers of a line's characters in their array
class __declspec(novtable) LineCharacters {
public:
    __forceinline LineCharacters()
    {
        set_vftable(this, &NumberArrayBase::vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }

    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual LineCharacters *deleting_destructor(unsigned flags);  // the deleting destructor

    void FUN_00496090(int size, int grow, int release);     // WordArray's

    int *elements;                      // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Those of each line, for a text that scrolls
class __declspec(novtable) LineCharactersArray {
public:
    __forceinline LineCharactersArray()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }

    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual LineCharactersArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef LineCharacters Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    LineCharacters *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What a window is drawn as in one state (0x98 bytes; vtable 0x73c8bc, one
// slot)
class WindowLook : public Counted {
public:
    WindowLook *construct();            // the constructor
    WindowLook *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void destruct();                    // the destructor

    __forceinline void give_up()
    {
        if (--references == 0 && this)
            deleting_destructor(1);
    }

    static const Vftable vftable;

    DWORD state;                        // the state, in its low half
    ScreenPictureArray pieces;          // the look's pieces
    DWORD text_flags;                   // the text's flags, as src/text.cpp takes them
    WideText text;                      // the text
    int text_top;                       // its top
    WordArray line_lengths;             // its lines: for each how many characters are drawn before
                                        // its end and how many there are, 10 bits each, and bit 31
                                        // for none
    int caret_and_selection;            // what the window's slot 13 gave
    ScreenPictureArray selection_pictures;  // what's selected of it
    ScreenPicture *caret;               // the caret, or 0
    LineCharactersArray glyphs;         // its lines' characters
    ScreenPictureArray characters;      // its characters
    TextureArray mark_textures;         // the textures its marks name
};

// An image put in a window's array, the one there let go of
static __forceinline void assign_window(WindowLook *&slot, WindowLook *image)
{
    WindowLook *old = slot;
    slot = image;
    if (image)
        ++image->references;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
}

// The windows shown, the last the topmost, and the one with the keys: held,
// or 0
class ShownWindowArray : public WindowArray<Window> {
public:
    virtual ShownWindowArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

extern "C" ShownWindowArray g_shown_windows;
extern "C" Window *g_focus_window;
extern "C" int g_focus_has_mouse;       // whether that one has the mouse too
extern "C" void __stdcall remove_shown_window(Window *window);      // one taken from them

// All of these at once, by the names of their elements in src/window.h
extern "C" LookArray g_look_array;          // the looks
extern "C" GameFontArray g_fonts;           // the fonts
extern "C" SoundArray g_look_sounds;        // the sounds
extern "C" TextureArray g_look_textures;    // the looks' textures

// An array's destructor, inline
template <class A>
__forceinline void destroy_array(A *array)
{
    set_vftable(array, &A::vftable);
    if (array->elements) {
        destroy_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

// A state's piece, its texture and the image of it, or 0 and -1
__forceinline const RECT *state_piece(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(state, found);
    const RECT *piece = &found.held->pieces[index];
    found.let_go();
    return piece;
}

__forceinline Texture *state_texture(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(state, found);
    int image = found.held->piece_images[index];
    if (image < 0) {
        found.let_go();
        return 0;
    }
    Texture *texture = g_look_textures.elements[image & 0xff];
    found.let_go();
    return texture;
}

__forceinline int state_image(Look *look, WORD state, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(state, found);
    int image = found.held->piece_images[index];
    if (image < 0) {
        found.let_go();
        return -1;
    }
    int number = image >> 8;
    found.let_go();
    return number;
}

#endif
