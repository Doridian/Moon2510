// The PNG reader, on files made here, whole and broken, and the smaller
// levels that are made of a picture (port/render/levels.cpp).
#include "test.h"
#include "../png.h"
#include "../../render/larger.h"
#include <zlib.h>

using platform::Pixels;
using platform::read_png;
typedef std::vector<uint8_t> Bytes;

static void number(Bytes *to, uint32_t value)
{
    for (int shift = 24; shift >= 0; shift -= 8)
        to->push_back((uint8_t)(value >> shift));
}

static void piece(Bytes *file, const char *kind, const Bytes &data)
{
    number(file, (uint32_t)data.size());
    size_t from = file->size();
    file->insert(file->end(), kind, kind + 4);
    file->insert(file->end(), data.begin(), data.end());
    number(file, (uint32_t)crc32(0, file->data() + from, (uInt)(data.size() + 4)));
}

struct Extra { const char *kind; Bytes data; };

static Bytes made(uint32_t width, uint32_t height, int bits, int kind, const Bytes &rows,
                  const std::vector<Extra> &extra = {}, int interlaced = 0)
{
    Bytes file = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'}, header;
    number(&header, width);
    number(&header, height);
    for (int byte : {bits, kind, 0, 0, interlaced})
        header.push_back((uint8_t)byte);
    piece(&file, "IHDR", header);
    for (const Extra &one : extra)
        piece(&file, one.kind, one.data);
    uLongf size = compressBound((uLong)rows.size());
    Bytes packed(size);
    compress(packed.data(), &size, rows.data(), (uLong)rows.size());
    packed.resize(size);
    // in two pieces, as programs that write large files have it
    std::ptrdiff_t half = (std::ptrdiff_t)(packed.size() / 2);
    piece(&file, "IDAT", Bytes(packed.begin(), packed.begin() + half));
    piece(&file, "IDAT", Bytes(packed.begin() + half, packed.end()));
    piece(&file, "IEND", {});
    return file;
}

static bool reads(const Bytes &file, Pixels *picture)
{
    std::string why;
    bool good = read_png(file.data(), file.size(), picture, &why);
    CHECK(good == why.empty());
    return good;
}

static bool is(const Bytes &file, const std::vector<uint32_t> &pixels)
{
    Pixels picture;
    return reads(file, &picture) && picture.pixels == pixels;
}

static void kinds()
{
    // each filter: the same colour throughout
    Bytes rows = {0, 10, 20, 30, 40, 10, 20, 30, 40,  1, 10, 20, 30, 40, 0, 0, 0, 0,  2, 0, 0, 0, 0, 0, 0, 0, 0,
                  3, 5, 10, 15, 20, 0, 0, 0, 0,  4, 0, 0, 0, 0, 0, 0, 0, 0};
    CHECK(is(made(2, 5, 8, 6, rows), std::vector<uint32_t>(10, 0x281e140a)));
    CHECK(is(made(1, 1, 8, 2, {0, 1, 2, 3}), {0xff030201}));
    CHECK(is(made(1, 1, 8, 2, {0, 1, 2, 3}, {{"tRNS", {0, 1, 0, 2, 0, 3}}}), {0x00030201}));
    CHECK(is(made(2, 1, 8, 4, {0, 7, 9, 8, 255}), {0x09070707, 0xff080808}));
    CHECK(is(made(1, 1, 16, 6, {0, 1, 99, 2, 99, 3, 99, 4, 99}), {0x04030201}));
    CHECK(is(made(4, 1, 2, 0, {0, 0x1b}), {0xff000000, 0xff555555, 0xffaaaaaa, 0xffffffff}));
    CHECK(is(made(3, 1, 1, 3, {0, 0x40}, {{"PLTE", {1, 2, 3, 4, 5, 6}}, {"tRNS", {128}}}),
             {0x80030201, 0xff060504, 0x80030201}));
}

static void broken()
{
    Pixels picture;
    Bytes rows = {0, 1, 2, 3, 4}, good = made(1, 1, 8, 6, rows);
    CHECK(reads(good, &picture));
    for (size_t size = 0; size < good.size(); size++)
        CHECK(!reads(Bytes(good.begin(), good.begin() + size), &picture));
    for (size_t at = 0; at < good.size(); at++) {
        Bytes bad = good;
        bad[at] ^= 0x10;
        CHECK(!reads(bad, &picture));
    }
    CHECK(!reads(made(1, 1, 8, 6, rows, {}, 1), &picture));             // interlaced
    CHECK(!reads(made(0, 1, 8, 6, rows), &picture));
    CHECK(!reads(made(0x7fffffff, 0x7fffffff, 8, 6, rows), &picture));
    CHECK(!reads(made(2, 1, 8, 6, rows), &picture));                    // fewer pixels than it says
    CHECK(!reads(made(1, 1, 8, 2, rows), &picture));                    // more
    CHECK(!reads(made(1, 1, 4, 6, rows), &picture));
    CHECK(!reads(made(1, 1, 8, 6, {5, 1, 2, 3, 4}), &picture));         // no such filter
    CHECK(!reads(made(1, 1, 8, 3, {0, 0}), &picture));                  // no palette
    CHECK(!reads(made(1, 1, 8, 3, {0, 1}, {{"PLTE", {1, 2, 3}}}), &picture));   // a colour that isn't in it
    CHECK(!reads(made(1, 1, 8, 6, rows, {{"ABCD", {}}}), &picture));    // something that can't be left out
}

static void levels()
{
    const uint32_t RED = 0xff0000ff, CLEAR = 0x0000ff00;
    render::Larger larger = {4, 4, 1, {RED, RED, CLEAR, CLEAR, RED, RED, CLEAR, RED,
                                       CLEAR, CLEAR, CLEAR, CLEAR, CLEAR, CLEAR, CLEAR, CLEAR}};
    render::make_levels(&larger, 2, 1);         // down to the original's size, no further
    CHECK(larger.levels == 2 && larger.pixels.size() == 20);
    CHECK(larger.pixels[16] == RED);
    CHECK(larger.pixels[17] == 0x400000ff);     // a quarter seen, and no less red for it
    CHECK(larger.pixels[2] == 0x000000ff);      // clear pixels have their neighbours' colour
    larger = {4, 4, 1, std::vector<uint32_t>(16, RED)};
    render::make_levels(&larger, 2, 2);         // the original has one more: so has this
    CHECK(larger.levels == 3 && larger.pixels.size() == 21 && larger.pixels[20] == RED);
    larger = {6, 2, 1, std::vector<uint32_t>(12, RED)};
    render::make_levels(&larger, 1, 1);         // 3 by 1 can't be halved
    CHECK(larger.levels == 2 && larger.pixels.size() == 15);
}

static bool part_is(unsigned size, float to, float u_from, float u_to, float want_from, float want_to)
{
    render::mean_part(size, 0, to, &u_from, &u_to);
    return u_from > want_from - 1e-5f && u_from < want_from + 1e-5f && u_to > want_to - 1e-5f && u_to < want_to + 1e-5f;
}

static void parts()
{
    // 16 of 32 pixels, drawn one for one: as it was; four times as large: the first pixel's
    // middle is an eighth into the texture's first, the last's an eighth before the next piece
    CHECK(part_is(32, 16, 0.5f / 32, 16.5f / 32, 0.5f / 32, 16.5f / 32));
    CHECK(part_is(32, 64, 0.5f / 32, 16.5f / 32, 0.125f / 32, 16.125f / 32));
    CHECK(part_is(32, 64, 0, 0.5f, 0, 0.5f));   // it asks for what it means
    CHECK(part_is(0, 64, 0.5f, 1.5f, 0.5f, 1.5f));      // the original's own picture
}

void test_png()
{
    parts();
    kinds();
    broken();
    levels();
}
