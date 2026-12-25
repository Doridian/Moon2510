// The controls (src/widgets.cpp): sliders, scroll bars, progress bars, lists,
// texts to edit, combo boxes and the windows in windows. They derive from
// Control (src/window.h); a class declares only the slots after its
// base's, its own functions in the base's slots called through the base's.
#ifndef E2150_WIDGETS_H
#define E2150_WIDGETS_H

#include "window.h"
#include "script.h"
#include "mesh.h"
#include "array.h"
#include "port.h"

class FileNameArray;                 // src/mission.h

// An array of what it deletes, from the last (0x14 bytes)
template <class T>
class OwnedArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);

    typedef T Element;

    T **elements;                       // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The textures'
class TextureArray : public OwnedArray<Texture> {
public:
    typedef Texture *Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    TextureArray *deleting_destructor(unsigned flags);    // the deleting destructor
    void destruct_textures();           // the destructor

    static const Vftable vftable;
};

// A font: its characters' places in the images of the fonts' textures, drawn
// there by Windows, twice each: once for a shadow and then in its own colour
// (load)
struct GameFont {
#pragma pack(push, 1)
    struct Glyph {
        BYTE place_x;                   // where it is in its texture
        BYTE place_y;
        BYTE glyph_width;               // how wide it is, less the shadow
        WORD texture_index;             // its texture, in textures; 0xffff the space's
    };
#pragma pack(pop)

    // Made as a file with fonts has it, its name's length read already: 0 if
    // the file's bad
    int load(class Stream *stream, int length);
    int put_glyph(Texture *texture, const BYTE *bits, int x, int y, int width, int height,
                  int bits_width, DWORD color);
    // A character at a point, in this colour, cut to a place unless whole: 0
    // with nothing to draw. blinks and shown (two halves): ScreenPicture's.
    // underline: the line under it, not it
    class ScreenPicture *draw_character(DWORD character, int x, int y, const RECT *place, DWORD color,
                                        WORD blinks, DWORD shown, int underline, int whole);
    int place_character(DWORD character);  // a character's place found and it's drawn there: the
                                        // first time it's needed
    int add_texture(DWORD character);   // another texture, for this one and those after it
    // Characters drawn by Windows: into their textures, or these pixels, so many across
    int draw_glyphs(DWORD first, DWORD last, DWORD *pixels, int across);

    // How far the shadow is, either way
    __forceinline static char size(char offset) { return offset < 0 ? -offset : offset; }
    __forceinline int line() const { return size(shadow_y) + line_height; }

    HDC device_context;                 // what the characters are drawn in by Windows
    HFONT windows_font;
    TEXTMETRICA text_metrics;
    HBITMAP glyph_bitmap;               // a character's bits, or 0
    BITMAPINFO *bitmap_format;          // how they're read from it
    DWORD text_colour;                  // the characters' colour
    DWORD shadow_colour;                // and their shadow's
    int next_glyph_x;                   // where the next character goes in the last texture
    int next_glyph_y;
    int widest_glyph;                   // how wide the widest is
    Glyph glyphs[0x10000];              // by the UTF-16 character
    unsigned __int64 drawn_glyphs[0x400];   // a bit for each: whether it's drawn yet
    int line_height;                    // the height of a line, less the shadow
    char shadow_x;                      // where the shadow is from the characters:
    char shadow_y;                      // to the right, and down
    int last_texture;                   // which texture is the last
    int glyphs_area;                    // the room all the characters take, in points
    BYTE ascent;                        // text_metrics's ascent
    BYTE descent;                       // and its descent
    TextureArray textures;              // the textures they're drawn into
};

extern "C" GameFont **g_font_list;

// A state's font, or 0
__forceinline GameFont *Look::called_font_first(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find_state(state, &found.held);
    int font = found.held->values.first_called();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// What a slider's, a scroll bar's or a progress bar's moves: its thumb
// (0x5c bytes), the same but for the vtable
class ScrollThumb : public Window {
public:
    ScrollThumb *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    Window *FUN_006301b0();             // slot 6: the control
    int own_state();                    // slot 10: the control's state

    int put(Window *control, int left, int top, int right, int bottom,
            Look *look);

    static const Vftable vftable;

    Window *control;                    // the control
};

class ProgressThumb : public ScrollThumb {          // a progress bar's
public:
    ProgressThumb *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    int make_progress_thumb(const RECT *place, Look *look, Window *control, int upright,
                            float share);  // made: that much of it is drawn
    int LS_0063e270(WindowLook *made, const WindowLook *of);            // slot 16

    static const Vftable vftable;

    float shown_share;                  // how much of its piece is shown
    int is_upright;                     // whether that's its height
};

class ScrollCorner : public ScrollThumb {           // the corner between two scroll bars
public:
    int make(RECT rect, Window *control, Look *look);

    static const Vftable vftable;
};

// The base of sliders and scroll bars (0x7c bytes; its constructor only
// inline). field_64's bit 16: upright; 17: its end isn't at its start
class RangeControl : public Control {
public:
    RangeControl *LS_0063ca50();        // the constructor
    virtual KeptFloat next_place(float at, int step); // where it can be next to at: a step (1 back,
                                        // -1 on, 0 none) from there
    virtual int thumb_moved(float at, int last);        // it moved; last: and the mouse let go

    RangeControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void destruct();                    // the destructor
    int make_range_control(unsigned flags, const RECT *rect, Window *window, int id,
                           Look *look, Look *thumb, unsigned where);                // made
    void put_thumb(float at);           // the thumb put there
    Window *own_child_window(int index);            // slot 7: the thumb
    int FUN_0062fb10(int x, int y);                 // slot 25
    // What a point is on: 0 the thumb, 1 and -1 the first and the last
    // button, 2 and -2 before and after the thumb
    int part_at(int x, int y);
    int own_left_pressed(int x, int y, int keys);   // slot 17
    int own_left_released(int x, int y, int keys);  // slot 18
    int own_mouse_moved(int x, int y, int keys);    // slot 16

    // The thumb put there, inline
#ifdef PORT
    // A range of one value gives 0 / 0: the original keeps the lower half of a
    // conversion to 64 bits, which is 0
#define PIXEL_AT(at) ((int)(__int64)(thumb_travel * (at) + thumb_start))
#else
#define PIXEL_AT(at) ((int)(thumb_travel * (at) + thumb_start))
#endif
    __forceinline void put(KeptFloat at)
    {
        if (thumb_share != at) {
            thumb_share = (float)at;
#ifdef PORT
            int now = PIXEL_AT(at);
#else
            int now = PIXEL_AT(thumb_share);
#endif
            RECT thumb = this->thumb->rect();
            if (control_flags & 0x10000)
                this->thumb->move_by(0, now - thumb.top);
            else
                this->thumb->move_by(now - thumb.left, 0);
        }
    }

    // The same with the place it was in cleared first (what it's given is a float in the original's code)
    __forceinline void put_cleared(float at)
    {
        ClearedRect thumb;
        thumb.clear();
        if (thumb_share != at) {
            thumb_share = (float)at;
            int now = PIXEL_AT(at);
            *(RECT *)&thumb = this->thumb->screen_place;
            if (control_flags & 0x10000)
                this->thumb->move_by(0, now - thumb.top);
            else
                this->thumb->move_by(now - thumb.left, 0);
        }
    }
#undef PIXEL_AT

    static const Vftable vftable;

    Window *thumb;                      // the thumb
    float thumb_share;                  // where it is: 0 to 1
    int thumb_travel;                   // how far it can go, in pixels
    int thumb_start;                    // where it starts on the screen
    int pressed_part;                   // what the mouse is pressed on, as part_at tells
};

// A scroll bar (0x88 bytes): its values are whole
class ScrollBar : public RangeControl {
public:
    virtual int send_scrolled(int value, int last);  // it moved: the window told, by WM_HSCROLL, or
                                        // WM_VSCROLL when it's the last

    ScrollBar *construct();             // the constructor
    int make_scroll_bar(unsigned flags, const RECT *rect, Window *window, int id,
                        Look *look);            // made
    int set_value(int value, int redraw);       // its value set: 0 if it's out of its range
    void set_range(int low, int high, int redraw);      // its range set
    // The same, drawn, inline
    __forceinline void set(int value)
    {
        if (value >= lowest && value <= highest && this->value != value) {
            this->value = value;
            put((float)(value - lowest) / (highest - lowest));
            update();
        }
    }
    __forceinline void set_cleared(int value)
    {
        if (value >= lowest && value <= highest && this->value != value) {
            this->value = value;
            put_cleared((float)(value - lowest) / (highest - lowest));
            update();
        }
    }
    __forceinline void get_range(int &low, int &last) const
    {
        low = lowest;
        last = highest;
    }
    __forceinline int at() const { return value; }
    __forceinline int is_disabled() const { return control_flags & 1; }
    __forceinline int is_enabled() const { return (BYTE)~control_flags & 1; }
    __forceinline void set_called(int value, int redraw = 1)
    {
        if (value >= lowest && value <= highest && this->value != value) {
            this->value = value;
            put_thumb((float)(value - lowest) / (highest - lowest));
            if (redraw)
                update();
        }
    }
    KeptFloat own_next_place(float at, int step);   // slot 42
    void own_thumb_moved(float at, int last);   // slot 43

    static const Vftable vftable;

    int value;                          // its value
    int lowest;                         // the lowest it can be
    int highest;                        // and the highest
};

// A scroll bar of a control with one or two (0x8c bytes)
class ScrollControlBar : public ScrollBar {
public:
    Window *own_parent();                      // slot 6: the control
    void FUN_006320c0(int value, int last);     // slot 44: the control told
    int make(unsigned flags, RECT rect, Window *window, class ScrollControl *control,
             Look *look);

    static const Vftable vftable;

    class ScrollControl *scroll_control;  // the control
};

// A slider (0x9c bytes; constructor 0x6305e0)
class Slider : public ScrollBar {
public:
    Slider *construct();                // the constructor
    int make_slider(unsigned flags, const RECT *rect, Window *window, int id,
                    Look *look);                // made
    void set_range(int low, int high, int put);     // its range set
    void set_value(int value);                  // its value set
    KeptFloat own_next_place(float at, int step);   // slot 42
    int own_thumb_moved(float at, int last);    // slot 43: it moved, and the window told

    static const Vftable vftable;

    int field_88;                       // set to 5 for the options' slider of the game's rate
    int field_8c;                       // the same; what reads them isn't found
    int slider_lowest;                  // the lowest its value can be
    int slider_highest;                 // and the highest
    int slider_value;                   // its value
};

// A progress bar (0x80 bytes; constructor 0x630960)
class ProgressBar : public Control {
public:
    ProgressBar *construct();           // the constructor
    ProgressBar *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int make_progress_bar(unsigned flags, const RECT *rect, Window *window, int id,
                          Look *look);          // made
    void set_range(int low, int high);          // its range set
    void set_value(int value);                  // its value set

    void show_share(float share);       // the full part made again, that much of the bar

    // Shown, with a value of a most, or hidden without a most
    __forceinline void show(int value, int most)
    {
        if (most > 0) {
            if (visible())
                set_shown(5);
            set_value(value * 100 / most);
        } else if (!visible())
            set_shown(0);
    }

    static const Vftable vftable;

    Window *full_part;                  // the part that's full
    int lowest;                         // the value it's empty at
    int highest;                        // and full at
    int value;                          // its value
    int field_78;
    int bar_length;                     // its length in pixels
};

// A control with scroll bars (0x78 bytes; constructor 0x630e60)
class ScrollControl : public Control {
public:
    virtual void bar_moved(ScrollBar *bar, int value, int last);            // a bar moved
    virtual int scroll_across(int value, int last);     // across
    virtual int scroll_down(int value, int last);       // up or down

    ScrollControl *construct();         // the constructor
    ScrollControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void destruct();                    // the destructor
    void destroy();
    void focus_on(Window *child);           // the one with the focus set
    int make_scroll_control(unsigned flags, const RECT *rect, Look *look, Window *window,
                      int id, unsigned where);  // made
    // The bar across, and the upright one: its range set, and made or taken away as it has to be
    int set_range_across(int low, int high);
    int set_range_upright(int low, int high);
    Window *own_child_window(int index);            // slot 7: the bars and the corner
    Window *own_window_at(int x, int y);            // slot 15
    int own_left_released(int x, int y, int keys);  // slot 18
    int own_set_focus(int focus);                   // slot 26
    Window *own_focus_child(int *captured);         // slot 28
    void own_set_focus_child(Window *child, int capture);   // slot 29
    RECT own_inner_place();                         // slot 30: without the bars
    void own_place_inside_frame(RECT *rect);        // slot 31

    static const Vftable vftable;

    ScrollBar *bar_across;              // the bar across, or 0
    ScrollBar *bar_upright;             // the upright one, or 0
    Window *corner;                     // the corner between them, or 0
    Window *focus;                      // the one with the focus, or 0
};

// A line of a list (0x64 bytes)
class ListLine : public Window {
public:
    ListLine *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int own_state();                    // slot 10: its state, or -1 when it's hidden
    const WCHAR *own_shown_text();       // slot 11: its text
    unsigned own_text_flags();          // slot 12: how its text is drawn
    void show(const RECT *rect, Look *look, const WCHAR *text, int hidden, BYTE data,
             unsigned tabs, unsigned plain, int across);

    static const Vftable vftable;

    WideText line_text;                   // its text
    int scrolled_across;                // how far it's scrolled across
    DWORD line_bits;                    // bits; 0: not selected, 14: hidden
};

// A list's lines on the screen
class ListLineArray : public WindowArray<ListLine> {
public:
    virtual ListLineArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;
};

// The room each of a list's texts takes, an array (0x14 bytes)
class TextSizeArray {
public:
    virtual unsigned class_bits();
    virtual void read();
    virtual void write();

    void set_size(int size, int grow, int release);     // MFC's SetSize
    TextSizeArray *LS_0064a9a0(unsigned flags);     // slot 3: the deleting destructor

    static const Vftable vftable;

    SIZE *elements;                     // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Strings, an array (0x14 bytes)
class ListTextArray {
public:
    virtual unsigned class_bits();
    virtual void read();
    virtual void write();
    virtual ListTextArray *deleting_destructor(unsigned flags);     // the deleting destructor

    __forceinline int size() const { return count; }
    __forceinline WideText &at(int index) const { return elements[index]; }
    void set_size(int size, int step, int free);        // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        destruct_strings(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    void FUN_0063adf0(int index, WideText text, int count);           // InsertAt: it takes the text

    static const Vftable vftable;

    WideText *elements;                   // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A list (0xe8 bytes; constructor 0x6321b0). field_64's bits 20 and 21: how
// it's selected from: 0 one line, 1 none, 2 any, each turned by a click, 3
// any, with Shift and Ctrl; 23 and 24: scrolled by the mouse with its right
// button, pressed and moved; 25: it can't have the focus
class ListControl : public ScrollControl {
public:
    virtual void tell_parent(int message, int param);   // the window told
    virtual int select_line(int line);      // a line selected, or none by -1: the line, or -1

    ListControl *construct();           // the constructor
    ListControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int make_list(unsigned flags, const RECT *rect, Window *window, int id,
                  Look *look);                  // made, by the flags' bits
    void FUN_006324d0(int on);          // field_64's bit 27
    unsigned own_enable(int enable);                // slot 40
    void own_set_focus_child(Window *child, int capture);   // slot 29
    Window *own_child_window(int index);            // slot 7: the lines, then the bars
    int add_line(int line, const WCHAR *text, BYTE data);        // a line added: 0 if it can't be
    __forceinline int add_last(const WCHAR *text)
    {
        return add_line(texts.count, text, 0);
    }
    __forceinline void append(const WCHAR *text, int data)
    {
        add_line(texts.count, text, data);
    }
    // A line added at an index (the end with -1), in a colour
    __forceinline void insert(int index, const WCHAR *text, int colour)
    {
        add_line(index != -1 ? index : texts.count, text, colour);
    }
    void insert_called(int index, const WCHAR *text, int colour);  // insert, out of line
    int remove_line(int line);          // a line taken out
    int scroll_to_line(int line);       // scrolled until a line shows
    void make_shown_lines(const RECT *rect, Look *look);        // the lines made again
    int own_mouse_moved(int x, int y, int keys);    // slot 16
    int own_left_pressed(int x, int y, int keys);   // slot 17
    int own_left_released(int x, int y, int keys);  // slot 18
    int own_double_clicked(int x, int y, int keys);  // slot 22
    int own_right_released(int x, int y, int keys);  // slot 20
    int own_key_pressed(int key, int keys);         // slot 23
    int own_wheel_turned(int x, int y, int turned, int keys);  // Lost Souls' slot 21: the wheel
    int LS_00642d10(int x, int y, int keys);        // its slots 24 and 26
    int own_middle_released(int x, int y, int keys);  // its slot 27
    int scroll(int line, int room);
    void mark(int line, int select);
    void mark_all(int &line, const int &from, int past, int select);
    // Whether a line's marked, when several can be, or -1
    __forceinline int marked(int line) const
    {
        return line >= 0 && line < texts.size() ? selected_marks.elements[line] : -1;
    }
    int own_set_focus(int focus);                   // slot 26
    int own_scroll_down(int line, int last);        // slot 44: scrolled to a line
    int own_scroll_across(int x, int last);         // slot 43: scrolled across
    void show_selected(int line, int select);
    int set_line_selected(int line, int select);  // a line, or all by -1, selected or not
    int line_text(int line, WideText *text);              // a line's text: its length, or -1
    int LS_006436b0(int line, ByteText *text);          // the same, in bytes
    int LS_006437e0(FileNameArray *lines);      // lines of bytes added at the end: 0 if one can't be
    void fit_to_lines(int width);       // this wide, and as high as all its lines
    int add_lines(ListTextArray *lines);          // lines added at the end
    void clear();                       // emptied
    int count_fitting_lines(int *room);  // how many lines fit from the first shown, and the
                                        // height of them all
    int bar_changed();
    void show_line(int index, const RECT *client, Look *look, BYTE data);
    int FUN_00635130(int after, const WCHAR *text);  // the next line that starts with the text
    int find(int after, const WCHAR *text);
    int FUN_006351d0(int after, const WCHAR *text);  // or is it, whatever the case
    int FUN_00635260(int after, const WCHAR *text);  // the same, and selected
    void scroll_to(int line);           // scrolled to a line
    int line_at(const POINT *point);        // the line at a point, or -1

    const WCHAR *text(int line);
    // The line selected, when it's one at a time
    __forceinline int chosen()
    {
        return control_flags & 0x300000 ? -1 : selected_line;
    }
    int chosen_line();                  // the next, out of line
    // The same, or -1 when it isn't one of its lines either
    __forceinline int selection()
    {
        return !(control_flags & 0x300000) && selected_line >= 0 ? selected_line : -1;
    }
    // Whether a line is selected
    __forceinline int is_marked(int line)
    {
        int mode = control_flags & 0x300000;
        return mode >= 0x200000 && selected_marks.elements[line] || mode >= 0 && selected_line == line;
    }
    // Whether a line is one of those on the screen
    __forceinline int is_shown(int line)
    {
        return line >= first_line && line < shown_lines.count + first_line;
    }

    static const Vftable vftable;

    ListTextArray texts;                  // the lines' texts
    TextSizeArray text_sizes;           // and their sizes, without the look's bits
    ScriptByteArray selected_marks;     // whether each is selected
    ScriptByteArray field_b4;
    int selected_line;                  // the line that's selected last, or -1
    ListLineArray shown_lines;          // the lines on the screen
    int first_line;                     // the first of them
    WORD right_press_x;                 // where the right button was pressed
    WORD right_press_y;
};

class ComboBox;

// A combo box's list (0xec bytes)
class ComboList : public ListControl {
public:
    ComboList *construct();             // the constructor
    int make_combo_list(const RECT *rect, Window *window, ComboBox *box, int shown,
                        int disabled, int a, int b, int c, Look *look);         // made
    Window *own_parent();                           // slot 6: the combo box
    int own_left_pressed(int x, int y, int keys);   // slot 17
    int own_key_pressed(int key, int keys);         // slot 23
    void own_tell_parent(int message, int param);   // slot 45: the combo box told

    static const Vftable vftable;

    ComboBox *combo_box;                // the combo box
};

// A text to edit (0x90 bytes; constructor 0x6356c0). field_64's bit 25: it
// can only be read, 26: it's a password, 20 and 21: how it's set
class EditControl : public ScrollControl {
public:
    virtual int tell_window(int message, int param);    // the window told

    EditControl *construct();           // the constructor
    int make_edit(unsigned flags, const RECT *rect, Window *window, int id,
                  Look *look);                  // made
    EditControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void destruct();                    // the destructor
    void set_wrapped(int on);           // field_64's bit 19: no bar across
    const WCHAR *own_shown_text();                   // slot 11: the text, or asterisks
    unsigned own_text_flags();                      // slot 12
    unsigned own_caret_and_selection();             // slot 13
    void own_set_focus_child(Window *child, int capture);   // slot 29
    int own_left_pressed(int x, int y, int keys);   // slot 17: the caret put there
    int own_pressed_anywhere(int x, int y, int keys);  // slot 21
    int own_key_pressed(int key, int keys);         // slot 23
    int own_set_focus(int focus);                   // slot 26
    int own_scroll_down(int lines, int last);     // slot 44: scrolled to a line
    int own_scroll_across(short x, int last);       // slot 43: scrolled across
    int own_set_shown_text(const WCHAR *text);       // slot 37: the text set
    const WCHAR *own_get_shown_text();               // slot 36
    int replace_selection(const WCHAR *text);  // the selection replaced: where it ends
    void scroll_to_caret(int bars);     // scrolled until the caret shows; bars: made as they need be
    void delete_selection();            // what's selected removed
    void copy_selection();              // what's selected copied to the clipboard
    void paste();                       // the clipboard's text put in
    int character_at(int x, int y);     // the character at a point, or -1
    SIZE caret_offset();                // how far the caret is from the text's start
    // A text to read (field_64's bit 27) is dragged with the right or the
    // middle button, and turned by the wheel; Lost Souls' slots
    int LS_00644bf0();                              // 18: the bar moved to where its text scrolled
    int own_mouse_moved(int x, int y, int keys);    // 20: the mouse moved
    int own_wheel_turned(int x, int y, int turned, int keys);  // 21
    int own_right_pressed(int x, int y, int keys);  // 24 and 25: the right button
    int own_right_released(int x, int y, int keys);
    int own_middle_pressed(int x, int y, int keys);  // 26 and 27: the middle one
    int own_middle_released(int x, int y, int keys);
    __forceinline int let_go(int message, int x, int y, int keys);
    __forceinline void scroll_to(int line);
    __forceinline int line_height();

    static const Vftable vftable;

    int caret;                          // the caret, or -1 for none
    int selection_start;                // what's selected: from
    int selection_end;                  // to, -1 with nothing
    short scrolled_across;              // how far it's scrolled
    short field_86;
    int field_88;
    WideText text;                        // the text
    int edit_flags;                   // bits; 18: a button that drags it's pressed, 19: it's dragged
    WORD press_x;                     // where it was pressed
    WORD press_y;
};

// A combo box's text (0x9c bytes)
class ComboText : public EditControl {
public:
    int make(const RECT *rect, Window *window, ComboBox *box, unsigned style,
             int disabled, int a, Look *look);
    ComboBox *own_parent();                         // slot 6: the combo box
    int own_tell_window(int message, int param);    // slot 45: the combo box told

    static const Vftable vftable;

    ComboBox *combo_box;                // the combo box
};

// A combo box (0x7c bytes; constructor 0x637f70). field_64's bits 16 and 17:
// 2 or 3 when its list drops down, 18: focus_part keeps the mouse
class ComboBox : public Control {
public:
    virtual int list_told(int message, int param);      // told by its list
    virtual int text_told(int message, int param);      // by its text
    virtual int button_told(int value, int last);       // by its button
    virtual int select_line(int line);      // a line of its list chosen: it, or -1

    ComboBox *construct();              // the constructor
    int make_combo_box(unsigned flags, const RECT *rect, Window *window, int id,
                       Look *look);                 // made
    ComboBox *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void own_set_focus_child(Window *child, int capture);   // slot 29
    Window *own_focus_child(int *captured);         // slot 28
    int own_contains(int x, int y);                 // slot 14
    unsigned own_enable(int enable);                // slot 40
    int own_left_pressed(int x, int y, int keys);   // slot 17
    int own_left_released(int x, int y, int keys);  // slot 18
    int own_pressed_anywhere(int x, int y, int keys);  // slot 21
    int own_mouse_moved(int x, int y, int keys);    // slot 16
    int own_key_pressed(int key, int b);            // slot 23
    int own_key_released(int key, int b);           // slot 24
    int own_set_focus(int focus);                   // slot 26
    Window *own_child_window(int index);            // slot 7
    Window *own_window_at(int x, int y);            // slot 15
    const WCHAR *own_get_shown_text();               // slot 36: its text's
    int own_set_shown_text(const WCHAR *text);       // slot 37: the same

    int own_wheel_turned(int x, int y, int turned, int keys);  // Lost Souls' slot 21: the wheel's

    static const Vftable vftable;

    // Whether its list drops down
    __forceinline int drops()
    {
        return (control_flags & 0x30000) == 0x20000 || (control_flags & 0x30000) == 0x30000;
    }

    ComboText *edit;                    // its text
    ComboList *list;                    // its list
    Control *open_button;               // its button, or 0
    Window *focus_part;                 // the one with the focus, or 0
    BYTE unknown_78[4];
};

// A button's part (0x38 bytes): its state is the button's
class ButtonPart : public ScrollThumb {
public:
    ButtonPart *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    static const Vftable vftable;
};

// A control with a text (0x6c bytes), the button's and the texts' base
class LabelledControl : public Control {
public:
    LabelledControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    __forceinline void construct_text();
    LabelledControl *construct();       // the constructor
    int make_labelled(const WCHAR *text, unsigned flags, const RECT *rect, Look *look,
                      Window *window, int id, unsigned where);          // made
    __forceinline int set_and_make(const WCHAR *text, unsigned flags, const RECT *rect,
                                   Look *look, Window *window, int id,
                                   unsigned where);
    const WCHAR *FUN_0062baa0();                     // slots 11 and 36: its text
    unsigned own_text_flags();                      // slot 12
    int own_set_shown_text(const WCHAR *text);       // slot 37
    unsigned text_bits_of_style(unsigned style);  // its bits for how a style sets the text

    static const Vftable vftable;

    WideText label;                       // its text
};

// A text (0x48 bytes; constructor 0x62bab0)
class TextControl : public LabelledControl {
public:
    TextControl *construct();           // the constructor
    Window *own_window_at(int x, int y);            // slot 15: it, if it takes the mouse (bit 22)
    int own_mouse_moved(int x, int y, int keys);    // slot 20
    unsigned own_text_flags();          // slot 12
    int make_text(const WCHAR *text, unsigned flags, const RECT *rect, Window *window,
                  int id, Look *look);                  // made
    int make_byte_text(const char *text, unsigned flags, const RECT *rect, Window *window,
                       int id, Look *look);             // the same, from a text of bytes
    __forceinline int make(const WCHAR *text, unsigned style, const RECT *rect,
                           Window *window, int id, Look *look);

    static const Vftable vftable;
};

// Two more texts, which nothing derives from: one whose slot 16 answers
// 0x10f, and one made as the text above (show_message_line) and always set with 0x20
// of slot 12's bits
class Class_0073bc08 : public LabelledControl {
public:
    Class_0073bc08 *construct();        // the constructor
    int FUN_0062bda0(int x, int y, int keys);       // slot 16

    static const Vftable vftable;
};

class MessageText : public TextControl {
public:
    MessageText *construct();           // the constructor
    unsigned FUN_0062bdf0();                        // slot 12

    static const Vftable vftable;
};

// A texture held, as an argument by value
struct HeldTexture {
    __forceinline HeldTexture() : texture(0) {}
    HeldTexture(const HeldTexture &other);
    HeldTexture *copy(const HeldTexture *other);                // the same, by its name
    __forceinline ~HeldTexture()
    {
        if (texture)
            texture->release_reference();
    }

    Texture *texture;
};

// The part of its texture an image shows, 0 to 1 (left, right, top, bottom; an
// argument's bytes), and which of the texture's images it's drawn with
struct ShownPart {
    float left;                         // the argument's bits 24 to 31,
    float right;                        // 8 to 15,
    float top;                          // 16 to 23
    float bottom;                       // and 0 to 7
};

struct ImageParts {
    int columns;                        // the flags' bits 4 to 7,
    int rows;                           // 0 to 3
    int layers;                         // and 8 to 11, 1 for none
};

// An image (0x88 bytes)
class ImageControl : public Control {
public:
    virtual int remake_image();         // drawn anew, after a change of what follows

    ImageControl *construct();          // the constructor
    // The same, by the file's name in bytes
    int make_image_by_byte_name(const ByteText *file, unsigned flags, int a, const RECT *rect,
                                Window *window, int id);
    int make_image_by_name(const WCHAR *file, unsigned flags, int a, const RECT *rect,
                           Window *window, int id);     // made of a file
    int make_image(HeldTexture texture, unsigned flags, unsigned colour, const RECT *rect,
                   Window *window, int id);             // or of a texture
    // Another texture, or 0; and the part of it shown and which of its images, or 0
    void change_image(Texture *texture, const ShownPart *part,
                      const ImageParts *parts);
    ImageControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    static const Vftable vftable;

    ShownPart shown_part;
    ImageParts image_parts;             // 1s for a texture of one image
    Texture *texture;                   // the texture drawn, or 0
};

// What plays a movie on a texture (0x28 bytes); only what our code calls
struct MoviePlayer {
    MoviePlayer *construct();           // the constructor
    void destruct();                    // the destructor
    int show_picture(Texture *texture);             // its picture put on it: 0 once it's over
    int open(const char *file); // a file opened
    int set_running(int on);            // run, or stopped
    float get_place();                  // where in it it is, 0 to 1,
    int set_place(float at);            // and put there
    void close();                       // all it holds let go of

    int field_0;
    int field_4;
    int field_8;
    int field_c;
    int field_10;
    BYTE unknown_14[0x14];
};

// A movie (0xb0 bytes). field_64's bit 17: it starts again at its end
class MovieControl : public ImageControl {
public:
    MovieControl *construct();          // the constructor
    MovieControl *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int make_movie(const char *file, unsigned flags, unsigned colour, const RECT *rect,
                   Window *window, int id);             // made
    void own_draw_window(int a);        // slot 5: drawn; the window's told once it's over

    static const Vftable vftable;

    MoviePlayer movie_player;
};

// A button (0x84 bytes; constructor 0x62c570). field_64's bit 2: it's
// pressed by the mouse, 3: it's on, 16 to 18: what it is, 4 one of a group of
// which one is on, 19: it turns itself on and off
class Button : public LabelledControl {
public:
    virtual int send_called(int message, int param);    // the window told

    Button *construct();                // the constructor
    // Made, with the window's extended style, and by one without it, which calls it
    int make_extended(const WCHAR *text, unsigned style, unsigned extended, const RECT *rect,
                     Window *window, int id, Look *look);
    int make_by_text(const WCHAR *text, unsigned flags, const RECT *rect, Window *window,
                     int id, Look *look);
    int make_button(const char *text, unsigned flags, const RECT *rect, Window *window,
                    int id, Look *look);                // the same, from a text of bytes
    Button *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    void set_checked(int pressed);      // shown pressed, or not
    int is_checked();                   // whether it is
    // A bit of its and of the button in it, set or cleared
    __forceinline void change_both(DWORD bit, int on)
    {
        if (inner_button)
            inner_button->change_bits(bit, on);
        change_bits(bit, on);
    }
    __forceinline void change_both_called(DWORD bit, int on)
    {
        if (inner_button)
            inner_button->change_bits_called(bit, on);
        change_bits_called(bit, on);
    }

    void own_close();                               // slot 33: closed
    const WCHAR *own_get_shown_text();               // slot 36
    int own_set_shown_text(const WCHAR *text);       // slot 37
    int own_is_grouped();                           // slot 39: whether it's one of a group
    Window *own_child_window(int index);            // slot 7: the button in it, then its parts
    int own_contains(int x, int y);                 // slot 14
    int own_mouse_moved(int x, int y, int keys);    // slot 16
    int own_left_pressed(int x, int y, int keys);   // slot 17
    int own_left_released(int x, int y, int keys);  // slot 18
    int own_key_pressed(int key, int b);            // slot 23
    int own_key_released(int key, int b);           // slot 24
    int own_press_by_key(int key);                  // slot 35
    unsigned own_enable(int enable);                // slot 40

    static const Vftable vftable;

    Button *inner_button;               // a button in it, counted
    Window *button_parts[4];            // its parts, counted
    int key;                            // its key, or -1
};

// A mesh drawn with a button's (0x28 bytes)
class ButtonMesh : public Counted {
public:
    ButtonMesh *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor

    static const Vftable vftable;

    Mesh *mesh;
    float x;                            // where it is, or how it's turned
    float field_10;
    float field_14;
    float field_18;
    float field_1c;
    float field_20;
    int is_mouse_on;                    // whether the mouse is on it, as it was drawn last
};

// One held
struct HeldButtonMesh {
    __forceinline HeldButtonMesh() : mesh(0) {}
    __forceinline void set(ButtonMesh *mesh);
    void let_go();                      // let go of (HeldReference's, the same code)

    ButtonMesh *mesh;
};

// Those by their number: an MFC CMap (vtable 0x73be04)
class ControlTable {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or free
        unsigned bucket;                // the bucket's number
        unsigned key;                   // the mesh's
        HeldButtonMesh mesh;
    };

    Entry *first_position() const;      // MFC's GetStartPosition: -1, or 0 without any
    void next_entry(Entry *&position, unsigned &number, HeldButtonMesh &mesh) const;    // and
                                        // GetNextAssoc

    __forceinline Entry *entry(unsigned number, unsigned &bucket) const;
    __forceinline ButtonMesh *lookup(unsigned number) const;
    __forceinline HeldButtonMesh &at(unsigned number);
    __forceinline Entry *new_entry();
    __forceinline void remove(unsigned number);
    __forceinline void remove_all();

    static const Vftable vftable;

    ControlTable *construct(int block);         // the constructor
    ControlTable *FUN_0063b080(unsigned flags);     // slot 3: the deleting destructor

    BYTE unknown_00[4];                 // its vtable
    Entry **buckets;                    // the buckets, or 0
    unsigned bucket_count;              // how many: 17
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    struct BlockLink *blocks;           // the blocks they come from (src/collection.h)
    int block_size;                     // how many a block has: 10
};

// A button with a mesh in it (0xf0 bytes; constructor 0x62e270)
class MeshButton : public Button {
public:
    MeshButton *construct();            // the constructor
    int make_mesh_button(unsigned flags, const RECT *rect, Window *window, int id,
                         Look *look);           // made
    // The meshes it draws, nine, each counted; the sides' colour they have, and
    // where the camera is
    void set_meshes(Mesh **meshes, int colour, float distance, float right, float down,
                    float angle, float slope);
    void set_turning(float about_x, float about_y, float about_z);  // how fast it turns
    void set_mesh_view(int colour, float distance, float right, float down, float angle,
                       float slope);    // the same without the meshes
    void set_turn(float about_x, float about_y, float about_z);     // how it's turned
    void get_turn(float *about_x, float *about_y, float *about_z);  // the same, or by now while
                                        // it turns
    MeshButton *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    Window *own_child_window(int index);            // slot 7: the window the mesh is in
    void own_draw_window(int how);                  // slot 5: drawn

    static const Vftable vftable;

    // More meshes with it, by a number: one put in, where and how it's turned
    void add_mesh(unsigned index, Mesh *mesh, float turn, float lean, float roll, float x,
                  float y, float z);
    void remove_mesh(unsigned index);   // and taken out,
    int is_mouse_on_mesh(unsigned index);  // whether the mouse is on it,
    void move_mesh(unsigned index, float turn, float lean, float roll);  // and turned

    Dialog *mesh_window;                // the window the mesh is in
    Mesh *meshes[9];                    // the meshes
    float mesh_view[5];                 // the camera's: its distance, how far it's moved to the
                                        // right and down, its angle and slope
    float turn[3];                      // how it's turned about each axis; with 0x100000 of
                                        // control_flags how far in a tick
    int mesh_colour;                    // the sides' colour it has
    int field_d0;                     // 0 as they're set (set_mesh_view)
    ControlTable added_meshes;          // the meshes with it, by their numbers
};

// A combo box's button (0x88 bytes)
class ComboButton : public Button {
public:
    int make(const RECT *rect, Window *window, ComboBox *box, int disabled,
             Look *look);
    ComboBox *own_parent();                         // slot 6: the combo box
    void FUN_0062f640(int message, int param);      // slot 42: the combo box told

    static const Vftable vftable;

    ComboBox *combo_box;                // the combo box
};

// A page's label (0x64 bytes)
class TabLabel : public Window {
public:
    virtual int press_by_id(int id);    // pressed, if this is its id

    TabLabel *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int own_state();                    // slot 10: its state: 1 while its page is shown
    const WCHAR *own_shown_text();       // slot 11: its text

    static const Vftable vftable;

    TabControl *tabs;                   // the tabs
    WideText label;                       // its text
    int id;                             // its id, or -1
};

// The window a button opens (0x6c bytes; MeshButton::make_mesh_button makes it, and the button
// keeps it at +0x60); only two of its slots are here
class MeshWindow : public Dialog {
public:
    void own_draw_window(int a);        // slot 5: its children drawn
    int FUN_0062f510(int show);         // slot 35: InnerDialog's, the same code

    static const Vftable vftable;

    MeshButton *button;               // the button
};

// A window in another (0x94 bytes; constructors 0x63a450, construct_made)
class InnerDialog : public Dialog {
public:
    InnerDialog *construct_called();                // the constructor
    InnerDialog *construct_made(int a, Look *look);             // the same, and made
    __forceinline void construct();
    int make_inner_dialog(unsigned style, const RECT *rect, Look *look);       // made
    Window *own_parent();                           // slot 6
    // The tabs, as its code asks for them: through slot 6
    __forceinline TabControl *tabs() { return (TabControl *)parent(); }
    void own_set_focus_child(Window *child, int capture);       // slot 29
    int own_set_shown(int show);                    // slot 35
    int own_message(int message, int id, int param);    // slot 37: the outermost window told

    static const Vftable vftable;

    Window *outer_window;               // the window it's in
};

// The fonts' look-ups (src/window.h)
__forceinline GameFont *Look::found_font(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

__forceinline GameFont *Look::found_font_first(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int font = found.held->values.first_called();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

__forceinline GameFont *Look::found_font_called(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find_state(state, &found.held);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

__forceinline GameFont *Look::found_font_freed(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int font = found.held->values.first();
    if (font < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    GameFont *made = g_font_list[font];
    if (found.held)
        found.held->release_reference();
    return made;
}

__forceinline GameFont *Look::found_font_let_go(WORD state)
{
    HeldReference found;
    found.held = 0;
    states.find(state, found);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go();
    return made;
}

// A text's size in a font
extern "C" SIZE __stdcall measure_text(const WCHAR *text, unsigned flags, GameFont *font,
                                       int width, int *at);
// And of a text of bytes
extern "C" SIZE __stdcall measure_byte_text(const char *text, unsigned flags, GameFont *font,
                                            int width, int *at);

// Nine meshes held; let go of from the last
struct NineMeshes {
    __forceinline NineMeshes() { memset(meshes, 0, sizeof meshes); }
    __forceinline void drop()
    {
        Mesh **end = &meshes[9];
        for (int i = 9; i; i--)
            if (*--end)
                (*end)->release_reference();
    }

    Mesh *meshes[9];
};

#endif
