// PNG files (the format's specification, third edition). A file is a
// signature and then pieces, each its length, its kind, its data and a CRC;
// the pixels are one zlib stream over all IDAT pieces, a byte before each row
// saying which filter the row has.
#include "png.h"
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

namespace platform {

enum { GREY = 0, COLOURS = 2, PALETTE = 3, GREY_ALPHA = 4, COLOURS_ALPHA = 6 };

static uint32_t number(const uint8_t *at)
{
    return (uint32_t)at[0] << 24 | at[1] << 16 | at[2] << 8 | at[3];
}

struct Png {
    int width, height, bits, kind;
    uint32_t palette[256];
    int palette_count;
    bool has_clear;                     // one colour that's transparent, of the kinds without alpha
    int clear[3];
    std::vector<uint8_t> packed;
};

static int samples_of(int kind)
{
    return kind == COLOURS ? 3 : kind == GREY_ALPHA ? 2 : kind == COLOURS_ALPHA ? 4 : 1;
}

static bool bits_fit(int kind, int bits)
{
    if (bits == 8)
        return kind == GREY || kind == COLOURS || kind == PALETTE || kind == GREY_ALPHA || kind == COLOURS_ALPHA;
    if (bits == 16)
        return kind == GREY || kind == COLOURS || kind == GREY_ALPHA || kind == COLOURS_ALPHA;
    return (bits == 1 || bits == 2 || bits == 4) && (kind == GREY || kind == PALETTE);
}

static const char *read_header(const uint8_t *at, uint32_t length, Png *png)
{
    if (length != 13)
        return "its header is broken";
    uint32_t width = number(at), height = number(at + 4);
    if (!width || !height)
        return "it has no size";
    if (width > (uint32_t)PNG_MOST || height > (uint32_t)PNG_MOST)
        return "it's too large";
    png->width = (int)width;
    png->height = (int)height;
    png->bits = at[8];
    png->kind = at[9];
    if (!bits_fit(png->kind, png->bits) || at[10] || at[11])
        return "its kind of pixels isn't one of the format's";
    if (at[12])
        return "it's interlaced, which isn't read: save it without";
    return nullptr;
}

static const char *read_palette(const uint8_t *at, uint32_t length, Png *png)
{
    if (!length || length % 3 || length > 256 * 3)
        return "its palette is broken";
    png->palette_count = (int)length / 3;
    for (int i = 0; i < png->palette_count; i++, at += 3)
        png->palette[i] = 0xff000000u | at[2] << 16 | at[1] << 8 | at[0];
    return nullptr;
}

static const char *read_transparency(const uint8_t *at, uint32_t length, Png *png)
{
    if (png->kind == PALETTE) {
        if (length > (uint32_t)png->palette_count)
            return "its transparency is broken";
        for (uint32_t i = 0; i < length; i++)
            png->palette[i] = (png->palette[i] & 0xffffff) | (uint32_t)at[i] << 24;
    } else if (png->kind == GREY || png->kind == COLOURS) {
        int count = samples_of(png->kind);
        if (length != (uint32_t)count * 2)
            return "its transparency is broken";
        for (int i = 0; i < count; i++, at += 2)
            png->clear[i] = at[0] << 8 | at[1];
        png->has_clear = true;
    }
    return nullptr;
}

static const char *read_pieces(const uint8_t *data, size_t size, Png *png)
{
    static const uint8_t SIGNATURE[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    if (size < sizeof SIGNATURE || memcmp(data, SIGNATURE, sizeof SIGNATURE))
        return "it isn't a PNG file";
    size_t at = sizeof SIGNATURE;
    for (bool first = true;; first = false) {
        if (size - at < 12)
            return "it's cut off";
        uint32_t length = number(data + at);
        if (length > size - at - 12)
            return "it's cut off";
        const uint8_t *kind = data + at + 4, *piece = kind + 4;
        if (crc32(crc32(0, nullptr, 0), kind, length + 4) != number(piece + length))
            return "it's damaged";
        at += (size_t)length + 12;
        const char *wrong = nullptr;
        if (first != !memcmp(kind, "IHDR", 4))
            return "its header is broken";
        if (first)
            wrong = read_header(piece, length, png);
        else if (!memcmp(kind, "PLTE", 4))
            wrong = read_palette(piece, length, png);
        else if (!memcmp(kind, "tRNS", 4))
            wrong = read_transparency(piece, length, png);
        else if (!memcmp(kind, "IDAT", 4))
            png->packed.insert(png->packed.end(), piece, piece + length);
        else if (!memcmp(kind, "IEND", 4))
            break;
        else if (!(kind[0] & 0x20))
            wrong = "it needs something that isn't read";
        if (wrong)
            return wrong;
    }
    if (png->kind == PALETTE && !png->palette_count)
        return "its palette is missing";
    return nullptr;
}

// All of the zlib stream, which must be so long and no longer
static bool unpack(const std::vector<uint8_t> &packed, std::vector<uint8_t> *rows)
{
    z_stream stream = {};
    if (inflateInit(&stream) != Z_OK)
        return false;
    stream.next_in = (Bytef *)packed.data();
    stream.avail_in = (uInt)packed.size();
    stream.next_out = rows->data();
    stream.avail_out = (uInt)rows->size();
    int result = inflate(&stream, Z_FINISH);
    bool good = result == Z_STREAM_END && !stream.avail_out;
    inflateEnd(&stream);
    return good;
}

static int nearest_of(int left, int above, int corner)
{
    int guess = left + above - corner;
    int a = abs(guess - left), b = abs(guess - above), c = abs(guess - corner);
    return a <= b && a <= c ? left : b <= c ? above : corner;
}

// A row's filter undone: `step` bytes are a pixel, or 1. `above` is the row before
static bool unfilter(int filter, uint8_t *row, const uint8_t *above, size_t length, size_t step)
{
    if (filter > 4)
        return false;
    for (size_t i = 0; i < length; i++) {
        int left = i >= step ? row[i - step] : 0;
        int up = above ? above[i] : 0;
        int corner = above && i >= step ? above[i - step] : 0;
        int add = filter == 1 ? left : filter == 2 ? up : filter == 3 ? (left + up) / 2
            : filter == 4 ? nearest_of(left, up, corner) : 0;
        row[i] = (uint8_t)(row[i] + add);
    }
    return true;
}

static int sample(const Png &png, const uint8_t *row, int index)
{
    if (png.bits == 16) {
        row += (size_t)index * 2;
        return row[0] << 8 | row[1];
    }
    if (png.bits == 8)
        return row[index];
    int per_byte = 8 / png.bits;
    return row[index / per_byte] >> (8 - png.bits * (index % per_byte + 1)) & ((1 << png.bits) - 1);
}

static bool put_row(const Png &png, const uint8_t *row, uint32_t *to)
{
    int count = samples_of(png.kind), most = (1 << png.bits) - 1;
    for (int x = 0; x < png.width; x++) {
        int have[4];
        for (int i = 0; i < count; i++)
            have[i] = sample(png, row, x * count + i);
        if (png.kind == PALETTE) {
            if (have[0] >= png.palette_count)
                return false;
            to[x] = png.palette[have[0]];
            continue;
        }
        bool clear = png.has_clear;
        for (int i = 0; clear && i < count; i++)
            clear = have[i] == png.clear[i];
        for (int i = 0; i < count; i++)
            have[i] = png.bits == 16 ? have[i] >> 8 : have[i] * 255 / most;
        bool grey = png.kind == GREY || png.kind == GREY_ALPHA;
        int alpha = clear ? 0 : png.kind == GREY_ALPHA ? have[1] : png.kind == COLOURS_ALPHA ? have[3] : 255;
        to[x] = (uint32_t)alpha << 24 | have[grey ? 0 : 2] << 16 | have[grey ? 0 : 1] << 8 | have[0];
    }
    return true;
}

bool read_png(const uint8_t *data, size_t size, Pixels *picture, std::string *why)
{
    Png png = {};
    if (const char *wrong = read_pieces(data, size, &png)) {
        *why = wrong;
        return false;
    }
    size_t bits = (size_t)samples_of(png.kind) * png.bits;
    size_t length = (png.width * bits + 7) / 8, step = bits < 8 ? 1 : bits / 8;
    std::vector<uint8_t> rows((length + 1) * png.height);
    if (!unpack(png.packed, &rows)) {
        *why = "its pixels are damaged";
        return false;
    }
    picture->width = png.width;
    picture->height = png.height;
    picture->pixels.resize((size_t)png.width * png.height);
    const uint8_t *above = nullptr;
    for (int y = 0; y < png.height; y++) {
        uint8_t *row = &rows[(length + 1) * y];
        if (!unfilter(row[0], row + 1, above, length, step)
            || !put_row(png, row + 1, &picture->pixels[(size_t)png.width * y])) {
            *why = "its pixels are damaged";
            return false;
        }
        above = row + 1;
    }
    return true;
}

}
