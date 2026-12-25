// The game's windows: counted objects of one root, Window, whose
// references are at +4 (Counted, src/counted.h). Two families derive
// from it: the controls (Control: buttons, texts, bars, lists, tabs;
// src/widgets.h) and the windows that hold them (Dialog: the panels,
// src/pages.h, the dialogs, src/dialog.h, and the tabs' pages). A window's
// slot 34 gives its kind, by number. The slots are written by tools/vtable.py; only what
// our code reads is a field.
#ifndef E2150_WINDOW_H
#define E2150_WINDOW_H

#include <windows.h>
#include "sound.h"
#include "counted.h"
#include "string.h"

class CActive;
class Building;
class MapObject;
class Texture;                      // a texture, src/mesh.h
class Control;
struct ShownPart;                 // src/widgets.h
struct ImageParts;
class ProductionPanel;              // src/pages.h

// The vtable stored as a constructor of the compiler's does it: kept in its
// place among the stores around it
__forceinline void keep_vftable(void *object, const Vftable *table)
{
    *(const Vftable *volatile *)object = table;
}

// How a window or a control looks (0x2c bytes; vtable 0x73c898), read by
// Look::read from the file 0x667dc0 names, 0x65c660 making them: its size and
// its states, each by a number
class LookValues {
public:
    int first_called();                 // the first, or -1 without any
    __forceinline int first()
    {
        return values ? *values : -1;
    }
    // The values kept for a kind, or 0
    const int *of_kind(int kind);
    LookValues *FUN_0065bfa0(unsigned flags);       // slot 0: the deleting destructor

    static const Vftable vftable;

    BYTE unknown_00[4];                 // its vtable
    int *values;                        // the first; then each kind's: the kind in the high
                                        // half and how many in the low, and the values
};

// A state (0xc4 bytes; vtable 0x73c894)
class LookState : public Counted {
public:
    LookState *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    static const Vftable vftable;

    LookValues values;                  // the first value: the font's index in g_font_list;
                                        // the second: the sound's in g_look_sound_elements. Kind 2's: the
                                        // looks of its parts, by their index in g_looks
    RECT pieces[9];                     // its pieces in their images: the middle, the top, the
                                        // bottom, the left, the right, ...
    int piece_images[9];                // their images, or -1
};

__forceinline void HeldReference::let_go()
{
    if (held && --held->references == 0)
        held->deleting_destructor(1);
}

// The states by their number: an MFC CMap (vtable 0x73c89c)
class LookStateTable {
public:
    struct Entry {
        Entry *next;                    // the next
        unsigned hash;                  // its hash
        WORD state;                     // the state's number
        LookState *look;
    };

    int find_state(WORD state, LookState **out);            // looked up, held in out: 0 if it's not
                                        // there
    LookStateTable *FUN_00669200(unsigned flags);   // slot 3: the deleting destructor
    LookStateTable *construct(int block);       // the constructor: its entries come this many at
                                        // a time
    Entry *new_entry();                 // a new entry, of no bucket yet (MFC's NewAssoc)

    static const Vftable vftable;

    // One looked up, inline: the entry, or 0
    __forceinline Entry *entry(WORD state)
    {
        if (!buckets)
            return 0;
        for (Entry *entry = buckets[(state >> 4) % bucket_count]; entry; entry = entry->next)
            if (entry->state == state)
                return entry;
        return 0;
    }

    __forceinline int find(WORD state, HeldReference &out)
    {
        Entry *found = entry(state);
        if (!found)
            return 0;
        out.held = found->look;
        if (out.held)
            ++out.held->references;
        return 1;
    }

    BYTE unknown_00[4];                 // its vtable
    Entry **buckets;                    // the hash table
    unsigned bucket_count;              // its size: 17
    int count;                          // how many
    Entry *free_entries;                // the free entries
    struct BlockLink *blocks;           // the blocks they're in (src/collection.h)
    int block_size;                     // the entries a block has
};

class Look {
public:
    // Read from a file with looks: 0 if it's bad
    int read(class Stream *stream);

    // A piece of a state's, and what it says of a kind
    __forceinline const RECT &piece(WORD state, int index)
    {
        HeldReference found;
        found.held = 0;
        states.find_state(state, &found.held);
        const RECT &piece = found.held->pieces[index];
        found.let_go_called();
        return piece;
    }
    // The same with the look-up inline
    __forceinline const RECT &held_piece(WORD state, int index)
    {
        HeldReference found;
        found.held = 0;
        states.find(state, found);
        const RECT &piece = found.held->pieces[index];
        found.let_go_called();
        return piece;
    }
    __forceinline const RECT &found_piece_freed(WORD state, int index)  // let go by a call
    {
        HeldReference found;
        found.held = 0;
        states.find(state, found);
        const RECT &piece = found.held->pieces[index];
        if (found.held)
            found.held->release_reference();
        return piece;
    }
    // What a state says of a kind
    __forceinline const int *values(WORD state, int kind)
    {
        HeldReference found;
        found.held = 0;
        states.find(state, found);
        const int *values = found.held ? found.held->values.of_kind(kind) : 0;
        found.let_go();
        return values;
    }
    __forceinline const int *called_values(WORD state, int kind)
    {
        HeldReference found;
        found.held = 0;
        states.find_state(state, &found.held);
        const int *values = found.held ? found.held->values.of_kind(kind) : 0;
        found.let_go_called();
        return values;
    }
    // Both with the state looked up by a call and let go by another
    __forceinline const RECT &freed_piece(WORD state, int index)
    {
        HeldReference found;
        found.held = 0;
        states.find_state(state, &found.held);
        const RECT &piece = found.held->pieces[index];
        if (found.held)
            found.held->release_reference();
        return piece;
    }
    __forceinline const int *freed_values(WORD state, int kind)
    {
        HeldReference found;
        found.held = 0;
        states.find_state(state, &found.held);
        const int *values = found.held ? found.held->values.of_kind(kind) : 0;
        if (found.held)
            found.held->release_reference();
        return values;
    }
    // The state looked up inline and let go by a call
    __forceinline const int *found_values_freed(WORD state, int kind)
    {
        HeldReference found;
        found.held = 0;
        states.find(state, found);
        const int *values = found.held ? found.held->values.of_kind(kind) : 0;
        if (found.held)
            found.held->release_reference();
        return values;
    }
    struct GameFont *font(HeldReference &found);
    struct GameFont *font_called(HeldReference &found);
    struct GameFont *called_font(WORD state);
    struct GameFont *called_font_first(WORD state);
    struct GameFont *called_font_freed(WORD state);
    struct GameFont *state_font(WORD state);           // the font of a state, or 0
    struct GameFont *found_font(WORD state);           // the same inline, with the look-up; its
    struct GameFont *found_font_called(WORD state);         // the look-up by a call
    struct GameFont *found_font_first(WORD state);          // first value by a call; the state
    struct GameFont *found_font_freed(WORD state);          // let go by one; and inline
    struct GameFont *found_font_let_go(WORD state);
    __forceinline const int *held_values(WORD state, int kind)
    {
        HeldReference found;
        found.held = 0;
        states.find(state, found);
        const int *values = found.held ? found.held->values.of_kind(kind) : 0;
        found.let_go_called();
        return values;
    }

    __forceinline void play(WORD state);
    __forceinline void play_called(WORD state);
    __forceinline void play_let_go(WORD state);
    const int *state_values(WORD state, int kind);      // values(), out of line
    const struct LSType_0063bbe0 *state_piece_rect(WORD state, int index);  // piece(), out of line
    Sound *state_sound(WORD state);      // the sound of a state, or 0

    virtual Look *deleting_destructor(unsigned flags);      // the deleting destructor

    static const Vftable vftable;

    // One of a state's pieces, its texture (0 without) and its image's number in
    // that, or -1 (src/looks.cpp)
    class Texture *state_texture(WORD state, int index);
    int state_image(WORD state, int index);

    DWORD look_flags;                   // bits; 1 and 2: its width and height are the pieces' whole
                                        // ones, scaled as the screen is (4 and 8 once they are)
    int width;                          // its width, or 0 for any: without the bit its sides',
                                        // below 0
    int height;                         // and its height, the same with its top and bottom
    LookStateTable states;              // its states
};

// The looks, by their number (0x65c660): 4 the dialogs' units, 6 a list's,
// 8 the tabs', 10 and 13 a scroll bar's, upright and across, 15 a slider's,
// 17 a progress bar's, 19 a tip's, 21 a window's in another
extern "C" Look **g_looks;

// The sounds, by their number
extern "C" Sound **g_look_sound_elements;
extern "C" int __stdcall play_sound(Sound *sound);      // played

// The images a window is drawn as (0x70 bytes; constructor 0x65ee00)
class WindowLook;

class Window;

// An element of theirs as it's made: 0
struct WindowSlot {
    WindowSlot() : window(0) {}

    Window *window;
};

// The windows' arrays (0x14 bytes): MFC's CArray with counted pointers for
// elements, the same code for all but the vtable, whose first three slots
// they share
template <class T>
class WindowArray {
public:
    virtual unsigned class_bits();
    virtual void read();
    virtual void write();

    typedef T Element;

    // An element, 0 past the end or before the start
    __forceinline T *get(int index)
    {
        return index < count ? elements[index] : 0;
    }
    __forceinline int size() const { return count; }
    __forceinline T *at(int index) const { return elements[index]; }

    // MFC's RemoveAt with a count of one, inline; the first with the
    // elements' destructor called
    __forceinline void remove_at_called(int index)
    {
        int move = count - (index + 1);
        HeldReference *gone = (HeldReference *)&elements[index];
        for (int count = 1; count; count--, gone++)
            gone->let_go_called();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        T **gone = &elements[index];
        for (int count = 1; count; count--, gone++)
            if (*gone)
                (*gone)->give_up();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }

    // The same with the element's deleting destructor
    __forceinline void remove_at_deleting(int index)
    {
        int move = count - (index + 1);
        destroy_elements((HeldReference *)&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    __forceinline void remove_at_freed(int index)       // the same with them let go by a call
    {
        int move = count - (index + 1);
        free_elements(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    static __forceinline void free_elements(T **elements, int count)
    {
        for (; count; count--, elements++)
            if (*elements)
                (*elements)->release_reference();
    }
    static __forceinline void destroy_elements(HeldReference *elements, int count)
    {
        for (; count; count--, elements++)
            elements->deleting_destructor(0);
    }
    static __forceinline void make_elements(WindowSlot *elements, int count)
    {
        memset((void *)elements, 0, count * sizeof *elements);
        for (; count; count--, elements++)
            ::new ((void *)elements) WindowSlot;
    }

    // MFC's Add, inline; the second with the one that was there let go by a
    // call
    __forceinline void add(T *element)
    {
        int index = count;
        set_size_called(index + 1, -1, 1);
        assign_window(elements[index], element);
    }
    __forceinline void add_called(T *element)
    {
        int index = count;
        set_size_called(index + 1, -1, 1);
        assign_window_called(elements[index], element);
    }

    // MFC's InsertAt, inline
    __forceinline void insert_at(int index, T *element, int count)
    {
        if (index >= this->count) {
            set_size_called(index + count, -1, 1);
        } else {
            int size = this->count;
            set_size_called(size + count, -1, 1);
            destroy_elements((HeldReference *)&elements[size], count);
            move_bytes(&elements[index + count], &elements[index], (size - index) * sizeof *elements);
            make_elements((WindowSlot *)&elements[index], count);
        }
        for (; count; count--)
            assign_window(elements[index++], element);
    }

    // The same with a count of one and the elements let go of inline
    static __forceinline void let_go_elements(T **elements, int count)
    {
        for (; count; count--, elements++)
            if (*elements)
                (*elements)->give_up();
    }
    __forceinline void set_size(int size, int step = -1) { set_size_called(size, step, 1); }
    __forceinline void insert_at_inline(int index, T *element, int count = 1)
    {
        if (index >= this->count) {
            set_size(index + count);
        } else {
            int size = this->count;
            set_size(this->count + count);
            let_go_elements(&elements[size], count);
            move_bytes(&elements[index + count], &elements[index], (size - index) * sizeof *elements);
            make_elements((WindowSlot *)&elements[index], count);
        }
        for (; count; count--)
            assign_window(elements[index++], element);
    }

    void set_size_called(int size, int step, int free);  // MFC's SetSize; step: -1 for the one it has

    T **elements;                       // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A window's images (vtable 0x73c954)
class WindowLookArray : public WindowArray<WindowLook> {
public:
    virtual WindowLookArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// A window's children
class WindowArrayInUse : public WindowArray<Window> {
public:
    virtual WindowArrayInUse *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// A place that tells its width and its height
struct LSType_0063bbe0 : public RECT {
    int LS_0063bbe0() const;
    int LS_0063bbf0() const;
};

// A place, which its constructor clears
struct ClearedRect : public RECT {
    void clear();                       // cleared
};

// The root (0x34 bytes; constructor 0x65efc0). Its slot 0 is
// Counted's, the deleting destructor. A window is told of the mouse
// and the keys by slots; x and y are on the screen, in pixels.
class Window : public Counted {
public:
    virtual int open_window(const RECT *rect, Look *look);              // placed: 0 if the look
                                        // doesn't fit
    virtual int close_window();         // closed
    virtual int is_window_open();       // whether it's open: a window's bit 15 at +0x48
                                        // (Dialog::own_is_window_open)
    virtual void update();              // its images made again, after a change
    virtual void draw_window(int a);    // drawn, and its children
    virtual Window *parent();                   // the window it's in, or 0
    virtual Window *child_window(int index);            // a child of its, or 0 after the last
    virtual int layer();
    virtual int FUN_0049bd90_s9();
    virtual int state();                // its state, a number of its look's, or -1 when it's hidden
    virtual const WCHAR *shown_text();           // its text, or 0
    virtual unsigned text_flags();          // how its text is drawn: bits
    virtual unsigned caret_and_selection();  // the caret and what's selected
    virtual int contains(int x, int y);         // whether a point is on it
    virtual Window *window_at(int x, int y);                // it or its child at a point, or 0
    virtual int make_frame_images(WindowLook *made, const WindowLook *of);       // its
                                        // frame's images made, or another's taken
    virtual int make_text_images(WindowLook *made, const WindowLook *of);        // its
                                        // text's
    virtual int LS_00404440();
    virtual int has_scrolling_text();   // whether its text scrolls (text_scrolls)
    virtual int mouse_moved(int x, int y, int keys);        // the mouse moved
    virtual int wheel_turned(int x, int y, int turned, int keys);   // its wheel turned
    virtual int left_pressed(int x, int y, int keys);       // its left button pressed
    virtual int left_released(int x, int y, int keys);      // and released
    virtual int right_pressed(int x, int y, int keys);      // the right one pressed
    virtual int right_released(int x, int y, int keys);     // and released
    virtual int middle_pressed(int x, int y, int keys);     // the middle one pressed
    virtual int middle_released(int x, int y, int keys);    // and released
    virtual int pressed_anywhere(int x, int y, int keys);   // a press anywhere, while it has the
                                        // focus (its message is 0x210)
    virtual int double_clicked(int x, int y, int keys);     // a double click
    virtual int right_pressed_anywhere(int x, int y, int keys);  // the right one pressed anywhere (0x211)
    virtual int right_double_clicked(int x, int y, int keys);  // and its double click
    virtual int middle_pressed_anywhere(int x, int y, int keys);  // the middle one's (0x212)
    virtual int middle_double_clicked(int x, int y, int keys);  // and its double click
    virtual int key_pressed(int key, int b);        // a key pressed
    virtual int key_released(int key, int b);       // and released
    virtual int was_moved(int x, int y);            // moved by this much
    virtual int set_focus(int focus);               // the focus given to it or taken
    virtual int frame_passed(DWORD ticks);          // every frame
    virtual Window *focus_child(int *captured);                 // the child with the focus, and
                                        // whether it keeps the mouse
    virtual void set_focus_child(Window *child, int capture);       // it set
    virtual RECT inner_place();         // its place without its borders
    virtual void place_inside_frame(RECT *rect);  // the same
    virtual int FUN_0049bd90_s32();

    Window *construct();                // the constructor
    void destruct();                    // the destructor
    Window *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void get_inner_size(RECT *rect);    // slot 31's, from 0, 0

    static const Vftable vftable;

    int character_at(int x, int y);     // the character of its text at a point, or -1
    void FUN_0062eb90(int how);         // its images' rectangles drawn (0x65dcc0's how)
    // One rectangle, or as many as it takes, added to an image's: a part of a
    // texture's image by its number (src/windowstack.cpp)
    int add_piece(class ScreenPictureArray *out, const RECT *rect, const RECT *piece,
                  class Texture *texture, int number, BYTE flags);
    void add_state_piece(ScreenPictureArray *out, const RECT *rect, WORD state, int index);
    void add_piece_down(ScreenPictureArray *out, const RECT *rect, const RECT *piece,
                        Texture *texture, int number, int first, int last, BYTE flags);
    void add_piece_across(ScreenPictureArray *out, const RECT *rect, const RECT *piece,
                          Texture *texture, int number, int first, int last, BYTE flags);
    int move_by(int x, int y);          // it and its children moved by this much
    Window *outermost_called();         // the outermost window it's in
    int place_bare(const RECT *place); // put there, without a look or images
    void draw_images(int how);          // its image drawn (0x66ee90's how)
    void draw_children(int how);        // its children, not by bit 1 of it
    void find_shown_lines();            // the lines that show found (first_shown_line, end_shown_line), the
                                        // first and the last cut to its place
    class ScreenPicture *character_after(int line, int index);  // the character after this one, or 0
    int scroll_down_to(ScreenPicture *character);   // scrolled up to it if it's below: whether it
                                        // still is
    int make_caret_and_selection(WindowLook *made, const WindowLook *of);  // the caret and what's
                                        // selected (src/windowimages.cpp)
    // One line of its text put into an image (src/textlayout.cpp)
    int lay_out_text(WindowLook *image, const WCHAR *text, unsigned flags, int left, int *top,
                     const RECT *place, struct GameFont **own, struct GameFont *first,
                     DWORD first_color, int *numbers, DWORD *color, WORD *blinks, DWORD *shown,
                     int *unused, class TextTabArray *tabs, class ParagraphLayout *paragraph,
                     int *moment, DWORD *delay, Sound **sound);
    void scroll_past_end();             // its text scrolled so that its last line ends at its top,
    void scroll_before_start();         // its first starts at its bottom
    void advance_scrolling(DWORD now, int from);  // or on, as long as it does
    // Its images made of a texture's (ImageControl)
    int set_tiled_image(Texture *texture, const ShownPart *part, const ImageParts *parts,
                        int a, int b);

    __forceinline RECT rect() const { return screen_place; }
    __forceinline int holds(int x, int y) const
    {
        POINT point = { x, y };
        return PtInRect(&screen_place, point);
    }

    // The same, one step of it inline
    __forceinline class Dialog *outermost()
    {
        return (class Dialog *)(parent() ? parent()->outermost_called() : this);
    }

    // Placed as a look's size has it, and drawn (the call of the root's own
    // function, for a class known to have it)
    __forceinline int place(RECT &rect, Look *look, unsigned char where);

    // A reference given up, as CountedObject's is
    __forceinline void give_up()
    {
        if (--references == 0 && this)
            deleting_destructor(1);
    }

    WindowLookArray images;             // its images, at most 4 kept
    Look *look;                         // its look, or 0
    RECT screen_place;                  // where it is on the screen
    DWORD window_flags;                 // bits; 0: placed, 6: with a look, 7: hidden; -1: not made
    int text_scrolls;                 // 1: its text scrolls, and only the lines that show are
    int lines_changed;                // drawn (draw_images)
    int scrolling_state;
    int first_shown_line;             // the first line drawn, and the one after the last; -1 at
    int end_shown_line;               // first
    int text_scroll;                  // how far its text has scrolled (scroll_past_end, scroll_before_start)
    int scroll_start;                   // from where it starts to (0x67db50): 0 and 1 the window's
                                        // top, 2 and 3 its bottom; even ones out of its sight
    DWORD scroll_start_moment;          // the moment it did
    void (__stdcall *scroll_step)(int ticks, int *scrolled);  // what moves it
};

// A slot set to another window, which it holds
template <class T>
static __forceinline void assign_window(T *&slot, Window *window)
{
    T *old = slot;
    slot = (T *)window;
    if (window)
        ++window->references;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
}

template <class T>
static __forceinline void assign_window_called(T *&slot, T *window)
{
    T *old = slot;
    slot = window;
    if (window)
        ++window->references;
    if (old)
        old->release_reference();
}

// A window's reference given up by a call, and another taken over
template <class T>
static __forceinline void take_called(T *&slot, T *window)
{
    if (slot)
        slot->release_reference();
    slot = window;
}

// The window in a slot
template <class T>
static __forceinline T *window_in(T *const &slot)
{
    return slot;
}

// A window held by a local while it's called
struct HeldWindow {
    __forceinline HeldWindow() : window(0) {}
    __forceinline HeldWindow(Window *window) : window(window)
    {
        if (window)
            ++window->references;
    }
    __forceinline void set(Window *window)
    {
        assign_window(this->window, window);
    }
    __forceinline int is(const Window *window) const { return this->window == window; }
    __forceinline ~HeldWindow()
    {
        if (window && --window->references == 0)
            window->deleting_destructor(1);
    }

    Window *window;
};

// What a window has for the texts written with an input method (0x24 bytes;
// constructor 0x66bea0): its place on the screen, its candidates
class InputMethodText {
public:
    virtual InputMethodText *deleting_destructor(unsigned flags);   // the deleting destructor
    __forceinline void give_up()
    {
        if (--references == 0 && this)
            deleting_destructor(1);
    }

    Window *set_control(Window *control);                   // the control to write in: the
                                        // one before, or 0
    int give_up_control();              // given up: the control it was for
    int choose_candidate(class ListControl *list, int entry);   // a candidate chosen, if this is
                                        // their list
    int place_beside_caret();           // put beside the caret
    int tell_key(int key, BYTE keys);       // a key pressed, told again if the method has no use
                                        // for it: 0 if no method is open

    int references;                     // the references to it
    class ListControl *candidates;      // the candidates' list
    Window *composition_line;
    class Dialog *window;               // the window
    Window *control;                    // the control written in, or 0
    Window *previous_control;           // and the one before
    int last_key;
    BYTE last_keys;
    BYTE unknown_21[3];
};
extern "C" int g_input_method_open;     // an input method is open
extern "C" InputMethodText *g_input_method_text;  // the one that has the control with the focus
__forceinline InputMethodText *open_method() { return g_input_method_open ? g_input_method_text : 0; }
extern "C" WCHAR *__stdcall character_buffer(int length);  // room for so many characters, the one buffer
extern "C" InputMethodText *__stdcall make_input_method_text(class Dialog *window);  // made for one
extern "C" Window *__stdcall tell_focus_control(Window *control);           // the control with
                                        // the focus told: the one before

// A dialog's units (Control::make) to pixels: the screen's height and width
// against those they're laid out for
extern "C" float g_dialog_unit_scale;
extern "C" float g_screen_scale;
extern "C" float g_screen_height_float;  // the screen's height and width themselves
extern "C" float g_screen_width_float;
// A reference held over a call, let go at the end of its block: taken from a
// slot in memory (copy) or from a value a call returned (set)
struct HeldSlot {
    __forceinline HeldSlot() : window(0) {}
    __forceinline HeldSlot(Window *window) : window(window)
    {
        if (this->window)
            this->window->more();
    }
    __forceinline void copy(Window *const &window)
    {
        Window *old = this->window;
        this->window = window;
        if (this->window)
            this->window->more();
        if (old)
            old->less();
    }
    __forceinline void set(Window *window)
    {
        Window *old = this->window;
        this->window = window;
        if (this->window)
            this->window->more();
        if (old)
            old->less();
    }
    __forceinline ~HeldSlot()
    {
        if (window)
            window->less();
    }

    Window *window;
};

__forceinline void to_pixels(RECT &rect)
{
    rect.left = (int)(rect.left * g_screen_scale);
    rect.top = (int)(rect.top * g_dialog_unit_scale);
    rect.right = (int)(rect.right * g_screen_scale);
    rect.bottom = (int)(rect.bottom * g_dialog_unit_scale);
}

// A place cut to a look's size: where in it, by the bits (1 the top, 2 the
// bottom, 4 the left, 8 the right, else the middle); 1 if it's the same
extern "C" int __stdcall cut_to_look_size(RECT *rect, Look *look, unsigned where);

__forceinline int Window::place(RECT &rect, Look *look, unsigned char where)
{
    cut_to_look_size(&rect, look, where);
    if (!Window::open_window(&rect, look))
        return 0;
    update();
    return 1;
}

// A window with children (0x90 bytes; constructors 0x626d60, construct_from_resource,
// construct_made): the dialogs and the panels
class Dialog : public Window {
public:
    virtual int press_key_control(int id);  // a control pressed by its key, the letter after its
                                        // text's '&' (TabLabel::press_by_id a tab)
    virtual int class_bits();           // its kind: 10 to 24 a dialog's
    virtual int set_shown(int show); // shown or hidden
    virtual Window *control(int id);                // a child of its (+0x58) by its id, or 0
    virtual int message(int message, int id, int param);        // a control's message: Windows'
                                        // (WM_LBUTTONDOWN, WM_HSCROLL, ...), the control's id and
                                        // the message's parameter
    // A step of its slide, with one that slides beside it to its end; at_once:
    // not by its look's steps; from where it is then: as slide_step's
    virtual void step_slide_beside(Window *beside, int at_once, int across, int down);

    Dialog *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    __forceinline int show_window(int show)
    {
        if (window_flags == -1)
            return 0;
        DWORD bits;
        if (!show) {
            bits = dialog_flags;
            if (bits & 0x4000)
                goto same;
            bits |= 0x4000;
        } else {
            bits = dialog_flags;
            if (!(bits & 0x4000))
                goto same;
            bits &= ~0x4000;
        }
        dialog_flags = bits;
        update();
        return dialog_flags & 0x4000;
    same:
        return ~dialog_flags >> 14 & 1;
    }
    int close(int a);                   // closed

    // Where it is once it has slid in (shown_place_called inline)
    __forceinline RECT shown_place() const
    {
        RECT place = rect();
        if (dialog_flags & 0x40000) {
            if (dialog_flags & 0x80000)
                OffsetRect(&place, 0, slide_end - place.top);
            else
                OffsetRect(&place, slide_end - place.left, 0);
        }
        return place;
    }
    int add_child(Window *child);               // a child added to +0x78, taking its reference over
    int remove_child(Window *child);            // and removed
    int make_dialog(unsigned style, const RECT *rect, Look *look);              // made
    int make_from_resource(const char *resource, Look *look);       // from a dialog's resource, its
                                        // controls too
    // A control of a class made in it: Windows' number for the class (0x80 a
    // button, 0x81 a text to edit, 0x82 a text, 0x83 a list, 0x84 a scroll bar,
    // 0x85 a combo box), or the game's: 0 a slider, 1 a progress bar, 2 tabs, 3
    // an image, 4 a movie, 5 a button with a mesh. 0 if it's none of these
    int make_control(int kind, const RECT *rect, DWORD style, DWORD extended, int id, int image,
                     const WCHAR *text);
    int take_children(Dialog *other);           // the children of another put in it

    // The constructors: the second makes it at once
    Dialog *construct();
    Dialog *construct_from_resource(const char *name, Look *look);          // by its resource
    Dialog *construct_made(unsigned style, const RECT *rect, Look *look);
    void destruct();                    // the destructor
    int set_procedure(int (__stdcall *procedure)(Dialog *dialog, unsigned message,
                                                 int a, int b), int a, int modal, int b);
                                        // its procedure set, and called with message 1
    void move_to(int left, int top, int upright);       // moved; how it slides in: upright, across
                                        // or, with -1, from the nearest edge
    // From where to where it slides: whether upright, and the ends. The same
    // place twice: it doesn't slide
    void set_slide(int upright, int to, int from);
    RECT shown_place_called();          // shown_place(), out of line
    // Where it slides from, off the screen: over the nearest edge, or the one
    // of this number (0 the top, 1 the bottom, 2 the left, 3 the right; -1
    // any); and whether that's upright
    int nearest_edge(const RECT *place, int *upright);
    int close_children();               // its children closed
    void construct_window();
    void hide();
    void end();
    // How far to move for a step of its slide, which its look has in hundredths
    // (kind 3), from this far off where it slides from
    void slide_step(int *x, int *y, int step, int across, int down);
    void soft_slide_step(int *x, int *y, int across, int down);  // and without steps: a tenth of what's left, and one more
    RECT screen_rect(const RECT *rect, Look *look, unsigned style);             // where it is on
                                        // the screen, from a dialog's units
    // Its controls' texts by their ids
    int get_wide_text(int id, WideText *out);
    void set_text(int id, const WCHAR *text);                // set
    void set_wide_text(int id, const WideText *text);
    // The same in bytes, for what isn't in UTF-16
    int copy_text(int id, char *out, int size);
    int get_byte_text(int id, ByteText *out);
    void set_byte_characters(int id, const char *text);
    void set_byte_text(int id, const ByteText *text);

    // The first of the group a control is in (slide_end's bit 31), and its index
    Control *first_of_group(Control *control, int *index);

    // Its slots
    int own_close_window();                         // slot 2: closed
    int own_is_window_open();                       // slot 3: whether it's open
    Window *own_child_window(int index);            // slot 7
    int FUN_0062a130();                             // slot 9
    int own_state();                                // slot 10
    Window *own_window_at(int x, int y);            // slot 15
    int own_mouse_moved(int x, int y, unsigned keys);  // slot 16
    int own_left_pressed(int x, int y, int keys);   // slot 17
    int own_left_released(int x, int y, int keys);  // slot 18
    int own_right_pressed(int x, int y, int keys);  // slot 19
    int own_right_released(int x, int y, int keys);  // slot 20
    int own_pressed_anywhere(int x, int y, int keys);  // slot 21
    int own_double_clicked(int x, int y, int keys);  // slot 22
    int own_middle_pressed(int x, int y, int keys);  // Lost Souls' slot 26: the middle button
    int own_middle_released(int x, int y, int keys);  // its slot 27
    int own_right_pressed_anywhere(int x, int y, int keys);  // its slot 30
    int own_right_double_clicked(int x, int y, int keys);  // its slot 31
    int own_middle_pressed_anywhere(int x, int y, int keys);  // its slot 32
    int own_middle_double_clicked(int x, int y, int keys);  // its slot 33
    int own_wheel_turned(int x, int y, int turned, int keys);  // its slot 21: the wheel
    int own_key_pressed(int key, int b);            // slot 23
    int own_key_released(int key, int b);           // slot 24
    int own_set_focus(int focus);                   // slot 26
    int own_frame_passed(DWORD ticks);              // slot 27: WM_TIMER told
    Window *own_focus_child(int *captured);         // slot 28
    void own_set_focus_child(Window *child, int capture);   // slot 29

    static const Vftable vftable;

    WideText title;                       // its title
    unsigned style;                     // its style, as a dialog's resource has it; 0 until
                                        // it's made
    int (__stdcall *procedure)(Dialog *dialog, unsigned message, int a, int b);
    int slide_end;                      // its left once it has slid in, or its top
    int slide_start;                    // nearest_edge's: from which side
    DWORD dialog_flags;                 // bits; 14: it's hidden, 15: it's open, 18: it slides in,
                                        // 19: upright, 22: field_74 keeps the mouse
    union {
        int *result_place;              // where a message's answer goes (show_message_box), or 0
        int result;                     // what it's closed with, while it slides out
    };
    Window *focus;                      // the child with the focus, or 0
    WindowArrayInUse children;          // the children
    class InputMethodText *input_method_text;  // the input method's part of it, made with it: it's told
                                        // when it closes
};

class ControlTip;

// A control: a button, a text, and what derives from it (0x68 bytes;
// constructor 0x62b010). What happens to it goes to its window's slot 37 as
// Windows' message.
// A string of bytes handed over by value
struct LSNarrow : public ByteText {
    __forceinline LSNarrow(const char *text) { make(text); }
    __forceinline LSNarrow(const LSNarrow &other) { copy(&other); }
    __forceinline ~LSNarrow() { destroy(); }
};

class Control : public Window {
public:
    virtual void close();               // closed
    virtual Control *with_id(int id);               // it, if this is its id, or 0
    virtual int press_by_key(int id);       // pressed, if it or a child has this key: 0 if not
    virtual const WCHAR *get_shown_text(); // its text
    virtual int set_shown_text(const WCHAR *text); // set
    virtual unsigned set_shown(int show);       // shown or hidden: whether it was shown
    virtual int is_grouped();
    virtual unsigned enable(int enable);        // whether it was disabled
    virtual int FUN_0062b7e0(int a);    // the focus taken

    Window *construct();                // the constructor
    // Made, by the bits field_64 keeps, a place in the window, its look, the
    // window, its id, and where the look is in the place (cut_to_look_size's bits;
    // 0x10: the place is in pixels, not in the dialog's units)
    int make(unsigned flags, const RECT *rect, Look *look, Window *window,
             int id, unsigned where);
    void change_flags(unsigned bits, int set);  // field_64's bits set or cleared
    void set_text(const WideText *text);              // its text set
    void set_byte_text(LSNarrow text);  // the same, of bytes
    void set_text_called(const WCHAR *text);
    void get_text(WideText *out);                 // its text, copied
    void LS_00638340(ByteText *out);            // copied in bytes, and set from them: it takes
    void set_byte_text(ByteText text);          // the string
    int get_id();                       // its id
    void set_tip(ControlTip *tip);              // its tip set, or none
    Control *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void destruct();                    // the destructor
    int own_close_window();             // slot 2: closed
    int own_is_window_open();           // slot 3: whether it's open
    int own_state();                    // slot 10
    Window *own_window_at(int x, int y);            // slot 15 of most controls
    int own_left_pressed(int x, int y, int keys);  // slot 17: WM_LBUTTONDOWN told
    int own_left_released(int x, int y, int keys);  // slot 18: WM_LBUTTONUP
    int own_right_pressed(int x, int y, int keys);  // slot 19: WM_RBUTTONDOWN
    int own_right_released(int x, int y, int keys);  // slot 20: WM_RBUTTONUP
    int own_pressed_anywhere(int x, int y, int keys);  // slot 21: 0x210
    int own_double_clicked(int x, int y, int keys);  // slot 22: WM_LBUTTONDBLCLK
    int own_middle_pressed(int x, int y, int keys);  // Lost Souls' slot 26: WM_MBUTTONDOWN
    int own_middle_released(int x, int y, int keys);  // its slot 27: WM_MBUTTONUP
    int own_right_pressed_anywhere(int x, int y, int keys);  // its slot 30: 0x211
    int own_right_double_clicked(int x, int y, int keys);  // its slot 31: WM_RBUTTONDBLCLK
    int own_middle_pressed_anywhere(int x, int y, int keys);  // its slot 32: 0x212
    int own_middle_double_clicked(int x, int y, int keys);  // its slot 33: WM_MBUTTONDBLCLK
    int own_key_pressed(int key, int b);        // slot 23: WM_KEYDOWN
    int own_key_released(int key, int b);       // slot 24: WM_KEYUP

    // A message to the outermost window
    __forceinline int send(int message, int param);
    // Its bits changed, and its tip told whether it's hidden
    __forceinline void set_bits(DWORD bits);

    // Some of them set or cleared: change_flags inline
    __forceinline void change_bits(DWORD bits, int on)
    {
        DWORD now = control_flags;
        set_bits(on ? now | bits : now & ~bits);
    }
    __forceinline void change_bits_called(DWORD bits, int on)
    {
        DWORD now = control_flags;
        set_bits_called(on ? now | bits : now & ~bits);
    }

    // The same with ControlTip::set_on called
    __forceinline void set_bits_called(DWORD bits)
    {
        if (control_flags != bits) {
            control_flags = bits;
            update();
            if (tip && control_flags & 0x4000)
                tell_tip(~control_flags >> 14 & 1);
        }
    }
    __forceinline void tell_tip(int shown);

    __forceinline int visible() { return ~control_flags & 0x4000; }

    static const Vftable vftable;

    Window *window;                     // the window it's in
    ControlTip *tip;                    // its tip, or 0
    int id;                             // its id, or -1
    DWORD control_flags;                // bits; 0: disabled, 1: focused, 14: hidden, 15: open;
                                        // the others by the class
};

// A control's tip: a text shown by the mouse once it stays on the control
// (0x80 bytes; constructor 0x63a730)
class ControlTip : public Window {
public:
    virtual int close_tip();            // closed: hidden, and taken out of the windows shown

    ControlTip *construct();            // the constructor
    // Made: the text, where it shows, which edge of its text is straight
    // (tip_flags's bits 29 and 30), its look and its place, or 0 for there
    int make_tip(const WCHAR *text, const RECT *over, unsigned flags, Look *look,
                 const RECT *place, Window *control);
    // Made for a control, which holds it
    int make_for_control(const WCHAR *text, Control *control, int align, Look *look,
                         const RECT *place);
    int own_close_window();             // slot 2: closed
    int own_state();                    // slot 10: its state: 0, or -1 while it's hidden
    int own_frame_passed(DWORD ticks);  // slot 27: shown while the mouse is over its place,
                                        // since a frame before; hidden once it leaves
    int own_is_window_open();           // slot 3: whether it's open
    int set_on(int on);                 // turned on, or off and hidden
    unsigned own_text_flags();          // slot 12: how its text is drawn: 0, 4 or 8, and 0x40 by
                                        // tip_flags's bit 24

    __forceinline void turn(int on)
    {
        if (!on) {
            if (!(tip_flags & 0x4000)) {
                tip_flags |= 0x14000;
                update();
            } else
                tip_flags |= 0x10000;
            show_tick = -1;
        } else
            tip_flags &= ~0x10000;
    }

    static const Vftable vftable;

    DWORD tip_flags;                    // bits; 14: hidden, 15: open, 16: off, 29 and 30: how its
                                        // text is set
    WideText tip_text;                    // the text
    RECT shown_over;                    // where the mouse has it shown
    Window *control;                    // the control, or 0
    int last_x;                         // where the mouse was
    int last_y;
    DWORD show_tick;                    // when it's shown, in ticks, or -1
};

// The tip of a building the mouse stays on (0x8c bytes; vtable 0x7310a8, made
// by the game's slot 10): the interface has one at +0x334
class BuildingTip : public ControlTip {
public:
    virtual int make_building_tip(const WCHAR *text, int wide);  // made, by the mouse; wide:
                                        // the money the building lacks is shown too

    BuildingTip *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int own_frame_passed(DWORD ticks);  // slot 27: the money brought up to date

    static const Vftable vftable;

    WideText building_name;               // the building's name
    int shows_money;                    // whether the money is shown,
    int shown_money;                    // and how much it was
};

__forceinline void Control::tell_tip(int shown)
{
    tip->set_on(shown);
}

__forceinline int Control::send(int message, int param)
{
    int id = this->id;
    return outermost()->message(message, id, param);
}

__forceinline void Control::set_bits(DWORD bits)
{
    if (control_flags != bits) {
        control_flags = bits;
        update();
        if (tip && control_flags & 0x4000)
            tip->turn(~control_flags >> 14 & 1);
    }
}

// The key a text has: the letter after its '&', small, or -1
extern "C" int __stdcall key_of_text(const WCHAR *text);

// A tab's pages
class TabPageArray : public WindowArray<Dialog> {
public:
    virtual TabPageArray *deleting_destructor(unsigned flags);    // the deleting destructor

    static const Vftable vftable;
};

class TabLabel;

// And its labels
class TabLabelArray : public WindowArray<TabLabel> {
public:
    virtual TabLabelArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
};

// Tabs, of whose pages one is shown (0x98 bytes; constructor 0x639410)
class TabControl : public Control {
public:
    TabControl *construct();            // the constructor
    TabControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int show(int index);
    int show_page(int index);           // a page shown: the one before it
    int make_tabs(unsigned flags, const RECT *rect, Window *window, int id,
                  Look *look);                  // made
    int insert_page(int index, class InnerDialog *page, const WCHAR *name,
                    Look *look);                // a page added
    int remove_page(int index);         // a page removed
    Dialog *page_called(int index);             // page(), out of line
    Window *own_child_window(int index);        // slot 7: the labels and the pages by turns
    Window *own_window_at(int x, int y);                // slot 15
    int own_mouse_moved(int x, int y, int keys);        // slot 16, the page's, as the next ones
    int own_left_pressed(int x, int y, int keys);       // slot 17: a label pressed shows its page
    int own_left_released(int x, int y, int keys);      // slot 18
    int own_right_pressed(int x, int y, int keys);      // slot 19
    int own_right_released(int x, int y, int keys);     // slot 20
    int own_pressed_anywhere(int x, int y, int keys);   // slot 21
    int own_double_clicked(int x, int y, int keys);     // slot 22
    int own_wheel_turned(int x, int y, int turned, int keys);  // Lost Souls' slot 21, the wheel's,
    int own_middle_pressed(int x, int y, int keys);  // and those of the other two buttons
    int own_middle_released(int x, int y, int keys);
    int own_right_pressed_anywhere(int x, int y, int keys);
    int own_right_double_clicked(int x, int y, int keys);
    int own_middle_pressed_anywhere(int x, int y, int keys);
    int own_middle_double_clicked(int x, int y, int keys);
    int own_key_pressed(int key, int b);                // slot 23
    int own_key_released(int key, int b);               // slot 24
    void own_set_focus_child(Window *child, int capture);   // slot 29
    Window *FUN_0063a380(int id);                       // slot 34: it or a page's control
    int own_press_by_key(int id);                       // slot 35: a control pressed by its id

    // The page shown, or 0
    __forceinline Dialog *current()
    {
        return page_index >= 0 ? pages.elements[page_index] : 0;
    }

    // A page by its index, or 0 past the last
    __forceinline Dialog *page(int index)
    {
        return index < pages.count ? pages.elements[index] : 0;
    }
    // Whether a page is the one shown
    __forceinline int shows(Dialog *page) { return current() && current() == page; }

    static const Vftable vftable;

    TabPageArray pages;                 // the pages
    TabLabelArray labels;               // their labels
    int page_index;                     // the one shown, or -1
    Window *field_94;                   // counted
};

// The dialogs, by their kind (10 to 23), are in src/dialog.h

// The panels, or 0: what the game has as text (its child 0x2112 the
// console's); the money (0x2110 and 0x2111); the labs and factories; and the
// one whose child 0x210d is the tabs of the game's pages at +0x2f0 to +0x300
extern "C" Dialog *g_text_panel;
extern "C" Dialog *g_top_bar;
extern "C" ProductionPanel *g_production_panel;
extern "C" Dialog *g_selection_panel;

// In the game object: whether a dialog is shown, and whether it's of a kind
#define OPEN() (dialog && dialog->is_window_open())
#define DIALOG(number) (dialog->class_bits() == number)

// A panel's child, or 0 without the panel
static __forceinline Window *child(Dialog *panel, int id)
{
    return panel ? panel->control(id) : 0;
}

// A reference to a window let go of and another stored, as the game has it
// inline
template <class T>
static __forceinline void set_window(T *&slot, T *window)
{
    if (slot)
        slot->give_up();
    slot = window;
}

// The null object the interface's slots are set to: 0, in .rdata
static CountedObject *const g_null_object_game = 0;

template <class T>
static __forceinline void clear_window(T *&slot)
{
    T *none = 0;
    set_window(slot, none);
}

// A window put below all the others shown (src/windowbase.cpp)
extern "C" void __stdcall put_window_lowest(Window *window);

#endif
