// The fonts the game draws its texts with (docs/PORT.md, "The text"):
// characters as pictures of one bit a pixel, with the sizes Windows would
// give them, by FreeType.
//
// The game asks for Arial, which isn't ours to ship. A face is found by name
// among the player's fonts, else the one that stands for it: Liberation Sans
// for Arial, whose characters are as wide.
#ifndef MOON_PLATFORM_FONT_H
#define MOON_PLATFORM_FONT_H

#include <stdint.h>
#include <string>
#include <vector>

namespace platform {

struct FontMetrics {
    int height;                         // ascent and descent: a line
    int ascent;
    int descent;
    int internal_leading;               // how much of the height is above the em square
    int external_leading;
    int average_width;
    int widest;
    int weight;
};

struct FontWanted {
    std::string face;
    int height;                         // as CreateFont's: negative the em square's, positive the
                                        // line's, in pixels
    int width;                          // each character's, or 0. Only a fixed font is made to it
    bool bold;
    bool italic;
};

// A picture of one bit a pixel: rows from the top, the first pixel a byte's
// highest bit, each row in whole bytes
struct Picture {
    Picture() = default;
    Picture(int width, int height)
        : width(width), height(height), across((width + 7) / 8), bits((size_t)across * height) {}

    bool get(int x, int y) const
    {
        return x >= 0 && x < width && y >= 0 && y < height
            && bits[(size_t)y * across + x / 8] & 0x80 >> x % 8;
    }
    void set(int x, int y, bool on)
    {
        if (x < 0 || x >= width || y < 0 || y >= height)
            return;
        uint8_t &byte = bits[(size_t)y * across + x / 8];
        byte = (uint8_t)(on ? byte | 0x80 >> x % 8 : byte & ~(0x80 >> x % 8));
    }

    int width = 0, height = 0;
    int across = 0;                     // a row's bytes
    std::vector<uint8_t> bits;
};

class Font {
public:
    virtual ~Font() = default;
    virtual const FontMetrics &metrics() const = 0;
    virtual int advance(char16_t character) = 0;        // how wide, as GetCharWidth has it
    // Its dots set in a picture, its place's upper left corner at x, y
    virtual void draw(char16_t character, Picture *to, int x, int y) = 0;
    virtual const std::string &file() const = 0;        // what it was read from
};

// Null: no file for it, or for what stands for it, is there (last_error)
Font *make_font(const FontWanted &wanted);
// Directories searched before the system's: the last given first
void add_font_directory(const std::string &directory);

}

#endif
