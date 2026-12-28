// A dialog's template made by the port, for a page of its own among the game's:
// a resource as Windows' DLGTEMPLATEEX has it, which Dialog::make_from_resource
// (src/dialogmade.cpp) reads. Included after src/window.h.
#ifndef MOON_TEMPLATE_H
#define MOON_TEMPLATE_H

#include <string.h>
#include <string>
#include <vector>
#include <windows.h>

// The controls' kinds, as Windows numbers them, and their styles
enum { BUTTON = 0x80, EDIT = 0x81, LABEL = 0x82, LIST = 0x83, COMBO = 0x85 };
enum { SHOWN = 0x50000000, REACHED_BY_KEYS = 0x10000, DEFAULT = 1, CHECK_BOX = 3, FRAME = 7 };

// Where the numbers of a template are, in words
enum { OF_STYLE = 6, OF_COUNT = 8, OF_TOP = 10, OF_WIDTH = 11, OF_HEIGHT = 12, OF_REST = 13 };
enum { HAS_FONT = 0x40 };              // of the style

struct Template {
    std::vector<WCHAR> words;

    void add(unsigned value)
    {
        words.push_back((WCHAR)value);
        words.push_back((WCHAR)(value >> 16));
    }
    void align()
    {
        if (words.size() & 1)
            words.push_back(0);
    }
    // A page of the options, without controls yet
    void start_page(int width, int height)
    {
        words = {1, 0xffff};
        add(0);                         // the help's number,
        add(0);                         // the extended style
        add(0x90000100);                // a window in another, shown
        words.push_back(0);
        for (int place : {0, 0, width, height})
            words.push_back((WCHAR)place);
        words.insert(words.end(), 3, 0);        // no menu, class or title
    }
    // A text the language has none for stays as it is (look_up_text)
    void add_control(int kind, unsigned style, int id, int left, int top, int width, int height, const char *text)
    {
        align();
        add(0);                         // the help's number,
        add(0);                         // the extended style
        add(SHOWN | style);
        for (int place : {left, top, width, height})
            words.push_back((WCHAR)place);
        add(id);
        words.push_back(0xffff);
        words.push_back((WCHAR)kind);
        for (; *text; text++)
            words.push_back((WCHAR)(unsigned char)*text);
        words.push_back(0);
        words.push_back(0);             // nothing of its own follows
    }
    // The same, counted
    void put(int kind, unsigned style, int id, int left, int top, int width, int height, const char *text)
    {
        add_control(kind, style, id, left, top, width, height, text);
        words[OF_COUNT]++;
    }
};

inline std::vector<WCHAR> moon_wide(const char *text)
{
    std::vector<WCHAR> wide(strlen(text) + 1);
    MultiByteToWideChar(CP_ACP, 0, text, -1, wide.data(), (int)wide.size());
    return wide;
}

inline void put_text(Dialog *page, int id, const char *text) { page->set_text(id, moon_wide(text).data()); }

// The same in lines as wide as the label, also where it has no blanks to break it at (modspage.cpp)
void moon_put_wrapped(Dialog *page, int id, const std::string &text);

// A text that tells the player of something: bright, as the game's messages are,
// where a page's other texts are part of its picture. After src/looks.h
#define SAYS_AS_MESSAGES(page, id) ((page)->control(id)->look = g_looks[50])

#endif
