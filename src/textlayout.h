// A text laid out in a window's place (src/textlayout.cpp): the paragraphs
// whose lines go round a picture, the tabs, and the arrays both take. Only in
// Lost Souls.
#ifndef E2150_TEXTLAYOUT_H
#define E2150_TEXTLAYOUT_H

#include "looks.h"

// A string, as its class's constructor and destructor have it
struct LocalText : public WideText {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { destroy(); }
};

struct LocalLines : public TextLineArray {
    __forceinline LocalLines()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }
    __forceinline ~LocalLines()
    {
        set_vftable(this, &vftable);
        if (elements)
            deallocate(elements);
    }
};

inline void destruct_elements(LineCharacters *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

inline void destruct_elements(LineCharactersArray *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// MFC's Add and RemoveAt of the characters' numbers
__forceinline void add_number(LineCharacters &characters, int number)
{
    int index = characters.count;
    characters.FUN_00496090(index + 1, -1, 1);
    characters.elements[index] = number;
}

__forceinline void remove_number(LineCharacters &characters, int index)
{
    int move = characters.count - (index + 1);
    if (move)
        memcpy(&characters.elements[index], &characters.elements[index + 1],
               move * sizeof *characters.elements);
    characters.count--;
}

// And RemoveAt of what has numbers in it
template <class A>
__forceinline void remove_numbers(A &array, int index)
{
    int move = array.count - (index + 1);
    destruct_elements(&array.elements[index], 1);
    if (move)
        memcpy((void *)&array.elements[index], &array.elements[index + 1],
               move * sizeof *array.elements);
    array.count--;
}

// The lines of a paragraph: for each its words, for each word its characters'
// numbers in the image's
class __declspec(novtable) WordLineArrayBase {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual WordLineArrayBase *deleting_destructor(unsigned flags);  // the deleting destructor

    __forceinline WordLineArrayBase()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }
    __forceinline ~WordLineArrayBase()
    {
        set_vftable(this, &vftable);
        if (elements) {
            destruct_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    static const Vftable vftable;

    typedef LineCharactersArray Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    LineCharactersArray *elements;      // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The numbers of the characters after one tab
struct TabCharacters : public LineCharacters {
    __forceinline TabCharacters() { set_vftable(this, &WordArray::vftable); }
};

inline void destruct_elements(TabCharacters *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// Those of each tab, kept from one line to the next
class __declspec(novtable) TabCharactersArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual TabCharactersArray *deleting_destructor(unsigned flags);  // the deleting destructor

    __forceinline TabCharactersArray()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }
    __forceinline ~TabCharactersArray()
    {
        set_vftable(this, &vftable);
        if (elements) {
            destruct_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    static const Vftable vftable;

    typedef TabCharacters Element;

    TabCharacters *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A tab: how far from the text's left it is, and what the text after it goes
// by: its left ('l'), its right ('r') or its middle ('c')
struct TextTab {
    int tab_place;
    WORD field_4;
};

class __declspec(novtable) TextTabArray {
public:
    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual TextTabArray *deleting_destructor(unsigned flags);      // the deleting destructor

    __forceinline TextTabArray()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }
    __forceinline ~TextTabArray()
    {
        array_destruct(this);
    }

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    TextTab *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The lines that were broken by a mark, by their number: 1 (MFC's CMap)
class __declspec(novtable) BrokenLineTable {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or free
        unsigned bucket;                // the bucket's number
        unsigned line;                  // the line
        int field_c;
    };

    virtual unsigned class_bits();
    virtual int read(int stream);
    virtual int write(int stream);
    virtual BrokenLineTable *deleting_destructor(unsigned flags);   // the deleting destructor

    BrokenLineTable *construct(int block);      // the constructor
    __forceinline BrokenLineTable(int block) { construct(block); }
    __forceinline ~BrokenLineTable()
    {
        set_vftable(this, &vftable);
        if (buckets) {
            for (unsigned i = 0; i < bucket_count; i++)
                for (Entry *entry = buckets[i]; entry; entry = entry->next)
                    ;
        }
        if (buckets)
            deallocate(buckets);
        buckets = 0;
        count = 0;
        free_entries = 0;
        blocks->free_chain();
        blocks = 0;
        set_vftable(this, &ArrayRoot::vftable);
    }

    static const Vftable vftable;

    Entry *new_entry();                 // NewAssoc, the other maps' of numbers

    // MFC's operator []
    __forceinline int &at(unsigned key)
    {
        unsigned hash = (key >> 4) % bucket_count;
        Entry *entry = 0;
        if (buckets)
            for (entry = buckets[hash]; entry; entry = entry->next)
                if (entry->line == key)
                    break;
        if (!entry) {
            if (!buckets) {
                unsigned count = bucket_count;
                buckets = (Entry **)allocate_cleared(count * sizeof(Entry *));
                memset(buckets, 0, count * sizeof(Entry *));
                bucket_count = count;
            }
            entry = new_entry();
            entry->bucket = hash;
            entry->line = key;
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        return entry->field_c;
    }

    Entry **buckets;                    // the buckets, or 0
    unsigned bucket_count;              // how many: 17
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // how many a block has: 10
};

// A paragraph on its way into an image (0x6c bytes): its characters are put
// where they come, then its lines moved to their side and apart when it ends
class __declspec(novtable) ParagraphLayout {
public:
    virtual ParagraphLayout *deleting_destructor(unsigned flags);   // the deleting destructor

    __forceinline ParagraphLayout(Window *window, WindowLook *image) : broken_lines(10)
    {
        set_vftable(this, &vftable);
        characters = 0;
        has_line_gap = 0;
        this->window = window;
        this->image = image;
    }
    __forceinline ~ParagraphLayout()
    {
        set_vftable(this, &vftable);
        if (has_line_gap) {
            align_lines();
            stack_lines();
            has_line_gap = 0;
        }
    }

    static const Vftable vftable;

    int begin_line_with_word(int width, int wrapped);  // the next line begun by the word that didn't fit
                                        // in the last, which is moved there; where that ends
    void stack_lines();                 // the lines put under each other
    void align_lines();                 // and to their side

    // Where a character of the image is
    __forceinline RECT &place(int number) const { return characters->elements[number]->screen_rect; }
    // All of a line's characters moved to the right
    __forceinline void move(int line, int by)
    {
        for (int i = 0; i < lines.elements[line].count; i++)
            move_word(line, i, by);
    }
    __forceinline void move_word(int line, int word, int by)
    {
        for (int i = 0; i < lines.elements[line].elements[word].count; i++)
            OffsetRect(&place(lines.elements[line].elements[word].elements[i]), by, 0);
    }
    // Where a line starts
    __forceinline int start(int line) const { return line == 0 ? first_left : left; }

    // The image's last character put in the line, in a word of its own after
    // a space
    __forceinline void put(int number, WCHAR character)
    {
        if (iswspace(character))
            character = ' ';
        LineCharactersArray &line = lines.elements[line_index];
        if ((line.count == 0 && character != ' ') || (last_character == ' ' && character != ' ')) {
            line.set_size(line.count + 1, -1, 1);
            add_number(line.elements[line.count - 1], number);
        } else if (character != ' ')
            add_number(line.elements[line.count - 1], number);
        last_character = character;
    }
    // On by a character's width; where the next goes
    __forceinline int advance(int width)
    {
        next_x += width;
        if (next_x > right)
            return begin_line_with_word(width, 1);
        return next_x;
    }
    // A line ended by a mark; where the next starts
    __forceinline int break_line()
    {
        next_x = left;
        if (lines.elements[line_index].count) {
            broken_lines.at(line_index) = 1;
            int last = line_index++;
            lines.set_size(last + 2, -1, 1);
            if (window->has_scrolling_text())
                image->glyphs.set_size(image->glyphs.count + 1, -1, 1);
        }
        return left;
    }

    int left;                           // where its lines start,
    int right;                          // end,
    int first_left;                     // and the first starts
    int next_x;                         // where the next character goes
    int top;                            // where they stand; at its end, below it
    int line_height;                    // the height of a line
    int line_gap;                       // the room between two
    int has_line_gap;                   // whether there's one
    WORD alignment;                     // the side its lines go to: 'l', 'r', 'c', or both ('a')
    Window *window;                     // the window
    WindowLook *image;                  // its image
    ScreenPictureArray *characters;     // and the image's characters
    BrokenLineTable broken_lines;       // the lines a mark ended
    int line_index;                     // the line it's at
    WORD last_character;                // the last character put there, any space as ' '
    WordLineArrayBase lines;            // the lines
};

#endif
