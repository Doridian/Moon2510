// A text laid out in a window's place (src/textlayout.cpp): the paragraphs
// whose lines go round a picture, the tabs, and the arrays both take. Only in
// Lost Souls.
#ifndef E2150_TEXTLAYOUT_H
#define E2150_TEXTLAYOUT_H

#include "looks.h"

// A string, as its class's constructor and destructor have it
struct LocalText : public LSType_00715ff0 {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { destroy(); }
};

struct LocalLines : public Class_0073c974 {
    __forceinline LocalLines()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }
    __forceinline ~LocalLines()
    {
        set_vftable(this, &vftable);
        if (field_4)
            FUN_0071e2bc(field_4);
    }
};

inline void destruct_elements(LineCharacters *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00438a10(0);
}

inline void destruct_elements(LSClass_0075a2d4 *elements, int count)
{
    for (; count; count--, elements++)
        elements->LS_0067e690(0);
}

// MFC's Add and RemoveAt of the characters' numbers
__forceinline void add_number(LineCharacters &characters, int number)
{
    int index = characters.field_8;
    characters.FUN_00496090(index + 1, -1, 1);
    characters.field_4[index] = number;
}

__forceinline void remove_number(LineCharacters &characters, int index)
{
    int move = characters.field_8 - (index + 1);
    if (move)
        memcpy(&characters.field_4[index], &characters.field_4[index + 1],
               move * sizeof *characters.field_4);
    characters.field_8--;
}

// And RemoveAt of what has numbers in it
template <class A>
__forceinline void remove_numbers(A &array, int index)
{
    int move = array.field_8 - (index + 1);
    destruct_elements(&array.field_4[index], 1);
    if (move)
        memcpy((void *)&array.field_4[index], &array.field_4[index + 1],
               move * sizeof *array.field_4);
    array.field_8--;
}

// The lines of a paragraph: for each its words, for each word its characters'
// numbers in the image's
class __declspec(novtable) LSClass_0075a3cc {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual LSClass_0075a3cc *LS_0067e770(unsigned flags);  // the deleting destructor

    __forceinline LSClass_0075a3cc()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }
    __forceinline ~LSClass_0075a3cc()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            destruct_elements(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    static const Vftable vftable;

    typedef LSClass_0075a2d4 Element;

    void LS_0067e1b0(int size, int grow, int release);      // MFC's SetSize

    LSClass_0075a2d4 *field_4;          // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The numbers of the characters after one tab
struct LSClass_0074c9c4 : public LineCharacters {
    __forceinline LSClass_0074c9c4() { set_vftable(this, &Class_00731084::vftable); }
};

inline void destruct_elements(LSClass_0074c9c4 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00438a10(0);
}

// Those of each tab, kept from one line to the next
class __declspec(novtable) LSClass_0075a408 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual LSClass_0075a408 *LS_0067e930(unsigned flags);  // the deleting destructor

    __forceinline LSClass_0075a408()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }
    __forceinline ~LSClass_0075a408()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            destruct_elements(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    static const Vftable vftable;

    typedef LSClass_0074c9c4 Element;

    LSClass_0074c9c4 *field_4;          // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A tab: how far from the text's left it is, and what the text after it goes
// by: its left ('l'), its right ('r') or its middle ('c')
struct TextTab {
    int field_0;
    WORD field_4;
};

class __declspec(novtable) LSClass_0075a3dc {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual LSClass_0075a3dc *LS_0067e8f0(unsigned flags);  // the deleting destructor

    __forceinline LSClass_0075a3dc()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }
    __forceinline ~LSClass_0075a3dc()
    {
        array_destruct(this);
    }

    static const Vftable vftable;

    void FUN_0046ae60(int size, int grow, int release);     // MFC's SetSize

    TextTab *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The lines that were broken by a mark, by their number: 1 (MFC's CMap)
class __declspec(novtable) LSClass_0075a3b8 {
public:
    struct Entry {
        Entry *field_0;                 // the next in its bucket, or free
        unsigned field_4;               // the bucket's number
        unsigned field_8;               // the line
        int field_c;
    };

    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual LSClass_0075a3b8 *LS_0067e6f0(unsigned flags);  // the deleting destructor

    LSClass_0075a3b8 *LS_0067e180(int block);   // the constructor
    __forceinline LSClass_0075a3b8(int block) { LS_0067e180(block); }
    __forceinline ~LSClass_0075a3b8()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            for (unsigned i = 0; i < field_8; i++)
                for (Entry *entry = field_4[i]; entry; entry = entry->field_0)
                    ;
        }
        if (field_4)
            FUN_0071e2bc(field_4);
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->FUN_006ffe50();
        field_14 = 0;
        set_vftable(this, &Class_0072b394::vftable);
    }

    static const Vftable vftable;

    Entry *FUN_0056d440();              // NewAssoc, the other maps' of numbers

    // MFC's operator []
    __forceinline int &at(unsigned key)
    {
        unsigned hash = (key >> 4) % field_8;
        Entry *entry = 0;
        if (field_4)
            for (entry = field_4[hash]; entry; entry = entry->field_0)
                if (entry->field_8 == key)
                    break;
        if (!entry) {
            if (!field_4) {
                unsigned count = field_8;
                field_4 = (Entry **)FUN_006f32e0(count * sizeof(Entry *));
                memset(field_4, 0, count * sizeof(Entry *));
                field_8 = count;
            }
            entry = FUN_0056d440();
            entry->field_4 = hash;
            entry->field_8 = key;
            entry->field_0 = field_4[hash];
            field_4[hash] = entry;
        }
        return entry->field_c;
    }

    Entry **field_4;                    // the buckets, or 0
    unsigned field_8;                   // how many: 17
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    Type_006ffe20 *field_14;            // the blocks they come from
    int field_18;                       // how many a block has: 10
};

// A paragraph on its way into an image (0x6c bytes): its characters are put
// where they come, then its lines moved to their side and apart when it ends
class __declspec(novtable) LSClass_0075a3c8 {
public:
    virtual LSClass_0075a3c8 *LS_0067c700(unsigned flags);  // the deleting destructor

    __forceinline LSClass_0075a3c8(Class_0073c8d0 *window, Class_0073c8bc *image) : field_34(10)
    {
        set_vftable(this, &vftable);
        field_30 = 0;
        field_20 = 0;
        field_28 = window;
        field_2c = image;
    }
    __forceinline ~LSClass_0075a3c8()
    {
        set_vftable(this, &vftable);
        if (field_20) {
            LS_0067d3a0();
            LS_0067d110();
            field_20 = 0;
        }
    }

    static const Vftable vftable;

    int LS_0067c7d0(int width, int wrapped);    // the next line begun by the word that didn't fit
                                        // in the last, which is moved there; where that ends
    void LS_0067d110();                 // the lines put under each other
    void LS_0067d3a0();                 // and to their side

    // Where a character of the image is
    __forceinline RECT &place(int number) const { return field_30->field_4[number]->field_8; }
    // All of a line's characters moved to the right
    __forceinline void move(int line, int by)
    {
        for (int i = 0; i < field_58.field_4[line].field_8; i++)
            move_word(line, i, by);
    }
    __forceinline void move_word(int line, int word, int by)
    {
        for (int i = 0; i < field_58.field_4[line].field_4[word].field_8; i++)
            OffsetRect(&place(field_58.field_4[line].field_4[word].field_4[i]), by, 0);
    }
    // Where a line starts
    __forceinline int start(int line) const { return line == 0 ? field_c : field_4; }

    // The image's last character put in the line, in a word of its own after
    // a space
    __forceinline void put(int number, WCHAR character)
    {
        if (iswspace(character))
            character = ' ';
        LSClass_0075a2d4 &line = field_58.field_4[field_50];
        if ((line.field_8 == 0 && character != ' ') || (field_54 == ' ' && character != ' ')) {
            line.LS_0067df40(line.field_8 + 1, -1, 1);
            add_number(line.field_4[line.field_8 - 1], number);
        } else if (character != ' ')
            add_number(line.field_4[line.field_8 - 1], number);
        field_54 = character;
    }
    // On by a character's width; where the next goes
    __forceinline int advance(int width)
    {
        field_10 += width;
        if (field_10 > field_8)
            return LS_0067c7d0(width, 1);
        return field_10;
    }
    // A line ended by a mark; where the next starts
    __forceinline int break_line()
    {
        field_10 = field_4;
        if (field_58.field_4[field_50].field_8) {
            field_34.at(field_50) = 1;
            int last = field_50++;
            field_58.LS_0067e1b0(last + 2, -1, 1);
            if (field_28->LS_004082b0())
                field_2c->field_5c.LS_0067df40(field_2c->field_5c.field_8 + 1, -1, 1);
        }
        return field_4;
    }

    int field_4;                        // where its lines start,
    int field_8;                        // end,
    int field_c;                        // and the first starts
    int field_10;                       // where the next character goes
    int field_14;                       // where they stand; at its end, below it
    int field_18;                       // the height of a line
    int field_1c;                       // the room between two
    int field_20;                       // whether there's one
    WORD field_24;                      // the side its lines go to: 'l', 'r', 'c', or both ('a')
    Class_0073c8d0 *field_28;           // the window
    Class_0073c8bc *field_2c;           // its image
    Class_0073c8c0 *field_30;           // and the image's characters
    LSClass_0075a3b8 field_34;          // the lines a mark ended
    int field_50;                       // the line it's at
    WORD field_54;                      // the last character put there, any space as ' '
    LSClass_0075a3cc field_58;          // the lines
};

#endif
