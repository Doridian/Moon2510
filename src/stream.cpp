// The streams' base (src/stream.h; docs/FORMATS.md, "Streams")
#include <ctype.h>
#include <string.h>
#include "stream.h"

Class_0073d070 *Class_0073d070::FUN_006f71f0(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073d070::FUN_006f3da0()
{
    field_8 = 0;
    field_4 = 0;
    return 1;
}

Class_0073d078 *Class_0073d078::FUN_006f3db0()
{
    construct();
    return this;
}

Class_0073d078 *Class_0073d078::FUN_006f3dd0(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073d078::FUN_006f3e00()
{
    destruct();
}

int Class_0073d078::FUN_006f3e20(unsigned mode, int offset, int length)
{
    if ((mode & 3) != 3 && (mode & 3) != 0 && (!(mode & MODE_TEXT) || !(mode & MODE_SEEK))
        && (!(mode & MODE_WRITE) || !offset)) {
        if (field_4 || field_8) {
            field_8 = STATUS_FAILED;
        } else {
            field_8 = STATUS_GOOD;
            field_4 = mode;
            field_10 = 0x200;
            field_c = (unsigned char *)FUN_006f32e0(0x200);
            if (field_c) {
                field_14 = (field_4 & MODE_READ) ? 0 : field_10;
                field_18 = 0;
                field_1c = 0;
                field_24 = offset;
                field_20 = length;
                if (!(mode & MODE_LEVEL))
                    return 1;
                field_2c = (unsigned char *)FUN_006f32e0(field_10);
                if (field_2c) {
                    field_28 = (z_stream *)FUN_006f32e0(sizeof(z_stream));
                    if (field_28) {
                        field_28->zalloc = 0;
                        field_28->zfree = 0;
                        if (!(mode & MODE_READ)) {
                            field_28->next_out = field_2c;
                            field_28->avail_out = field_10;
                            if (deflateInit(field_28, (int)mode >> 12) == Z_OK)
                                return 1;
                        } else {
                            field_28->next_in = 0;
                            field_28->avail_in = 0;
                            if (inflateInit(field_28) == Z_OK)
                                return 1;
                        }
                    }
                }
            }
        }
    }
    field_8 = STATUS_FAILED;
    return 0;
}

int Class_0073d078::FUN_006f3f60()
{
    end_zlib();
    if (field_2c)
        FUN_0071e2bc(field_2c);
    field_2c = 0;
    if (field_28)
        FUN_0071e2bc(field_28);
    field_28 = 0;
    if (field_c)
        FUN_0071e2bc(field_c);
    field_c = 0;
    if (good()) {
        field_8 = 0;
        field_4 = 0;
        return 1;
    }
    field_8 = 0;
    field_4 = 0;
    return 0;
}

void Class_0073d078::FUN_006f4030(int flush)
{
    unsigned mode = field_4;
    if (mode & MODE_LEVEL) {
        field_28->next_out = field_c;
        field_28->avail_out = field_10;
        if (!field_28->avail_in) {
            field_28->avail_in = field_10;
            field_28->next_in = field_2c;
            if ((int)(field_28->avail_in + field_28->total_in) > field_20)
                field_28->avail_in = field_20 - field_28->total_in;
            if (!field_28->avail_in) {
                field_8 = STATUS_END;
                return;
            }
            field_8 = FUN_0071f1df(field_2c, (int *)&field_28->avail_in, -1);
            if (field_8)
                return;
        }
        int result = inflate(field_28, flush);
        if (result != Z_OK) {
            if (result != Z_STREAM_END) {
                field_8 = STATUS_FAILED;
                return;
            }
            if ((int)field_28->avail_out == field_10) {
                field_8 = STATUS_END;
                return;
            }
        }
        field_14 = field_10 - field_28->avail_out;
        field_18 = 0;
        return;
    }
    field_1c += field_18;
    field_18 = 0;
    field_14 = field_10;
    if (field_20 >= 0 && field_10 + field_1c > field_20)
        field_14 = field_20 - field_1c;
    if (!field_14) {
        field_8 = STATUS_END;
        return;
    }
    field_8 = FUN_0071f1df(field_c, &field_14,
        (mode & MODE_SEEK) || field_24 + field_1c == 0 ? field_24 + field_1c : -1);
}

Class_0073d078 *Class_0073d078::FUN_006f4190(char *c)
{
    if (good()) {
        if (!(field_4 & MODE_READ)) {
            field_8 = STATUS_MISUSE;
            return this;
        }
        if (field_18 == field_14)
            FUN_006f4030(Z_NO_FLUSH);
        if (good()) {
            *c = field_c[field_18];
            field_18++;
        }
    }
    return this;
}

Class_0073d078 *Class_0073d078::FUN_006f4200(char *text, int size, char end)
{
    if (!size)
        return this;
    *text = 0;
    if (good()) {
        if (!(field_4 & MODE_READ)) {
            field_8 = STATUS_MISUSE;
            return this;
        }
        if (field_18 == field_14)
            FUN_006f4030(Z_NO_FLUSH);
        if (good()) {
            int at;
            do {
                int start = field_18;
                int n = field_14 - start;
                if (n >= size)
                    n = size;
                int length = 0;
                at = start;
                while (length < n && field_c[at] != end) {
                    length++;
                    at++;
                }
                memcpy(text, field_c + start, length);
                text[length] = 0;
                text += length;
                field_18 += length + (field_c[at] == end && length < n ? 1 : 0);
                if (field_c[at] == end && length < n)
                    return this;
                FUN_006f4030(Z_NO_FLUSH);
                size -= n;
            } while (good() && size);
            if (field_8 == STATUS_END && field_c[at] != end)
                field_8 = STATUS_GOOD;
        }
    }
    return this;
}

Class_0073d078 *Class_0073d078::FUN_006f4370(char *text, int size, unsigned char flags, int *line)
{
    int length = 0;
    int c = -1;
    unsigned char state = 0;   // 1 in quotes, 2 in a "/* */" comment, 4 in a "//" one
    int last = -1;
    while (length < size) {
        if (!good())
            break;
        c = get();
        if (c == -1)
            break;
        if (c == '\n') {
            if (line)
                ++*line;
            if (!(state & 3)) {
                if (state & 4) {
                    state &= ~4;
                    if (!length || (flags & 1) && length == 1 && text[0] == ' ') {
                        last = 0;
                        continue;
                    }
                }
                if ((flags & 1) && length > 0 && text[length - 1] == ' ')
                    length--;
                if (length > 0)
                    break;
            }
        } else if (c == '"' && !(state & 6) && (flags & 2)) {
            if (!(state & 1))
                state |= 1;
            else
                state &= ~1;
        }
        if (!state && c == '*') {
            if ((flags & 8) && last == '/') {
                state = 2;
                length--;
            }
        } else if (c == '/' && (state & 2) && last == '*') {
            state &= ~2;
            continue;
        }
        if (!state && c == '/' && (flags & 4) && last == '/' && ((flags & 8) || length == 1)) {
            state = 4;
            length--;
        }
        if (!(state & 6)) {
            if (!(flags & 1) || (state & 1)) {
                text[length++] = (char)c;
            } else if (!isspace(c) || length > 0 && !isspace(last)) {
                if (isspace(c)) {
                    c = ' ';
                    text[length] = ' ';
                } else {
                    text[length] = (char)c;
                }
                length++;
            }
        }
        last = c;
    }
    text[length] = 0;
    if (c == -1 && length > 0 && field_8 == STATUS_END)
        field_8 = STATUS_GOOD;
    return this;
}

Class_0073d078 *Class_0073d078::FUN_006f4590(void *data, unsigned size)
{
    if (size && good()) {
        if (!(field_4 & MODE_READ)) {
            field_8 = STATUS_MISUSE;
        } else {
            if (field_18 == field_14)
                FUN_006f4030(Z_NO_FLUSH);
            if (good()) {
                do {
                    if (field_18 == field_14)
                        FUN_006f4030(Z_NO_FLUSH);
                    unsigned n = field_14 - field_18;
                    if ((int)size <= (int)n)
                        n = size;
                    memcpy(data, field_c + field_18, n);
                    size -= n;
                    data = (char *)data + n;
                    field_18 += n;
                } while (good() && size);
                return this;
            }
        }
    }
    return this;
}

void Class_0073d078::FUN_006f4660(int offset, int origin)
{
    if ((field_4 & MODE_READ) && ((field_4 & MODE_SEEK) || !offset && !origin)) {
        int at = 0;
        switch (origin) {
        case 0:
            at = offset;
            break;
        case 1:
            at = field_1c + field_18 + offset;
            break;
        case 2:
            at = field_20 + offset;
            break;
        }
        if (at >= 0 && at <= field_20) {
            if (at < field_1c || at >= field_14 + field_1c) {
                field_1c = at;
                field_18 = 0;
                field_14 = 0;
            } else {
                field_18 = at - field_1c;
            }
            return;
        }
    }
    field_8 = STATUS_MISUSE;
}

void Class_0073d078::FUN_006f46f0(int flush)
{
    unsigned mode = field_4;
    if (mode & MODE_LEVEL) {
        field_28->avail_in = field_18;
        field_28->next_in = field_c;
        int result = deflate(field_28, flush);
        for (;;) {
            if (result == Z_STREAM_ERROR || result == Z_BUF_ERROR) {
                field_8 = STATUS_FAILED;
                return;
            }
            unsigned room = field_28->avail_out;
            if (room) {
                if (!flush)
                    break;
                if (room && flush != Z_FINISH)
                    result = Z_STREAM_END;
            }
            for (;;) {
                int n = field_10 - room;
                field_8 = FUN_0071f1df_s3(field_2c, &n, -1);
                memcpy(field_2c, field_2c + n, field_10 - field_28->avail_out - n);
                field_28->next_out = field_2c + (field_10 - field_28->avail_out - n);
                field_28->avail_out += n;
                if (result != Z_STREAM_END)
                    break;
                if (!flush || (int)(room = field_28->avail_out) == field_10 || !good())
                    goto kept;
            }
            result = deflate(field_28, flush);
        }
    kept:
        memcpy(field_c, field_c + (field_18 - field_28->avail_in), field_28->avail_in);
        field_1c += field_18 - field_28->avail_in;
        field_18 = field_28->avail_in;
        if (flush)
            FUN_0071f1df_s4();
        return;
    }
    while (field_18 && (mode & 3) && !field_8) {
        int n = field_18;
        field_8 = FUN_0071f1df_s3(field_c, &n, (mode & MODE_SEEK) ? field_1c : -1);
        memcpy(field_c, field_c + n, field_18 - n);
        field_1c += n;
        field_18 -= n;
        if (!flush)
            return;
        mode = field_4;
    }
    if (flush)
        FUN_0071f1df_s4();
}

Class_0073d078 *Class_0073d078::FUN_006f4910(char c)
{
    if (good()) {
        if (!(field_4 & MODE_WRITE)) {
            field_8 = STATUS_MISUSE;
            return this;
        }
        if (field_18 == field_14)
            FUN_006f46f0(Z_NO_FLUSH);
        if (good()) {
            field_c[field_18] = c;
            field_18++;
            if (field_18 + field_1c > field_20)
                field_20 = field_18 + field_1c;
        }
    }
    return this;
}

Class_0073d078 *Class_0073d078::FUN_006f4990(const void *data, unsigned size)
{
    if (size && good()) {
        if (!(field_4 & MODE_WRITE)) {
            field_8 = STATUS_MISUSE;
        } else {
            if (field_18 == field_14)
                FUN_006f46f0(Z_NO_FLUSH);
            if (good()) {
                do {
                    unsigned n = field_14 - field_18;
                    if ((int)size <= (int)n)
                        n = size;
                    memcpy(field_c + field_18, data, n);
                    size -= n;
                    data = (const char *)data + n;
                    field_18 += n;
                    if (field_18 == field_14)
                        FUN_006f46f0(Z_NO_FLUSH);
                } while (good() && size);
                return this;
            }
        }
    }
    return this;
}

Class_0073d078 *Class_0073d078::FUN_006f4a60()
{
    if (!(field_4 & MODE_LEVEL))
        return this;
    end_zlib();
    if (field_28)
        FUN_0071e2bc(field_28);
    field_28 = 0;
    field_28 = (z_stream *)FUN_006f32e0(sizeof(z_stream));
    if (field_28) {
        field_28->zalloc = 0;
        field_28->zfree = 0;
        if (field_4 & MODE_READ) {
            field_28->next_in = 0;
            field_28->avail_in = 0;
            if (inflateInit(field_28) == Z_OK)
                return this;
            field_8 = STATUS_MISUSE;
            return this;
        }
        field_28->next_out = field_2c;
        field_28->avail_out = field_10;
        if (deflateInit(field_28, (int)field_4 >> 12) == Z_OK)
            return this;
    }
    field_8 = STATUS_MISUSE;
    return this;
}

// --- a file ----------------------------------------------------------------

Class_0073d08c *Class_0073d08c::FUN_006f4b70()
{
    construct();
    return this;
}

Class_0073d08c *Class_0073d08c::FUN_006f4ba0(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d08c *Class_0073d08c::FUN_006f4bf0(const char *path, unsigned mode, int offset, int length)
{
    construct();
    FUN_006f4c80(path, mode, offset, length);
    return this;
}

void Class_0073d08c::FUN_006f4c40()
{
    destruct();
}

int Class_0073d08c::FUN_006f4c80(const char *path, unsigned mode, int offset, int length)
{
    if (!FUN_006f3e20(mode, offset, length))
        return 0;
    if (field_4 & MODE_WRITE)
        FUN_006f5120(path);
    mode = field_4;
    field_30 = CreateFileA(path, (mode & MODE_READ) ? GENERIC_READ : GENERIC_WRITE,
        mode & MODE_READ ? FILE_SHARE_READ : 0, 0,
        (mode & MODE_WRITE) ? (mode & MODE_KEEP) ? OPEN_ALWAYS : CREATE_ALWAYS : OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, 0);
    if (field_30 != INVALID_HANDLE_VALUE) {
        DWORD size = SetFilePointer(field_30, 0, 0, FILE_END);
        if (size != (DWORD)-1 && SetFilePointer(field_30, 0, 0, FILE_BEGIN) != (DWORD)-1
            && offset <= (int)size) {
            if ((int)(size - offset) < length || length < 0)
                field_20 = size - offset;
            if (!offset || !(field_4 & MODE_READ)
                || SetFilePointer(field_30, offset, 0, FILE_BEGIN) != (DWORD)-1) {
                field_34 = 0;
                if ((field_4 & MODE_TEXT) && (field_4 & MODE_READ))
                    find_mark();
                return good();
            }
        }
    }
    field_8 = STATUS_FAILED;
    return 0;
}

int Class_0073d08c::FUN_006f4d80()
{
    return close();
}

int Class_0073d08c::FUN_006f4dc0(void *data, int *size, int offset)
{
    if (offset >= 0 && SetFilePointer(field_30, offset, 0, FILE_BEGIN) == (DWORD)-1) {
        *size = 0;
        return STATUS_FAILED;
    }
    DWORD got;
    if (!ReadFile(field_30, data, *size, &got, 0)) {
        *size = 0;
        return STATUS_FAILED;
    }
    if (field_4 & MODE_TEXT) {
        char *text = (char *)data;
        int i;
        for (i = 0; i < (int)got - 1; i++) {
            if (text[i] == '\r' && text[i + 1] == '\n') {
                text[i] = '\n';
                FUN_0071eb10(text + i + 1, text + i + 2, got - i - 2);
                got--;
            }
        }
        // the byte after the last one read (sic), and a "\r\n" across blocks
        if (text[got] == '\r') {
            DWORD at = SetFilePointer(field_30, 0, 0, FILE_CURRENT);
            if (at == (DWORD)-1) {
                *size = 0;
                return STATUS_FAILED;
            }
            char next;
            DWORD one;
            if (!ReadFile(field_30, &next, 1, &one, 0)) {
                *size = 0;
                return STATUS_FAILED;
            }
            if (one == 1) {
                if (next == '\n') {
                    text[i] = '\n';
                } else if (SetFilePointer(field_30, at, 0, FILE_BEGIN) == (DWORD)-1) {
                    *size = 0;
                    return STATUS_FAILED;
                }
            }
        }
    }
    *size = got;
    return got == 0;
}

int Class_0073d08c::FUN_006f4f40(const void *data, int *size, int offset)
{
    DWORD done;
    if (offset >= 0 && SetFilePointer(field_30, offset, 0, FILE_BEGIN) == (DWORD)-1)
        goto failed;
    if (field_4 & MODE_TEXT) {
        // "\n" written as "\r\n"
        const char *from = (const char *)data;
        const char *end = (const char *)memchr(data, '\n', *size);
        while (end) {
            while (end - from) {
                if (!WriteFile(field_30, from, end - from, &done, 0))
                    goto failed;
                from += done;
            }
            char c;
            do {
                c = '\r';
                if (!WriteFile(field_30, &c, 1, &done, 0))
                    goto failed;
            } while (!done);
            do {
                c = '\n';
                if (!WriteFile(field_30, &c, 1, &done, 0))
                    goto failed;
            } while (!done);
            from = end + 1;
            end = (const char *)memchr(from, '\n', *size - (from - (const char *)data));
        }
        while (*size - (from - (const char *)data)) {
            if (!WriteFile(field_30, from, *size - (from - (const char *)data), &done, 0))
                goto failed;
            from += done;
        }
        done = *size;
    } else {
        if (!WriteFile(field_30, data, *size, &done, 0))
            goto failed;
    }
    *size = done;
    return done ? STATUS_GOOD : STATUS_FAILED;
failed:
    *size = 0;
    return STATUS_FAILED;
}

int Class_0073d08c::FUN_006f5100()
{
    return FlushFileBuffers(field_30) ? STATUS_GOOD : STATUS_FAILED;
}

extern "C" int __stdcall FUN_006f5120(const char *path)
{
    const char *at = path;
    if (path[0] == '\\' && path[1] == '\\') {
        // \\server\share\: no directories to make
        at = strchr(path + 2, '\\');
        if (!at)
            return 0;
        at = strchr(at + 1, '\\');
        if (!at)
            return 0;
        at++;
    }
    char *directory = (char *)FUN_006f32e0(strlen(path) + 1);
    for (at = strchr(at, '\\'); at; at = strchr(at, '\\')) {
        at++;
        strcpy(directory, path);
        directory[at - path - 1] = 0;
        if (!CreateDirectoryA(directory, 0))
            GetLastError();
    }
    FUN_0071e2bc(directory);
    return 1;
}

// --- memory ----------------------------------------------------------------

Class_0073d0a0 *Class_0073d0a0::FUN_006f5210(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d0a0 *Class_0073d0a0::FUN_006f5250(unsigned char **data, int *size, unsigned mode, int length, int step)
{
    Class_0073d078::construct();
    field_30 = 0;
    field_34 = 0;
    set_vftable(this, &vftable);
    open(data, size, mode, length, step);
    return this;
}

void Class_0073d0a0::FUN_006f52f0()
{
    destruct();
}

int Class_0073d0a0::FUN_006f5320(unsigned char **data, int *size, unsigned mode, int length, int step)
{
    return open(data, size, mode, length, step);
}

int Class_0073d0a0::FUN_006f53a0()
{
    return Class_0073d078::FUN_006f3f60();
}

int Class_0073d0a0::FUN_006f53b0(void *data, int *size, int offset)
{
    if (offset < 0)
        offset = field_38;
    if (*size + offset > *field_34)
        *size = *field_34 - offset;
    memcpy(data, *field_30 + offset, *size);
    field_38 += *size;
    return *size == 0;
}

int Class_0073d0a0::FUN_006f5410(const void *data, int *size, int offset)
{
    if (offset == -1)
        offset = *field_34;
    if (*size + offset > field_38) {
        if (!field_3c)
            return STATUS_FAILED;
        unsigned char *grown = (unsigned char *)FUN_006f32e0(field_3c + field_38);
        if (!grown)
            return STATUS_FAILED;
        memcpy(grown, *field_30, field_38);
        if (*field_30)
            FUN_0071e2bc(*field_30);
        *field_30 = grown;
        field_38 += field_3c;
    }
    memcpy(*field_30 + offset, data, *size);
    if (offset + *size > *field_34)
        *field_34 = offset + *size;
    return STATUS_GOOD;
}

// --- a file through the index -----------------------------------------------

Class_0073d0b4 *Class_0073d0b4::FUN_006f54f0()
{
    construct();
    return this;
}

Class_0073d0b4 *Class_0073d0b4::FUN_006f5530(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d0b4 *Class_0073d0b4::FUN_006f5730(const char *name, unsigned mode)
{
    construct();
    FUN_006f59d0(name, mode);
    return this;
}

void Class_0073d0b4::FUN_006f5910()
{
    destruct();
}

int Class_0073d0b4::FUN_006f59d0(const char *name, unsigned mode)
{
    Type_006f67d0 entry;
    entry.init();
    unsigned how = MODE_READ;
    if (mode & MODE_WRITE) {
        field_38.assign(name);
        Type_006fe590 directory;
        directory.field_0 = DAT_00759fb8.field_0;
        directory.field_0->field_0++;
        Type_006fe590 path;
        int result = FUN_006f4c80(FUN_006ff5c0(&path, &directory, &field_38)->field_0->field_c, mode, 0, -1);
        path.release();
        path.field_0 = 0;
        directory.release();
        directory.field_0 = 0;
        entry.release();
        return result;
    }
    const char *file = DAT_00759f58.FUN_006f7530(name, &entry);
    if (!file) {
        entry.release();
        return 0;
    }
    bool whole;
    if (!entry.field_4 && entry.field_8 == -1 && !entry.field_0) {
        how = mode;
        whole = true;
    } else {
        whole = false;
        field_3c = entry.field_8;
    }
    if (entry.field_0 & 1)
        how |= 0x6000;
    if (!FUN_006f4c80(file, how, entry.field_4, entry.field_8)) {
        entry.release();
        return 0;
    }
    // an archive's member isn't opened as text: its mark is looked for here
    if (whole)
        field_3c = field_20;
    else if ((mode & MODE_TEXT) && find_mark())
        field_3c -= 2;
    entry.release();
    return 1;
}

int Class_0073d0b4::FUN_006f5bf0()
{
    if (good() && (field_4 & MODE_WRITE)) {
        int result = close();
        if (result == 1) {
            Type_006fe590 directory;
            directory.field_0 = DAT_00759fb8.field_0;
            directory.field_0->field_0++;
            DAT_00759f58.FUN_006f8570(directory.field_0->field_c, field_38.field_0->field_c);
            directory.release();
            return 1;
        }
        Type_006fe590 directory;
        directory.field_0 = DAT_00759fb8.field_0;
        directory.field_0->field_0++;
        Type_006fe590 path;
        DeleteFileA(FUN_006ff5c0(&path, &directory, &field_38)->field_0->field_c);
        path.release();
        path.field_0 = 0;
        directory.release();
        directory.field_0 = 0;
        return result;
    }
    return close();
}

int Class_0073d078::FUN_006f7250()
{
    if (!good())
        return 0;
    if (!(field_4 & MODE_READ)) {
        field_8 = STATUS_MISUSE;
        return 0;
    }
    if (field_18 == field_14)
        FUN_006f4030(0);
    if (!good())
        return 0;
    return 1;
}

int Class_0073d078::FUN_006f72b0()
{
    if (!good())
        return 0;
    if (!(field_4 & MODE_WRITE)) {
        field_8 = STATUS_MISUSE;
        return 0;
    }
    if (field_18 == field_14)
        FUN_006f46f0(0);
    if (!good())
        return 0;
    return 1;
}

// Text up to the character or size characters of UTF-16; the one before it
// dropped too if it's a "\r" before a "\n". As 0x6f4200 does for bytes.
Class_0073d078 *Class_0073d078::LS_0070bc40(WCHAR *text, unsigned size, WCHAR end)
{
    if (!size)
        return this;
    *text = 0;
    if (!good())
        return this;
    if (!(field_4 & MODE_READ)) {
        field_8 = STATUS_MISUSE;
        return this;
    }
    if (field_18 == field_14)
        FUN_006f4030(Z_NO_FLUSH);
    while (good()) {
        while (good() && field_14 < field_18 + 2)
            FUN_006f4030(Z_NO_FLUSH);
        int start = field_18;
        unsigned count = (unsigned)(field_14 - start) >> 1;
        if (count > size)
            count = size;
        unsigned length = 0;
        int at = start;
        for (; length < count * sizeof(WCHAR); length += sizeof(WCHAR), at += sizeof(WCHAR))
            if (*(WCHAR *)(field_c + at) == end)
                break;
        memcpy(text, field_c + start, length);
        unsigned characters = length / sizeof(WCHAR);
        text[characters] = 0;
        if (characters && end == '\n' && text[characters - 1] == '\r')
            text[characters - 1] = 0;
        text += characters;
        WCHAR *stopped = (WCHAR *)(field_c + at);
        field_18 += length + (*stopped == end && length < count * sizeof(WCHAR) ? sizeof(WCHAR) : 0);
        if (*stopped == end && length < count * sizeof(WCHAR))
            return this;
        size -= count;
        if (!good() || !size) {
            if (field_8 == STATUS_END && *(WCHAR *)(field_c + at) != end)
                field_8 = STATUS_GOOD;
            return this;
        }
    }
    return this;
}

// The root's slots, which every class that has none of its own keeps: what
// kind it is, none; and read from a stream, which does nothing
unsigned Class_0073d004::FUN_00404110()
{
    return 0;
}

int Class_0073d004::FUN_00404120(Class_0073d078 *)
{
    return 1;
}
