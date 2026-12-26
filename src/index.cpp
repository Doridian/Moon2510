// The archives' index (src/index.h; docs/FORMATS.md, "The index")
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "stream.h"

// --- the ids as text --------------------------------------------------------

extern "C" ByteText *__stdcall guid_to_text(ByteText *out, const GUID *id)
{
    ByteText text;
    text.init();
    format_bytes(&text, "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", id->Data1,
                 id->Data2, id->Data3, id->Data4[0], id->Data4[1], id->Data4[2], id->Data4[3],
                 id->Data4[4], id->Data4[5], id->Data4[6], id->Data4[7]);
    out->buffer = text.buffer;
    out->buffer->references++;
    text.release();
    return out;
}

extern "C" GUID __stdcall text_to_guid(const char *name)
{
    DWORD data1;
    int data2, data3;
    int b0, b1, b2, b3, b4, b5, b6, b7;
    ByteText text;
    text.buffer = 0;
    text.assign(name);
    int read = sscanf(text.buffer->text, "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", &data1, &data2,
               &data3, &b0, &b1, &b2, &b3, &b4, &b5, &b6, &b7);
    text.release();
    if (read != 11)
        return g_no_guid;
    GUID id;
    id.Data1 = data1;
    id.Data2 = (WORD)data2;
    id.Data3 = (WORD)data3;
    id.Data4[0] = (BYTE)b0;
    id.Data4[1] = (BYTE)b1;
    id.Data4[2] = (BYTE)b2;
    id.Data4[3] = (BYTE)b3;
    id.Data4[4] = (BYTE)b4;
    id.Data4[5] = (BYTE)b5;
    id.Data4[6] = (BYTE)b6;
    id.Data4[7] = (BYTE)b7;
    return id;
}

// --- the search -------------------------------------------------------------

int NameIndex::matches(const char *name, const char *pattern)
{
    int i;
    for (i = 0; i < (int)strlen(pattern); i++) {
        char c = pattern[i];
        if (c == '?') {
            if (name[i] == '\\' || name[i] == '/')
                return 0;
        } else if (c == '*') {
            // a run within a directory: the rest tried from each place up
            // to the next separator, where it goes on from there
            int j = i;
            while (pattern[j] == '*' || pattern[j] == '>')
                j++;
            if (pattern[j - 1] == '>')
                return matches(name + i, pattern + j - 1);
            for (; i < (int)strlen(name); i++) {
                c = pattern[j];
                if (c == '?') {
                    if (matches(name + i, pattern + j))
                        return 1;
                } else if (c == '\\' || c == '/') {
                    if ((name[i] == '\\' || name[i] == '/') && matches(name + i, pattern + j))
                        return 1;
                } else if (name[i] != '\\' && name[i] != '/') {
                    if (matches(name + i, pattern + j))
                        return 1;
                } else {
                    return matches(name + i, pattern + j);
                }
            }
            return pattern[j] == 0;
        } else if (c == '>') {
            // a run across directories: the rest tried from each place
            int j = i;
            while (pattern[j] == '*' || pattern[j] == '>')
                j++;
            if (!pattern[j])
                return 1;
            for (; i < (int)strlen(name); i++) {
                c = pattern[j];
                if (c == '?') {
                    if (matches(name + i, pattern + j))
                        return 1;
                } else if (c == '\\' || c == '/') {
                    if ((name[i] == '\\' || name[i] == '/') && matches(name + i, pattern + j))
                        return 1;
                } else if (c == name[i]) {
                    if (matches(name + i, pattern + j))
                        return 1;
                }
            }
            return pattern[j] == 0;
        } else if (c == '\\' || c == '/') {
            if (name[i] != '\\' && name[i] != '/')
                return 0;
        } else if (toupper(name[i]) != toupper(c)) {
            return 0;
        }
    }
    return name[i] == 0;
}

#ifdef PORT
// The player's mods (port/runtime/mods.h)
void moon_add_mods(NameIndex *index);
bool moon_is_left_out(const char *directory, const char *below, const char *name);
uint64_t moon_stamp(uint64_t stamp);
#endif

void NameIndex::add_matching_files(const char *directory, const char *pattern)
{
    char path[260];
    char rest[260];
    char name[260];
    char part[260];
    char next[260];
    strncpy(path, pattern, 260);
    char *wild = strchr(path, '*');
    char *c = strchr(path, '>');
    if (c && (!wild || c < wild))
        wild = c;
    c = strchr(path, '?');
    if (c && (!wild || c < wild))
        wild = c;
    if (wild) {
        // the directory part with the first wildcard; what follows it is
        // the rest
        char *separator = strchr(wild, '\\');
        if (separator) {
            strcpy(rest, separator);
            *separator = 0;
        } else {
            rest[0] = 0;
        }
        separator = strrchr(path, '\\');
        if (separator) {
            strcpy(name, separator + 1);
            separator[1] = 0;
        } else {
            strcpy(name, path);
            path[0] = 0;
        }
        // each ">" in it: the directories below, then a "*" there
        for (c = strchr(name, '>'); c; c = strchr(name, '>')) {
            part[0] = 0;
            strncpy(part, name, c - name);
            strcat(part, "*");
            strcpy(next, "\\>");
            strcat(next, c + 1);
            strcat(next, rest);
            add_matching_in_directory(directory, path, part, next);
            *c = '*';
        }
        add_matching_in_directory(directory, path, name, rest);
    } else {
        add_file(directory, pattern);
    }
}

void NameIndex::add_matching_in_directory(const char *directory, const char *prefix, const char *name,
                                          const char *rest)
{
    char path[260];
    WIN32_FIND_DATAA found;
    char next[260];
    strcpy(path, directory);
    if (directory[strlen(directory) - 1] != '\\')
        strncat(path, "\\", 260);
    strcat(path, prefix);
    strcat(path, "*");
    HANDLE find = FindFirstFileA(path, &found);
    if (find == INVALID_HANDLE_VALUE)
        return;
    do {
        // a "?" in a name is what the code page hasn't got: no wildcard
        for (char *c = found.cFileName; *c; c++)
            if (*c == '?')
                *c = 'x';
        if (strcmp(found.cFileName, ".") && strcmp(found.cFileName, "..")
            && matches(found.cFileName, name)) {
#ifdef PORT
            if (moon_is_left_out(directory, prefix, found.cFileName))
                continue;
#endif
            strcpy(next, prefix);
            strncat(next, found.cFileName, 260);
            strncat(next, rest, 260);
            add_matching_files(directory, next);
        }
    } while (FindNextFileA(find, &found));
    FindClose(find);
}

// --- the lookup -------------------------------------------------------------

const char *NameIndex::find_file(const char *name, IndexRecord *entry)
{
    if (!names.lookup(name, entry))
        return 0;
    if (entry->entry_flags & ENTRY_ELSEWHERE) {
        // held in another archive: by its id (">" and the id), or by its
        // name
        NameFile file;
        file.copy_construct(&files.elements[entry->file_index]);
        bool by_id = file.path.own()[0] == '>';
        file.path.release();
        if (by_id) {
            ByteText path;
            path.buffer = files.elements[entry->file_index].path.buffer;
            path.buffer->references++;
            IdEntry *named;
            const GUID &id = text_to_guid(path.buffer->text + 1);
            ByteText held;
            held.init();
            named = ids.find(id);
            const char *result;
            if (named) {
                held.release();
                held.buffer = named->name.buffer;
                held.buffer->references++;
                result = find_file(held.buffer->text, entry);
                held.release();
            } else {
                held.release();
                result = 0;
            }
            path.release();
            return result;
        } else {
            ByteText path;
            path.buffer = files.elements[entry->file_index].path.buffer;
            path.buffer->references++;
            const char *result = find_file(path.buffer->text, entry);
            path.release();
            return result;
        }
    }
    ByteText path;
    path.buffer = files.elements[entry->file_index].path.buffer;
    path.buffer->references++;
    const char *text = path.buffer->text;
    path.release();
    return text;
}

// --- the streams' constructors ----------------------------------------------

// The game's module, its string resources' (WinMain's hInstance)
extern "C" HINSTANCE g_instance;

IndexedFile *IndexedFile::construct_by_resource(unsigned id)
{
    char format[256];
    char text[256];
    construct();
    // the resource with the low byte cleared is the format, the id's own
    // text its argument
    unsigned length = LoadStringA(g_instance, id & 0xffffff00, format, 255);
    ByteText a;
    a.make_buffer(length);
    ByteText::Buffer *buffer = a.buffer;
    memcpy(buffer->text, format, length);
    buffer->length = length;
    buffer->text[length] = 0;
    unsigned size = LoadStringA(g_instance, id, text, 255);
    ByteText b;
    b.make_buffer(size);
    ByteText::Buffer *other = b.buffer;
    memcpy(other->text, text, size);
    other->length = size;
    other->text[size] = 0;
    ByteText name;
    join_path_called(&name, a.buffer->text, b.buffer->text);
    b.release();
    b.buffer = 0;
    a.release();
    a.buffer = 0;
    open(name.buffer->text, MODE_READ);
    name.release();
    return this;
}

IndexedFile *IndexedFile::construct_by_id(const GUID *id, unsigned mode)
{
    construct();
    ByteText held;
    held.init();
    ByteText name;
    IdEntry *named = g_index.ids.find(*id);
    if (named) {
        held.release();
        name.buffer = named->name.buffer;
        name.buffer->references++;
    } else {
        name.make(g_empty_text);
        held.release();
    }
    open(name.buffer->text, mode);
    name.release();
    return this;
}

// --- the index's pieces -----------------------------------------------------

ArchiveId *ArchiveId::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

IndexRecord *IndexRecord::construct()
{
    init();
    return this;
}

IndexRecord *IndexRecord::copy_construct(const IndexRecord *other)
{
    copy(other);
    return this;
}

NameFile *NameFile::copy_construct(const NameFile *other)
{
    path.buffer = 0;
    path.copy(&other->path);
    alignment = other->alignment;
    stamp = other->stamp;
    return this;
}

IndexRecord *IndexRecord::assign_called(const IndexRecord *other)
{
    entry_flags = other->entry_flags;
    offset = other->offset;
    size = other->size;
    entry_name.release();
    entry_name.buffer = other->entry_name.buffer;
    entry_name.buffer->references++;
    value = other->value;
    file_index = other->file_index;
    if (ArchiveId *id = other->archive_id) {
        ArchiveId *old = archive_id;
        archive_id = id;
        id->more();
        if (old && --old->references == 0)
            old->deleting_destructor(1);
    } else {
        ArchiveId *none = g_null_archive_id;
        if (archive_id)
            archive_id->less();
        archive_id = none;
    }
    return this;
}

IdEntry *IdTable::new_entry()
{
    if (!free_entries) {
        BlockLink *block = add_pool_block(&blocks, block_size, sizeof(IdEntry));
        IdEntry *entry = (IdEntry *)(block + 1) + block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, entry--) {
            entry->next = free_entries;
            free_entries = entry;
        }
    }
    IdEntry *entry = free_entries;
    free_entries = entry->next;
    count++;
    memset(&entry->id, 0, sizeof entry->id);
    construct_strings(&entry->name, 1);
    return entry;
}

NameEntry *NameTable::new_entry()
{
    if (!free_entries) {
        BlockLink *block = add_pool_block(&blocks, block_size, sizeof(NameEntry));
        NameEntry *free = (NameEntry *)(block + 1) + block_size - 1;
        for (int i = block_size - 1; i >= 0; i--, free--) {
            free->next = free_entries;
            free_entries = free;
        }
    }
    NameEntry *entry = free_entries;
    free_entries = entry->next;
    count++;
    construct_strings(&entry->name, 1);
    memset(&entry->record, 0, sizeof entry->record);
    for (int n = 1; n--; )
        entry->record.init();
    return entry;
}

// --- the builder ------------------------------------------------------------

NameIndex *NameIndex::construct(const char *name, const char *title, const char *id,
                                int value, const char *key,
                                const char *search_value, const char *data_value)
{
    names.construct();
    ids.construct();
    files.construct();
    searches.construct();
    data_directory.buffer = 0;
    data_directory.init();
    unused_numbers.construct();
    unsigned char *data = 0;
    IndexRecord entry;
    entry.init();
    ByteText module;
    module.init();
    if (!key || !*key) {
        module.release();
        module.buffer = 0;
        if (entry.archive_id)
            entry.archive_id->release_reference();
        entry.entry_name.release();
        return this;
    }
    HKEY user = 0;
    HKEY machine = 0;
    DWORD type;
    RegCreateKeyExA(g_registry_read_root, key, 0, 0, 0, KEY_READ, 0, &machine, &type);
    RegCreateKeyExA(g_registry_root, key, 0, 0, 0, KEY_ALL_ACCESS, 0, &user, &type);
    // the data directory, with a "\\" after it (none there: no index)
    DWORD size = 0;
    if (RegQueryValueExA(user, data_value, 0, &type, 0, &size))
        RegQueryValueExA(machine, data_value, 0, &type, 0, &size);
    unsigned char *text = 0;
    if (size) {
        text = data = (unsigned char *)allocate_cleared(size);
        if (data && RegQueryValueExA(user, data_value, 0, &type, data, &size))
            RegQueryValueExA(machine, data_value, 0, &type, data, &size);
    }
    data_directory.assign((const char *)text);
    if (data_directory.find_last('\\', -1) != (int)data_directory.buffer->length - 1)
        data_directory.append("\\");
    if (data)
        deallocate(data);
#ifdef PORT
    data = 0;                           // the original frees it again below where there's no search list
#endif
    // the search list: "directory/pattern" items, ";" between them
    DWORD length = 0;
    if (RegQueryValueExA(user, search_value, 0, &type, 0, &length))
        RegQueryValueExA(machine, search_value, 0, &type, 0, &length);
    DWORD list = length;
    if (length) {
        data = (unsigned char *)allocate_cleared(length);
        if (data) {
            length = list;
            if (RegQueryValueExA(user, search_value, 0, &type, data, &length))
                RegQueryValueExA(machine, search_value, 0, &type, data, &length);
            list = length;
        }
    }
    names.init_table(503);
    ids.init_table(199);
    if (list && data && *data) {
        char *item = (char *)data;
        do {
            char *following = strchr(item, ';');
            if (following) {
                *following = 0;
                following++;
            }
            char *slash;
            if (*item && (slash = strchr(item, '/')) != 0) {
                *slash = 0;
                // a directory without wildcards, on a drive or a share
                if (!strchr(item, '*') && !strchr(item, '?') && !strchr(item, '<')
                    && !strchr(item, '>')) {
                    while (*++slash)
                        if (*slash == '/')
                            *slash = '\\';
                    if (item[1] == ':' || (item[0] == '\\' && item[1] == '\\'))
                        add_matching_files(item, item + strlen(item) + 1);
                }
            }
            item = following;
        } while (item);
    }
    deallocate(data);
#ifdef PORT
    moon_add_mods(this);
#endif
    // the program's own entry, held by the executable
    entry.entry_name.assign(title);
    entry.value = value;
    entry.offset = 0;
    entry.entry_flags = 0;
    entry.size = -1;
    entry.file_index = files.count;
    ArchiveId *held = (ArchiveId *)allocate_cleared(sizeof(ArchiveId));
    if (held)
        held->construct(text_to_guid(id));
    if (entry.archive_id && --entry.archive_id->references == 0 && entry.archive_id)
        entry.archive_id->deleting_destructor(1);
    entry.archive_id = held;
    IndexRecord copy;
    copy.copy_construct(&entry);
    names.set(name, &copy);
    if (entry.archive_id)
        ids.at(entry.archive_id->id)->assign(name);
    char *path = (char *)allocate_cleared(260);
    GetModuleFileNameA(0, path, 260);
    module.assign(path);
    NameFile file;
    file.path.buffer = module.buffer;
    file.path.buffer->references++;
    file.stamp = 0;
    int index = files.count;
    if (index >= files.count)
        files.set_size(index + 1, -1, 1);
    files.elements[index].path.ref(&file.path);
    files.elements[index].alignment = file.alignment;
    files.elements[index].stamp = file.stamp;
    file.path.release();
    deallocate(path);
    if (g_registry_root == user)
        g_registry_root = 0;
    if (g_registry_read_root == machine)
        g_registry_read_root = 0;
    if (user)
        RegCloseKey(user);
    user = 0;
    if (machine)
        RegCloseKey(machine);
    machine = 0;
    module.release();
    module.buffer = 0;
    entry.release();
    return this;
}

// --- the reader -------------------------------------------------------------

// Whether two entries' ids are both there and differ
static __forceinline bool other_ids(const IndexRecord *a, const IndexRecord *b)
{
    return a->archive_id && b->archive_id && memcmp(&a->archive_id->id, &b->archive_id->id,
                                                    sizeof(GUID));
}

// ">" and the id as text, into out
static __forceinline void alias(ByteText *out, const ArchiveId *id)
{
    ByteText gt;
    gt.make(">");
    ByteText text;
    guid_to_text(&text, &id->id);
    join_strings(out, &gt, &text);
    text.release();
    gt.release();
}

// A new id read from the stream, its reference the caller's (0 if there's
// no memory)
static __forceinline ArchiveId *read_id(FileStream *stream)
{
    GUID id;
    stream->read(&id, sizeof id);
    ArchiveId *held = (ArchiveId *)allocate_cleared(sizeof(ArchiveId));
    if (held)
        held->construct(id);
    return held;
}

// The name in front of an entry's field: a byte of length, then the text,
// into text (length is the caller's: a failed read leaves the one before)
static __forceinline void read_text(FileStream *stream, char *text, BYTE &length)
{
    stream->read(&length, 1);
    stream->read(text, length);
    text[length] = 0;
}

// A file's path (260 characters): its directory's, a backslash and its name
static __forceinline void make_path(char *path, const char *directory, const char *name)
{
    strncpy(path, directory, 260);
    if (directory[strlen(directory) - 1] != '\\')
        strncat(path, "\\", 260);
    strncat(path, name, 260);
}

// A file added to the index: under its own name, or under its id if a copy at
// least as new has the name; and if it's an archive, its members the same way.
// It's this long as with its parts in functions of their own the compiler
// inlines other calls
void NameIndex::add_file(const char *directory, const char *name)
{
    ByteTextList removed;
    removed.construct();
    ByteText key;
    key.init();
    IndexRecord header;
    header.init();
    IndexRecord old;
    old.init();
    NameFile file;
    file.path.init();
    FileStream stream;
    stream.construct();
    char path[260];
    char text[260];
    WIN32_FIND_DATAA found;
    unsigned magic;
    BYTE size;          // of a text, of the header; the pass
    int added;
    int i;

    make_path(path, directory, name);
    HANDLE find = FindFirstFileA(path, &found);
    if (find == INVALID_HANDLE_VALUE || !FindClose(find)
        || (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        goto done;

    // a file the index has already: the names it held taken out first
    i = files.find(path);
    if (i < files.count) {
        removed.set_size(0, -1, 1);
        NameEntry *position = names.count ? (NameEntry *)-1 : 0;
        while (position) {
            NameEntry *entry = names.next(&position);
            key.release();
            key.buffer = entry->name.buffer;
            key.buffer->references++;
            header.assign_called(&entry->record);
            if (header.file_index == i) {
                int n = removed.count;
                removed.set_size(n + 1, -1, 1);
                removed.elements[n].assign(key.buffer->text);
                if (header.archive_id)
                    ids.remove(header.archive_id->id);
            }
        }
        for (int j = 0; j < removed.count; j++)
            names.remove(removed.elements[j].buffer->text);
    }

    // opened inflating, and as it is if the tag isn't there
    {
        for (size = 0; size < 2; size++) {
            stream.open(path, size ? MODE_READ : MODE_READ | 0x6000, 0, -1);
            if (!stream.good()) {
                if (!(stream.mode & 0x6000))
                    goto done;
                continue;
            }
            if (!stream.read(&magic, 4)->good())
                magic = 0;
            if ((magic & 0xffffff) == 0xd0a1ff || !(stream.mode & 0x6000))
                break;
            stream.close();
        }
    }

    // the header, if it has one
    header.size = -1;
    header.entry_name.assign(g_empty_text);
    header.entry_flags = 0;
    header.offset = 0;
    header.value = 0;
    header.set_id(g_null_archive_id);
    if ((magic & 0xffffff) == 0xd0a1ff) {
        size = 0;
        if (magic & ENTRY_NAME << 24) {
            stream.read(&size, 1);
            stream.read(text, size);
            text[size] = 0;
            header.entry_name.assign(text);
            size++;
        }
        if (magic & ENTRY_VALUE << 24) {
            stream.read(&header.value, 4);
            size += 4;
        }
        if (magic & ENTRY_ID << 24) {
            header.set_id(read_id(&stream));
            size += 16;
        }
        size += 4;
        header.entry_flags = (BYTE)(magic >> 24);
        header.offset = size;
        if ((header.entry_flags & ENTRY_COMPRESSED) != ((stream.mode & MODE_LEVEL) != 0))
            goto done;
    }
    if (unsigned level = stream.mode & MODE_LEVEL) {
        // the data starts after the header as stored: deflated, its size
        // is what it takes written again
        int written = 0;
        unsigned char *data = 0;
        BufferStream memory;
        memory.construct();
        memory.open_buffer(&data, &written, level | MODE_WRITE, -1, 0);
        memory.write_header(header.archive_id ? &header.archive_id->id : 0,
                            header.entry_name.buffer->text, header.value, 0);
        memory.Stream::own_finish();
        if (data) {
            deallocate(data);
            data = 0;
        }
        header.offset = written;
        memory.destruct();
    }
    if (!stream.good())
        goto done;

    // the file that holds it: this one, or the archive it names
    added = 0;
    if (header.entry_flags & ENTRY_ELSEWHERE) {
        read_text(&stream, text, size);
        i = files.find(text);
        if (i == files.count) {
            file.path.assign(text);
            goto add_file;
        }
    } else {
        i = files.find(path);
        if (i == files.count) {
            file.path.assign(path);
add_file:
            file.stamp = (unsigned __int64)found.ftLastWriteTime.dwHighDateTime << 32
                           | found.ftLastWriteTime.dwLowDateTime;
#ifdef PORT
            file.stamp = moon_stamp(file.stamp);
#endif
            NameFile copy = file;
            copy.path.buffer->references++;
            NameFile added_file;
            added_file.copy_construct(&copy);
            files.add(&added_file);
            copy.path.release();
            added = 1;
        }
    }
    header.file_index = i;
    stream.close();

    // the file's own name ("Which copy wins", docs/FORMATS.md)
    strcpy(path, name);
    if (names.lookup(name, &old)) {
        if (files.elements[old.file_index].stamp >= file.stamp) {
            // the copy there is at least as new: this one is kept under
            // its id if it has another, unless a copy there is as new
            if (!other_ids(&header, &old)) {
                if (added)
                    files.remove_last();
                goto done;
            }
            ByteText other;
            alias(&other, header.archive_id);
            bool there = names.lookup(other.buffer->text, &old);
            other.release();
            if (there && files.elements[old.file_index].stamp >= file.stamp) {
                if (added)
                    files.remove_last();
                goto done;
            }
            alias(&other, header.archive_id);
            strcpy(path, other.buffer->text);
            other.release();
            if (there) {
                if (old.archive_id)
                    ids.remove(old.archive_id->id);
                names.remove(path);
            }
        } else if (other_ids(&header, &old)) {
            // this one is newer: the old copy kept under its id
            ids.remove(old.archive_id->id);
            names.remove(path);
            ByteText other;
            alias(&other, old.archive_id);
            IndexRecord copy;
            copy.copy_construct(&old);
            names.set(other.buffer->text, &copy, true);
            ids.at(old.archive_id->id)->assign(other.buffer->text);
            other.release();
        } else {
            if (old.archive_id)
                ids.remove(old.archive_id->id);
            names.remove(path);
        }
    }
    {
        IndexRecord copy;
        copy.copy_construct(&header);
        names.set(path, &copy, true);
        if (header.archive_id)
            ids.at(header.archive_id->id)->assign(path);
    }
    if (header.value != VALUE_ARCHIVE)
        goto done;

    // an archive: its directory, from the trailer at its end
    {
        make_path(path, directory, name);
        stream.open(path, MODE_READ | MODE_SEEK, 0, -1);
        if (!stream.good())
            goto forget;
        stream.seek(0, 2);
        int end = stream.tell();
        if (!end)
            goto forget;
        stream.seek(-4, 2);
        int length;
        if (!stream.read(&length, 4)->good())
            goto forget;
        stream.close();
        if (!stream.open(path, header.entry_flags & ENTRY_COMPRESSED ? MODE_READ | 0x6000
                                                                         : MODE_READ,
                         end - length, length))
            goto forget;
        int archive = header.file_index;
        unsigned __int64 stamp;
        stream.read(&stamp, 8);
#ifdef PORT
        stamp = moon_stamp(stamp);
#endif
        files.elements[archive].stamp = stamp;
        WORD count;
        stream.read(&count, 2);

        // each member. A member held elsewhere leaves its file's index in the
        // count: the original's own slip, kept
        for (i = 0; i < count; i++) {
            read_text(&stream, path, size);
            stream.read(&header.entry_flags, 1);
            stream.read(&header.offset, 4);
            stream.read(&header.size, 4);
            stream.read(&header.file_index, 4);         // its size inflated: not kept
            if (header.entry_flags & ENTRY_NAME) {
                read_text(&stream, text, size);
                header.entry_name.assign(text);
            } else {
                header.entry_name.assign(g_empty_text);
            }
            if (header.entry_flags & ENTRY_VALUE)
                stream.read(&header.value, 4);
            else
                header.value = 0;
            header.set_id(header.entry_flags & ENTRY_ID ? read_id(&stream) : g_null_archive_id);
            added = 0;
            if (header.entry_flags & ENTRY_ELSEWHERE) {
                read_text(&stream, text, size);
                i = files.find(text);
                if (i == files.count) {
                    // a new archive, with the stamp in file as it was left
                    file.path.assign(text);
                    NameFile copy = file;
                    copy.path.buffer->references++;
                    NameFile added_file;
                    added_file.copy_construct(&copy);
                    files.add(&added_file);
                    copy.path.release();
                    added = 1;
                }
                header.file_index = i;
            } else {
                header.file_index = archive;
            }
            if (!stream.good())
                goto forget;

            if (names.lookup(path, &old)) {
                if (files.elements[old.file_index].stamp
                    >= files.elements[header.file_index].stamp) {
                    if (!other_ids(&header, &old)) {
                        if (added)
                            files.remove_last();
                        continue;
                    }
                    ByteText other;
                    alias(&other, header.archive_id);
                    bool there = names.lookup(other.buffer->text, &old);
                    other.release();
                    if (there && files.elements[old.file_index].stamp
                                 >= files.elements[header.file_index].stamp) {
                        if (added)
                            files.remove_last();
                        continue;
                    }
                    alias(&other, header.archive_id);
                    strcpy(path, other.buffer->text);
                    other.release();
                    if (there) {
                        if (old.archive_id)
                            ids.remove(old.archive_id->id);
                        names.remove(path);
                    }
                } else if (other_ids(&header, &old)) {
                    ids.remove(old.archive_id->id);
                    names.remove(path);
                    ByteText other;
                    alias(&other, old.archive_id);
                    IndexRecord copy;
                    copy.copy_construct(&old);
                    names.set(other.buffer->text, &copy);
                    ids.at(old.archive_id->id)->assign(other.buffer->text);
                    other.release();
                } else {
                    if (old.archive_id)
                        ids.remove(old.archive_id->id);
                    names.remove(path);
                }
            }
            IndexRecord copy;
            copy.copy_construct(&header);
            names.set(path, &copy);
            if (header.archive_id)
                ids.at(header.archive_id->id)->assign(path);
        }
        if (!stream.good())
            remove_file(name);
    }
done:
    stream.destruct();
    file.path.release();
    file.path.buffer = 0;
    old.release();
    header.release();
    key.release();
    removed.destruct();
    return;
forget:
    remove_file(name);
    goto done;
}

// --- by name ----------------------------------------------------------------

extern "C" ByteText *__stdcall find_file_path(ByteText *out, const char *name)
{
    IndexRecord entry;
    entry.init();
    const char *path = g_index.find_file(name, &entry);
    if (!path) {
        out->make(g_empty_text);
        if (entry.archive_id)
            entry.archive_id->release_reference();
        entry.entry_name.release();
        return out;
    }
    if (entry.size != -1) {
        out->make(g_empty_text);
        entry.release();
        return out;
    }
    out->make(path);
    entry.release();
    return out;
}

extern "C" int __stdcall delete_file_called(const char *name)
{
    IndexRecord entry;
    entry.init();
    const char *path = g_index.find_file(name, &entry);
    if (!path) {
        entry.release();
        return 0;
    }
    if (entry.size == -1)
        DeleteFileA(path);
    g_index.remove_file(name);
    entry.release();
    return 1;
}

#define COPY_BLOCK 0x4000

// The file a name is in, or its part of an archive, copied to another name in
// the data directory, which goes into the index; whether it was
extern "C" int __stdcall copy_indexed_file(const char *to, const char *from)
{
    IndexRecord entry;
    entry.init();
    const char *path = g_index.find_file(from, &entry);
    if (!path) {
        entry.destruct();
        return 0;
    }
    if (entry.size == -1) {
        ByteText joined, directory;
        directory.copy(&g_data_directory);
        int copied = CopyFileA(path, join_byte_texts(&joined, &directory, to)->buffer->text, FALSE);
        joined.release();
        joined.buffer = 0;
        directory.release();
        if (!copied) {
            entry.release();
            return 0;
        }
    } else if (entry.entry_flags & ENTRY_COMPRESSED ? entry.entry_flags & ENTRY_DEFLATE
                                                : !(entry.entry_flags & (ENTRY_DEFLATE | ENTRY_TEXT))) {
        // as it is in the archive
        FileStream in;
        in.Stream::construct_called();
        in.file = INVALID_HANDLE_VALUE;
        set_vftable(&in, &FileStream::vftable);
        in.open(path, MODE_READ, entry.offset, entry.size);
        ByteText joined, directory;
        directory.copy(&g_data_directory);
        const char *name = join_byte_texts(&joined, &directory, to)->buffer->text;
        FileStream out;
        out.Stream::construct_called();
        out.file = INVALID_HANDLE_VALUE;
        set_vftable(&out, &FileStream::vftable);
        out.open(name, MODE_WRITE, 0, -1);
        joined.release();
        joined.buffer = 0;
        directory.release();
        int left = entry.size;
        // (never freed)
        char *block = (char *)allocate_cleared(left < COPY_BLOCK ? left : COPY_BLOCK);
        for (; left > COPY_BLOCK; left -= COPY_BLOCK) {
            in.read(block, COPY_BLOCK);
            out.Stream::write(block, COPY_BLOCK);
        }
        in.read(block, left);
        out.Stream::write(block, left);
        if (!in.good() || !out.good()) {
            set_vftable(&out, &FileStream::vftable);
            out.own_finish();
            out.Stream::destruct_called();
            set_vftable(&in, &FileStream::vftable);
            in.own_finish();
            in.Stream::destruct_called();
            entry.destruct();
            return 0;
        }
        in.Stream::own_finish();
        if (in.file)
            CloseHandle(in.file);
        in.file = 0;
        out.Stream::own_finish();
        if (out.file)
            CloseHandle(out.file);
        out.file = 0;
        ByteText where;
        where.copy(&g_data_directory);
        g_index.add_file(where.buffer->text, to);
        where.release();
        set_vftable(&out, &FileStream::vftable);
        out.own_finish();
        out.Stream::destruct_called();
        set_vftable(&in, &FileStream::vftable);
        in.own_finish();
        in.Stream::destruct_called();
        entry.release();
        return 1;
    } else {
        // inflated, a byte at a time
        IndexedFile in;
        in.FileStream::construct_called();
        in.written_name.buffer = 0;
        in.written_name.init();
        set_vftable(&in, &IndexedFile::vftable);
        in.open(from, MODE_READ);
        IndexedFile out;
        out.FileStream::construct_called();
        out.written_name.buffer = 0;
        out.written_name.init();
        set_vftable(&out, &IndexedFile::vftable);
        out.open(to, MODE_WRITE | (entry.entry_flags & ENTRY_TEXT ? MODE_TEXT : 0)
                                 | (entry.entry_flags & ENTRY_DEFLATE ? 0x6000 : 0));
        char c;
        if (in.can_read())
            c = in.buffer[in.buffer_position++];
#ifdef PORT
        else
            c = 0;                      // an empty file
#endif
        while (in.good() && out.good()) {
            if (out.can_write()) {
                out.buffer[out.buffer_position++] = c;
                if (out.buffer_position + out.buffer_start > out.length)
                    out.length = out.buffer_position + out.buffer_start;
            }
            if (in.can_read())
                c = in.buffer[in.buffer_position++];
        }
        int copied = out.good() && (in.status & STATUS_END);
        if (copied) {
            in.own_finish();
            out.own_finish();
        } else {
            out.status = STATUS_FAILED;         // it doesn't go into the index
        }
        set_vftable(&out, &IndexedFile::vftable);
        out.own_finish();
        out.written_name.release();
        out.written_name.buffer = 0;
        out.FileStream::destruct_called();
        set_vftable(&in, &IndexedFile::vftable);
        in.own_finish();
        in.written_name.release();
        in.written_name.buffer = 0;
        in.FileStream::destruct_called();
        if (!copied) {
            entry.destruct();
            return 0;
        }
        entry.release();
        return 1;
    }
    ByteText where;
    where.copy(&g_data_directory);
    g_index.add_file(where.buffer->text, to);
    where.release();
    entry.release();
    return 1;
}

extern "C" ByteText *__stdcall join_path(ByteText *out, const char *directory,
                                         const char *name, va_list arguments)
{
    ByteText path;
    path.init();
    if (directory && *directory) {
        if (name && *name) {
            ByteText text, separated, format;
            text.make(directory);
            ByteText *joined = join_byte_texts(&format, join_byte_texts(&separated, &text, "\\"),
                                               name);
            path.format_list(joined->buffer->text, arguments);
            format.release();
            format.buffer = 0;
            separated.release();
            separated.buffer = 0;
            text.release();
            text.buffer = 0;
        } else {
            path.format_list(directory, arguments);
        }
    } else if (name && *name) {
        // The original gives the arguments' list as an argument here
        format_bytes(&path, name, arguments);
    }
    return path.give(out);
}

extern "C" int __cdecl open_formatted_name(IndexedFile *stream, const char *directory,
                                           const char *name, ...)
{
    va_list arguments;
    va_start(arguments, name);
    ByteText path;
    ByteText *formatted = join_path(&path, directory, name, arguments);
    int result = stream->open(formatted->buffer->text, MODE_READ);
    path.release();
    return result;
}

// --- an archive's header ----------------------------------------------------

Stream *Stream::write_header(const GUID *id, const char *name, int value, int restart)
{
    if (!good() || buffer_start) {
        status = STATUS_FAILED;
        return this;
    }
    if (name && !*name)
        name = 0;
    if (!name && !id && !value)
        return this;
    // zlib's two header bytes and "\xa1\xd0", the flags in the byte between;
    // the original has it as one number
    unsigned magic = ((((mode & MODE_LEVEL ? ENTRY_COMPRESSED : 0) | (id ? ENTRY_ID : 0)
                        | (name ? ENTRY_NAME : 0) | (value ? ENTRY_VALUE : 0)) << 4
                       | (mode & MODE_TEXT)) << 20) | 0xd0a1ff;
    write(&magic, 4);
    if (name) {
        BYTE length = (BYTE)strlen(name);
        write(&length, 1);
        write(name, length);
    }
    if (value)
        write(&value, 4);
    if (id)
        write(id, sizeof *id);
    if (restart)
        restart_zlib();
    return this;
}

void IndexRecord::destruct()
{
    release();
    entry_name.buffer = 0;
}
