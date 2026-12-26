// What the original's globals start with, out of the player's executable. The
// tables that tools/port_link.py writes at the build say what goes where, in
// the original's addresses; the bytes, and what an address in them is of, are
// only known here, as the program starts.
#include <map>
#include <windows.h>
#include "../platform/error.h"
#include "runtime.h"

// Bytes to copy: into which global of ours, their address in the original
struct Load {
    void *to;
    uintptr_t address;
    uintptr_t size;
};
// A word that's an address: where ours goes, and where the original has its
struct Address {
    const void **at;
    uintptr_t address;
};
// What's ours at an address of the original's (a global, a vtable, a function),
// and for how many bytes from there a place in it is the same place in ours
struct Ours {
    const void *place;
    uintptr_t address;
    uintptr_t size;
};
extern "C" const Load moon_loads[];
extern "C" const Address moon_addresses[];
extern "C" const Ours moon_ours[];

static uint32_t word(const unsigned char *at)
{
    return at[0] | at[1] << 8 | at[2] << 16 | (uint32_t)at[3] << 24;
}

// The executable as the file has it, and where it's loaded
struct Image {
    const unsigned char *file;
    size_t size;
    const unsigned char *header;
    uint32_t base, end, code_end;
};

// The section an address is in, or 0
static const unsigned char *section_of(const Image &image, uint32_t address)
{
    int sections = image.header[6] | image.header[7] << 8;
    const unsigned char *section = image.header + 24 + (image.header[20] | image.header[21] << 8);
    for (int i = 0; i < sections && section + 40 <= image.file + image.size; i++, section += 40) {
        uint32_t from = image.base + word(section + 12);
        uint32_t loaded = word(section + 8), kept = word(section + 16);
        if (address >= from && address - from < (loaded > kept ? loaded : kept))
            return section;
    }
    return 0;
}

// The place in the file of what the program finds at an address, with so
// many bytes after it; 0 where the file has none
static const unsigned char *find(const Image &image, uint32_t address, uint32_t wanted)
{
    const unsigned char *section = section_of(image, address);
    if (!section)
        return 0;
    uint32_t offset = address - image.base - word(section + 12);
    uint32_t kept = word(section + 16), place = word(section + 20);
    if (offset >= kept || wanted > kept - offset || place > image.size || kept > image.size - place)
        return 0;
    return image.file + place + offset;
}

// What an address of the original's is of, here. One in no global of ours is
// a text's, mostly, which stays where the file has it; or a variable's that
// starts as zero, which gets room for an address. 0: it can't be said
static const void *translated(const Image &image, uint32_t address)
{
    for (const Ours *one = moon_ours; one->place; one++)
        if (one->address == address)
            return one->place;
    for (const Ours *one = moon_ours; one->place; one++)
        if (address > one->address && address - one->address < one->size)
            return (const char *)one->place + (address - one->address);
    if (address < image.code_end)
        return 0;
    if (const unsigned char *there = find(image, address, 1))
        return there;
    if (!section_of(image, address))
        return 0;
    static std::map<uint32_t, void *> variables;
    return &variables[address];
}

int moon_fill_globals(const unsigned char *file, size_t size)
{
    uint32_t header = size < 0x200 ? 0 : word(file + 0x3c);
    if (!header || header > size - 0x100)
        return 0;
    Image image = {file, size, file + header, word(file + header + 0x34), 0, 0};
    image.end = image.base + word(image.header + 0x50);
    image.code_end = image.base + word(image.header + 0x2c) + word(image.header + 0x1c);
    int good = 1;
    for (const Load *load = moon_loads; load->to; load++) {
        const unsigned char *from = find(image, load->address, load->size);
        if (from)
            memcpy(load->to, from, load->size);
        else {
            platform::log_line("the executable has nothing at %#lx", (unsigned long)load->address);
            good = 0;
        }
    }
    for (const Address *one = moon_addresses; one->at; one++) {
        const unsigned char *from = find(image, one->address, 4);
        uint32_t there = from ? word(from) : 0;
        if (!there)
            continue;
        if (there < image.base || there >= image.end)
            *one->at = (const void *)(intptr_t)(int32_t)there;  // a number (-1: no file)
        else if (!(*one->at = translated(image, there))) {
            platform::log_line("nothing is known of %#x, which is at %#lx", there,
                               (unsigned long)one->address);
            good = 0;
        }
    }
    return good;
}
