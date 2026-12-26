// Whether a player's file is one that the game can take into its index. The game's own reader
// (NameIndex::add_file, src/index.cpp) believes what a .wd archive (docs/FORMATS.md) says, and paths go
// into places of 260 characters: so what isn't sound is refused before
#include <string.h>
#include <string>
#include <zlib.h>
#include "../platform/files.h"
#include "mods.h"

namespace {

const uint8_t TAG[] = {0xff, 0xa1, 0xd0};
const uint32_t ARCHIVE = 0x02004457;            // the header's value
enum { COMPRESSED = 1, NAME = 8, VALUE = 0x10, ID = 0x20, ELSEWHERE = 0x40 };
const size_t HEAD_MOST = 4096;                  // the header is far shorter
const size_t DIRECTORY_MOST = 48 << 20;         // more than 65,535 of the longest entries have

struct Bytes {
    const std::string &all;
    size_t at;
    bool good;

    void take(void *out, size_t size)
    {
        memset(out, 0, size);
        good = good && size <= all.size() - at;
        if (!good)
            return;
        memcpy(out, all.data() + at, size);
        at += size;
    }
    template <class T>
    T number()
    {
        T value;
        take(&value, sizeof value);
        return value;
    }
    std::string text()
    {
        char kept[256];
        uint8_t length = number<uint8_t>();
        take(kept, length);
        return std::string(kept, length);
    }
    // What the header and each entry have or not, by their flags: the value
    uint32_t optional(unsigned flags)
    {
        char id[16];
        if (flags & NAME)
            text();
        uint32_t value = flags & VALUE ? number<uint32_t>() : 0;
        if (flags & ID)
            take(id, sizeof id);
        return value;
    }
};

// The first zlib stream of the bytes: false if it has no end or is longer than the most
bool inflated(const std::string &bytes, size_t most, std::string *out)
{
    z_stream stream = {};
    if (inflateInit(&stream) != Z_OK)
        return false;
    stream.next_in = (Bytef *)bytes.data();
    stream.avail_in = (uInt)bytes.size();
    char part[16384];
    int result = Z_OK;
    while (result == Z_OK && out->size() <= most) {
        stream.next_out = (Bytef *)part;
        stream.avail_out = sizeof part;
        result = inflate(&stream, Z_NO_FLUSH);
        out->append(part, sizeof part - stream.avail_out);
    }
    inflateEnd(&stream);
    return result == Z_STREAM_END && out->size() <= most;
}

bool read_at(platform::File &file, int64_t at, size_t size, std::string *out)
{
    out->resize(size);
    return file.seek(at, SEEK_SET) == at && file.read(&(*out)[0], (int64_t)size) == (int64_t)size;
}

}

const char *moon_name_fault(const std::string &name)
{
    enum { NAME_MOST = 120 };                   // the longest of the game's have 57
    if (name.size() > NAME_MOST)
        return "a file in it has a name that is too long";
    if (name.empty())
        return "a file in it has no name";
    for (char c : name)
        if ((unsigned char)c < ' ')
            return "a file in it has a name that can't be used";
    return 0;
}

const char *moon_file_fault(const char *path, bool is_archive)
{
    static const char DAMAGED[] = "it is damaged", OTHER[] = "it is not an Earth 2150 archive",
                      NEEDS[] = "it needs another archive";
    platform::File file;
    if (!file.open(path, platform::File::Read))
        return "it can't be read";
    int64_t size = file.size();
    if (!size)
        return "it is empty";
    std::string head, plain, directory;
    if (!read_at(file, 0, (size_t)(size < (int64_t)HEAD_MOST ? size : (int64_t)HEAD_MOST), &head))
        return "it can't be read";
    bool is_compressed = inflated(head, HEAD_MOST, &plain) && !plain.compare(0, sizeof TAG, (const char *)TAG, sizeof TAG);
    const std::string &header = is_compressed ? plain : head;
    if (header.compare(0, sizeof TAG, (const char *)TAG, sizeof TAG))
        return is_archive ? OTHER : 0;
    // Any file can start like this, and the index takes one for an archive by its value alone
    Bytes start = {header, sizeof TAG, true};
    unsigned flags = start.number<uint8_t>();
    uint32_t value = start.optional(flags);
    if (!start.good)
        return DAMAGED;
    if (flags & ELSEWHERE)
        return NEEDS;
    if (value != ARCHIVE)
        return is_archive ? OTHER : 0;
    if (!(flags & COMPRESSED) == is_compressed)
        return DAMAGED;

    // The directory: the last four bytes say how far from the end it starts
    uint32_t back;
    if (size < 8 || file.seek(size - 4, SEEK_SET) != size - 4 || file.read(&back, 4) != 4 || back <= 4
        || back > size || back > DIRECTORY_MOST || !read_at(file, size - back, back - 4, &directory))
        return DAMAGED;
    if (is_compressed) {
        plain.clear();
        if (!inflated(directory, DIRECTORY_MOST, &plain))
            return DAMAGED;
        directory.swap(plain);
    }
    Bytes entries = {directory, 0, true};
    entries.number<uint64_t>();                 // its date
    for (unsigned left = entries.number<uint16_t>(); left && entries.good; left--) {
        std::string name = entries.text();
        flags = entries.number<uint8_t>();
        uint64_t at = entries.number<uint32_t>();
        at += entries.number<uint32_t>();       // where it ends
        entries.number<uint32_t>();             // its size inflated
        entries.optional(flags);
        if (!entries.good || at > (uint64_t)size)
            return DAMAGED;
        // (one can name another archive that has the file, itself even: none known does)
        if (flags & ELSEWHERE)
            return NEEDS;
        if (const char *fault = moon_name_fault(name))
            return fault;
    }
    return entries.good ? 0 : DAMAGED;
}
