// The controls (src/widgets.cpp): sliders, scroll bars, progress bars, lists,
// texts to edit, combo boxes and the windows in windows. They derive from
// Class_0073badc (src/window.h); a class declares only the slots after its
// base's, its own functions in the base's slots called through the base's.
#ifndef E2150_WIDGETS_H
#define E2150_WIDGETS_H

#include "window.h"
#include "script.h"
#include "mesh.h"
#include "array.h"

class Class_00734fac;                // src/mission.h

// An array of what it deletes, from the last (0x14 bytes)
template <class T>
class OwnedArray {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);

    typedef T Element;

    T **field_4;                        // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The textures'
class Class_0073ae40 : public OwnedArray<Class_0073ae70> {
public:
    typedef Class_0073ae70 *Element;

    void FUN_0063b300(int size, int grow, int release);     // MFC's SetSize
    Class_0073ae40 *FUN_005edd30(unsigned flags);   // the deleting destructor
    void LS_0067dcf0();                 // the destructor

    static const Vftable vftable;
};

// A font: its characters' places in the images of the fonts' textures, drawn
// there by Windows, twice each: once for a shadow and then in its own colour
// (0x65de70)
struct Type_0065de70 {
#pragma pack(push, 1)
    struct Glyph {
        BYTE field_0;                   // where it is in its texture
        BYTE field_1;
        BYTE field_2;                   // how wide it is, less the shadow
        WORD field_3;                   // its texture, in field_52074; 0xffff the space's
    };
#pragma pack(pop)

    // Made as a file with fonts has it, its name's length read already: 0 if
    // the file's bad
    int FUN_0065de70(class Class_0073d078 *stream, int length);
    int FUN_0065e830(Class_0073ae70 *texture, const BYTE *bits, int x, int y, int width, int height,
                     int bits_width, DWORD color);
    // A character at a point, in this colour, cut to a place unless whole: 0
    // with nothing to draw. blinks and shown (two halves): Class_0073c8ac's.
    // underline: the line under it, not it
    class Class_0073c8ac *FUN_0065e970(DWORD character, int x, int y, const RECT *place, DWORD color,
                                       WORD blinks, DWORD shown, int underline, int whole);
    int LS_0066ff20(DWORD character);   // a character's place found and it's drawn there: the
                                        // first time it's needed
    int LS_006700c0(DWORD character);   // another texture, for this one and those after it
    // Characters drawn by Windows: into their textures, or these pixels, so many across
    int LS_00670290(DWORD first, DWORD last, DWORD *pixels, int across);

    // How far the shadow is, either way
    __forceinline static char size(char offset) { return offset < 0 ? -offset : offset; }
    __forceinline int line() const { return size(field_52065) + field_52060; }

    HDC field_0;                        // what the characters are drawn in by Windows
    HFONT field_4;
    TEXTMETRICA field_8;
    HBITMAP field_40;                   // a character's bits, or 0
    BITMAPINFO *field_44;               // how they're read from it
    DWORD field_48;                     // the characters' colour
    DWORD field_4c;                     // and their shadow's
    int field_50;                       // where the next character goes in the last texture
    int field_54;
    int field_58;                       // how wide the widest is
    Glyph field_5c[0x10000];            // by the UTF-16 character
    unsigned __int64 field_50060[0x400];    // a bit for each: whether it's drawn yet
    int field_52060;                    // the height of a line, less the shadow
    char field_52064;                   // where the shadow is from the characters:
    char field_52065;                   // to the right, and down
    int field_52068;                    // which texture is the last
    int field_5206c;                    // the room all the characters take, in points
    BYTE field_52070;                   // field_8's ascent
    BYTE field_52071;                   // and its descent
    Class_0073ae40 field_52074;         // the textures they're drawn into
};

extern "C" Type_0065de70 **DAT_00a3d304;

// A state's font, or 0
__forceinline Type_0065de70 *Class_0073c898::called_font_first(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.FUN_004961e0(state, &found.field_0);
    int font = found.field_0->field_8.FUN_00494e60();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// What a slider's, a scroll bar's or a progress bar's moves: its thumb
// (0x5c bytes), the same but for the vtable
class Class_0073c02c : public Class_0073c8d0 {
public:
    Class_0073c02c *FUN_00630170(unsigned flags);   // slot 0: the deleting destructor
    Class_0073c8d0 *FUN_006301b0();     // slot 6: the control
    int FUN_006301a0();                 // slot 10: the control's state

    int put(Class_0073c8d0 *control, int left, int top, int right, int bottom,
            Class_0073c898 *look);

    static const Vftable vftable;

    Class_0073c8d0 *field_58;           // the control
};

class Class_0073c0b0 : public Class_0073c02c {      // a progress bar's
public:
    Class_0073c0b0 *FUN_00630e30(unsigned flags);   // slot 0: the deleting destructor

    int LS_0063e1b0(const RECT *place, Class_0073c898 *look, Class_0073c8d0 *control, int upright,
                    float share);       // made: that much of it is drawn
    int LS_0063e270(Class_0073c8bc *made, const Class_0073c8bc *of);    // slot 16

    static const Vftable vftable;

    float field_5c;                     // how much of its piece is shown
    int field_60;                       // whether that's its height
};

class Class_0073c1e8 : public Class_0073c02c {      // the corner between two scroll bars
public:
    int make(RECT rect, Class_0073c8d0 *control, Class_0073c898 *look);

    static const Vftable vftable;
};

// The base of sliders and scroll bars (0x7c bytes; its constructor only
// inline). field_64's bit 16: upright; 17: its end isn't at its start
class Class_0073bf7c : public Class_0073badc {
public:
    Class_0073bf7c *LS_0063ca50();      // the constructor
    virtual float FUN_00630150(float at, int step); // where it can be next to at: a step (1 back,
                                        // -1 on, 0 none) from there
    virtual int FUN_00630160_s43(float at, int last);   // it moved; last: and the mouse let go

    Class_0073bf7c *FUN_0062f660(unsigned flags);   // slot 0: the deleting destructor
    void FUN_0062f6d0();                // the destructor
    int FUN_0062f720(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look, Class_0073c898 *thumb, unsigned where);  // made
    void FUN_0062fa70(float at);        // the thumb put there
    Class_0073c8d0 *FUN_0062faf0(int index);        // slot 7: the thumb
    int FUN_0062fb10(int x, int y);                 // slot 25
    // What a point is on: 0 the thumb, 1 and -1 the first and the last
    // button, 2 and -2 before and after the thumb
    int FUN_0062fb50(int x, int y);
    int FUN_0062fc00(int x, int y, int keys);       // slot 17
    int FUN_0062fd70(int x, int y, int keys);       // slot 18
    int FUN_0062fe90(int x, int y, int keys);       // slot 16

    // The thumb put there, inline
    __forceinline void put(float at)
    {
        if (field_6c != at) {
            field_6c = at;
            int now = (int)(field_70 * field_6c + field_74);
            RECT thumb = field_68->rect();
            if (field_64 & 0x10000)
                field_68->FUN_00667b20(0, now - thumb.top);
            else
                field_68->FUN_00667b20(now - thumb.left, 0);
        }
    }

    // The same with the place it was in cleared first
    __forceinline void put_cleared(float at)
    {
        Type_005d6b60 thumb;
        thumb.FUN_005d6b60();
        if (field_6c != at) {
            field_6c = at;
            int now = (int)(field_70 * at + field_74);
            *(RECT *)&thumb = field_68->field_20;
            if (field_64 & 0x10000)
                field_68->FUN_00667b20(0, now - thumb.top);
            else
                field_68->FUN_00667b20(now - thumb.left, 0);
        }
    }

    static const Vftable vftable;

    Class_0073c8d0 *field_68;           // the thumb
    float field_6c;                     // where it is: 0 to 1
    int field_70;                       // how far it can go, in pixels
    int field_74;                       // where it starts on the screen
    int field_78;                       // what the mouse is pressed on, as 0x62fb50 tells
};

// A scroll bar (0x88 bytes): its values are whole
class Class_0073b7fc : public Class_0073bf7c {
public:
    virtual int FUN_00630580(int value, int last);  // it moved: the window told, by WM_HSCROLL, or
                                        // WM_VSCROLL when it's the last

    Class_0073b7fc *FUN_006301c0();     // the constructor
    int FUN_006301f0(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);     // made
    int FUN_00630310(int value, int redraw);    // its value set: 0 if it's out of its range
    void FUN_006303e0(int low, int high, int redraw);   // its range set
    // The same, drawn, inline
    __forceinline void set(int value)
    {
        if (value >= field_80 && value <= field_84 && field_7c != value) {
            field_7c = value;
            put((float)(value - field_80) / (field_84 - field_80));
            FUN_0065f2c0();
        }
    }
    __forceinline void set_cleared(int value)
    {
        if (value >= field_80 && value <= field_84 && field_7c != value) {
            field_7c = value;
            put_cleared((float)(value - field_80) / (field_84 - field_80));
            FUN_0065f2c0();
        }
    }
    __forceinline void get_range(int &low, int &last) const
    {
        low = field_80;
        last = field_84;
    }
    __forceinline int at() const { return field_7c; }
    __forceinline int is_disabled() const { return field_64 & 1; }
    __forceinline int is_enabled() const { return (BYTE)~field_64 & 1; }
    __forceinline void set_called(int value, int redraw = 1)
    {
        if (value >= field_80 && value <= field_84 && field_7c != value) {
            field_7c = value;
            FUN_0062fa70((float)(value - field_80) / (field_84 - field_80));
            if (redraw)
                FUN_0065f2c0();
        }
    }
    float FUN_006304c0(float at, int step);     // slot 42
    void FUN_00630530(float at, int last);      // slot 43

    static const Vftable vftable;

    int field_7c;                       // its value
    int field_80;                       // the lowest it can be
    int field_84;                       // and the highest
};

// A scroll bar of a control with one or two (0x8c bytes)
class Class_0073c26c : public Class_0073b7fc {
public:
    Class_0073c8d0 *LS_0063fc30();             // slot 6: the control
    void FUN_006320c0(int value, int last);     // slot 44: the control told
    int make(unsigned flags, RECT rect, Class_0073c8d0 *window, class Class_0073c134 *control,
             Class_0073c898 *look);

    static const Vftable vftable;

    class Class_0073c134 *field_88;     // the control
};

// A slider (0x9c bytes; constructor 0x6305e0)
class Class_0073b690 : public Class_0073b7fc {
public:
    Class_0073b690 *FUN_006305e0();     // the constructor
    int FUN_00630620(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);     // made
    void FUN_00630700(int low, int high, int put);  // its range set
    void FUN_006307c0(int value);               // its value set
    float FUN_00630860(float at, int step);     // slot 42
    int FUN_006308d0(float at, int last);       // slot 43: it moved, and the window told

    static const Vftable vftable;

    int field_88;                       // set to 5 for the options' slider of the game's rate
    int field_8c;                       // the same; what reads them isn't found
    int field_90;                       // the lowest its value can be
    int field_94;                       // and the highest
    int field_98;                       // its value
};

// A progress bar (0x80 bytes; constructor 0x630960)
class Class_0073b5e8 : public Class_0073badc {
public:
    Class_0073b5e8 *FUN_00630960();     // the constructor
    Class_0073b5e8 *FUN_006309a0(unsigned flags);   // slot 0: the deleting destructor
    int FUN_00630a10(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);     // made
    void FUN_00630c60(int low, int high);       // its range set
    void FUN_00630d40(int value);               // its value set

    void LS_0063e080(float share);      // the full part made again, that much of the bar

    // Shown, with a value of a most, or hidden without a most
    __forceinline void show(int value, int most)
    {
        if (most > 0) {
            if (visible())
                FUN_0062b3e0(5);
            FUN_00630d40(value * 100 / most);
        } else if (!visible())
            FUN_0062b3e0(0);
    }

    static const Vftable vftable;

    Class_0073c8d0 *field_68;           // the part that's full
    int field_6c;                       // the value it's empty at
    int field_70;                       // and full at
    int field_74;                       // its value
    int field_78;
    int field_7c;                       // its length in pixels
};

// A control with scroll bars (0x78 bytes; constructor 0x630e60)
class Class_0073c134 : public Class_0073badc {
public:
    virtual void FUN_00631eb0(Class_0073b7fc *bar, int value, int last);    // a bar moved
    virtual int FUN_00630160_s43(int value, int last);  // across
    virtual int FUN_00630160_s44(int value, int last);  // up or down

    Class_0073c134 *FUN_00630e60();     // the constructor
    Class_0073c134 *FUN_00630e90(unsigned flags);   // slot 0: the deleting destructor
    void FUN_00630f50();                // the destructor
    void destroy();
    void focus_on(Class_0073c8d0 *child);   // the one with the focus set
    int FUN_00630ff0(unsigned flags, const RECT *rect, Class_0073c898 *look, Class_0073c8d0 *window,
                      int id, unsigned where);  // made
    // The bar across, and the upright one: its range set, and made or taken away as it has to be
    int FUN_00631020(int low, int high);
    int FUN_00631710(int low, int high);
    Class_0073c8d0 *FUN_00631e00(int index);        // slot 7: the bars and the corner
    Class_0073c8d0 *FUN_00631e50(int x, int y);     // slot 15
    int FUN_00631ee0(int x, int y, int keys);       // slot 18
    int FUN_00631f20(int focus);                    // slot 26
    Class_0073c8d0 *FUN_00631fa0(int *captured);    // slot 28
    void FUN_00631fc0(Class_0073c8d0 *child, int capture);  // slot 29
    RECT FUN_00632030();                            // slot 30: without the bars
    void FUN_00632080(RECT *rect);                  // slot 31

    static const Vftable vftable;

    Class_0073b7fc *field_68;           // the bar across, or 0
    Class_0073b7fc *field_6c;           // the upright one, or 0
    Class_0073c8d0 *field_70;           // the corner between them, or 0
    Class_0073c8d0 *field_74;           // the one with the focus, or 0
};

// A line of a list (0x64 bytes)
class Class_0073c320 : public Class_0073c8d0 {
public:
    Class_0073c320 *FUN_006320f0(unsigned flags);   // slot 0: the deleting destructor
    int FUN_00632190();                 // slot 10: its state, or -1 when it's hidden
    const WCHAR *FUN_00632140();         // slot 11: its text
    unsigned FUN_00632150();            // slot 12: how its text is drawn
    void show(const RECT *rect, Class_0073c898 *look, const WCHAR *text, int hidden, BYTE data,
             unsigned tabs, unsigned plain, int across);

    static const Vftable vftable;

    LSType_00715ff0 field_58;             // its text
    int field_5c;                       // how far it's scrolled across
    DWORD field_60;                     // bits; 0: not selected, 14: hidden
};

// A list's lines on the screen
class Class_0073b96c : public WindowArray<Class_0073c320> {
public:
    virtual Class_0073b96c *FUN_0063b140(unsigned flags);  // the deleting destructor

    static const Vftable vftable;
};

// The room each of a list's texts takes, an array (0x14 bytes)
class LSClass_00759ce0 {
public:
    virtual unsigned FUN_00404110();
    virtual void FUN_00404120();
    virtual void FUN_00404120_s2();

    void LS_0067ece0(int size, int grow, int release);  // MFC's SetSize
    LSClass_00759ce0 *LS_0064a9a0(unsigned flags);  // slot 3: the deleting destructor

    static const Vftable vftable;

    SIZE *field_4;                      // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Strings, an array (0x14 bytes)
class LSClass_00759cf0 {
public:
    virtual unsigned FUN_00404110();
    virtual void FUN_00404120();
    virtual void FUN_00404120_s2();
    virtual LSClass_00759cf0 *LS_0064a950(unsigned flags);  // the deleting destructor

    __forceinline int count() const { return field_8; }
    __forceinline LSType_00715ff0 &at(int index) const { return field_4[index]; }
    void FUN_004095a0(int size, int step, int free);    // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        FUN_006ffd10(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
    void FUN_0063adf0(int index, LSType_00715ff0 text, int count);    // InsertAt: it takes the text

    static const Vftable vftable;

    LSType_00715ff0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A list (0xe8 bytes; constructor 0x6321b0). field_64's bits 20 and 21: how
// it's selected from: 0 one line, 1 none, 2 any, each turned by a click, 3
// any, with Shift and Ctrl; 23 and 24: scrolled by the mouse with its right
// button, pressed and moved; 25: it can't have the focus
class Class_0073b8b0 : public Class_0073c134 {
public:
    virtual void FUN_00635550(int message, int param);  // the window told
    virtual int FUN_00634dc0(int line);     // a line selected, or none by -1: the line, or -1

    Class_0073b8b0 *FUN_006321b0();     // the constructor
    Class_0073b8b0 *FUN_00632250(unsigned flags);   // slot 0: the deleting destructor
    int FUN_006323a0(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);     // made, by the flags' bits
    void FUN_006324d0(int on);          // field_64's bit 27
    unsigned FUN_00632500(int enable);              // slot 40
    void FUN_006325b0(Class_0073c8d0 *child, int capture);  // slot 29
    Class_0073c8d0 *FUN_00632650(int index);        // slot 7: the lines, then the bars
    int FUN_006326d0(int line, const WCHAR *text, BYTE data);    // a line added: 0 if it can't be
    __forceinline int add_last(const WCHAR *text)
    {
        return FUN_006326d0(field_78.field_8, text, 0);
    }
    __forceinline void append(const WCHAR *text, int data)
    {
        FUN_006326d0(field_78.field_8, text, data);
    }
    // A line added at an index (the end with -1), in a colour
    __forceinline void insert(int index, const WCHAR *text, int colour)
    {
        FUN_006326d0(index != -1 ? index : field_78.field_8, text, colour);
    }
    void FUN_004090b0(int index, const WCHAR *text, int colour);   // insert, out of line
    int FUN_006331e0(int line);         // a line taken out
    int FUN_00633b60(int line);         // scrolled until a line shows
    void FUN_00633cb0(const RECT *rect, Class_0073c898 *look);  // the lines made again
    int FUN_006340e0(int x, int y, int keys);       // slot 16
    int FUN_00634390(int x, int y, int keys);       // slot 17
    int FUN_00634750(int x, int y, int keys);       // slot 18
    int FUN_006347a0(int x, int y, int keys);       // slot 22
    int FUN_00634850(int x, int y, int keys);       // slot 20
    int FUN_006348e0(int key, int keys);            // slot 23
    int LS_006425c0(int x, int y, int turned, int keys);    // Lost Souls' slot 21: the wheel
    int LS_00642d10(int x, int y, int keys);        // its slots 24 and 26
    int LS_00642d30(int x, int y, int keys);        // its slot 27
    int scroll(int line, int room);
    void mark(int line, int select);
    void mark_all(int &line, const int &from, int past, int select);
    // Whether a line's marked, when several can be, or -1
    __forceinline int marked(int line) const
    {
        return line >= 0 && line < field_78.count() ? field_a0.field_4[line] : -1;
    }
    int FUN_00634b80(int focus);                    // slot 26
    int FUN_00634ca0(int line, int last);           // slot 44: scrolled to a line
    int FUN_00634d80(int x, int last);              // slot 43: scrolled across
    void show_selected(int line, int select);
    int FUN_00634ec0(int line, int select);     // a line, or all by -1, selected or not
    int FUN_00635000(int line, LSType_00715ff0 *text);    // a line's text: its length, or -1
    int LS_006436b0(int line, Type_006fe590 *text);     // the same, in bytes
    int LS_006437e0(Class_00734fac *lines);     // lines of bytes added at the end: 0 if one can't be
    void LS_00641a50(int width);        // this wide, and as high as all its lines
    int FUN_00635070(LSClass_00759cf0 *lines);    // lines added at the end
    void FUN_006350c0();                // emptied
    int LS_006401e0(int *room);         // how many lines fit from the first shown, and the
                                        // height of them all
    int bar_changed();
    void show_line(int index, const RECT *client, Class_0073c898 *look, BYTE data);
    int FUN_00635130(int after, const WCHAR *text);  // the next line that starts with the text
    int find(int after, const WCHAR *text);
    int FUN_006351d0(int after, const WCHAR *text);  // or is it, whatever the case
    int FUN_00635260(int after, const WCHAR *text);  // the same, and selected
    void FUN_00635320(int line);        // scrolled to a line
    int FUN_006354a0(const POINT *point);   // the line at a point, or -1

    const WCHAR *text(int line);
    // The line selected, when it's one at a time
    __forceinline int chosen()
    {
        return field_64 & 0x300000 ? -1 : field_c8;
    }
    int FUN_00409090();                 // the next, out of line
    // The same, or -1 when it isn't one of its lines either
    __forceinline int selection()
    {
        return !(field_64 & 0x300000) && field_c8 >= 0 ? field_c8 : -1;
    }
    // Whether a line is selected
    __forceinline int is_marked(int line)
    {
        int mode = field_64 & 0x300000;
        return mode >= 0x200000 && field_a0.field_4[line] || mode >= 0 && field_c8 == line;
    }
    // Whether a line is one of those on the screen
    __forceinline int is_shown(int line)
    {
        return line >= field_e0 && line < field_cc.field_8 + field_e0;
    }

    static const Vftable vftable;

    LSClass_00759cf0 field_78;            // the lines' texts
    LSClass_00759ce0 field_8c;          // and their sizes, without the look's bits
    Class_00751cc0 field_a0;            // whether each is selected
    Class_00751cc0 field_b4;
    int field_c8;                       // the line that's selected last, or -1
    Class_0073b96c field_cc;            // the lines on the screen
    int field_e0;                       // the first of them
    WORD field_e4;                      // where the right button was pressed
    WORD field_e6;
};

class Class_0073b744;

// A combo box's list (0xec bytes)
class Class_0073c3d4 : public Class_0073b8b0 {
public:
    Class_0073c3d4 *LS_00643df0();      // the constructor
    int FUN_00635590(const RECT *rect, Class_0073c8d0 *window, Class_0073b744 *box, int shown,
                     int disabled, int a, int b, int c, Class_0073c898 *look);  // made
    Class_0073c8d0 *FUN_00635610();                 // slot 6: the combo box
    int FUN_00635620(int x, int y, int keys);       // slot 17
    int FUN_00635650(int key, int keys);            // slot 23
    void FUN_00635690(int message, int param);      // slot 45: the combo box told

    static const Vftable vftable;

    Class_0073b744 *field_e8;           // the combo box
};

// A text to edit (0x90 bytes; constructor 0x6356c0). field_64's bit 25: it
// can only be read, 26: it's a password, 20 and 21: how it's set
class Class_0073b97c : public Class_0073c134 {
public:
    virtual int FUN_00637e20(int message, int param);   // the window told

    Class_0073b97c *FUN_006356c0();     // the constructor
    int FUN_006357c0(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);     // made
    Class_0073b97c *FUN_00637e60(unsigned flags);   // slot 0: the deleting destructor
    void FUN_00635700();                // the destructor
    void FUN_00635b90(int on);          // field_64's bit 19: no bar across
    const WCHAR *FUN_00635bc0();                     // slot 11: the text, or asterisks
    unsigned FUN_00635d80();                        // slot 12
    unsigned FUN_00635df0();                        // slot 13
    void FUN_00635e70(Class_0073c8d0 *child, int capture);  // slot 29
    int FUN_00635f10(int x, int y, int keys);       // slot 17: the caret put there
    int FUN_00635f90(int x, int y, int keys);       // slot 21
    int FUN_00635ff0(int key, int keys);            // slot 23
    int FUN_00636a50(int focus);                    // slot 26
    int FUN_00636b70(int lines, int last);        // slot 44: scrolled to a line
    int FUN_00636c80(short x, int last);            // slot 43: scrolled across
    int FUN_00636ca0(const WCHAR *text);             // slot 37: the text set
    const WCHAR *FUN_00636d50();                     // slot 36
    int FUN_00636d60(const WCHAR *text);     // the selection replaced: where it ends
    void FUN_00637120(int bars);        // scrolled until the caret shows; bars: made as they need be
    void FUN_00637980();                // what's selected removed
    void FUN_00637b10();                // what's selected copied to the clipboard
    void FUN_00637c20();                // the clipboard's text put in
    int FUN_006661e0(int x, int y);     // the character at a point, or -1
    SIZE LS_00644670();                 // how far the caret is from the text's start
    // A text to read (field_64's bit 27) is dragged with the right or the
    // middle button, and turned by the wheel; Lost Souls' slots
    int LS_00644bf0();                              // 18: the bar moved to where its text scrolled
    int LS_00644ce0(int x, int y, int keys);        // 20: the mouse moved
    int LS_00645100(int x, int y, int turned, int keys);    // 21
    int LS_00645330(int x, int y, int keys);        // 24 and 25: the right button
    int LS_006453b0(int x, int y, int keys);
    int LS_00645490(int x, int y, int keys);        // 26 and 27: the middle one
    int LS_00645510(int x, int y, int keys);
    __forceinline int let_go(int message, int x, int y, int keys);
    __forceinline void scroll_to(int line);
    __forceinline int line_height();

    static const Vftable vftable;

    int field_78;                       // the caret, or -1 for none
    int field_7c;                       // what's selected: from
    int field_80;                       // to, -1 with nothing
    short field_84;                     // how far it's scrolled
    short field_86;
    int field_88;
    LSType_00715ff0 field_8c;             // the text
    int field_90;                     // bits; 18: a button that drags it's pressed, 19: it's dragged
    WORD field_94;                    // where it was pressed
    WORD field_96;
};

// A combo box's text (0x9c bytes)
class Class_0073c490 : public Class_0073b97c {
public:
    int make(const RECT *rect, Class_0073c8d0 *window, Class_0073b744 *box, unsigned style,
             int disabled, int a, Class_0073c898 *look);
    Class_0073b744 *FUN_00637f40();                 // slot 6: the combo box
    void FUN_00637f50(int message, int param);      // slot 45: the combo box told

    static const Vftable vftable;

    Class_0073b744 *field_98;           // the combo box
};

// A combo box (0x7c bytes; constructor 0x637f70). field_64's bits 16 and 17:
// 2 or 3 when its list drops down, 18: field_74 keeps the mouse
class Class_0073b744 : public Class_0073badc {
public:
    virtual int FUN_00639220(int message, int param);   // told by its list
    virtual int FUN_006392d0(int message, int param);   // by its text
    virtual int FUN_00639370(int value, int last);      // by its button
    virtual int FUN_006391b0(int line);     // a line of its list chosen: it, or -1

    Class_0073b744 *FUN_00637f70();     // the constructor
    int FUN_00638060(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);         // made
    Class_0073b744 *FUN_00637fa0(unsigned flags);   // slot 0: the deleting destructor
    void FUN_00638c60(Class_0073c8d0 *child, int capture);  // slot 29
    Class_0073c8d0 *FUN_00638da0(int *captured);    // slot 28
    int FUN_00638dc0(int x, int y);                 // slot 14
    unsigned FUN_00638df0(int enable);              // slot 40
    int FUN_00638e90(int x, int y, int keys);       // slot 17
    int FUN_00638f10(int x, int y, int keys);       // slot 18
    int FUN_00638f40(int x, int y, int keys);       // slot 21
    int FUN_00638f70(int x, int y, int keys);       // slot 16
    int FUN_00638fa0(int key, int b);               // slot 23
    int FUN_00638fd0(int key, int b);               // slot 24
    int FUN_00639000(int focus);                    // slot 26
    Class_0073c8d0 *FUN_006390e0(int index);        // slot 7
    Class_0073c8d0 *FUN_00639120(int x, int y);     // slot 15
    const WCHAR *FUN_00639180();                     // slot 36: its text's
    int FUN_00639190(const WCHAR *text);             // slot 37: the same

    int LS_006487f0(int x, int y, int turned, int keys);    // Lost Souls' slot 21: the wheel's

    static const Vftable vftable;

    // Whether its list drops down
    __forceinline int drops()
    {
        return (field_64 & 0x30000) == 0x20000 || (field_64 & 0x30000) == 0x30000;
    }

    Class_0073c490 *field_68;           // its text
    Class_0073c3d4 *field_6c;           // its list
    Class_0073badc *field_70;           // its button, or 0
    Class_0073c8d0 *field_74;           // the one with the focus, or 0
    BYTE unknown_78[4];
};

// A button's part (0x38 bytes): its state is the button's
class Class_0073bb84 : public Class_0073c02c {
public:
    Class_0073bb84 *FUN_0062b910(unsigned flags);   // slot 0: the deleting destructor

    static const Vftable vftable;
};

// A control with a text (0x6c bytes), the button's and the texts' base
class Class_0073ba34 : public Class_0073badc {
public:
    Class_0073ba34 *FUN_0062bd00(unsigned flags);   // slot 0: the deleting destructor
    __forceinline void construct_text();
    Class_0073ba34 *LS_006384e0();      // the constructor
    int FUN_0062b940(const WCHAR *text, unsigned flags, const RECT *rect, Class_0073c898 *look,
                     Class_0073c8d0 *window, int id, unsigned where);   // made
    __forceinline int set_and_make(const WCHAR *text, unsigned flags, const RECT *rect,
                                   Class_0073c898 *look, Class_0073c8d0 *window, int id,
                                   unsigned where);
    const WCHAR *FUN_0062baa0();                     // slots 11 and 36: its text
    unsigned FUN_0062b9d0();                        // slot 12
    int FUN_0062ba20(const WCHAR *text);             // slot 37
    unsigned FUN_0062bc60(unsigned style);  // its bits for how a style sets the text

    static const Vftable vftable;

    LSType_00715ff0 field_68;             // its text
};

// A text (0x48 bytes; constructor 0x62bab0)
class Class_0073b310 : public Class_0073ba34 {
public:
    Class_0073b310 *FUN_0062bab0();     // the constructor
    Class_0073c8d0 *LS_00638ad0(int x, int y);      // slot 15: it, if it takes the mouse (bit 22)
    int LS_00638b10(int x, int y, int keys);        // slot 20
    unsigned LS_00638b30();             // slot 12
    int FUN_0062baf0(const WCHAR *text, unsigned flags, const RECT *rect, Class_0073c8d0 *window,
                     int id, Class_0073c898 *look);     // made
    int LS_00638770(const char *text, unsigned flags, const RECT *rect, Class_0073c8d0 *window,
                    int id, Class_0073c898 *look);      // the same, from a text of bytes
    __forceinline int make(const WCHAR *text, unsigned style, const RECT *rect,
                           Class_0073c8d0 *window, int id, Class_0073c898 *look);

    static const Vftable vftable;
};

// Two more texts, which nothing derives from: one whose slot 16 answers
// 0x10f, and one made as the text above (0x6596e0) and always set with 0x20
// of slot 12's bits
class Class_0073bc08 : public Class_0073ba34 {
public:
    Class_0073bc08 *FUN_0062bcc0();     // the constructor
    int FUN_0062bda0(int x, int y, int keys);       // slot 16

    static const Vftable vftable;
};

class Class_0073bcb0 : public Class_0073b310 {
public:
    Class_0073bcb0 *FUN_0062bdb0();     // the constructor
    unsigned FUN_0062bdf0();                        // slot 12

    static const Vftable vftable;
};

// A texture held, as an argument by value
struct Type_0063ac90 {
    __forceinline Type_0063ac90() : field_0(0) {}
    Type_0063ac90(const Type_0063ac90 &other);
    Type_0063ac90 *FUN_0063ac90(const Type_0063ac90 *other);    // the same, by its name
    __forceinline ~Type_0063ac90()
    {
        if (field_0)
            field_0->FUN_005ed2c0();
    }

    Class_0073ae70 *field_0;
};

// An image's colour, 1 the whole, and which of its texture's images it's
// drawn with
struct ImageColour {
    float field_0;                      // the argument's bits 24 to 31,
    float field_4;                      // 8 to 15,
    float field_8;                      // 16 to 23
    float field_c;                      // and 0 to 7
};

struct ImageParts {
    int field_0;                        // the flags' bits 4 to 7,
    int field_4;                        // 0 to 3
    int field_8;                        // and 8 to 11, 1 for none
};

// An image (0x88 bytes)
class Class_0073b474 : public Class_0073badc {
public:
    virtual int FUN_0062c260();         // drawn anew, after a change of what follows

    Class_0073b474 *FUN_0062be40();     // the constructor
    // The same, by the file's name in bytes
    int LS_00638c90(const Type_006fe590 *file, unsigned flags, int a, const RECT *rect,
                    Class_0073c8d0 *window, int id);
    int FUN_0062bec0(const WCHAR *file, unsigned flags, int a, const RECT *rect,
                     Class_0073c8d0 *window, int id);   // made of a file
    int FUN_0062c020(Type_0063ac90 texture, unsigned flags, unsigned colour, const RECT *rect,
                     Class_0073c8d0 *window, int id);   // or of a texture
    // Another texture, or 0; and its colour and which of its images, or 0
    void FUN_0062c1b0(Class_0073ae70 *texture, const ImageColour *colour,
                      const ImageParts *parts);
    Class_0073b474 *FUN_0062be60(unsigned flags);   // slot 0: the deleting destructor

    static const Vftable vftable;

    ImageColour field_68;
    ImageParts field_78;                // 1s for a texture of one image
    Class_0073ae70 *field_84;           // the texture drawn, or 0
};

// What plays a movie on a texture (0x28 bytes); only what our code calls
struct Type_00677620 {
    Type_00677620 *FUN_00677620();      // the constructor
    void FUN_00677640();                // the destructor
    int FUN_006776f0(Class_0073ae70 *texture);      // its picture put on it: 0 once it's over
    int FUN_00677800(const char *file); // a file opened
    int FUN_00678720(int on);           // run, or stopped
    float FUN_00678770();               // where in it it is, 0 to 1,
    int FUN_006787b0(float at);         // and put there
    void FUN_00678800();                // all it holds let go of

    int field_0;
    int field_4;
    int field_8;
    int field_c;
    int field_10;
    BYTE unknown_14[0x14];
};

// A movie (0xb0 bytes). field_64's bit 17: it starts again at its end
class Class_0073b3c8 : public Class_0073b474 {
public:
    Class_0073b3c8 *FUN_0062c280();     // the constructor
    Class_0073b3c8 *FUN_0062c2b0(unsigned flags);   // slot 0: the deleting destructor
    int FUN_0062c320(const char *file, unsigned flags, unsigned colour, const RECT *rect,
                     Class_0073c8d0 *window, int id);   // made
    void FUN_0062c490(int a);           // slot 5: drawn; the window's told once it's over

    static const Vftable vftable;

    Type_00677620 field_88;
};

// A button (0x84 bytes; constructor 0x62c570). field_64's bit 2: it's
// pressed by the mouse, 3: it's on, 16 to 18: what it is, 4 one of a group of
// which one is on, 19: it turns itself on and off
class Class_0073b264 : public Class_0073ba34 {
public:
    virtual int FUN_0062e230(int message, int param);   // the window told

    Class_0073b264 *FUN_0062c570();     // the constructor
    // Made, with the window's extended style, and by one without it, which calls it
    int LS_00639840(const WCHAR *text, unsigned style, unsigned extended, const RECT *rect,
                     Class_0073c8d0 *window, int id, Class_0073c898 *look);
    int LS_00639810(const WCHAR *text, unsigned flags, const RECT *rect, Class_0073c8d0 *window,
                    int id, Class_0073c898 *look);
    int FUN_0062c660(const char *text, unsigned flags, const RECT *rect, Class_0073c8d0 *window,
                    int id, Class_0073c898 *look);      // the same, from a text of bytes
    Class_0073b264 *FUN_0062f570(unsigned flags);   // slot 0: the deleting destructor
    void FUN_0062d470(int pressed);     // shown pressed, or not
    int FUN_0062d460();                 // whether it is
    // A bit of its and of the button in it, set or cleared
    __forceinline void change_both(DWORD bit, int on)
    {
        if (field_6c)
            field_6c->change_bits(bit, on);
        change_bits(bit, on);
    }
    __forceinline void change_both_called(DWORD bit, int on)
    {
        if (field_6c)
            field_6c->change_bits_called(bit, on);
        change_bits_called(bit, on);
    }

    void FUN_0062c5c0();                            // slot 33: closed
    const WCHAR *FUN_0062d690();                     // slot 36
    int FUN_0062d5a0(const WCHAR *text);             // slot 37
    int FUN_0062d580();                             // slot 39: whether it's one of a group
    Class_0073c8d0 *FUN_0062e120(int index);        // slot 7: the button in it, then its parts
    int FUN_0062d780(int x, int y);                 // slot 14
    int FUN_0062dd10(int x, int y, int keys);       // slot 16
    int FUN_0062d820(int x, int y, int keys);       // slot 17
    int FUN_0062d9c0(int x, int y, int keys);       // slot 18
    int FUN_0062df00(int key, int b);               // slot 23
    int FUN_0062df20(int key, int b);               // slot 24
    int FUN_0062df50(int key);                      // slot 35
    unsigned FUN_0062e150(int enable);              // slot 40

    static const Vftable vftable;

    Class_0073b264 *field_6c;           // a button in it, counted
    Class_0073c8d0 *field_70[4];        // its parts, counted
    int field_80;                       // its key, or -1
};

// A mesh drawn with a button's (0x28 bytes)
class LSClass_007595ac : public Class_0073d168 {
public:
    LSClass_007595ac *LS_0063c580(unsigned flags);  // slot 0: the deleting destructor

    static const Vftable vftable;

    Class_0073ae94 *field_8;
    float field_c;                      // where it is, or how it's turned
    float field_10;
    float field_14;
    float field_18;
    float field_1c;
    float field_20;
    int field_24;                       // whether the mouse is on it, as it was drawn last
};

// One held
struct LSType_0063c3c0 {
    __forceinline LSType_0063c3c0() : field_0(0) {}
    __forceinline void set(LSClass_007595ac *mesh);
    void FUN_006cde90();                // let go of (Type_006cde90's, the same code)

    LSClass_007595ac *field_0;
};

// Those by their number: an MFC CMap (vtable 0x73be04)
class Class_0073be04 {
public:
    struct Entry {
        Entry *field_0;                 // the next in its bucket, or free
        unsigned field_4;               // the bucket's number
        unsigned field_8;               // the mesh's
        LSType_0063c3c0 field_c;
    };

    Entry *LS_0064a7b0() const;         // MFC's GetStartPosition: -1, or 0 without any
    void LS_0064a7c0(Entry *&position, unsigned &number, LSType_0063c3c0 &mesh) const;  // and
                                        // GetNextAssoc

    __forceinline Entry *entry(unsigned number, unsigned &bucket) const;
    __forceinline LSClass_007595ac *lookup(unsigned number) const;
    __forceinline LSType_0063c3c0 &at(unsigned number);
    __forceinline Entry *new_entry();
    __forceinline void remove(unsigned number);
    __forceinline void remove_all();

    static const Vftable vftable;

    Class_0073be04 *LS_0064a780(int block);     // the constructor
    Class_0073be04 *FUN_0063b080(unsigned flags);   // slot 3: the deleting destructor

    BYTE unknown_00[4];                 // its vtable
    Entry **field_4;                    // the buckets, or 0
    unsigned field_8;                   // how many: 17
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    struct Type_006ffe20 *field_14;     // the blocks they come from (src/collection.h)
    int field_18;                       // how many a block has: 10
};

// A button with a mesh in it (0xf0 bytes; constructor 0x62e270)
class Class_0073bd58 : public Class_0073b264 {
public:
    Class_0073bd58 *FUN_0062e270();     // the constructor
    int FUN_0062e490(unsigned flags, const RECT *rect, Class_0073c8d0 *window, int id,
                     Class_0073c898 *look);     // made
    // The meshes it draws, nine, each counted; then what they look like and
    // where from
    void FUN_0062ec80(Class_0073ae94 **meshes, int colour, float a, float b, float c, float d,
                      float e);
    void FUN_0062ed00(float a, float b, float c);   // how it turns
    void FUN_0062ed50(int colour, float a, float b, float c, float d, float e);     // 0x62ec80's
                                        // without its meshes
    void FUN_0062ed90(float a, float b, float c);   // how it's turned
    void FUN_0062edc0(float *a, float *b, float *c);    // the same, or by now while it turns
    Class_0073bd58 *FUN_0062e2f0(unsigned flags);   // slot 0: the deleting destructor
    Class_0073c8d0 *FUN_0062ee40(int index);        // slot 7: the window the mesh is in
    void FUN_0062e5b0(int how);                     // slot 5: drawn

    static const Vftable vftable;

    // More meshes with it, by a number: one put in, where and how it's turned
    void FUN_0062ee60(unsigned index, Class_0073ae94 *mesh, float a, float b, float c, float d,
                      float e, float f);
    void FUN_0062f060(unsigned index);  // and taken out,
    int FUN_0062f1c0(unsigned index);   // whether the mouse is on it,
    void FUN_0062f230(unsigned index, float a, float b, float c);   // and moved

    Class_0073b1bc *field_84;           // the window the mesh is in
    Class_0073ae94 *field_88[9];        // the meshes
    float field_ac[5];
    float field_c0[3];
    int field_cc;
    int field_d0;                     // 0 as they're set (0x62ed50)
    Class_0073be04 field_d4;            // the meshes with it, by their numbers
};

// A combo box's button (0x88 bytes)
class Class_0073bed0 : public Class_0073b264 {
public:
    int make(const RECT *rect, Class_0073c8d0 *window, Class_0073b744 *box, int disabled,
             Class_0073c898 *look);
    Class_0073b744 *FUN_0062f630();                 // slot 6: the combo box
    void FUN_0062f640(int message, int param);      // slot 42: the combo box told

    static const Vftable vftable;

    Class_0073b744 *field_84;           // the combo box
};

// A page's label (0x64 bytes)
class Class_0073c548 : public Class_0073c8d0 {
public:
    virtual int FUN_0063a400(int id);   // pressed, if this is its id

    Class_0073c548 *FUN_0063a770(unsigned flags);   // slot 0: the deleting destructor
    int FUN_0063a3d0();                 // slot 10: its state: 1 while its page is shown
    const WCHAR *FUN_0063a3f0();         // slot 11: its text

    static const Vftable vftable;

    Class_0073b520 *field_58;           // the tabs
    LSType_00715ff0 field_5c;             // its text
    int field_60;                       // its id, or -1
};

// The window a button opens (0x6c bytes; 0x62e490 makes it, and the button
// keeps it at +0x60); only two of its slots are here
class Class_0073be14 : public Class_0073b1bc {
public:
    void FUN_0062f4d0(int a);           // slot 5: its children drawn
    int FUN_0062f510(int show);         // slot 35: Class_0073c5d0's, the same code

    static const Vftable vftable;

    Class_0073bd58 *field_90;         // the button
};

// A window in another (0x94 bytes; constructors 0x63a450, 0x63a4a0)
class Class_0073c5d0 : public Class_0073b1bc {
public:
    Class_0073c5d0 *FUN_0063a450();                 // the constructor
    Class_0073c5d0 *FUN_0063a4a0(int a, Class_0073c898 *look);  // the same, and made
    __forceinline void construct();
    int FUN_0063a510(unsigned style, const RECT *rect, Class_0073c898 *look);  // made
    Class_0073c8d0 *FUN_0062f4c0();                 // slot 6
    // The tabs, as its code asks for them: through slot 6
    __forceinline Class_0073b520 *tabs() { return (Class_0073b520 *)FUN_0049bd90(); }
    void FUN_0063a540(Class_0073c8d0 *child, int capture);      // slot 29
    int FUN_0063a690(int show);                     // slot 35
    int FUN_0063a6f0(int message, int id, int param);   // slot 37: the outermost window told

    static const Vftable vftable;

    Class_0073c8d0 *field_90;           // the window it's in
};

// The fonts' look-ups (src/window.h)
__forceinline Type_0065de70 *Class_0073c898::found_font(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

__forceinline Type_0065de70 *Class_0073c898::found_font_first(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int font = found.field_0->field_8.FUN_00494e60();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

__forceinline Type_0065de70 *Class_0073c898::found_font_called(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.FUN_004961e0(state, &found.field_0);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

__forceinline Type_0065de70 *Class_0073c898::found_font_freed(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    if (found.field_0)
        found.field_0->FUN_00462c20();
    return made;
}

__forceinline Type_0065de70 *Class_0073c898::found_font_let_go(WORD state)
{
    Type_006cde90 found;
    found.field_0 = 0;
    field_10.find(state, found);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.let_go();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.let_go();
    return made;
}

// A text's size in a font
extern "C" SIZE __stdcall FUN_00665980(const WCHAR *text, unsigned flags, Type_0065de70 *font,
                                       int width, int *at);
// And of a text of bytes
extern "C" SIZE __stdcall LS_00678500(const char *text, unsigned flags, Type_0065de70 *font,
                                      int width, int *at);

// Nine meshes held; let go of from the last
struct NineMeshes {
    __forceinline NineMeshes() { memset(field_0, 0, sizeof field_0); }
    __forceinline void drop()
    {
        Class_0073ae94 **end = &field_0[9];
        for (int i = 9; i; i--)
            if (*--end)
                (*end)->FUN_005efa20();
    }

    Class_0073ae94 *field_0[9];
};

#endif
