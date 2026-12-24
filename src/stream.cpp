// The streams' base (src/stream.h; docs/FORMATS.md, "Streams")
#include <ctype.h>
#include <string.h>
#include "stream.h"

Class_0073d070 *Class_0073d070::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0073d070::FUN_006f3da0()
{
    status = 0;
    mode = 0;
    return 1;
}

Stream *Stream::FUN_006f3db0()
{
    construct();
    return this;
}

Stream *Stream::FUN_006f3dd0(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void Stream::FUN_006f3e00()
{
    destruct();
}

int Stream::start(unsigned mode, int offset, int length)
{
    if ((mode & 3) != 3 && (mode & 3) != 0 && (!(mode & MODE_TEXT) || !(mode & MODE_SEEK))
        && (!(mode & MODE_WRITE) || !offset)) {
        if (this->mode || status) {
            status = STATUS_FAILED;
        } else {
            status = STATUS_GOOD;
            this->mode = mode;
            buffer_size = 0x200;
            buffer = (unsigned char *)allocate_cleared(0x200);
            if (buffer) {
                buffer_end = (this->mode & MODE_READ) ? 0 : buffer_size;
                buffer_position = 0;
                buffer_start = 0;
                field_24 = offset;
                this->length = length;
                if (!(mode & MODE_LEVEL))
                    return 1;
                zlib_buffer = (unsigned char *)allocate_cleared(buffer_size);
                if (zlib_buffer) {
                    zlib = (z_stream *)allocate_cleared(sizeof(z_stream));
                    if (zlib) {
                        zlib->zalloc = 0;
                        zlib->zfree = 0;
                        if (!(mode & MODE_READ)) {
                            zlib->next_out = zlib_buffer;
                            zlib->avail_out = buffer_size;
                            if (deflateInit(zlib, (int)mode >> 12) == Z_OK)
                                return 1;
                        } else {
                            zlib->next_in = 0;
                            zlib->avail_in = 0;
                            if (inflateInit(zlib) == Z_OK)
                                return 1;
                        }
                    }
                }
            }
        }
    }
    status = STATUS_FAILED;
    return 0;
}

int Stream::FUN_006f3f60()
{
    end_zlib();
    if (zlib_buffer)
        deallocate(zlib_buffer);
    zlib_buffer = 0;
    if (zlib)
        deallocate(zlib);
    zlib = 0;
    if (buffer)
        deallocate(buffer);
    buffer = 0;
    if (good()) {
        status = 0;
        mode = 0;
        return 1;
    }
    status = 0;
    mode = 0;
    return 0;
}

void Stream::FUN_006f4030(int flush)
{
    unsigned mode = this->mode;
    if (mode & MODE_LEVEL) {
        zlib->next_out = buffer;
        zlib->avail_out = buffer_size;
        if (!zlib->avail_in) {
            zlib->avail_in = buffer_size;
            zlib->next_in = zlib_buffer;
            if ((int)(zlib->avail_in + zlib->total_in) > length)
                zlib->avail_in = length - zlib->total_in;
            if (!zlib->avail_in) {
                status = STATUS_END;
                return;
            }
            status = FUN_0071f1df(zlib_buffer, (int *)&zlib->avail_in, -1);
            if (status)
                return;
        }
        int result = inflate(zlib, flush);
        if (result != Z_OK) {
            if (result != Z_STREAM_END) {
                status = STATUS_FAILED;
                return;
            }
            if ((int)zlib->avail_out == buffer_size) {
                status = STATUS_END;
                return;
            }
        }
        buffer_end = buffer_size - zlib->avail_out;
        buffer_position = 0;
        return;
    }
    buffer_start += buffer_position;
    buffer_position = 0;
    buffer_end = buffer_size;
    if (length >= 0 && buffer_size + buffer_start > length)
        buffer_end = length - buffer_start;
    if (!buffer_end) {
        status = STATUS_END;
        return;
    }
    status = FUN_0071f1df(buffer, &buffer_end,
        (mode & MODE_SEEK) || field_24 + buffer_start == 0 ? field_24 + buffer_start : -1);
}

Stream *Stream::FUN_006f4190(char *c)
{
    if (good()) {
        if (!(mode & MODE_READ)) {
            status = STATUS_MISUSE;
            return this;
        }
        if (buffer_position == buffer_end)
            FUN_006f4030(Z_NO_FLUSH);
        if (good()) {
            *c = buffer[buffer_position];
            buffer_position++;
        }
    }
    return this;
}

Stream *Stream::read_line(char *text, int size, char end)
{
    if (!size)
        return this;
    *text = 0;
    if (good()) {
        if (!(mode & MODE_READ)) {
            status = STATUS_MISUSE;
            return this;
        }
        if (buffer_position == buffer_end)
            FUN_006f4030(Z_NO_FLUSH);
        if (good()) {
            int at;
            do {
                int start = buffer_position;
                int n = buffer_end - start;
                if (n >= size)
                    n = size;
                int length = 0;
                at = start;
                while (length < n && buffer[at] != end) {
                    length++;
                    at++;
                }
                memcpy(text, buffer + start, length);
                text[length] = 0;
                text += length;
                buffer_position += length + (buffer[at] == end && length < n ? 1 : 0);
                if (buffer[at] == end && length < n)
                    return this;
                FUN_006f4030(Z_NO_FLUSH);
                size -= n;
            } while (good() && size);
            if (status == STATUS_END && buffer[at] != end)
                status = STATUS_GOOD;
        }
    }
    return this;
}

Stream *Stream::read_source_line(char *text, int size, unsigned char flags, int *line)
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
    if (c == -1 && length > 0 && status == STATUS_END)
        status = STATUS_GOOD;
    return this;
}

Stream *Stream::read(void *data, unsigned size)
{
    if (size && good()) {
        if (!(mode & MODE_READ)) {
            status = STATUS_MISUSE;
        } else {
            if (buffer_position == buffer_end)
                FUN_006f4030(Z_NO_FLUSH);
            if (good()) {
                do {
                    if (buffer_position == buffer_end)
                        FUN_006f4030(Z_NO_FLUSH);
                    unsigned n = buffer_end - buffer_position;
                    if ((int)size <= (int)n)
                        n = size;
                    memcpy(data, buffer + buffer_position, n);
                    size -= n;
                    data = (char *)data + n;
                    buffer_position += n;
                } while (good() && size);
                return this;
            }
        }
    }
    return this;
}

void Stream::FUN_006f4660(int offset, int origin)
{
    if ((mode & MODE_READ) && ((mode & MODE_SEEK) || !offset && !origin)) {
        int at = 0;
        switch (origin) {
        case 0:
            at = offset;
            break;
        case 1:
            at = buffer_start + buffer_position + offset;
            break;
        case 2:
            at = length + offset;
            break;
        }
        if (at >= 0 && at <= length) {
            if (at < buffer_start || at >= buffer_end + buffer_start) {
                buffer_start = at;
                buffer_position = 0;
                buffer_end = 0;
            } else {
                buffer_position = at - buffer_start;
            }
            return;
        }
    }
    status = STATUS_MISUSE;
}

void Stream::flush_buffer(int flush)
{
    unsigned mode = this->mode;
    if (mode & MODE_LEVEL) {
        zlib->avail_in = buffer_position;
        zlib->next_in = buffer;
        int result = deflate(zlib, flush);
        for (;;) {
            if (result == Z_STREAM_ERROR || result == Z_BUF_ERROR) {
                status = STATUS_FAILED;
                return;
            }
            unsigned room = zlib->avail_out;
            if (room) {
                if (!flush)
                    break;
                if (room && flush != Z_FINISH)
                    result = Z_STREAM_END;
            }
            for (;;) {
                int n = buffer_size - room;
                status = FUN_0071f1df_s3(zlib_buffer, &n, -1);
                memcpy(zlib_buffer, zlib_buffer + n, buffer_size - zlib->avail_out - n);
                zlib->next_out = zlib_buffer + (buffer_size - zlib->avail_out - n);
                zlib->avail_out += n;
                if (result != Z_STREAM_END)
                    break;
                if (!flush || (int)(room = zlib->avail_out) == buffer_size || !good())
                    goto kept;
            }
            result = deflate(zlib, flush);
        }
    kept:
        memcpy(buffer, buffer + (buffer_position - zlib->avail_in), zlib->avail_in);
        buffer_start += buffer_position - zlib->avail_in;
        buffer_position = zlib->avail_in;
        if (flush)
            FUN_0071f1df_s4();
        return;
    }
    while (buffer_position && (mode & 3) && !status) {
        int n = buffer_position;
        status = FUN_0071f1df_s3(buffer, &n, (mode & MODE_SEEK) ? buffer_start : -1);
        memcpy(buffer, buffer + n, buffer_position - n);
        buffer_start += n;
        buffer_position -= n;
        if (!flush)
            return;
        mode = this->mode;
    }
    if (flush)
        FUN_0071f1df_s4();
}

Stream *Stream::FUN_006f4910(char c)
{
    if (good()) {
        if (!(mode & MODE_WRITE)) {
            status = STATUS_MISUSE;
            return this;
        }
        if (buffer_position == buffer_end)
            flush_buffer(Z_NO_FLUSH);
        if (good()) {
            buffer[buffer_position] = c;
            buffer_position++;
            if (buffer_position + buffer_start > length)
                length = buffer_position + buffer_start;
        }
    }
    return this;
}

Stream *Stream::write(const void *data, unsigned size)
{
    if (size && good()) {
        if (!(mode & MODE_WRITE)) {
            status = STATUS_MISUSE;
        } else {
            if (buffer_position == buffer_end)
                flush_buffer(Z_NO_FLUSH);
            if (good()) {
                do {
                    unsigned n = buffer_end - buffer_position;
                    if ((int)size <= (int)n)
                        n = size;
                    memcpy(buffer + buffer_position, data, n);
                    size -= n;
                    data = (const char *)data + n;
                    buffer_position += n;
                    if (buffer_position == buffer_end)
                        flush_buffer(Z_NO_FLUSH);
                } while (good() && size);
                return this;
            }
        }
    }
    return this;
}

Stream *Stream::FUN_006f4a60()
{
    if (!(mode & MODE_LEVEL))
        return this;
    end_zlib();
    if (zlib)
        deallocate(zlib);
    zlib = 0;
    zlib = (z_stream *)allocate_cleared(sizeof(z_stream));
    if (zlib) {
        zlib->zalloc = 0;
        zlib->zfree = 0;
        if (mode & MODE_READ) {
            zlib->next_in = 0;
            zlib->avail_in = 0;
            if (inflateInit(zlib) == Z_OK)
                return this;
            status = STATUS_MISUSE;
            return this;
        }
        zlib->next_out = zlib_buffer;
        zlib->avail_out = buffer_size;
        if (deflateInit(zlib, (int)mode >> 12) == Z_OK)
            return this;
    }
    status = STATUS_MISUSE;
    return this;
}

// --- a file ----------------------------------------------------------------

FileStream *FileStream::FUN_006f4b70()
{
    construct();
    return this;
}

FileStream *FileStream::FUN_006f4ba0(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

FileStream *FileStream::FUN_006f4bf0(const char *path, unsigned mode, int offset, int length)
{
    construct();
    FUN_006f4c80(path, mode, offset, length);
    return this;
}

void FileStream::FUN_006f4c40()
{
    destruct();
}

int FileStream::FUN_006f4c80(const char *path, unsigned mode, int offset, int length)
{
    if (!start(mode, offset, length))
        return 0;
    if (this->mode & MODE_WRITE)
        FUN_006f5120(path);
    mode = this->mode;
    file = CreateFileA(path, (mode & MODE_READ) ? GENERIC_READ : GENERIC_WRITE,
        mode & MODE_READ ? FILE_SHARE_READ : 0, 0,
        (mode & MODE_WRITE) ? (mode & MODE_KEEP) ? OPEN_ALWAYS : CREATE_ALWAYS : OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, 0);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD size = SetFilePointer(file, 0, 0, FILE_END);
        if (size != (DWORD)-1 && SetFilePointer(file, 0, 0, FILE_BEGIN) != (DWORD)-1
            && offset <= (int)size) {
            if ((int)(size - offset) < length || length < 0)
                this->length = size - offset;
            if (!offset || !(this->mode & MODE_READ)
                || SetFilePointer(file, offset, 0, FILE_BEGIN) != (DWORD)-1) {
                field_34 = 0;
                if ((this->mode & MODE_TEXT) && (this->mode & MODE_READ))
                    find_mark();
                return good();
            }
        }
    }
    status = STATUS_FAILED;
    return 0;
}

int FileStream::FUN_006f4d80()
{
    return close();
}

int FileStream::FUN_006f4dc0(void *data, int *size, int offset)
{
    if (offset >= 0 && SetFilePointer(file, offset, 0, FILE_BEGIN) == (DWORD)-1) {
        *size = 0;
        return STATUS_FAILED;
    }
    DWORD got;
    if (!ReadFile(file, data, *size, &got, 0)) {
        *size = 0;
        return STATUS_FAILED;
    }
    if (mode & MODE_TEXT) {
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
            DWORD at = SetFilePointer(file, 0, 0, FILE_CURRENT);
            if (at == (DWORD)-1) {
                *size = 0;
                return STATUS_FAILED;
            }
            char next;
            DWORD one;
            if (!ReadFile(file, &next, 1, &one, 0)) {
                *size = 0;
                return STATUS_FAILED;
            }
            if (one == 1) {
                if (next == '\n') {
                    text[i] = '\n';
                } else if (SetFilePointer(file, at, 0, FILE_BEGIN) == (DWORD)-1) {
                    *size = 0;
                    return STATUS_FAILED;
                }
            }
        }
    }
    *size = got;
    return got == 0;
}

int FileStream::write(const void *data, int *size, int offset)
{
    DWORD done;
    if (offset >= 0 && SetFilePointer(file, offset, 0, FILE_BEGIN) == (DWORD)-1)
        goto failed;
    if (mode & MODE_TEXT) {
        // "\n" written as "\r\n"
        const char *from = (const char *)data;
        const char *end = (const char *)memchr(data, '\n', *size);
        while (end) {
            while (end - from) {
                if (!WriteFile(file, from, end - from, &done, 0))
                    goto failed;
                from += done;
            }
            char c;
            do {
                c = '\r';
                if (!WriteFile(file, &c, 1, &done, 0))
                    goto failed;
            } while (!done);
            do {
                c = '\n';
                if (!WriteFile(file, &c, 1, &done, 0))
                    goto failed;
            } while (!done);
            from = end + 1;
            end = (const char *)memchr(from, '\n', *size - (from - (const char *)data));
        }
        while (*size - (from - (const char *)data)) {
            if (!WriteFile(file, from, *size - (from - (const char *)data), &done, 0))
                goto failed;
            from += done;
        }
        done = *size;
    } else {
        if (!WriteFile(file, data, *size, &done, 0))
            goto failed;
    }
    *size = done;
    return done ? STATUS_GOOD : STATUS_FAILED;
failed:
    *size = 0;
    return STATUS_FAILED;
}

int FileStream::FUN_006f5100()
{
    return FlushFileBuffers(file) ? STATUS_GOOD : STATUS_FAILED;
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
    char *directory = (char *)allocate_cleared(strlen(path) + 1);
    for (at = strchr(at, '\\'); at; at = strchr(at, '\\')) {
        at++;
        strcpy(directory, path);
        directory[at - path - 1] = 0;
        if (!CreateDirectoryA(directory, 0))
            GetLastError();
    }
    deallocate(directory);
    return 1;
}

// --- memory ----------------------------------------------------------------

Class_0073d0a0 *Class_0073d0a0::FUN_006f5210(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073d0a0 *Class_0073d0a0::FUN_006f5250(unsigned char **data, int *size, unsigned mode, int length, int step)
{
    Stream::construct();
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
    return Stream::FUN_006f3f60();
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
        unsigned char *grown = (unsigned char *)allocate_cleared(field_3c + field_38);
        if (!grown)
            return STATUS_FAILED;
        memcpy(grown, *field_30, field_38);
        if (*field_30)
            deallocate(*field_30);
        *field_30 = grown;
        field_38 += field_3c;
    }
    memcpy(*field_30 + offset, data, *size);
    if (offset + *size > *field_34)
        *field_34 = offset + *size;
    return STATUS_GOOD;
}

// --- a file through the index -----------------------------------------------

IndexedFile *IndexedFile::FUN_006f54f0()
{
    construct();
    return this;
}

IndexedFile *IndexedFile::FUN_006f5530(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

IndexedFile *IndexedFile::FUN_006f5730(const char *name, unsigned mode)
{
    construct();
    open(name, mode);
    return this;
}

void IndexedFile::FUN_006f5910()
{
    destruct();
}

int IndexedFile::open(const char *name, unsigned mode)
{
    IndexRecord entry;
    entry.init();
    unsigned how = MODE_READ;
    if (mode & MODE_WRITE) {
        field_38.assign(name);
        ByteText directory;
        directory.buffer = DAT_00759fb8.buffer;
        directory.buffer->references++;
        ByteText path;
        int result = FUN_006f4c80(join_strings(&path, &directory, &field_38)->buffer->text, mode, 0, -1);
        path.release();
        path.buffer = 0;
        directory.release();
        directory.buffer = 0;
        entry.release();
        return result;
    }
    const char *file = g_index.find_file(name, &entry);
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
        field_3c = length;
    else if ((mode & MODE_TEXT) && find_mark())
        field_3c -= 2;
    entry.release();
    return 1;
}

int IndexedFile::FUN_006f5bf0()
{
    if (good() && (mode & MODE_WRITE)) {
        int result = close();
        if (result == 1) {
            ByteText directory;
            directory.buffer = DAT_00759fb8.buffer;
            directory.buffer->references++;
            g_index.FUN_006f8570(directory.buffer->text, field_38.buffer->text);
            directory.release();
            return 1;
        }
#ifndef PORT                            // (the one there was before is still there)
        ByteText directory;
        directory.buffer = DAT_00759fb8.buffer;
        directory.buffer->references++;
        ByteText path;
        DeleteFileA(join_strings(&path, &directory, &field_38)->buffer->text);
        path.release();
        path.buffer = 0;
        directory.release();
        directory.buffer = 0;
#endif
        return result;
    }
    return close();
}

int Stream::FUN_006f7250()
{
    if (!good())
        return 0;
    if (!(mode & MODE_READ)) {
        status = STATUS_MISUSE;
        return 0;
    }
    if (buffer_position == buffer_end)
        FUN_006f4030(0);
    if (!good())
        return 0;
    return 1;
}

int Stream::FUN_006f72b0()
{
    if (!good())
        return 0;
    if (!(mode & MODE_WRITE)) {
        status = STATUS_MISUSE;
        return 0;
    }
    if (buffer_position == buffer_end)
        flush_buffer(0);
    if (!good())
        return 0;
    return 1;
}

// Text up to the character or size characters of UTF-16; the one before it
// dropped too if it's a "\r" before a "\n". As 0x6f4200 does for bytes.
Stream *Stream::read_wide_line(WCHAR *text, unsigned size, WCHAR end)
{
    if (!size)
        return this;
    *text = 0;
    if (!good())
        return this;
    if (!(mode & MODE_READ)) {
        status = STATUS_MISUSE;
        return this;
    }
    if (buffer_position == buffer_end)
        FUN_006f4030(Z_NO_FLUSH);
    while (good()) {
        while (good() && buffer_end < buffer_position + 2)
            FUN_006f4030(Z_NO_FLUSH);
        int start = buffer_position;
        unsigned count = (unsigned)(buffer_end - start) >> 1;
        if (count > size)
            count = size;
        unsigned length = 0;
        int at = start;
        for (; length < count * sizeof(WCHAR); length += sizeof(WCHAR), at += sizeof(WCHAR))
            if (*(WCHAR *)(buffer + at) == end)
                break;
        memcpy(text, buffer + start, length);
        unsigned characters = length / sizeof(WCHAR);
        text[characters] = 0;
        if (characters && end == '\n' && text[characters - 1] == '\r')
            text[characters - 1] = 0;
        text += characters;
        WCHAR *stopped = (WCHAR *)(buffer + at);
        buffer_position += length + (*stopped == end && length < count * sizeof(WCHAR) ? sizeof(WCHAR) : 0);
        if (*stopped == end && length < count * sizeof(WCHAR))
            return this;
        size -= count;
        if (!good() || !size) {
            if (status == STATUS_END && *(WCHAR *)(buffer + at) != end)
                status = STATUS_GOOD;
            return this;
        }
    }
    return this;
}

// The root's slots, which every class that has none of its own keeps: what
// kind it is, none; and read from a stream, which does nothing
unsigned Class_0073d004::class_bits()
{
    return 0;
}

int Class_0073d004::FUN_00404120(Stream *)
{
    return 1;
}
