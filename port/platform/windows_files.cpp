// Windows' files, over files.h, and its registry, over settings.h
#include "error.h"
#include "windows_objects.h"
#include "files.h"
#include "settings.h"
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

using namespace platform;

namespace {

const DWORD NOT_FOUND = 2, INVALID_HANDLE = 6, INVALID_PARAMETER = 87, MORE_DATA = 234,
            NO_MORE_ITEMS = 259;


struct FileObject : Object {
    File *file() override { return &held; }
    bool close() override { return held.close(); }
    File held;
};

struct FindObject : Object {
    std::vector<FileInfo> found;
    size_t next = 0;
};

// "*" and "?", case ignored
bool matches(const char *pattern, const char *name)
{
    if (*pattern == '*')
        return matches(pattern + 1, name) || (*name && matches(pattern, name + 1));
    if (!*pattern || !*name)
        return !*pattern && !*name;
    return (*pattern == '?' || !strncasecmp(pattern, name, 1)) && matches(pattern + 1, name + 1);
}

BOOL next_found(FindObject *find, WIN32_FIND_DATAA *data)
{
    if (find->next >= find->found.size())
        return FALSE;
    const FileInfo &info = find->found[find->next++];
    memset(data, 0, sizeof *data);
    data->dwFileAttributes = info.directory ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    data->ftLastWriteTime = {(DWORD)info.written, (DWORD)(info.written >> 32)};
    data->ftCreationTime = data->ftLastAccessTime = data->ftLastWriteTime;
    data->nFileSizeHigh = (DWORD)(info.size >> 32);
    data->nFileSizeLow = (DWORD)info.size;
    strcpy(data->cFileName, info.name.c_str());
    return TRUE;
}

File *file_of(HANDLE handle)
{
    Object *object = object_of(handle);
    return object ? object->file() : 0;
}

struct Key {
    Root root;
    std::string path;
};

const Key PLAYER = {Root::Player, ""}, MACHINE = {Root::Machine, ""};

const Key *key_of(HKEY key)
{
    return key == HKEY_CURRENT_USER ? &PLAYER : key == HKEY_LOCAL_MACHINE ? &MACHINE : (const Key *)key;
}

// A name into a buffer whose size is given and told, the end not counted
LONG put_name(const std::string &name, LPSTR to, DWORD *size)
{
    if (*size <= name.size())
        return MORE_DATA;
    strcpy(to, name.c_str());
    *size = (DWORD)name.size();
    return 0;
}

}

extern "C" {

HANDLE CreateFileA(LPCSTR path, DWORD access, DWORD, void *, DWORD how, DWORD, HANDLE)
{
    FileObject *made = new FileObject;
    File::Mode mode = !(access & GENERIC_WRITE) ? File::Read
                      : how == CREATE_ALWAYS ? File::Write : File::Change;
    bool there = made->held.open(path, mode);
    platform::note("%s %s%s", mode == File::Read ? "reads" : "writes", path, there ? "" : ": not there");
    if (there)
        return static_cast<Object *>(made);
    delete made;
    set_windows_error(NOT_FOUND);
    return INVALID_HANDLE_VALUE;
}

BOOL ReadFile(HANDLE handle, void *data, DWORD size, DWORD *done, void *)
{
    File *file = file_of(handle);
    int64_t got = file ? file->read(data, size) : -1;
    *done = got < 0 ? 0 : (DWORD)got;
    return got >= 0;
}

BOOL WriteFile(HANDLE handle, const void *data, DWORD size, DWORD *done, void *)
{
    File *file = file_of(handle);
    bool good = file && file->write(data, size);
    *done = good ? size : 0;
    return good;
}

DWORD SetFilePointer(HANDLE handle, LONG by, LONG *high, DWORD from)
{
    File *file = file_of(handle);
    int64_t offset = high ? (int64_t)*high << 32 | (DWORD)by : by;
    static const int whence[] = {SEEK_SET, SEEK_CUR, SEEK_END};
    int64_t at = file && from <= FILE_END ? file->seek(offset, whence[from]) : -1;
    if (at >= 0 && high)
        *high = (LONG)(at >> 32);
    return (DWORD)at;
}

BOOL FlushFileBuffers(HANDLE handle)
{
    File *file = file_of(handle);
    return file && file->flush();
}

// What was written to a file isn't to take the old one's place (src/port.h)
void __stdcall moon_give_up_file(HANDLE handle)
{
    if (File *file = file_of(handle))
        file->give_up();
}

void __stdcall moon_files_together() { files_together(); }
int __stdcall moon_files_placed() { return files_placed(); }

BOOL DeleteFileA(LPCSTR path) { return delete_file(path); }

// The directory for passing files, with a separator after it
DWORD GetTempPathA(DWORD size, LPSTR directory)
{
    // Beside the player's own files, as nothing is written elsewhere (files.h).
    // Only maps from another player go there, until they're whole
    const std::string path = std::string(1, USER_DRIVE) + ":\\Unfinished\\";
    make_directory(path.c_str());
    if (path.size() >= size)
        return (DWORD)path.size() + 1;
    strcpy(directory, path.c_str());
    return (DWORD)path.size();
}

// A name nobody has, its file made, when no number is given
UINT GetTempFileNameA(LPCSTR directory, LPCSTR prefix, UINT number, LPSTR path)
{
    static unsigned next = (unsigned)time(0);
    std::string before = directory;
    if (!before.empty() && before.back() != '/' && before.back() != '\\')
        before += '/';
    before += std::string(prefix).substr(0, 3);
    for (int tries = 0; tries < 0x10000; tries++) {
        UINT used = number ? number & 0xffff : next++ & 0xffff;
        char name[16];
        sprintf(name, "%x.tmp", used);
        std::string whole = before + name;
        if (whole.size() >= MAX_PATH)
            return 0;
        FileInfo there;
        if (!number) {
            if (!used || file_info(whole.c_str(), &there))
                continue;
            HANDLE made = CreateFileA(whole.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
            if (made == INVALID_HANDLE_VALUE)
                return 0;
            CloseHandle(made);
        }
        strcpy(path, whole.c_str());
        return used;
    }
    return 0;
}

BOOL CreateDirectoryA(LPCSTR path, void *) { return make_directory(path); }
BOOL RemoveDirectoryA(LPCSTR path) { return remove_directory(path); }

BOOL CopyFileA(LPCSTR from, LPCSTR to, BOOL keep)
{
    FileInfo there;
    return !(keep && file_info(to, &there)) && copy_file(from, to);
}

HANDLE FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATAA *data)
{
    size_t name = strlen(pattern);
    while (name && pattern[name - 1] != '\\' && pattern[name - 1] != '/')
        name--;
    std::string directory(pattern, name);
    pattern += name;
    FindObject *find = new FindObject;
    if (strpbrk(pattern, "*?")) {
        std::vector<FileInfo> all;
        // Windows has the two at a directory's start; all of src/ steps over them
        if (list_directory(directory.c_str(), &all))
            for (const FileInfo &info : all)
                // "*.*" is any name, one without a dot too
                if (info.name.size() < MAX_PATH
                    && (!strcmp(pattern, "*.*") || matches(pattern, info.name.c_str())))
                    find->found.push_back(info);
    } else {
        FileInfo info;
        if (*pattern && file_info((directory + pattern).c_str(), &info) && info.name.size() < MAX_PATH)
            find->found.push_back(info);
    }
    if (next_found(find, data))
        return static_cast<Object *>(find);
    delete find;
    set_windows_error(NOT_FOUND);
    return INVALID_HANDLE_VALUE;
}

BOOL FindNextFileA(HANDLE handle, WIN32_FIND_DATAA *data)
{
    Object *object = object_of(handle);
    if (object && next_found(static_cast<FindObject *>(object), data))
        return TRUE;
    set_windows_error(object ? 18 : INVALID_HANDLE);
    return FALSE;
}

BOOL FindClose(HANDLE handle) { return CloseHandle(handle); }

// --- the registry ----------------------------------------------------------------

LONG RegCreateKeyExA(HKEY in, LPCSTR name, DWORD, LPSTR, DWORD, DWORD, void *, HKEY *made,
                     DWORD *how)
{
    const Key *above = key_of(in);
    *made = 0;
    if (!above)
        return INVALID_HANDLE;
    Key *key = new Key{above->root, above->path + "\\" + name};
    if (how)
        *how = has_key(key->root, key->path.c_str()) ? 2 : 1;       // opened, or made
    make_key(key->root, key->path.c_str());
    *made = (HKEY)key;
    return 0;
}

LONG RegCloseKey(HKEY key)
{
    if (!key)
        return INVALID_HANDLE;
    const Key *held = key_of(key);
    if (held != &PLAYER && held != &MACHINE)
        delete held;
    return 0;
}

LONG RegQueryValueExA(HKEY key, LPCSTR name, DWORD *, DWORD *type, BYTE *data, DWORD *size)
{
    const Key *held = key_of(key);
    Setting value;
    if (!held)
        return INVALID_HANDLE;
    if (!read_setting(held->root, held->path.c_str(), name, &value))
        return NOT_FOUND;
    DWORD number = value.number;
    const void *from = value.is_text ? (const void *)value.text.c_str() : &number;
    DWORD needed = value.is_text ? (DWORD)value.text.size() + 1 : sizeof number;
    DWORD room = size ? *size : 0;
    if (type)
        *type = value.is_text ? REG_SZ : REG_DWORD;
    if (size)
        *size = needed;
    if (!data)
        return 0;
    if (room < needed)
        return MORE_DATA;
    memcpy(data, from, needed);
    return 0;
}

LONG RegSetValueExA(HKEY key, LPCSTR name, DWORD, DWORD type, const BYTE *data, DWORD size)
{
    const Key *held = key_of(key);
    if (!held)
        return INVALID_HANDLE;
    if (type == REG_DWORD && size == sizeof(DWORD)) {
        DWORD number;
        memcpy(&number, data, sizeof number);
        write_number(held->root, held->path.c_str(), name, number);
        return 0;
    }
    if (type != REG_SZ)
        return INVALID_PARAMETER;
    write_text(held->root, held->path.c_str(), name,
               std::string((const char *)data, strnlen((const char *)data, size)));
    return 0;
}

LONG RegQueryInfoKeyA(HKEY key, LPSTR, DWORD *, DWORD *, DWORD *keys, DWORD *longest_key, DWORD *,
                      DWORD *values, DWORD *longest_name, DWORD *, DWORD *, FILETIME *)
{
    const Key *held = key_of(key);
    if (!held)
        return INVALID_HANDLE;
    auto tell = [](const std::vector<std::string> &names, DWORD *count, DWORD *longest) {
        size_t size = 0;
        for (const std::string &name : names)
            size = std::max(size, name.size());
        if (count)
            *count = (DWORD)names.size();
        if (longest)
            *longest = (DWORD)size;
    };
    tell(keys_below(held->root, held->path.c_str()), keys, longest_key);
    tell(setting_names(held->root, held->path.c_str()), values, longest_name);
    return 0;
}

LONG RegEnumKeyExA(HKEY key, DWORD index, LPSTR name, DWORD *size, DWORD *, LPSTR, DWORD *,
                   FILETIME *)
{
    const Key *held = key_of(key);
    if (!held)
        return INVALID_HANDLE;
    std::vector<std::string> names = keys_below(held->root, held->path.c_str());
    return index < names.size() ? put_name(names[index], name, size) : NO_MORE_ITEMS;
}

LONG RegEnumValueA(HKEY key, DWORD index, LPSTR name, DWORD *size, DWORD *, DWORD *type, BYTE *data,
                   DWORD *data_size)
{
    const Key *held = key_of(key);
    if (!held)
        return INVALID_HANDLE;
    std::vector<std::string> names = setting_names(held->root, held->path.c_str());
    if (index >= names.size())
        return NO_MORE_ITEMS;
    if (LONG error = put_name(names[index], name, size))
        return error;
    return type || data || data_size
               ? RegQueryValueExA(key, names[index].c_str(), 0, type, data, data_size) : 0;
}

}
