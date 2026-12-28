// Notes after a saved game's own end (savenote.h).
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../platform/files.h"
#include "../platform/error.h"
#undef max
#undef min
#include <windows.h>
#include "savenote.h"
#include "../../src/index.h"
#include "../../src/names.h"

namespace {

const uint32_t NOTE_MOST = 0x10000;
const char ANY_MARK[] = "\nMoon2510 ";   // each mark's beginning

}

// Where the game puts a file it writes by a name, or has one
std::string moon_path_of(const char *file)
{
    IndexRecord entry;
    entry.init();
    const char *path = g_index.find_file(file, &entry);
    std::string found = path ? path : std::string(g_data_directory.buffer->text) + file;
    entry.release();
    return found;
}

bool moon_add_note(const char *name, const char *mark, const std::string &text)
{
    platform::File file;
    const std::string note = mark + text;
    const uint32_t size = (uint32_t)note.size();
    if (size < NOTE_MOST && file.open(moon_path_of(name).c_str(), platform::File::Change)
        && file.seek(0, SEEK_END) >= 0 && file.write(note.data(), size) && file.write(&size, sizeof size))
        return true;
    platform::log_line("nothing could be noted in %s", name);
    return false;
}

bool moon_read_note(const char *name, const char *mark, std::string *text)
{
    platform::File file;
    text->clear();
    if (!file.open(moon_path_of(name).c_str(), platform::File::Read))
        return false;
    std::string note;
    for (int64_t end = file.size();;) {
        uint32_t size = 0;
        end -= sizeof size;
        if (end <= 0 || file.seek(end, SEEK_SET) != end || file.read(&size, sizeof size) != sizeof size
            || size >= NOTE_MOST || size > end)
            return false;
        end -= size;
        note.resize(size);
        if (file.seek(end, SEEK_SET) != end || file.read(&note[0], size) != size
            || note.compare(0, strlen(ANY_MARK), ANY_MARK))
            return false;
        if (note.compare(0, strlen(mark), mark))
            continue;                   // another one: before it
        *text = note.substr(strlen(mark));
        return true;
    }
}
