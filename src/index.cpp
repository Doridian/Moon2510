// The archives' index (src/index.h; docs/FORMATS.md, "The index")
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "globals.h"
#include "stream.h"

// --- the ids as text --------------------------------------------------------

extern "C" Type_006fe590 *__stdcall FUN_006fcb80(Type_006fe590 *out, const GUID *id)
{
    Type_006fe590 text;
    text.init();
    FUN_00408c50(&text, "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", id->Data1,
                 id->Data2, id->Data3, id->Data4[0], id->Data4[1], id->Data4[2], id->Data4[3],
                 id->Data4[4], id->Data4[5], id->Data4[6], id->Data4[7]);
    out->field_0 = text.field_0;
    out->field_0->field_0++;
    text.release();
    return out;
}

extern "C" GUID __stdcall FUN_006fcc20(const char *name)
{
    unsigned long data1;
    int data2, data3;
    int b0, b1, b2, b3, b4, b5, b6, b7;
    Type_006fe590 text;
    text.field_0 = 0;
    text.assign(name);
    int read = sscanf(text.field_0->field_c, "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", &data1, &data2,
               &data3, &b0, &b1, &b2, &b3, &b4, &b5, &b6, &b7);
    text.release();
    if (read != 11)
        return DAT_0073ded8;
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

const char *Type_006f6940::FUN_006f7530(const char *name, Type_006f67d0 *entry)
{
    if (!field_0.lookup(name, entry))
        return 0;
    if (entry->field_0 & ENTRY_ELSEWHERE) {
        // held in another archive: by its id (">" and the id), or by its
        // name
        Type_0073d0ec file;
        file.FUN_006f7790(&field_38.field_4[entry->field_18]);
        bool by_id = file.field_0.own()[0] == '>';
        file.field_0.release();
        if (by_id) {
            Type_006fe590 path;
            path.field_0 = field_38.field_4[entry->field_18].field_0.field_0;
            path.field_0->field_0++;
            Type_0073d0fc *named;
            const GUID &id = FUN_006fcc20(path.field_0->field_c + 1);
            Type_006fe590 held;
            held.init();
            named = field_1c.find(id);
            const char *result;
            if (named) {
                held.release();
                held.field_0 = named->field_18.field_0;
                held.field_0->field_0++;
                result = FUN_006f7530(held.field_0->field_c, entry);
                held.release();
            } else {
                held.release();
                result = 0;
            }
            path.release();
            return result;
        } else {
            Type_006fe590 path;
            path.field_0 = field_38.field_4[entry->field_18].field_0.field_0;
            path.field_0->field_0++;
            const char *result = FUN_006f7530(path.field_0->field_c, entry);
            path.release();
            return result;
        }
    }
    Type_006fe590 path;
    path.field_0 = field_38.field_4[entry->field_18].field_0.field_0;
    path.field_0->field_0++;
    const char *text = path.field_0->field_c;
    path.release();
    return text;
}

// --- the streams' constructors ----------------------------------------------

// The game's module, its string resources' (WinMain's hInstance)
extern "C" HINSTANCE DAT_00a6a104;

Class_0073d0b4 *Class_0073d0b4::FUN_006f55b0(unsigned id)
{
    char format[256];
    char text[256];
    construct();
    // the resource with the low byte cleared is the format, the id's own
    // text its argument
    unsigned length = LoadStringA(DAT_00a6a104, id & 0xffffff00, format, 255);
    Type_006fe590 a;
    a.FUN_006fe590(length);
    Type_006fe590::Buffer *buffer = a.field_0;
    memcpy(buffer->field_c, format, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
    unsigned size = LoadStringA(DAT_00a6a104, id, text, 255);
    Type_006fe590 b;
    b.FUN_006fe590(size);
    Type_006fe590::Buffer *other = b.field_0;
    memcpy(other->field_c, text, size);
    other->field_8 = size;
    other->field_c[size] = 0;
    Type_006fe590 name;
    FUN_0051b160(&name, a.field_0->field_c, b.field_0->field_c);
    b.release();
    b.field_0 = 0;
    a.release();
    a.field_0 = 0;
    FUN_006f59d0(name.field_0->field_c, MODE_READ);
    name.release();
    return this;
}

Class_0073d0b4 *Class_0073d0b4::FUN_006f5780(const GUID *id, unsigned mode)
{
    construct();
    Type_006fe590 held;
    held.init();
    Type_006fe590 name;
    Type_0073d0fc *named = DAT_00759f58.field_1c.find(*id);
    if (named) {
        held.release();
        name.field_0 = named->field_18.field_0;
        name.field_0->field_0++;
    } else {
        name.make(DAT_00759e7c);
        held.release();
    }
    FUN_006f59d0(name.field_0->field_c, mode);
    name.release();
    return this;
}

// --- the index's pieces -----------------------------------------------------

Class_0073d0c8 *Class_0073d0c8::FUN_006f7220(unsigned flags)
{
    FUN_006ffcd0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Type_006f67d0 *Type_006f67d0::FUN_006f67d0()
{
    init();
    return this;
}

Type_006f67d0 *Type_006f67d0::FUN_006f67f0(const Type_006f67d0 *other)
{
    copy(other);
    return this;
}

Type_0073d0ec *Type_0073d0ec::FUN_006f7790(const Type_0073d0ec *other)
{
    field_0.field_0 = 0;
    field_0.copy(&other->field_0);
    field_4 = other->field_4;
    field_8 = other->field_8;
    return this;
}

Type_006f67d0 *Type_006f67d0::FUN_006f6890(const Type_006f67d0 *other)
{
    field_0 = other->field_0;
    field_4 = other->field_4;
    field_8 = other->field_8;
    field_c.release();
    field_c.field_0 = other->field_c.field_0;
    field_c.field_0->field_0++;
    field_10 = other->field_10;
    field_18 = other->field_18;
    if (Class_0073d0c8 *id = other->field_14) {
        Class_0073d0c8 *old = field_14;
        field_14 = id;
        id->more();
        if (old && --old->field_4 == 0)
            old->FUN_006ffca0(1);
    } else {
        Class_0073d0c8 *none = DAT_0073d06c;
        if (field_14)
            field_14->less();
        field_14 = none;
    }
    return this;
}

Type_0073d0fc *Class_0073d0fc::FUN_006fe250()
{
    if (!field_10) {
        Type_006ffe20 *block = FUN_006ffe20(&field_14, field_18, sizeof(Type_0073d0fc));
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
    FUN_006ffcf0(&entry->field_18, 1);
    return entry;
}

void Class_0073d10c::FUN_006fd8c0(const char *key, Type_006f67d0 value)
{
    unsigned hash = FUN_006ffde0(key) % field_8;
    Type_0073d10c *entry = 0;
    if (field_4) {
        for (entry = field_4[hash]; entry; entry = entry->field_0)
            if (FUN_006ffdb0(&entry->field_8, &key))
                break;
    }
    if (!entry) {
        if (!field_4)
            init_table(field_8);
        // a new entry (MFC's NewAssoc), its value made empty
        if (!field_10) {
            Type_006ffe20 *block = FUN_006ffe20(&field_14, field_18, sizeof(Type_0073d10c));
            Type_0073d10c *free = (Type_0073d10c *)(block + 1) + field_18 - 1;
            for (int i = field_18 - 1; i >= 0; i--, free--) {
                free->field_0 = field_10;
                field_10 = free;
            }
        }
        entry = field_10;
        field_10 = entry->field_0;
        field_c++;
        FUN_006ffcf0(&entry->field_8, 1);
        memset(&entry->field_c, 0, sizeof entry->field_c);
        for (int n = 1; n--; )
            entry->field_c.init();
        entry->field_4 = hash;
        entry->field_8.assign(key);
        entry->field_0 = field_4[hash];
        field_4[hash] = entry;
    }
    Type_006f67d0 *held = &entry->field_c;
    held->field_0 = value.field_0;
    held->field_4 = value.field_4;
    held->field_8 = value.field_8;
    held->field_c.release();
    held->field_c.field_0 = value.field_c.field_0;
    held->field_c.field_0->field_0++;
    held->field_10 = value.field_10;
    held->field_18 = value.field_18;
    if (Class_0073d0c8 *id = value.field_14) {
        Class_0073d0c8 *old = held->field_14;
        held->field_14 = id;
        id->field_4++;
        if (old && --old->field_4 == 0)
            old->FUN_006ffca0(1);
    } else {
        Class_0073d0c8 *none = DAT_0073d06c;
        if (held->field_14 && --held->field_14->field_4 == 0 && held->field_14)
            held->field_14->FUN_006ffca0(1);
        held->field_14 = none;
    }
    // the value was the callee's
    value.release();
}

// --- the builder ------------------------------------------------------------

Type_006f6940 *Type_006f6940::FUN_006f6940(const char *name, const char *title, const char *id,
                                           int value, const char *key,
                                           const char *search_value, const char *data_value)
{
    field_0.construct();
    field_1c.construct();
    field_38.construct();
    field_4c.construct();
    field_60.field_0 = 0;
    field_60.init();
    field_64.construct();
    unsigned char *data = 0;
    Type_006f67d0 entry;
    entry.init();
    Type_006fe590 module;
    module.init();
    if (!key || !*key) {
        module.release();
        module.field_0 = 0;
        if (entry.field_14)
            entry.field_14->FUN_00462c20();
        entry.field_c.release();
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
        text = data = (unsigned char *)FUN_006f32e0(size);
        if (data && RegQueryValueExA(user, data_value, 0, &type, data, &size))
            RegQueryValueExA(machine, data_value, 0, &type, data, &size);
    }
    field_60.assign((const char *)text);
    if (field_60.FUN_006ff580('\\', -1) != (int)field_60.field_0->field_8 - 1)
        field_60.append("\\");
    if (data)
        FUN_0071e2bc(data);
    // the search list: "directory/pattern" items, ";" between them
    DWORD length = 0;
    if (RegQueryValueExA(user, search_value, 0, &type, 0, &length))
        RegQueryValueExA(machine, search_value, 0, &type, 0, &length);
    DWORD list = length;
    if (length) {
        data = (unsigned char *)FUN_006f32e0(length);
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
    FUN_0071e2bc(data);
    // the program's own entry, held by the executable
    entry.field_c.assign(title);
    entry.field_10 = value;
    entry.field_4 = 0;
    entry.field_0 = 0;
    entry.field_8 = -1;
    entry.field_18 = field_38.field_8;
    Class_0073d0c8 *held = (Class_0073d0c8 *)FUN_006f32e0(sizeof(Class_0073d0c8));
    if (held)
        held->construct(FUN_006fcc20(id));
    if (entry.field_14 && --entry.field_14->field_4 == 0 && entry.field_14)
        entry.field_14->FUN_006ffca0(1);
    entry.field_14 = held;
    Type_006f67d0 copy;
    copy.copy(&entry);
    field_0.FUN_006fd8c0(name, copy);
    if (entry.field_14)
        field_1c.at(entry.field_14->field_8)->assign(name);
    char *path = (char *)FUN_006f32e0(260);
    GetModuleFileNameA(0, path, 260);
    module.assign(path);
    Type_0073d0ec file;
    file.field_0.field_0 = module.field_0;
    file.field_0.field_0->field_0++;
    file.field_8 = 0;
    field_38.FUN_006fdbc0(file);
    FUN_0071e2bc(path);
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
    module.field_0 = 0;
    entry.release();
    return this;
}

// --- the reader -------------------------------------------------------------

// Whether two entries' ids are both there and differ
static __forceinline bool other_ids(const Type_006f67d0 *a, const Type_006f67d0 *b)
{
    return a->field_14 && b->field_14 && memcmp(&a->field_14->field_8, &b->field_14->field_8,
                                                sizeof(GUID));
}

// ">" and the id as text, into out
static __forceinline void alias(Type_006fe590 *out, const Class_0073d0c8 *id)
{
    Type_006fe590 gt;
    gt.make(">");
    Type_006fe590 text;
    FUN_006fcb80(&text, &id->field_8);
    FUN_006ff5c0(out, &gt, &text);
    text.release();
    gt.release();
}

// A new id read from the stream, its reference the caller's (0 if there's
// no memory)
static __forceinline Class_0073d0c8 *read_id(Class_0073d08c *stream)
{
    GUID id;
    stream->FUN_006f4590(&id, sizeof id);
    Class_0073d0c8 *held = (Class_0073d0c8 *)FUN_006f32e0(sizeof(Class_0073d0c8));
    if (held)
        held->construct(id);
    return held;
}

// The name in front of an entry's field: a byte of length, then the text,
// into text (length is the caller's: a failed read leaves the one before)
static __forceinline void read_text(Class_0073d08c *stream, char *text, BYTE &length)
{
    stream->FUN_006f4590(&length, 1);
    stream->FUN_006f4590(text, length);
    text[length] = 0;
}

void Type_006f6940::FUN_006f8570(const char *directory, const char *name)
{
    Class_0072b690 removed;
    removed.construct();
    Type_006fe590 key;
    key.init();
    Type_006f67d0 header;
    header.init();
    Type_006f67d0 old;
    old.init();
    Type_0073d0ec file;
    file.field_0.init();
    Class_0073d08c stream;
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
    i = field_38.find(path);
    if (i < field_38.field_8) {
        removed.FUN_004095a0(0, -1, 1);
        Type_0073d10c *position = field_0.field_c ? (Type_0073d10c *)-1 : 0;
        while (position) {
            Type_0073d10c *entry = field_0.next(&position);
            key.release();
            key.field_0 = entry->field_8.field_0;
            key.field_0->field_0++;
            header.FUN_006f6890(&entry->field_c);
            if (header.field_18 == i) {
                int n = removed.field_8;
                removed.FUN_004095a0(n + 1, -1, 1);
                removed.field_4[n].assign(key.field_0->field_c);
                if (header.field_14)
                    field_1c.remove(header.field_14->field_8);
            }
        }
        for (int j = 0; j < removed.field_8; j++)
            field_0.remove(removed.field_4[j].field_0->field_c);
    }

    // opened inflating, and as it is if the tag isn't there
    {
        for (size = 0; size < 2; size++) {
            stream.FUN_006f4c80(path, size ? MODE_READ : MODE_READ | 0x6000, 0, -1);
            if (!stream.good()) {
                if (!(stream.field_4 & 0x6000))
                    goto done;
                continue;
            }
            if (!stream.FUN_006f4590(&magic, 4)->good())
                magic = 0;
            if ((magic & 0xffffff) == 0xd0a1ff || !(stream.field_4 & 0x6000))
                break;
            stream.close();
        }
    }

    // the header, if it has one
    header.field_8 = -1;
    header.field_c.assign(DAT_00759e7c);
    header.field_0 = 0;
    header.field_4 = 0;
    header.field_10 = 0;
    header.set_id(DAT_0073d06c);
    if ((magic & 0xffffff) == 0xd0a1ff) {
        size = 0;
        if (magic & ENTRY_NAME << 24) {
            stream.FUN_006f4590(&size, 1);
            stream.FUN_006f4590(text, size);
            text[size] = 0;
            header.field_c.assign(text);
            size++;
        }
        if (magic & ENTRY_VALUE << 24) {
            stream.FUN_006f4590(&header.field_10, 4);
            size += 4;
        }
        if (magic & ENTRY_ID << 24) {
            header.set_id(read_id(&stream));
            size += 16;
        }
        size += 4;
        header.field_0 = (BYTE)(magic >> 24);
        header.field_4 = size;
        if ((header.field_0 & ENTRY_COMPRESSED) != ((stream.field_4 & MODE_LEVEL) != 0))
            goto done;
    }
    if (unsigned level = stream.field_4 & MODE_LEVEL) {
        // the data starts after the header as stored: deflated, its size
        // is what it takes written again
        int written = 0;
        unsigned char *data = 0;
        Class_0073d0a0 memory;
        memory.construct();
        memory.FUN_006f5320(&data, &written, level | MODE_WRITE, -1, 0);
        memory.FUN_006f5d30(header.field_14 ? &header.field_14->field_8 : 0,
                            header.field_c.field_0->field_c, header.field_10, 0);
        memory.FUN_006f3f60();
        if (data) {
            FUN_0071e2bc(data);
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
        i = field_38.find(text);
        if (i == field_38.field_8) {
            file.field_0.assign(text);
            goto add_file;
        }
    } else {
        i = field_38.find(path);
        if (i == field_38.field_8) {
            file.field_0.assign(path);
add_file:
            file.field_8 = (unsigned __int64)found.ftLastWriteTime.dwHighDateTime << 32
                           | found.ftLastWriteTime.dwLowDateTime;
            Type_0073d0ec copy = file;
            copy.field_0.field_0->field_0++;
            field_38.FUN_006fdbc0(copy);
            added = 1;
        }
    }
    header.field_18 = i;
    stream.close();

    // the file's own name ("Which copy wins", docs/FORMATS.md)
    strcpy(path, name);
    if (field_0.lookup(name, &old)) {
        if (field_38.field_4[old.field_18].field_8 >= file.field_8) {
            // the copy there is at least as new: this one is kept under
            // its id if it has another, unless a copy there is as new
            if (!other_ids(&header, &old)) {
                if (added)
                    field_38.remove_last();
                goto done;
            }
            Type_006fe590 other;
            alias(&other, header.field_14);
            bool there = field_0.lookup(other.field_0->field_c, &old);
            other.release();
            if (there && field_38.field_4[old.field_18].field_8 >= file.field_8) {
                if (added)
                    field_38.remove_last();
                goto done;
            }
            alias(&other, header.field_14);
            strcpy(path, other.field_0->field_c);
            other.release();
            if (there) {
                if (old.field_14)
                    field_1c.remove(old.field_14->field_8);
                field_0.remove(path);
            }
        } else if (other_ids(&header, &old)) {
            // this one is newer: the old copy kept under its id
            field_1c.remove(old.field_14->field_8);
            field_0.remove(path);
            Type_006fe590 other;
            alias(&other, old.field_14);
            Type_006f67d0 copy;
            copy.copy(&old);
            field_0.FUN_006fd8c0(other.field_0->field_c, copy);
            field_1c.at(old.field_14->field_8)->assign(other.field_0->field_c);
            other.release();
        } else {
            if (old.field_14)
                field_1c.remove(old.field_14->field_8);
            field_0.remove(path);
        }
    }
    {
        Type_006f67d0 copy;
        copy.copy(&header);
        field_0.FUN_006fd8c0(path, copy);
        if (header.field_14)
            field_1c.at(header.field_14->field_8)->assign(path);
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
        if (!stream.FUN_006f4590(&length, 4)->good())
            goto forget;
        stream.close();
        if (!stream.FUN_006f4c80(path, header.field_0 & ENTRY_COMPRESSED ? MODE_READ | 0x6000
                                                                         : MODE_READ,
                                 end - length, length))
            goto forget;
        int archive = header.field_18;
        unsigned __int64 stamp;
        stream.FUN_006f4590(&stamp, 8);
        field_38.field_4[archive].field_8 = stamp;
        WORD count;
        stream.FUN_006f4590(&count, 2);

        // each member. A member held elsewhere leaves its file's index in the
        // count: the original's own slip, kept
        for (i = 0; i < count; i++) {
            read_text(&stream, path, size);
            stream.FUN_006f4590(&header.field_0, 1);
            stream.FUN_006f4590(&header.field_4, 4);
            stream.FUN_006f4590(&header.field_8, 4);
            stream.FUN_006f4590(&header.field_18, 4);   // its size inflated: not kept
            if (header.field_0 & ENTRY_NAME) {
                read_text(&stream, text, size);
                header.field_c.assign(text);
            } else {
                header.field_c.assign(DAT_00759e7c);
            }
            if (header.field_0 & ENTRY_VALUE)
                stream.FUN_006f4590(&header.field_10, 4);
            else
                header.field_10 = 0;
            header.set_id(header.field_0 & ENTRY_ID ? read_id(&stream) : DAT_0073d06c);
            added = 0;
            if (header.field_0 & ENTRY_ELSEWHERE) {
                read_text(&stream, text, size);
                i = field_38.find(text);
                if (i == field_38.field_8) {
                    // a new archive, with the stamp in file as it was left
                    file.field_0.assign(text);
                    Type_0073d0ec copy = file;
                    copy.field_0.field_0->field_0++;
                    field_38.FUN_006fdbc0(copy);
                    added = 1;
                }
                header.field_18 = i;
            } else {
                header.field_18 = archive;
            }
            if (!stream.good())
                goto forget;

            if (field_0.lookup(path, &old)) {
                if (field_38.field_4[old.field_18].field_8
                    >= field_38.field_4[header.field_18].field_8) {
                    if (!other_ids(&header, &old)) {
                        if (added)
                            field_38.remove_last();
                        continue;
                    }
                    Type_006fe590 other;
                    alias(&other, header.field_14);
                    bool there = field_0.lookup(other.field_0->field_c, &old);
                    other.release();
                    if (there && field_38.field_4[old.field_18].field_8
                                 >= field_38.field_4[header.field_18].field_8) {
                        if (added)
                            field_38.remove_last();
                        continue;
                    }
                    alias(&other, header.field_14);
                    strcpy(path, other.field_0->field_c);
                    other.release();
                    if (there) {
                        if (old.field_14)
                            field_1c.remove(old.field_14->field_8);
                        field_0.remove(path);
                    }
                } else if (other_ids(&header, &old)) {
                    field_1c.remove(old.field_14->field_8);
                    field_0.remove(path);
                    Type_006fe590 other;
                    alias(&other, old.field_14);
                    Type_006f67d0 copy;
                    copy.copy(&old);
                    field_0.FUN_006fd8c0(other.field_0->field_c, copy);
                    field_1c.at(old.field_14->field_8)->assign(other.field_0->field_c);
                    other.release();
                } else {
                    if (old.field_14)
                        field_1c.remove(old.field_14->field_8);
                    field_0.remove(path);
                }
            }
            Type_006f67d0 copy;
            copy.copy(&header);
            field_0.FUN_006fd8c0(path, copy);
            if (header.field_14)
                field_1c.at(header.field_14->field_8)->assign(path);
        }
        if (!stream.good())
            FUN_006fc3d0(name);
    }
done:
    stream.destruct();
    file.field_0.release();
    file.field_0.field_0 = 0;
    old.release();
    header.release();
    key.release();
    removed.destruct();
    return;
forget:
    FUN_006fc3d0(name);
    goto done;
}

// --- by name ----------------------------------------------------------------

extern "C" Type_006fe590 *__stdcall FUN_006f5fb0(Type_006fe590 *out, const char *name)
{
    Type_006f67d0 entry;
    entry.init();
    const char *path = DAT_00759f58.FUN_006f7530(name, &entry);
    if (!path) {
        out->make(DAT_00759e7c);
        if (entry.field_14)
            entry.field_14->FUN_00462c20();
        entry.field_c.release();
        return out;
    }
    if (entry.field_8 != -1) {
        out->make(DAT_00759e7c);
        entry.release();
        return out;
    }
    out->make(path);
    entry.release();
    return out;
}

extern "C" int __stdcall FUN_006f6150(const char *name)
{
    Type_006f67d0 entry;
    entry.init();
    const char *path = DAT_00759f58.FUN_006f7530(name, &entry);
    if (!path) {
        entry.release();
        return 0;
    }
    if (entry.field_8 == -1)
        DeleteFileA(path);
    DAT_00759f58.FUN_006fc3d0(name);
    entry.release();
    return 1;
}

#define COPY_BLOCK 0x4000

// The file a name is in, or its part of an archive, copied to another name in
// the data directory, which goes into the index; whether it was
extern "C" int __stdcall FUN_006f6230(const char *to, const char *from)
{
    Type_006f67d0 entry;
    entry.init();
    const char *path = DAT_00759f58.FUN_006f7530(from, &entry);
    if (!path) {
        entry.FUN_00408670();
        return 0;
    }
    if (entry.field_8 == -1) {
        Type_006fe590 joined, directory;
        directory.copy(&DAT_00759fb8);
        int copied = CopyFileA(path, FUN_006ff6a0(&joined, &directory, to)->field_0->field_c, FALSE);
        joined.release();
        joined.field_0 = 0;
        directory.release();
        if (!copied) {
            entry.release();
            return 0;
        }
    } else if (entry.field_0 & ENTRY_COMPRESSED ? entry.field_0 & ENTRY_DEFLATE
                                                : !(entry.field_0 & (ENTRY_DEFLATE | ENTRY_TEXT))) {
        // as it is in the archive
        Class_0073d08c in;
        in.FUN_006f3db0();
        in.field_30 = INVALID_HANDLE_VALUE;
        set_vftable(&in, &Class_0073d08c::vftable);
        in.FUN_006f4c80(path, MODE_READ, entry.field_4, entry.field_8);
        Type_006fe590 joined, directory;
        directory.copy(&DAT_00759fb8);
        const char *name = FUN_006ff6a0(&joined, &directory, to)->field_0->field_c;
        Class_0073d08c out;
        out.FUN_006f3db0();
        out.field_30 = INVALID_HANDLE_VALUE;
        set_vftable(&out, &Class_0073d08c::vftable);
        out.FUN_006f4c80(name, MODE_WRITE, 0, -1);
        joined.release();
        joined.field_0 = 0;
        directory.release();
        int left = entry.field_8;
        // (never freed)
        char *block = (char *)FUN_006f32e0(left < COPY_BLOCK ? left : COPY_BLOCK);
        for (; left > COPY_BLOCK; left -= COPY_BLOCK) {
            in.FUN_006f4590(block, COPY_BLOCK);
            out.FUN_006f4990(block, COPY_BLOCK);
        }
        in.FUN_006f4590(block, left);
        out.FUN_006f4990(block, left);
        if (!in.good() || !out.good()) {
            set_vftable(&out, &Class_0073d08c::vftable);
            out.FUN_006f4d80();
            out.FUN_006f3e00();
            set_vftable(&in, &Class_0073d08c::vftable);
            in.FUN_006f4d80();
            in.FUN_006f3e00();
            entry.FUN_00408670();
            return 0;
        }
        in.FUN_006f3f60();
        if (in.field_30)
            CloseHandle(in.field_30);
        in.field_30 = 0;
        out.FUN_006f3f60();
        if (out.field_30)
            CloseHandle(out.field_30);
        out.field_30 = 0;
        Type_006fe590 where;
        where.copy(&DAT_00759fb8);
        DAT_00759f58.FUN_006f8570(where.field_0->field_c, to);
        where.release();
        set_vftable(&out, &Class_0073d08c::vftable);
        out.FUN_006f4d80();
        out.FUN_006f3e00();
        set_vftable(&in, &Class_0073d08c::vftable);
        in.FUN_006f4d80();
        in.FUN_006f3e00();
        entry.release();
        return 1;
    } else {
        // inflated, a byte at a time
        Class_0073d0b4 in;
        in.FUN_006f4b70();
        in.field_38.field_0 = 0;
        in.field_38.init();
        set_vftable(&in, &Class_0073d0b4::vftable);
        in.FUN_006f59d0(from, MODE_READ);
        Class_0073d0b4 out;
        out.FUN_006f4b70();
        out.field_38.field_0 = 0;
        out.field_38.init();
        set_vftable(&out, &Class_0073d0b4::vftable);
        out.FUN_006f59d0(to, MODE_WRITE | (entry.field_0 & ENTRY_TEXT ? MODE_TEXT : 0)
                                 | (entry.field_0 & ENTRY_DEFLATE ? 0x6000 : 0));
        char c;
        if (in.FUN_006f7250())
            c = in.field_c[in.field_18++];
        while (in.good() && out.good()) {
            if (out.FUN_006f72b0()) {
                out.field_c[out.field_18++] = c;
                if (out.field_18 + out.field_1c > out.field_20)
                    out.field_20 = out.field_18 + out.field_1c;
            }
            if (in.FUN_006f7250())
                c = in.field_c[in.field_18++];
        }
        int copied = out.good() && (in.field_8 & STATUS_END);
        if (copied) {
            in.FUN_006f5bf0();
            out.FUN_006f5bf0();
        } else {
            out.field_8 = STATUS_FAILED;        // it doesn't go into the index
        }
        set_vftable(&out, &Class_0073d0b4::vftable);
        out.FUN_006f5bf0();
        out.field_38.release();
        out.field_38.field_0 = 0;
        out.FUN_006f4c40();
        set_vftable(&in, &Class_0073d0b4::vftable);
        in.FUN_006f5bf0();
        in.field_38.release();
        in.field_38.field_0 = 0;
        in.FUN_006f4c40();
        if (!copied) {
            entry.FUN_00408670();
            return 0;
        }
        entry.release();
        return 1;
    }
    Type_006fe590 where;
    where.copy(&DAT_00759fb8);
    DAT_00759f58.FUN_006f8570(where.field_0->field_c, to);
    where.release();
    entry.release();
    return 1;
}

extern "C" Type_006fe590 *__stdcall FUN_006f5e50(Type_006fe590 *out, const char *directory,
                                                 const char *name, va_list arguments)
{
    Type_006fe590 path;
    path.init();
    if (directory && *directory) {
        if (name && *name) {
            Type_006fe590 text, separated, format;
            text.make(directory);
            Type_006fe590 *joined = FUN_006ff6a0(&format, FUN_006ff6a0(&separated, &text, "\\"),
                                                 name);
            path.FUN_006fe6e0(joined->field_0->field_c, arguments);
            format.release();
            format.field_0 = 0;
            separated.release();
            separated.field_0 = 0;
            text.release();
            text.field_0 = 0;
        } else {
            path.FUN_006fe6e0(directory, arguments);
        }
    } else if (name && *name) {
        // The original gives the arguments' list as an argument here
        FUN_00408c50(&path, name, arguments);
    }
    return path.give(out);
}

extern "C" int __cdecl FUN_006f5980(Class_0073d0b4 *stream, const char *directory,
                                    const char *name, ...)
{
    va_list arguments;
    va_start(arguments, name);
    Type_006fe590 path;
    Type_006fe590 *formatted = FUN_006f5e50(&path, directory, name, arguments);
    int result = stream->FUN_006f59d0(formatted->field_0->field_c, MODE_READ);
    path.release();
    return result;
}

// --- an archive's header ----------------------------------------------------

Class_0073d078 *Class_0073d078::FUN_006f5d30(const GUID *id, const char *name, int value, int restart)
{
    if (!good() || field_1c) {
        field_8 = STATUS_FAILED;
        return this;
    }
    if (name && !*name)
        name = 0;
    if (!name && !id && !value)
        return this;
    // zlib's two header bytes and "\xa1\xd0", the flags in the byte between;
    // the original has it as one number
    unsigned magic = ((((field_4 & MODE_LEVEL ? ENTRY_COMPRESSED : 0) | (id ? ENTRY_ID : 0)
                        | (name ? ENTRY_NAME : 0) | (value ? ENTRY_VALUE : 0)) << 4
                       | (field_4 & MODE_TEXT)) << 20) | 0xd0a1ff;
    FUN_006f4990(&magic, 4);
    if (name) {
        BYTE length = (BYTE)strlen(name);
        FUN_006f4990(&length, 1);
        FUN_006f4990(name, length);
    }
    if (value)
        FUN_006f4990(&value, 4);
    if (id)
        FUN_006f4990(id, sizeof *id);
    if (restart)
        FUN_006f4a60();
    return this;
}
