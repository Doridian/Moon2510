// The archives' index (src/index.h; docs/FORMATS.md, "The index")
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "stream.h"

// --- the ids as text --------------------------------------------------------

extern "C" ByteText *__stdcall FUN_006fcb80(ByteText *out, const GUID *id)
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

extern "C" GUID __stdcall FUN_006fcc20(const char *name)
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

int Type_006f6940::FUN_006f8320(const char *name, const char *pattern)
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
                return FUN_006f8320(name + i, pattern + j - 1);
            for (; i < (int)strlen(name); i++) {
                c = pattern[j];
                if (c == '?') {
                    if (FUN_006f8320(name + i, pattern + j))
                        return 1;
                } else if (c == '\\' || c == '/') {
                    if ((name[i] == '\\' || name[i] == '/') && FUN_006f8320(name + i, pattern + j))
                        return 1;
                } else if (name[i] != '\\' && name[i] != '/') {
                    if (FUN_006f8320(name + i, pattern + j))
                        return 1;
                } else {
                    return FUN_006f8320(name + i, pattern + j);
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
                    if (FUN_006f8320(name + i, pattern + j))
                        return 1;
                } else if (c == '\\' || c == '/') {
                    if ((name[i] == '\\' || name[i] == '/') && FUN_006f8320(name + i, pattern + j))
                        return 1;
                } else if (c == name[i]) {
                    if (FUN_006f8320(name + i, pattern + j))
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

void Type_006f6940::FUN_006f7e70(const char *directory, const char *pattern)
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
            FUN_006f8120(directory, path, part, next);
            *c = '*';
        }
        FUN_006f8120(directory, path, name, rest);
    } else {
        FUN_006f8570(directory, pattern);
    }
}

void Type_006f6940::FUN_006f8120(const char *directory, const char *prefix, const char *name,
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
            && FUN_006f8320(found.cFileName, name)) {
            strcpy(next, prefix);
            strncat(next, found.cFileName, 260);
            strncat(next, rest, 260);
            FUN_006f7e70(directory, next);
        }
    } while (FindNextFileA(find, &found));
    FindClose(find);
}

// --- the lookup -------------------------------------------------------------

const char *Type_006f6940::find_file(const char *name, IndexRecord *entry)
{
    if (!field_0.lookup(name, entry))
        return 0;
    if (entry->field_0 & ENTRY_ELSEWHERE) {
        // held in another archive: by its id (">" and the id), or by its
        // name
        Type_0073d0ec file;
        file.FUN_006f7790(&files.elements[entry->field_18]);
        bool by_id = file.path.own()[0] == '>';
        file.path.release();
        if (by_id) {
            ByteText path;
            path.buffer = files.elements[entry->field_18].path.buffer;
            path.buffer->references++;
            Type_0073d0fc *named;
            const GUID &id = FUN_006fcc20(path.buffer->text + 1);
            ByteText held;
            held.init();
            named = field_1c.find(id);
            const char *result;
            if (named) {
                held.release();
                held.buffer = named->field_18.buffer;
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
            path.buffer = files.elements[entry->field_18].path.buffer;
            path.buffer->references++;
            const char *result = find_file(path.buffer->text, entry);
            path.release();
            return result;
        }
    }
    ByteText path;
    path.buffer = files.elements[entry->field_18].path.buffer;
    path.buffer->references++;
    const char *text = path.buffer->text;
    path.release();
    return text;
}

// --- the streams' constructors ----------------------------------------------

// The game's module, its string resources' (WinMain's hInstance)
extern "C" HINSTANCE g_instance;

IndexedFile *IndexedFile::FUN_006f55b0(unsigned id)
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
    FUN_0051b160(&name, a.buffer->text, b.buffer->text);
    b.release();
    b.buffer = 0;
    a.release();
    a.buffer = 0;
    open(name.buffer->text, MODE_READ);
    name.release();
    return this;
}

IndexedFile *IndexedFile::FUN_006f5780(const GUID *id, unsigned mode)
{
    construct();
    ByteText held;
    held.init();
    ByteText name;
    Type_0073d0fc *named = g_index.field_1c.find(*id);
    if (named) {
        held.release();
        name.buffer = named->field_18.buffer;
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

ArchiveId *ArchiveId::FUN_006f7220(unsigned flags)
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

IndexRecord *IndexRecord::FUN_006f67f0(const IndexRecord *other)
{
    copy(other);
    return this;
}

Type_0073d0ec *Type_0073d0ec::FUN_006f7790(const Type_0073d0ec *other)
{
    path.buffer = 0;
    path.copy(&other->path);
    field_4 = other->field_4;
    field_8 = other->field_8;
    return this;
}

IndexRecord *IndexRecord::FUN_006f6890(const IndexRecord *other)
{
    field_0 = other->field_0;
    field_4 = other->field_4;
    field_8 = other->field_8;
    entry_name.release();
    entry_name.buffer = other->entry_name.buffer;
    entry_name.buffer->references++;
    field_10 = other->field_10;
    field_18 = other->field_18;
    if (ArchiveId *id = other->archive_id) {
        ArchiveId *old = archive_id;
        archive_id = id;
        id->more();
        if (old && --old->references == 0)
            old->deleting_destructor(1);
    } else {
        ArchiveId *none = DAT_0073d06c;
        if (archive_id)
            archive_id->less();
        archive_id = none;
    }
    return this;
}

Type_0073d0fc *Class_0073d0fc::FUN_006fe250()
{
    if (!field_10) {
        BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Type_0073d0fc));
        Type_0073d0fc *entry = (Type_0073d0fc *)(block + 1) + field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Type_0073d0fc *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    memset(&entry->field_8, 0, sizeof entry->field_8);
    construct_strings(&entry->field_18, 1);
    return entry;
}

NameEntry *Class_0073d10c::LS_00715420()
{
    if (!field_10) {
        BlockLink *block = add_pool_block(&field_14, field_18, sizeof(NameEntry));
        NameEntry *free = (NameEntry *)(block + 1) + field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, free--) {
            free->field_0 = field_10;
            field_10 = free;
        }
    }
    NameEntry *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    construct_strings(&entry->field_8, 1);
    memset(&entry->field_c, 0, sizeof entry->field_c);
    for (int n = 1; n--; )
        entry->field_c.init();
    return entry;
}

// --- the builder ------------------------------------------------------------

Type_006f6940 *Type_006f6940::FUN_006f6940(const char *name, const char *title, const char *id,
                                           int value, const char *key,
                                           const char *search_value, const char *data_value)
{
    field_0.construct();
    field_1c.construct();
    files.construct();
    field_4c.construct();
    field_60.buffer = 0;
    field_60.init();
    field_64.construct();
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
    RegCreateKeyExA(DAT_00a6a254, key, 0, 0, 0, KEY_READ, 0, &machine, &type);
    RegCreateKeyExA(DAT_00a6a250, key, 0, 0, 0, KEY_ALL_ACCESS, 0, &user, &type);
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
    field_60.assign((const char *)text);
    if (field_60.find_last('\\', -1) != (int)field_60.buffer->length - 1)
        field_60.append("\\");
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
    field_0.init_table(503);
    field_1c.init_table(199);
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
                        FUN_006f7e70(item, item + strlen(item) + 1);
                }
            }
            item = following;
        } while (item);
    }
    deallocate(data);
    // the program's own entry, held by the executable
    entry.entry_name.assign(title);
    entry.field_10 = value;
    entry.field_4 = 0;
    entry.field_0 = 0;
    entry.field_8 = -1;
    entry.field_18 = files.count;
    ArchiveId *held = (ArchiveId *)allocate_cleared(sizeof(ArchiveId));
    if (held) {
        const GUID &made = FUN_006fcc20(id);
        held->construct(made);
    }
    if (entry.archive_id && --entry.archive_id->references == 0 && entry.archive_id)
        entry.archive_id->deleting_destructor(1);
    entry.archive_id = held;
    IndexRecord copy;
    copy.FUN_006f67f0(&entry);
    field_0.set(name, &copy);
    if (entry.archive_id)
        field_1c.at(entry.archive_id->field_8)->assign(name);
    char *path = (char *)allocate_cleared(260);
    GetModuleFileNameA(0, path, 260);
    module.assign(path);
    Type_0073d0ec file;
    file.path.buffer = module.buffer;
    file.path.buffer->references++;
    file.field_8 = 0;
    int index = files.count;
    if (index >= files.count)
        files.LS_00715520(index + 1, -1, 1);
    files.elements[index].path.ref(&file.path);
    files.elements[index].field_4 = file.field_4;
    files.elements[index].field_8 = file.field_8;
    file.path.release();
    deallocate(path);
    if (DAT_00a6a250 == user)
        DAT_00a6a250 = 0;
    if (DAT_00a6a254 == machine)
        DAT_00a6a254 = 0;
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
    return a->archive_id && b->archive_id && memcmp(&a->archive_id->field_8, &b->archive_id->field_8,
                                                    sizeof(GUID));
}

// ">" and the id as text, into out
static __forceinline void alias(ByteText *out, const ArchiveId *id)
{
    ByteText gt;
    gt.make(">");
    ByteText text;
    FUN_006fcb80(&text, &id->field_8);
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

void Type_006f6940::FUN_006f8570(const char *directory, const char *name)
{
    Class_0072b690 removed;
    removed.construct();
    ByteText key;
    key.init();
    IndexRecord header;
    header.init();
    IndexRecord old;
    old.init();
    Type_0073d0ec file;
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

    strncpy(path, directory, 260);
    if (directory[strlen(directory) - 1] != '\\')
        strncat(path, "\\", 260);
    strncat(path, name, 260);
    HANDLE find = FindFirstFileA(path, &found);
    if (find == INVALID_HANDLE_VALUE || !FindClose(find)
        || (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        goto done;

    // a file the index has already: the names it held taken out first
    i = files.find(path);
    if (i < files.count) {
        removed.FUN_004095a0(0, -1, 1);
        NameEntry *position = field_0.field_c ? (NameEntry *)-1 : 0;
        while (position) {
            NameEntry *entry = field_0.next(&position);
            key.release();
            key.buffer = entry->field_8.buffer;
            key.buffer->references++;
            header.FUN_006f6890(&entry->field_c);
            if (header.field_18 == i) {
                int n = removed.count;
                removed.FUN_004095a0(n + 1, -1, 1);
                removed.elements[n].assign(key.buffer->text);
                if (header.archive_id)
                    field_1c.remove(header.archive_id->field_8);
            }
        }
        for (int j = 0; j < removed.count; j++)
            field_0.remove(removed.elements[j].buffer->text);
    }

    // opened inflating, and as it is if the tag isn't there
    {
        for (size = 0; size < 2; size++) {
            stream.FUN_006f4c80(path, size ? MODE_READ : MODE_READ | 0x6000, 0, -1);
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
    header.field_8 = -1;
    header.entry_name.assign(g_empty_text);
    header.field_0 = 0;
    header.field_4 = 0;
    header.field_10 = 0;
    header.set_id(DAT_0073d06c);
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
            stream.read(&header.field_10, 4);
            size += 4;
        }
        if (magic & ENTRY_ID << 24) {
            header.set_id(read_id(&stream));
            size += 16;
        }
        size += 4;
        header.field_0 = (BYTE)(magic >> 24);
        header.field_4 = size;
        if ((header.field_0 & ENTRY_COMPRESSED) != ((stream.mode & MODE_LEVEL) != 0))
            goto done;
    }
    if (unsigned level = stream.mode & MODE_LEVEL) {
        // the data starts after the header as stored: deflated, its size
        // is what it takes written again
        int written = 0;
        unsigned char *data = 0;
        Class_0073d0a0 memory;
        memory.construct();
        memory.FUN_006f5320(&data, &written, level | MODE_WRITE, -1, 0);
        memory.FUN_006f5d30(header.archive_id ? &header.archive_id->field_8 : 0,
                            header.entry_name.buffer->text, header.field_10, 0);
        memory.FUN_006f3f60();
        if (data) {
            deallocate(data);
            data = 0;
        }
        header.field_4 = written;
        memory.destruct();
    }
    if (!stream.good())
        goto done;

    // the file that holds it: this one, or the archive it names
    added = 0;
    if (header.field_0 & ENTRY_ELSEWHERE) {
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
            file.field_8 = (unsigned __int64)found.ftLastWriteTime.dwHighDateTime << 32
                           | found.ftLastWriteTime.dwLowDateTime;
            Type_0073d0ec copy = file;
            copy.path.buffer->references++;
            Type_0073d0ec added_file;
            added_file.FUN_006f7790(&copy);
            files.add(&added_file);
            copy.path.release();
            added = 1;
        }
    }
    header.field_18 = i;
    stream.close();

    // the file's own name ("Which copy wins", docs/FORMATS.md)
    strcpy(path, name);
    if (field_0.lookup(name, &old)) {
        if (files.elements[old.field_18].field_8 >= file.field_8) {
            // the copy there is at least as new: this one is kept under
            // its id if it has another, unless a copy there is as new
            if (!other_ids(&header, &old)) {
                if (added)
                    files.remove_last();
                goto done;
            }
            ByteText other;
            alias(&other, header.archive_id);
            bool there = field_0.lookup(other.buffer->text, &old);
            other.release();
            if (there && files.elements[old.field_18].field_8 >= file.field_8) {
                if (added)
                    files.remove_last();
                goto done;
            }
            alias(&other, header.archive_id);
            strcpy(path, other.buffer->text);
            other.release();
            if (there) {
                if (old.archive_id)
                    field_1c.remove(old.archive_id->field_8);
                field_0.remove(path);
            }
        } else if (other_ids(&header, &old)) {
            // this one is newer: the old copy kept under its id
            field_1c.remove(old.archive_id->field_8);
            field_0.remove(path);
            ByteText other;
            alias(&other, old.archive_id);
            IndexRecord copy;
            copy.FUN_006f67f0(&old);
            field_0.set(other.buffer->text, &copy, true);
            field_1c.at(old.archive_id->field_8)->assign(other.buffer->text);
            other.release();
        } else {
            if (old.archive_id)
                field_1c.remove(old.archive_id->field_8);
            field_0.remove(path);
        }
    }
    {
        IndexRecord copy;
        copy.FUN_006f67f0(&header);
        field_0.set(path, &copy, true);
        if (header.archive_id)
            field_1c.at(header.archive_id->field_8)->assign(path);
    }
    if (header.field_10 != VALUE_ARCHIVE)
        goto done;

    // an archive: its directory, from the trailer at its end
    {
        strncpy(path, directory, 260);
        if (directory[strlen(directory) - 1] != '\\')
            strncat(path, "\\", 260);
        strncat(path, name, 260);
        stream.FUN_006f4c80(path, MODE_READ | MODE_SEEK, 0, -1);
        if (!stream.good())
            goto forget;
        stream.FUN_006f4660(0, 2);
        int end = stream.tell();
        if (!end)
            goto forget;
        stream.FUN_006f4660(-4, 2);
        int length;
        if (!stream.read(&length, 4)->good())
            goto forget;
        stream.close();
        if (!stream.FUN_006f4c80(path, header.field_0 & ENTRY_COMPRESSED ? MODE_READ | 0x6000
                                                                         : MODE_READ,
                                 end - length, length))
            goto forget;
        int archive = header.field_18;
        unsigned __int64 stamp;
        stream.read(&stamp, 8);
        files.elements[archive].field_8 = stamp;
        WORD count;
        stream.read(&count, 2);

        // each member. A member held elsewhere leaves its file's index in the
        // count: the original's own slip, kept
        for (i = 0; i < count; i++) {
            read_text(&stream, path, size);
            stream.read(&header.field_0, 1);
            stream.read(&header.field_4, 4);
            stream.read(&header.field_8, 4);
            stream.read(&header.field_18, 4);           // its size inflated: not kept
            if (header.field_0 & ENTRY_NAME) {
                read_text(&stream, text, size);
                header.entry_name.assign(text);
            } else {
                header.entry_name.assign(g_empty_text);
            }
            if (header.field_0 & ENTRY_VALUE)
                stream.read(&header.field_10, 4);
            else
                header.field_10 = 0;
            header.set_id(header.field_0 & ENTRY_ID ? read_id(&stream) : DAT_0073d06c);
            added = 0;
            if (header.field_0 & ENTRY_ELSEWHERE) {
                read_text(&stream, text, size);
                i = files.find(text);
                if (i == files.count) {
                    // a new archive, with the stamp in file as it was left
                    file.path.assign(text);
                    Type_0073d0ec copy = file;
                    copy.path.buffer->references++;
                    Type_0073d0ec added_file;
                    added_file.FUN_006f7790(&copy);
                    files.add(&added_file);
                    copy.path.release();
                    added = 1;
                }
                header.field_18 = i;
            } else {
                header.field_18 = archive;
            }
            if (!stream.good())
                goto forget;

            if (field_0.lookup(path, &old)) {
                if (files.elements[old.field_18].field_8
                    >= files.elements[header.field_18].field_8) {
                    if (!other_ids(&header, &old)) {
                        if (added)
                            files.remove_last();
                        continue;
                    }
                    ByteText other;
                    alias(&other, header.archive_id);
                    bool there = field_0.lookup(other.buffer->text, &old);
                    other.release();
                    if (there && files.elements[old.field_18].field_8
                                 >= files.elements[header.field_18].field_8) {
                        if (added)
                            files.remove_last();
                        continue;
                    }
                    alias(&other, header.archive_id);
                    strcpy(path, other.buffer->text);
                    other.release();
                    if (there) {
                        if (old.archive_id)
                            field_1c.remove(old.archive_id->field_8);
                        field_0.remove(path);
                    }
                } else if (other_ids(&header, &old)) {
                    field_1c.remove(old.archive_id->field_8);
                    field_0.remove(path);
                    ByteText other;
                    alias(&other, old.archive_id);
                    IndexRecord copy;
                    copy.FUN_006f67f0(&old);
                    field_0.set(other.buffer->text, &copy);
                    field_1c.at(old.archive_id->field_8)->assign(other.buffer->text);
                    other.release();
                } else {
                    if (old.archive_id)
                        field_1c.remove(old.archive_id->field_8);
                    field_0.remove(path);
                }
            }
            IndexRecord copy;
            copy.FUN_006f67f0(&header);
            field_0.set(path, &copy);
            if (header.archive_id)
                field_1c.at(header.archive_id->field_8)->assign(path);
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
    if (entry.field_8 != -1) {
        out->make(g_empty_text);
        entry.release();
        return out;
    }
    out->make(path);
    entry.release();
    return out;
}

extern "C" int __stdcall FUN_006f6150(const char *name)
{
    IndexRecord entry;
    entry.init();
    const char *path = g_index.find_file(name, &entry);
    if (!path) {
        entry.release();
        return 0;
    }
    if (entry.field_8 == -1)
        DeleteFileA(path);
    g_index.remove_file(name);
    entry.release();
    return 1;
}

#define COPY_BLOCK 0x4000

// The file a name is in, or its part of an archive, copied to another name in
// the data directory, which goes into the index; whether it was
extern "C" int __stdcall FUN_006f6230(const char *to, const char *from)
{
    IndexRecord entry;
    entry.init();
    const char *path = g_index.find_file(from, &entry);
    if (!path) {
        entry.destruct();
        return 0;
    }
    if (entry.field_8 == -1) {
        ByteText joined, directory;
        directory.copy(&DAT_00759fb8);
        int copied = CopyFileA(path, FUN_006ff6a0(&joined, &directory, to)->buffer->text, FALSE);
        joined.release();
        joined.buffer = 0;
        directory.release();
        if (!copied) {
            entry.release();
            return 0;
        }
    } else if (entry.field_0 & ENTRY_COMPRESSED ? entry.field_0 & ENTRY_DEFLATE
                                                : !(entry.field_0 & (ENTRY_DEFLATE | ENTRY_TEXT))) {
        // as it is in the archive
        FileStream in;
        in.FUN_006f3db0();
        in.file = INVALID_HANDLE_VALUE;
        set_vftable(&in, &FileStream::vftable);
        in.FUN_006f4c80(path, MODE_READ, entry.field_4, entry.field_8);
        ByteText joined, directory;
        directory.copy(&DAT_00759fb8);
        const char *name = FUN_006ff6a0(&joined, &directory, to)->buffer->text;
        FileStream out;
        out.FUN_006f3db0();
        out.file = INVALID_HANDLE_VALUE;
        set_vftable(&out, &FileStream::vftable);
        out.FUN_006f4c80(name, MODE_WRITE, 0, -1);
        joined.release();
        joined.buffer = 0;
        directory.release();
        int left = entry.field_8;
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
            out.FUN_006f4d80();
            out.FUN_006f3e00();
            set_vftable(&in, &FileStream::vftable);
            in.FUN_006f4d80();
            in.FUN_006f3e00();
            entry.destruct();
            return 0;
        }
        in.FUN_006f3f60();
        if (in.file)
            CloseHandle(in.file);
        in.file = 0;
        out.FUN_006f3f60();
        if (out.file)
            CloseHandle(out.file);
        out.file = 0;
        ByteText where;
        where.copy(&DAT_00759fb8);
        g_index.FUN_006f8570(where.buffer->text, to);
        where.release();
        set_vftable(&out, &FileStream::vftable);
        out.FUN_006f4d80();
        out.FUN_006f3e00();
        set_vftable(&in, &FileStream::vftable);
        in.FUN_006f4d80();
        in.FUN_006f3e00();
        entry.release();
        return 1;
    } else {
        // inflated, a byte at a time
        IndexedFile in;
        in.FUN_006f4b70();
        in.field_38.buffer = 0;
        in.field_38.init();
        set_vftable(&in, &IndexedFile::vftable);
        in.open(from, MODE_READ);
        IndexedFile out;
        out.FUN_006f4b70();
        out.field_38.buffer = 0;
        out.field_38.init();
        set_vftable(&out, &IndexedFile::vftable);
        out.open(to, MODE_WRITE | (entry.field_0 & ENTRY_TEXT ? MODE_TEXT : 0)
                                 | (entry.field_0 & ENTRY_DEFLATE ? 0x6000 : 0));
        char c;
        if (in.FUN_006f7250())
            c = in.buffer[in.buffer_position++];
        while (in.good() && out.good()) {
            if (out.FUN_006f72b0()) {
                out.buffer[out.buffer_position++] = c;
                if (out.buffer_position + out.buffer_start > out.length)
                    out.length = out.buffer_position + out.buffer_start;
            }
            if (in.FUN_006f7250())
                c = in.buffer[in.buffer_position++];
        }
        int copied = out.good() && (in.status & STATUS_END);
        if (copied) {
            in.FUN_006f5bf0();
            out.FUN_006f5bf0();
        } else {
            out.status = STATUS_FAILED;         // it doesn't go into the index
        }
        set_vftable(&out, &IndexedFile::vftable);
        out.FUN_006f5bf0();
        out.field_38.release();
        out.field_38.buffer = 0;
        out.FUN_006f4c40();
        set_vftable(&in, &IndexedFile::vftable);
        in.FUN_006f5bf0();
        in.field_38.release();
        in.field_38.buffer = 0;
        in.FUN_006f4c40();
        if (!copied) {
            entry.destruct();
            return 0;
        }
        entry.release();
        return 1;
    }
    ByteText where;
    where.copy(&DAT_00759fb8);
    g_index.FUN_006f8570(where.buffer->text, to);
    where.release();
    entry.release();
    return 1;
}

extern "C" ByteText *__stdcall FUN_006f5e50(ByteText *out, const char *directory,
                                            const char *name, va_list arguments)
{
    ByteText path;
    path.init();
    if (directory && *directory) {
        if (name && *name) {
            ByteText text, separated, format;
            text.make(directory);
            ByteText *joined = FUN_006ff6a0(&format, FUN_006ff6a0(&separated, &text, "\\"),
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

extern "C" int __cdecl FUN_006f5980(IndexedFile *stream, const char *directory,
                                    const char *name, ...)
{
    va_list arguments;
    va_start(arguments, name);
    ByteText path;
    ByteText *formatted = FUN_006f5e50(&path, directory, name, arguments);
    int result = stream->open(formatted->buffer->text, MODE_READ);
    path.release();
    return result;
}

// --- an archive's header ----------------------------------------------------

Stream *Stream::FUN_006f5d30(const GUID *id, const char *name, int value, int restart)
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
        FUN_006f4a60();
    return this;
}

void IndexRecord::destruct()
{
    release();
    entry_name.buffer = 0;
}
