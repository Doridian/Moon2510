// The streams (docs/FORMATS.md, "Streams"): every file the game reads or
// writes goes through one of these. The base (vtable 0x73d078) is buffered,
// and through zlib when its mode has a level; its subclasses fill and empty
// the buffer through the slots it leaves pure: a file (FileStream), memory
// (BufferStream), and a file found through the game's index of names (IndexedFile,
// src/index.h).
//
// The game's constructors and destructors are inline in its code. Ours are
// too: construct() and destruct(), which store the game's own vtables as the
// compiler would (set_vftable), so an object our code makes is the game's.
// The classes are __declspec(novtable): the compiler makes no vtable of ours
// for them. Where the game has one out of line it's a member named by its
// address.
#ifndef E2150_STREAM_H
#define E2150_STREAM_H

#include <windows.h>
#include "port.h"
#include "counted.h"
#include "string.h"
#include "zlib.h"
#include "index.h"


// The modes' bits (0x6f3e20)
enum {
    MODE_READ = 0x1,
    MODE_WRITE = 0x2,
    MODE_SEEK = 0x4,          // the subclass is handed each block's offset
    MODE_KEEP = 0x8,          // a file to write: kept (OPEN_ALWAYS), not made anew (CREATE_ALWAYS)
    MODE_TEXT = 0x40,         // a file: "\r\n" read as "\n" and written back
    MODE_LEVEL = 0xf000       // a zlib level: inflated or deflated
};

// The status (+8): what went wrong first; a stream does nothing more after
enum {
    STATUS_GOOD = 0,
    STATUS_END = 1,             // read to the end
    STATUS_MISUSE = 2,          // read from a stream for writing, or a seek out of range
    STATUS_FAILED = 4           // the file, zlib or memory failed
};

// The root (vtable 0x73d070): two slots, and the mode and status every
// stream has
class __declspec(novtable) StreamRoot {
public:
    virtual StreamRoot *deleting_destructor(unsigned flags);      // the deleting destructor
    virtual int finish();               // closes: the mode and status cleared, 1

    static const Vftable vftable;

    void destruct()
    {
        set_vftable(this, &vftable);
    }

    unsigned mode;                      // the mode (MODE_*)
    int status;                         // the status (STATUS_GOOD, ...)
};

// The base: a 0x200-byte buffer, and zlib's state when the mode has a level
class __declspec(novtable) Stream : public StreamRoot {
public:
    // pure here (the C runtime's _purecall, 0x71f1df, in all three slots):
    // the subclass's own reading and writing of a block, at an offset when
    // the mode has MODE_SEEK (else -1), its size in and out; and its flush.
    // Each returns a status. Not declared pure, so that a subclass can be
    // made on the stack (the archives' reader, NameIndex::add_file, has a file and a
    // memory stream there): the class has no vtable of ours to fill.
    virtual int read_block(void *data, int *size, int offset);
    virtual int write_block(const void *data, int *size, int offset);
    virtual int flush_file();

    static const Vftable vftable;

    // The constructor, inline; construct_called is the game's out-of-line copy
    __forceinline void construct()
    {
        status = 0;
        mode = 0;
        buffer = 0;
        set_vftable(this, &vftable);
        zlib = 0;
        zlib_buffer = 0;
    }
    Stream *construct_called();

    // The destructor, inline; destruct_called out of line
    void destruct()
    {
        set_vftable(this, &vftable);
        own_finish();
        StreamRoot::destruct();
    }
    void destruct_called();
    Stream *own_deleting_destructor(unsigned flags);  // the deleting destructor

    int start(unsigned mode, int offset, int length);         // opens
    int own_finish();                   // finishes: flushes, ends zlib, frees; 1 if it was good
    void fill_buffer(int flush);        // fills the buffer
    void flush_buffer(int flush);       // empties the buffer (Z_FINISH: and the subclass's flush)
    void seek(int offset, int origin);          // seeks (origin: 0 start, 1 here, 2 end)
    Stream *restart_zlib();             // zlib started again

    Stream *read_byte(char *c);             // reads a byte
    // reads text up to the character (it's dropped) or size bytes, with a 0 after
    Stream *read_line(char *text, int size, char end);
    // the same in UTF-16, size in characters
    Stream *read_wide_line(WCHAR *text, unsigned size, WCHAR end);
    // reads a line of text into size bytes; flags: 1 spaces collapsed, 2
    // quotes kept whole, 4 "//" comments dropped, 8 "/* */" too; lines
    // counted in *line
    Stream *read_source_line(char *text, int size, unsigned char flags, int *line);
    Stream *read(void *data, unsigned size);                  // reads (182 callers)
    Stream *write_byte(char c);            // writes a byte
    Stream *write(const void *data, unsigned size);                 // writes
    Stream *read_number(int &value);            // a number read, and
    Stream *write_number(int value);            // one written (src/command.cpp)
    Stream *write_wide_text(const WCHAR *text);          // writes a text, its length first
    Stream *read_object(CountedObject **object);            // an object read, into its variable
    Stream *write_object(CountedObject *object);            // an object written (both src/objectstream.cpp:
                                        // a ObjectStream only)
    // A header written (docs/FORMATS.md, ".wd"): the tag and flags, then
    // the name, value and id there are (none of them: nothing); with
    // restart, zlib started again after it
    Stream *write_header(const GUID *id, const char *name, int value, int restart);

    // Whether there's more to read (the buffer filled if it's used up), and
    // whether more can be written (the buffer emptied if it's full)
    int can_read();
    int can_write();

    // Inline: where it is, reading without zlib; 0 with zlib, -1 writing
    int tell()
    {
        if (!(mode & MODE_READ))
            return -1;
        if (mode & MODE_LEVEL)
            return 0;
        return buffer_start + buffer_position;
    }

    // Inline: whether it's open (for reading or writing) and nothing failed
    bool good()
    {
        return (mode & MODE_READ || mode & MODE_WRITE) && !status;
    }

    // Inline (read_source_line): the next byte, -1 at the end or on a failure
    int get()
    {
        if (!(mode & MODE_READ)) {
            if (mode & MODE_WRITE)
                status = STATUS_MISUSE;
            return -1;
        }
        if (buffer_position == buffer_end)
            fill_buffer(Z_NO_FLUSH);
        if (!good())
            return -1;
        return buffer[buffer_position++];
    }

    // Inline (own_finish, restart_zlib): what's buffered written out, and zlib ended
    void end_zlib()
    {
        if (good() && (mode & MODE_WRITE))
            flush_buffer(Z_FINISH);
        if (good() && (mode & MODE_READ) && (mode & MODE_LEVEL))
            inflate(zlib, Z_FINISH);
        if ((mode & MODE_READ) && zlib)
            inflateEnd(zlib);
        if ((mode & MODE_WRITE) && zlib)
            deflateEnd(zlib);
    }

    unsigned char *buffer;              // the buffer
    int buffer_size;                    // its size: 0x200
    int buffer_end;                     // the bytes in it (reading), its end (writing)
    int buffer_position;                // the position in it
    int buffer_start;                   // the stream's position at the buffer's start
    int length;                         // the length (reading: no more is read)
    int data_start;                     // where it starts in the subclass's data
    z_stream *zlib;                     // zlib's state, with a level
    unsigned char *zlib_buffer;         // zlib's side of the buffer
};

// What a text file read holds (FileStream::text_kind)
enum {
    TEXT_BYTES = 1,
    TEXT_WIDE = 2                       // UTF-16
};

// A file (0x34 bytes)
class __declspec(novtable) FileStream : public Stream {
public:
    static const Vftable vftable;

    void construct()
    {
        Stream::construct();
        file = INVALID_HANDLE_VALUE;
        set_vftable(this, &vftable);
    }
    FileStream *construct_called();     // the constructor, out of line
    // constructed and opened (0x6f4c80)
    FileStream *construct_opened(const char *path, unsigned mode, int offset, int length);

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
#ifdef PORT
        if (!Stream::own_finish())
            GIVE_UP_FILE(file);
#else
        Stream::own_finish();
#endif
        if (file)
            CloseHandle(file);
        file = 0;
        Stream::destruct();
    }
    void destruct_called();             // the destructor, out of line
    FileStream *own_deleting_destructor(unsigned flags);  // the deleting destructor (slot 0)

    // opens the file at offset (reading), length bytes of it at most (-1: all)
    int open(const char *path, unsigned mode, int offset, int length);
    // Closes, inline; own_finish out of line (slot 1): finished, then CloseHandle
    int close()
    {
        int result = Stream::own_finish();
#ifdef PORT
        if (!result)
            GIVE_UP_FILE(file);
#endif
        if (file && CloseHandle(file)) {
            file = 0;
            return result;
        }
        file = 0;
        return 0;
    }
    int own_finish();
    int own_read_block(void *data, int *size, int offset);      // ReadFile (slot 2)
    int write(const void *data, int *size, int offset);         // WriteFile (slot 3)
    int own_flush_file();               // FlushFileBuffers (slot 4)

    // A text file being read: whether it starts with UTF-16's byte order
    // mark, which is skipped. Without one it's bytes, from the start.
    __forceinline bool find_mark()
    {
        WCHAR mark;
#ifdef PORT                                 // an empty file leaves it as it is
        mark = 0;
#endif
        text_kind = TEXT_WIDE;
        read(&mark, sizeof mark);
        if (mark == 0xfeff)
            return true;
        text_kind = TEXT_BYTES;
        seek(0, 0);
        return false;
    }

    HANDLE file;
    int text_kind;                      // what a text file read holds: TEXT_* (0: not looked at)
};

// The directories of a path made, each in turn (FileStream::open, before it creates
// a file to write)
extern "C" int __stdcall make_directories_called(const char *path);

// Memory: a buffer of the caller's, grown by a step when written past its
// room (0x40 bytes)
class __declspec(novtable) BufferStream : public Stream {
public:
    static const Vftable vftable;

    // The constructor, inline (the base's out of line)
    void construct()
    {
        construct_called();
        buffer_place = 0;
        size_place = 0;
        set_vftable(this, &vftable);
    }
    // constructed and opened (open_buffer)
    BufferStream *construct_opened(unsigned char **data, int *size, unsigned mode, int length, int step);

    void destruct()
    {
        set_vftable(this, &vftable);
        Stream::own_finish();
        Stream::destruct();
    }
    void destruct_called();             // the destructor, out of line
    BufferStream *own_deleting_destructor(unsigned flags);  // the deleting destructor (slot 0)

    // opens it over *data, of *size bytes (0 if *data is); reading: length
    // bytes at most (-1: *size); step: what it grows by (0 for nothing, 0x800
    // when it starts empty). Inline in the constructor; open_buffer out of line.
    bool open(unsigned char **data, int *size, unsigned mode, int length, int step)
    {
        if (!data || !size) {
            status = STATUS_FAILED;
            return false;
        }
        if (!*data)
            *size = 0;
        if (length == -1)
            length = *size;
        if (!*size && !step)
            step = 0x800;
        buffer_place = data;
        size_place = size;
        data_end = (mode & MODE_READ) ? 0 : length;
        buffer_step = step;
        return start(mode, 0, length) != 0;
    }
    int open_buffer(unsigned char **data, int *size, unsigned mode, int length, int step);
    int own_finish();                   // closes (slot 1): the base's
    int own_read_block(void *data, int *size, int offset);      // slot 2
    int own_write_block(const void *data, int *size, int offset);  // slot 3

    unsigned char **buffer_place;       // the buffer, the caller's pointer to it
    int *size_place;                    // its size, the caller's
    int data_end;                       // where reading goes on (writing: its room)
    int buffer_step;                    // the step it grows by
};

// Two strings joined, into out (the string's operator +)
extern "C" ByteText *__stdcall join_strings(ByteText *out, const ByteText *a, const ByteText *b);

// A file found through the index (0x40 bytes): read from wherever the index
// has its name, written to the data directory and added to the index
class __declspec(novtable) IndexedFile : public FileStream {
public:
    static const Vftable vftable;

    void construct()
    {
        FileStream::construct();
        written_name.buffer = 0;
        written_name.init();
        set_vftable(this, &vftable);
    }
    IndexedFile *construct_called();    // the constructor, out of line
    IndexedFile *construct_opened(const char *name, unsigned mode);  // constructed and opened
    // constructed and opened for reading, the name formatted from two
    // string resources: the id's with its low byte cleared, the format, and
    // the id's own
    IndexedFile *construct_by_resource(unsigned id);
    // constructed and opened, the name the index's ids give the id (none:
    // the empty one)
    IndexedFile *construct_by_id(const GUID *id, unsigned mode);

    void destruct()
    {
        set_vftable(this, &vftable);
        own_finish();
        written_name.release();
        written_name.buffer = 0;
        FileStream::destruct();
    }
    void destruct_called();             // the destructor, out of line
    IndexedFile *own_deleting_destructor(unsigned flags);  // the deleting destructor (slot 0)

    // Opens a name: for reading where the index has it (an archive's member
    // with its offset, size and compression), for writing in the data
    // directory. 1 if it's open.
    int open(const char *name, unsigned mode);
    // Closes (slot 1). A file written whole is added to the index; one that
    // failed is deleted.
    int own_finish();

    ByteText written_name;              // the name, when written
    int data_size;                      // read: its size, the byte order mark left out
};

// What a stream of objects knows an object by when it reads one: the number
// it was written with (where it was in the writer's memory), and the object
// read (0xc bytes; vtable 0x73d004). Written, the number is all it has.
class __declspec(novtable) ObjectKey {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                           // both do nothing: 1
    virtual int write(Stream *stream);
    virtual ObjectKey *deleting_destructor(unsigned flags);       // the deleting destructor

    static const Vftable vftable;

    __forceinline ObjectKey()
    {
        object_number = 0;
        object = 0;
        set_vftable(this, &vftable);
    }
    __forceinline ObjectKey(unsigned number, CountedObject *object)
    {
        object_number = number;
        this->object = object;
        set_vftable(this, &vftable);
    }
    ObjectKey *construct();             // the first constructor, out of line

    // The vtable's is the root's: this sets the two alone
    __forceinline void operator=(const ObjectKey &other)
    {
        object_number = other.object_number;
        object = other.object;
    }

    unsigned object_number;
    CountedObject *object;
};

// The arrays the two below are of (MFC's CArray): their destructors' part of
// it stores its vtable
class StreamObjectArrayBase {
public:
    static const Vftable vftable;
};
class ReadObjectArrayBase {
public:
    static const Vftable vftable;
};

// The objects written so far, sorted by where they are (0x18 bytes)
class ObjectStream;
class __declspec(novtable) StreamObjectArray {
public:
    virtual unsigned class_bits();
    virtual int read(ObjectStream *stream);             // the objects read from one
    virtual int write(ObjectStream *stream);            // written to one
    virtual StreamObjectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef CountedObject *Element;

    void set_size(int size, int step, int free);        // MFC's SetSize

    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // the room
    int grow_by;                        // the step it grows by
    int (__stdcall *comes_before)(CountedObject *const *element, CountedObject *key);   // sorted
                                                // with this: whether an element is before
};

// The objects read so far, sorted by the number they had (0x18 bytes)
class __declspec(novtable) ReadObjectArray {
public:
    virtual unsigned class_bits();
    virtual int read(ObjectStream *stream);             // read from one, and
    virtual int write(ObjectStream *stream);            // written: the numbers alone
    virtual ReadObjectArray *deleting_destructor(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    typedef ObjectKey Element;

    void set_size(int size, int step, int free);        // MFC's SetSize
    int add_in_order(const ObjectKey *entry);           // added in its place, which it returns

    Element *elements;
    int count;
    int room;
    int grow_by;
    int (__stdcall *comes_before)(const ObjectKey *a, const ObjectKey *b);
};

// A stream over another, which it gives back with itself (0x64 bytes; vtable
// 0x73cfb0): 28 functions read and write objects through one on the stack,
// each object once and by its number after that (src/objectstream.cpp)
class __declspec(novtable) ObjectStream : public Stream {
public:
    static const Vftable vftable;

    ObjectStream *construct_on(Stream *stream);             // the constructor
    ObjectStream *construct_called();   // the same without another, which
    int attach(Stream *stream);                 // is given then: 1 if it's open
    int own_finish();                   // closed, the stream under it too; 1 (slot 1)
    void destruct_called();             // the destructor
    ObjectStream *own_deleting_destructor(unsigned flags);  // the deleting destructor (slot 0)

    // Slots 2 to 4: the other stream's, whose mode and status it then has
    int own_read_block(void *data, int *size, int offset);
    int own_write_block(const void *data, int *size, int offset);
    int own_flush_file();

    __forceinline void construct();
    __forceinline void destruct();
    __forceinline int open(Stream *stream);
    __forceinline void end();
    __forceinline void take_state()
    {
        mode = stream->mode;
        status = stream->status;
    }

    bool good() const { return (mode & (MODE_READ | MODE_WRITE)) && status == 0; }

    Stream *stream;                     // the other
    StreamObjectArray written_objects;  // written
    ReadObjectArray read_objects;       // read
};

#endif
