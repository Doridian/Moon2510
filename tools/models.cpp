// The port's own models' textures made smaller for what ships (tools/models.py), with the port's own
// reader of PNG files and its own way of halving a picture: what's clear counts for no colour.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <zlib.h>
#include "../port/platform/png.h"
#include "../port/render/larger.h"

static int fail(const char *file, const std::string &why)
{
    fprintf(stderr, "%s: %s\n", file, why.c_str());
    return 1;
}

static bool read(const char *path, std::vector<uint8_t> *data)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return false;
    uint8_t part[0x10000];
    while (size_t count = fread(part, 1, sizeof part, file))
        data->insert(data->end(), part, part + count);
    return !fclose(file);
}

static bool write(const char *path, const void *data, size_t size)
{
    FILE *file = fopen(path, "wb");
    bool written = file && fwrite(data, 1, size, file) == size;
    return file && !fclose(file) && written;
}

static void put(std::vector<uint8_t> *file, const char *name, const std::vector<uint8_t> &data)
{
    auto number = [&](uint32_t n) { for (int at = 24; at >= 0; at -= 8) file->push_back((uint8_t)(n >> at)); };
    number((uint32_t)data.size());
    size_t from = file->size();
    file->insert(file->end(), name, name + 4);
    file->insert(file->end(), data.begin(), data.end());
    number((uint32_t)crc32(0, file->data() + from, (uInt)(file->size() - from)));
}

// Eight bits a colour, with alpha only if there's any; each row by the filter that leaves the least
static std::vector<uint8_t> write_png(const uint32_t *pixels, int width, int height)
{
    bool clear = false;
    for (size_t i = 0; i < (size_t)width * height; i++)
        clear |= pixels[i] >> 24 != 0xff;
    const int each = clear ? 4 : 3;
    const size_t row = (size_t)width * each;
    std::vector<uint8_t> above(row + each), now(row + each), rows, one(row), best(row);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++)
            for (int i = 0; i < each; i++)
                now[each + (size_t)x * each + i] = (uint8_t)(pixels[(size_t)y * width + x] >> 8 * i);
        long least = -1;
        int filter = 0;
        for (int how = 0; how < 5; how++) {
            long sum = 0;
            for (size_t i = 0; i < row; i++) {
                int a = now[i], b = above[i + each], c = above[i], p = a + b - c;
                int near_a = abs(p - a), near_b = abs(p - b), near_c = abs(p - c);
                int by = how == 0 ? 0 : how == 1 ? a : how == 2 ? b : how == 3 ? (a + b) / 2
                    : near_a <= near_b && near_a <= near_c ? a : near_b <= near_c ? b : c;
                one[i] = (uint8_t)(now[i + each] - by);
                sum += abs((int8_t)one[i]);
            }
            if (least < 0 || sum < least) {
                least = sum;
                filter = how;
                best = one;
            }
        }
        rows.push_back((uint8_t)filter);
        rows.insert(rows.end(), best.begin(), best.end());
        now.swap(above);
    }
    std::vector<uint8_t> packed(compressBound((uLong)rows.size()));
    uLongf size = (uLongf)packed.size();
    compress2(packed.data(), &size, rows.data(), (uLong)rows.size(), 9);
    packed.resize(size);
    static const uint8_t SIGNATURE[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    std::vector<uint8_t> file(SIGNATURE, SIGNATURE + sizeof SIGNATURE), head;
    for (int side : {width, height})
        for (int at = 24; at >= 0; at -= 8)
            head.push_back((uint8_t)(side >> at));
    for (int one_byte : {8, clear ? 6 : 2, 0, 0, 0})
        head.push_back((uint8_t)one_byte);
    put(&file, "IHDR", head);
    put(&file, "IDAT", packed);
    put(&file, "IEND", {});
    return file;
}

// Halved till neither side is over `most`; the file itself if it needn't be any smaller
static int shrink(const char *from, const std::vector<uint8_t> &data, render::Larger *picture, int most, const char *to)
{
    int width = picture->width, height = picture->height;
    for (; width > most || height > most; width /= 2, height /= 2)
        if (width % 2 || height % 2)
            return fail(from, "its sides can't be halved so often");
    std::vector<uint8_t> file = data;
    if (width != picture->width) {
        render::make_levels(picture, width, 1);
        file = write_png(&picture->pixels[picture->pixels.size() - (size_t)width * height], width, height);
    }
    return write(to, file.data(), file.size()) ? 0 : fail(to, "it can't be written");
}

// What's drawn until a picture has been unpacked: an eighth of it, and all its smaller levels down to
// one that can't be halved. Its width, its height and how many levels, then their pixels
static int make_small(const char *from, render::Larger *picture, const char *to)
{
    const int width = picture->width / 8, height = picture->height / 8;
    if (picture->width % 8 || picture->height % 8 || !width || !height)
        return fail(from, "its sides can't be divided by 8");
    render::make_levels(picture, width, 32);
    size_t start = 0;
    for (int i = 0; i < 3; i++)
        start += (size_t)(picture->width >> i) * (picture->height >> i);
    std::vector<uint32_t> file = {(uint32_t)width, (uint32_t)height, (uint32_t)picture->levels - 3};
    file.insert(file.end(), picture->pixels.begin() + (ptrdiff_t)start, picture->pixels.end());
    return write(to, file.data(), file.size() * 4) ? 0 : fail(to, "it can't be written");
}

// models MOST FROM.png TO.png; models small FROM.png TO
int main(int count, char **arguments)
{
    if (count != 4)
        return fail("models", "MOST|small FROM TO");
    const char *how = arguments[1], *from = arguments[2], *to = arguments[3];
    std::vector<uint8_t> data;
    platform::Pixels pixels;
    std::string why;
    if (!read(from, &data) || !platform::read_png(data.data(), data.size(), &pixels, &why))
        return fail(from, why.empty() ? "it can't be read" : why);
    render::Larger picture = {pixels.width, pixels.height, 1, std::move(pixels.pixels)};
    return !strcmp(how, "small") ? make_small(from, &picture, to) : shrink(from, data, &picture, atoi(how), to);
}
