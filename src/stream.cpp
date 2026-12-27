// The streams' base (src/stream.h; docs/FORMATS.md, "Streams")
#include <ctype.h>
#include <string.h>
#include "stream.h"

StreamRoot *StreamRoot::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int StreamRoot::finish()
{
    status = 0;
    mode = 0;
    return 1;
}

Stream *Stream::construct_called()
{
    construct();
    return this;
}

Stream *Stream::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void Stream::destruct_called()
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
                data_start = offset;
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

int Stream::own_finish()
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

void Stream::fill_buffer(int flush)
{
    unsigned mode = this->mode;
    if (mode & MODE_LEVEL) {
        do {                            // (what's there of it may not make a byte yet)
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
                status = read_block(zlib_buffer, (int *)&zlib->avail_in, -1);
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
        } while ((int)zlib->avail_out == buffer_size);
        buffer_end = buffer_size - zlib->avail_out;
        buffer_position = 0;
        return;
    }
    buffer_start += buffer_position;
    buffer_position = 0;
    buffer_end = buffer_size;
    if (length >= 0 && buffer_size + buffer_start > length)
        buffer_end = length - buffer_start;
    if (buffer_end <= 0) {
        buffer_end = 0;
        status = STATUS_END;
        return;
    }
    status = read_block(buffer, &buffer_end,
        (mode & MODE_SEEK) || data_start + buffer_start == 0 ? data_start + buffer_start : -1);
}

Stream *Stream::read_byte(char *c)
{
    if (good()) {
        if (!(mode & MODE_READ)) {
            status = STATUS_MISUSE;
            return this;
        }
        if (buffer_position == buffer_end)
            fill_buffer(Z_NO_FLUSH);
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
            fill_buffer(Z_NO_FLUSH);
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
                bool ended = length < n;
                buffer_position += length + ended;
                if (ended)
                    return this;
                fill_buffer(Z_NO_FLUSH);
                size -= n;
            } while (good() && size);
            if (status == STATUS_END && (at == buffer_size || buffer[at] != end))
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
    while (length < size - 1) {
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

bool Stream::holds(unsigned count, unsigned size)
{
    __int64 left = buffer_end - buffer_position;
    if (mode & MODE_LEVEL)
        left += (length - (__int64)zlib->total_in + 1) * 1032;      // at most what deflate makes of a byte
    else
        left += length - ((__int64)buffer_start + buffer_end);
    return good() && left >= 0 && (unsigned __int64)count * size <= (unsigned __int64)left;
}

Stream *Stream::read(void *data, unsigned size)
{
    if (size && good()) {
        if (!(mode & MODE_READ)) {
            status = STATUS_MISUSE;
        } else {
            if (buffer_position == buffer_end)
                fill_buffer(Z_NO_FLUSH);
            if (good()) {
                do {
                    if (buffer_position == buffer_end)
                        fill_buffer(Z_NO_FLUSH);
                    unsigned n = buffer_end - buffer_position;
                    if (size <= n)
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

void Stream::seek(int offset, int origin)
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
                status = write_block(zlib_buffer, &n, -1);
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
            flush_file();
        return;
    }
    while (buffer_position && (mode & 3) && !status) {
        int n = buffer_position;
        status = write_block(buffer, &n, (mode & MODE_SEEK) ? buffer_start : -1);
        memcpy(buffer, buffer + n, buffer_position - n);
        buffer_start += n;
        buffer_position -= n;
        if (!flush)
            return;
        mode = this->mode;
    }
    if (flush)
        flush_file();
}

Stream *Stream::write_byte(char c)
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

Stream *Stream::restart_zlib()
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

FileStream *FileStream::construct_called()
{
    construct();
    return this;
}

FileStream *FileStream::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

FileStream *FileStream::construct_opened(const char *path, unsigned mode, int offset, int length)
{
    construct();
    open(path, mode, offset, length);
    return this;
}

void FileStream::destruct_called()
{
    destruct();
}

int FileStream::open(const char *path, unsigned mode, int offset, int length)
{
    if (!start(mode, offset, length))
        return 0;
    if (this->mode & MODE_WRITE)
        make_directories_called(path);
    mode = this->mode;
    file = CreateFileA(path, (mode & MODE_READ) ? GENERIC_READ : GENERIC_WRITE,
        mode & MODE_READ ? FILE_SHARE_READ : 0, 0,
        (mode & MODE_WRITE) ? (mode & MODE_KEEP) ? OPEN_ALWAYS : CREATE_ALWAYS : OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, 0);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD size = SetFilePointer(file, 0, 0, FILE_END);
        if (size != (DWORD)-1 && SetFilePointer(file, 0, 0, FILE_BEGIN) != (DWORD)-1
            && offset >= 0 && offset <= (int)size) {
            if ((int)(size - offset) < length || length < 0)
                this->length = size - offset;
            if (!offset || !(this->mode & MODE_READ)
                || SetFilePointer(file, offset, 0, FILE_BEGIN) != (DWORD)-1) {
                text_kind = 0;
                if ((this->mode & MODE_TEXT) && (this->mode & MODE_READ))
                    find_mark();
                return good();
            }
        }
    }
    status = STATUS_FAILED;
    return 0;
}

int FileStream::own_finish()
{
    return close();
}

int FileStream::own_read_block(void *data, int *size, int offset)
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
                move_bytes(text + i + 1, text + i + 2, got - i - 2);
                got--;
            }
        }
        // the byte after the last one read (sic), and a "\r\n" across blocks
        if ((int)got < *size && text[got] == '\r') {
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

int FileStream::own_flush_file()
{
    return FlushFileBuffers(file) ? STATUS_GOOD : STATUS_FAILED;
}

extern "C" int make_directories_called(const char *path)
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

BufferStream *BufferStream::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

BufferStream *BufferStream::construct_opened(unsigned char **data, int *size, unsigned mode, int length, int step)
{
    Stream::construct();
    buffer_place = 0;
    size_place = 0;
    set_vftable(this, &vftable);
    open(data, size, mode, length, step);
    return this;
}

void BufferStream::destruct_called()
{
    destruct();
}

int BufferStream::open_buffer(unsigned char **data, int *size, unsigned mode, int length, int step)
{
    return open(data, size, mode, length, step);
}

int BufferStream::own_finish()
{
    return Stream::own_finish();
}

int BufferStream::own_read_block(void *data, int *size, int offset)
{
    if (offset < 0)
        offset = data_end;
    if (*size + offset > *size_place)
        *size = offset < *size_place ? *size_place - offset : 0;
    memcpy(data, *buffer_place + offset, *size);
    data_end += *size;
    return *size == 0;
}

int BufferStream::own_write_block(const void *data, int *size, int offset)
{
    if (offset == -1)
        offset = *size_place;
    if (*size + offset > data_end) {
        if (!buffer_step)
            return STATUS_FAILED;
        unsigned char *grown = (unsigned char *)allocate_cleared(buffer_step + data_end);
        if (!grown)
            return STATUS_FAILED;
        memcpy(grown, *buffer_place, data_end);
        if (*buffer_place)
            deallocate(*buffer_place);
        *buffer_place = grown;
        data_end += buffer_step;
    }
    memcpy(*buffer_place + offset, data, *size);
    if (offset + *size > *size_place)
        *size_place = offset + *size;
    return STATUS_GOOD;
}

// --- a file through the index -----------------------------------------------

IndexedFile *IndexedFile::construct_called()
{
    construct();
    return this;
}

IndexedFile *IndexedFile::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

IndexedFile *IndexedFile::construct_opened(const char *name, unsigned mode)
{
    construct();
    open(name, mode);
    return this;
}

void IndexedFile::destruct_called()
{
    destruct();
}

int IndexedFile::open(const char *name, unsigned mode)
{
    IndexRecord entry;
    entry.init();
    unsigned how = MODE_READ;
    if (mode & MODE_WRITE) {
        written_name.assign(name);
        ByteText directory;
        directory.buffer = g_data_directory.buffer;
        directory.buffer->references++;
        ByteText path;
        int result = FileStream::open(join_strings(&path, &directory, &written_name)->buffer->text, mode, 0,
                                      -1);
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
    if (!entry.offset && entry.size == -1 && !entry.entry_flags) {
        how = mode;
        whole = true;
    } else {
        whole = false;
        data_size = entry.size;
    }
    if (entry.entry_flags & 1)
        how |= 0x6000;
    if (!FileStream::open(file, how, entry.offset, entry.size)) {
        entry.release();
        return 0;
    }
    // an archive's member isn't opened as text: its mark is looked for here
    if (whole)
        data_size = length;
    else if ((mode & MODE_TEXT) && find_mark())
        data_size -= 2;
    entry.release();
    return 1;
}

int IndexedFile::own_finish()
{
    if (good() && (mode & MODE_WRITE)) {
        int result = close();
        if (result == 1) {
            ByteText directory;
            directory.buffer = g_data_directory.buffer;
            directory.buffer->references++;
            g_index.add_file(directory.buffer->text, written_name.buffer->text);
            directory.release();
            return 1;
        }
        return result;
    }
    return close();
}

int Stream::can_read()
{
    if (!good())
        return 0;
    if (!(mode & MODE_READ)) {
        status = STATUS_MISUSE;
        return 0;
    }
    if (buffer_position == buffer_end)
        fill_buffer(0);
    if (!good())
        return 0;
    return 1;
}

int Stream::can_write()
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
// dropped too if it's a "\r" before a "\n". As read_line does for bytes.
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
        fill_buffer(Z_NO_FLUSH);
    while (good()) {
        while (good() && buffer_end < buffer_position + 2)
            fill_buffer(Z_NO_FLUSH);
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
unsigned ObjectKey::class_bits()
{
    return 0;
}

int ObjectKey::read(Stream *)
{
    return 1;
}
