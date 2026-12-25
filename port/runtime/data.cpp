// The original's globals, filled from the player's own executable. What to
// copy where is in the tables tools/port_link.py writes at the build; the
// bytes themselves are only ever the player's.
#include <windows.h>
#include "../platform/error.h"
#include "runtime.h"

// What to copy: a global, its address in the original and its size
struct Load {
    void *to;
    uintptr_t address;
    uintptr_t size;
};
// Which words are addresses, and of what
struct Address {
    const void **at;
    const void *target;
};
extern "C" const Load moon_loads[];
extern "C" const Address moon_addresses[];
extern "C" const char moon_executable_sha1[];

static uint32_t word(const unsigned char *at)
{
    return at[0] | at[1] << 8 | at[2] << 16 | (uint32_t)at[3] << 24;
}

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return 0;
    unsigned char *data = 0;
    long length = fseek(file, 0, SEEK_END) ? -1 : ftell(file);
    if (length > 0 && !fseek(file, 0, SEEK_SET) && (data = (unsigned char *)malloc(length))
        && fread(data, 1, length, file) != (size_t)length) {
        free(data);
        data = 0;
    }
    fclose(file);
    *size = length > 0 ? length : 0;
    return data;
}

// The place in the file of what the program finds at an address, with so
// many bytes after it; 0 where the file has none
static const unsigned char *find(const unsigned char *file, size_t size, uint32_t address,
                                 uint32_t wanted)
{
    uint32_t header = word(file + 0x3c);
    if (header > size - 0x100)
        return 0;
    uint32_t base = word(file + header + 0x34);
    int sections = file[header + 6] | file[header + 7] << 8;
    const unsigned char *section
        = file + header + 24 + (file[header + 20] | file[header + 21] << 8);
    for (int i = 0; i < sections && section + 40 <= file + size; i++, section += 40) {
        uint32_t from = base + word(section + 12);
        uint32_t length = word(section + 16);
        uint32_t place = word(section + 20);
        if (address >= from && address - from < length && wanted <= length - (address - from)
            && place <= size && length <= size - place)
            return file + place + (address - from);
    }
    return 0;
}

// The executable, if it's the known one; else 0, and the log says why
static unsigned char *read_known(const char *path, size_t *size)
{
    unsigned char *file = read_file(path, size);
    char digits[41] = "";
    if (file)
        moon_sha1(file, *size, digits);
    if (file && !strcmp(digits, moon_executable_sha1))
        return file;
    if (file)
        platform::log_line("%s isn't the version this port knows (sha1 %s, not %s)", path, digits,
                           moon_executable_sha1);
    else
        platform::log_line("can't read %s", path);
    free(file);
    return 0;
}

bool moon_is_known(const char *executable)
{
    size_t size;
    unsigned char *file = read_known(executable, &size);
    free(file);
    return file != 0;
}

int moon_load_data(const char *path)
{
    size_t size;
    unsigned char *file = read_known(path, &size);
    if (!file)
        return 0;
    int good = 1;
    for (const Load *load = moon_loads; load->to; load++) {
        const unsigned char *from = find(file, size, load->address, load->size);
        if (from)
            memcpy(load->to, from, load->size);
        else {
            fprintf(stderr, "moon2510: %s has nothing at %#lx\n", path, (unsigned long)load->address);
            good = 0;
        }
    }
    for (const Address *address = moon_addresses; address->at; address++)
        *address->at = address->target;
    moon_keep_executable(file, size);
    return good;
}

// --- SHA-1 (FIPS 180) ---------------------------------------------------------

static uint32_t left(uint32_t value, int bits) { return value << bits | value >> (32 - bits); }

static void sha1_block(uint32_t *hash, const unsigned char *block)
{
    uint32_t w[80];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)block[4 * i] << 24 | block[4 * i + 1] << 16 | block[4 * i + 2] << 8
            | block[4 * i + 3];
    for (int i = 16; i < 80; i++)
        w[i] = left(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = hash[0], b = hash[1], c = hash[2], d = hash[3], e = hash[4];
    for (int i = 0; i < 80; i++) {
        uint32_t f = i < 20 ? (b & c | ~b & d) + 0x5a827999 : i < 40 ? (b ^ c ^ d) + 0x6ed9eba1
            : i < 60 ? (b & c | b & d | c & d) + 0x8f1bbcdc : (b ^ c ^ d) + 0xca62c1d6;
        uint32_t next = left(a, 5) + f + e + w[i];
        e = d;
        d = c;
        c = left(b, 30);
        b = a;
        a = next;
    }
    hash[0] += a;
    hash[1] += b;
    hash[2] += c;
    hash[3] += d;
    hash[4] += e;
}

void moon_sha1(const void *data, size_t size, char *digits)
{
    uint32_t hash[5] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0};
    const unsigned char *at = (const unsigned char *)data;
    size_t left_over = size;
    for (; left_over >= 64; left_over -= 64, at += 64)
        sha1_block(hash, at);
    unsigned char last[128] = {0};
    memcpy(last, at, left_over);
    last[left_over] = 0x80;
    size_t end = left_over < 56 ? 64 : 128;
    for (int i = 0; i < 8; i++)
        last[end - 1 - i] = (unsigned char)((uint64_t)size * 8 >> (8 * i));
    for (size_t i = 0; i < end; i += 64)
        sha1_block(hash, last + i);
    for (int i = 0; i < 5; i++)
        sprintf(digits + 8 * i, "%08x", hash[i]);
}
