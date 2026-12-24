// The streams (docs/FORMATS.md, "Streams"): every file the game reads or
// writes goes through one of these. The base (vtable 0x73d078) is buffered,
// and through zlib when its mode has a level; its subclasses fill and empty
// the buffer through the slots it leaves pure: a file (0x73d08c), memory
// (0x73d0a0), and a file found through the game's index of names (0x73d0b4,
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
class __declspec(novtable) Class_0073d070 {
public:
    virtual Class_0073d070 *deleting_destructor(unsigned flags);  // the deleting destructor
    virtual int FUN_006f3da0();         // closes: the mode and status cleared, 1

    static const Vftable vftable;

    void destruct()
    {
        set_vftable(this, &vftable);
    }

    unsigned mode;                      // the mode (MODE_*)
    int status;                         // the status (STATUS_GOOD, ...)
};

// The base: a 0x200-byte buffer, and zlib's state when the mode has a level
class __declspec(novtable) Stream : public Class_0073d070 {
public:
    // pure here (the C runtime's _purecall, 0x71f1df, in all three slots):
    // the subclass's own reading and writing of a block, at an offset when
    // the mode has MODE_SEEK (else -1), its size in and out; and its flush.
    // Each returns a status. Not declared pure, so that a subclass can be
    // made on the stack (the archives' reader, 0x6f8570, has a file and a
    // memory stream there): the class has no vtable of ours to fill.
    virtual int FUN_0071f1df(void *data, int *size, int offset);
    virtual int FUN_0071f1df_s3(const void *data, int *size, int offset);
    virtual int FUN_0071f1df_s4();

    static const Vftable vftable;

    // The constructor, inline; 0x6f3db0 is the game's out-of-line copy
    __forceinline void construct()
    {
        status = 0;
        mode = 0;
        buffer = 0;
        set_vftable(this, &vftable);
        zlib = 0;
        zlib_buffer = 0;
    }
    Stream *FUN_006f3db0();

    // The destructor, inline; 0x6f3e00 out of line
    void destruct()
    {
        set_vftable(this, &vftable);
        FUN_006f3f60();
        Class_0073d070::destruct();
    }
    void FUN_006f3e00();
    Stream *FUN_006f3dd0(unsigned flags);          // the deleting destructor

    int start(unsigned mode, int offset, int length);         // opens
    int FUN_006f3f60();                 // finishes: flushes, ends zlib, frees; 1 if it was good
    void FUN_006f4030(int flush);       // fills the buffer
    void flush_buffer(int flush);       // empties the buffer (Z_FINISH: and the subclass's flush)
    void FUN_006f4660(int offset, int origin);  // seeks (origin: 0 start, 1 here, 2 end)
    Stream *FUN_006f4a60();             // zlib started again

    Stream *FUN_006f4190(char *c);          // reads a byte
    // reads text up to the character (it's dropped) or size bytes, with a 0 after
    Stream *read_line(char *text, int size, char end);
    // the same in UTF-16, size in characters
    Stream *read_wide_line(WCHAR *text, unsigned size, WCHAR end);
    // reads a line of text into size bytes; flags: 1 spaces collapsed, 2
    // quotes kept whole, 4 "//" comments dropped, 8 "/* */" too; lines
    // counted in *line
    Stream *read_source_line(char *text, int size, unsigned char flags, int *line);
    Stream *read(void *data, unsigned size);                  // reads (182 callers)
    Stream *FUN_006f4910(char c);          // writes a byte
    Stream *write(const void *data, unsigned size);                 // writes
    Stream *FUN_00458b80(int &value);           // a number read, and
    Stream *FUN_00458bf0(int value);            // one written (src/command.cpp)
    Stream *FUN_005354e0(const WCHAR *text);             // writes a text, its length first
    Stream *read_object(CountedObject **object);            // an object read, into its variable
    Stream *write_object(CountedObject *object);            // an object written (both src/objectstream.cpp:
                                        // a ObjectStream only)
    // A header written (docs/FORMATS.md, ".wd"): the tag and flags, then
    // the name, value and id there are (none of them: nothing); with
    // restart, zlib started again after it
    Stream *FUN_006f5d30(const GUID *id, const char *name, int value, int restart);

    // Whether there's more to read (the buffer filled if it's used up), and
    // whether more can be written (the buffer emptied if it's full)
    int FUN_006f7250();
    int FUN_006f72b0();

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

    // Inline (0x6f4370): the next byte, -1 at the end or on a failure
    int get()
    {
        if (!(mode & MODE_READ)) {
            if (mode & MODE_WRITE)
                status = STATUS_MISUSE;
            return -1;
        }
        if (buffer_position == buffer_end)
            FUN_006f4030(Z_NO_FLUSH);
        if (!good())
            return -1;
        return buffer[buffer_position++];
    }

    // Inline (0x6f3f60, 0x6f4a60): what's buffered written out, and zlib ended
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
    int field_24;                       // where it starts in the subclass's data
    z_stream *zlib;                     // zlib's state, with a level
    unsigned char *zlib_buffer;         // zlib's side of the buffer
};

// What a text file read holds (FileStream::field_34)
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
    FileStream *FUN_006f4b70();         // the constructor, out of line
    // constructed and opened (0x6f4c80)
    FileStream *FUN_006f4bf0(const char *path, unsigned mode, int offset, int length);

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
#ifdef PORT
        if (!Stream::FUN_006f3f60())
            GIVE_UP_FILE(file);
#else
        Stream::FUN_006f3f60();
#endif
        if (file)
            CloseHandle(file);
        file = 0;
        Stream::destruct();
    }
    void FUN_006f4c40();                // the destructor, out of line
    FileStream *FUN_006f4ba0(unsigned flags);      // the deleting destructor (slot 0)

    // opens the file at offset (reading), length bytes of it at most (-1: all)
    int FUN_006f4c80(const char *path, unsigned mode, int offset, int length);
    // Closes, inline; 0x6f4d80 out of line (slot 1): finished, then CloseHandle
    int close()
    {
        int result = Stream::FUN_006f3f60();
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
    int FUN_006f4d80();
    int FUN_006f4dc0(void *data, int *size, int offset);        // ReadFile (slot 2)
    int write(const void *data, int *size, int offset);         // WriteFile (slot 3)
    int FUN_006f5100();                 // FlushFileBuffers (slot 4)

    // A text file being read: whether it starts with UTF-16's byte order
    // mark, which is skipped. Without one it's bytes, from the start.
    __forceinline bool find_mark()
    {
        WCHAR mark;
        field_34 = TEXT_WIDE;
        read(&mark, sizeof mark);
        if (mark == 0xfeff)
            return true;
        field_34 = TEXT_BYTES;
        FUN_006f4660(0, 0);
        return false;
    }

    HANDLE file;
    int field_34;                       // what a text file read holds: TEXT_* (0: not looked at)
};

// The directories of a path made, each in turn (0x6f4c80, before it creates
// a file to write)
extern "C" int __stdcall FUN_006f5120(const char *path);

// Memory: a buffer of the caller's, grown by a step when written past its
// room (0x40 bytes)
class __declspec(novtable) Class_0073d0a0 : public Stream {
public:
    static const Vftable vftable;

    // The constructor, inline (the base's out of line)
    void construct()
    {
        FUN_006f3db0();
        field_30 = 0;
        field_34 = 0;
        set_vftable(this, &vftable);
    }
    // constructed and opened (0x6f5320)
    Class_0073d0a0 *FUN_006f5250(unsigned char **data, int *size, unsigned mode, int length, int step);

    void destruct()
    {
        set_vftable(this, &vftable);
        Stream::FUN_006f3f60();
        Stream::destruct();
    }
    void FUN_006f52f0();                // the destructor, out of line
    Class_0073d0a0 *FUN_006f5210(unsigned flags);  // the deleting destructor (slot 0)

    // opens it over *data, of *size bytes (0 if *data is); reading: length
    // bytes at most (-1: *size); step: what it grows by (0 for nothing, 0x800
    // when it starts empty). Inline in the constructor; 0x6f5320 out of line.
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
        field_30 = data;
        field_34 = size;
        field_38 = (mode & MODE_READ) ? 0 : length;
        field_3c = step;
        return start(mode, 0, length) != 0;
    }
    int FUN_006f5320(unsigned char **data, int *size, unsigned mode, int length, int step);
    int FUN_006f53a0();                 // closes (slot 1): the base's
    int FUN_006f53b0(void *data, int *size, int offset);        // slot 2
    int FUN_006f5410(const void *data, int *size, int offset);  // slot 3

    unsigned char **field_30;           // the buffer, the caller's pointer to it
    int *field_34;                      // its size, the caller's
    int field_38;                       // where reading goes on (writing: its room)
    int field_3c;                       // the step it grows by
};

// Two strings joined, into out (the string's operator +)
extern "C" ByteText *__stdcall join_strings(ByteText *out, const ByteText *a, const ByteText *b);

// A file found through the index (0x38 bytes): read from wherever the index
// has its name, written to the data directory and added to the index
class __declspec(novtable) IndexedFile : public FileStream {
public:
    static const Vftable vftable;

    void construct()
    {
        FileStream::construct();
        field_38.buffer = 0;
        field_38.init();
        set_vftable(this, &vftable);
    }
    IndexedFile *FUN_006f54f0();        // the constructor, out of line
    IndexedFile *FUN_006f5730(const char *name, unsigned mode);     // constructed and opened
    // constructed and opened for reading, the name formatted from two
    // string resources: the id's with its low byte cleared, the format, and
    // the id's own
    IndexedFile *FUN_006f55b0(unsigned id);
    // constructed and opened, the name the index's ids give the id (none:
    // the empty one)
    IndexedFile *FUN_006f5780(const GUID *id, unsigned mode);

    void destruct()
    {
        set_vftable(this, &vftable);
        FUN_006f5bf0();
        field_38.release();
        field_38.buffer = 0;
        FileStream::destruct();
    }
    void FUN_006f5910();                // the destructor, out of line
    IndexedFile *FUN_006f5530(unsigned flags);     // the deleting destructor (slot 0)

    // Opens a name: for reading where the index has it (an archive's member
    // with its offset, size and compression), for writing in the data
    // directory. 1 if it's open.
    int open(const char *name, unsigned mode);
    // Closes (slot 1). A file written whole is added to the index; one that
    // failed is deleted.
    int FUN_006f5bf0();

    ByteText field_38;                  // the name, when written
    int field_3c;                       // read: its size, the byte order mark left out
};

// What a stream of objects knows an object by when it reads one: the number
// it was written with (where it was in the writer's memory), and the object
// read (0xc bytes; vtable 0x73d004). Written, the number is all it has.
class __declspec(novtable) Class_0073d004 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(Stream *stream);                   // both do nothing: 1
    virtual int FUN_00404120_s2(Stream *stream);
    virtual Class_0073d004 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline Class_0073d004()
    {
        field_4 = 0;
        field_8 = 0;
        set_vftable(this, &vftable);
    }
    __forceinline Class_0073d004(unsigned number, CountedObject *object)
    {
        field_4 = number;
        field_8 = object;
        set_vftable(this, &vftable);
    }
    Class_0073d004 *FUN_006ef060();     // the first constructor, out of line

    // The vtable's is the root's: this sets the two alone
    __forceinline void operator=(const Class_0073d004 &other)
    {
        field_4 = other.field_4;
        field_8 = other.field_8;
    }

    unsigned field_4;
    CountedObject *field_8;
};

// The arrays the two below are of (MFC's CArray): their destructors' part of
// it stores its vtable
class LSClass_0075aa9c {
public:
    static const Vftable vftable;
};
class LSClass_0075aaac {
public:
    static const Vftable vftable;
};

// The objects written so far, sorted by where they are (0x18 bytes)
class ObjectStream;
class __declspec(novtable) LSClass_0075aa8c {
public:
    virtual unsigned class_bits();
    virtual int FUN_006ef3b0(ObjectStream *stream);     // the objects read from one
    virtual int FUN_006ef460(ObjectStream *stream);     // written to one
    virtual LSClass_0075aa8c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef CountedObject *Element;

    void FUN_00496090(int size, int step, int free);    // MFC's SetSize

    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // the room
    int grow_by;                        // the step it grows by
    int (__stdcall *field_14)(CountedObject *const *element, CountedObject *key);       // sorted
                                                // with this: whether an element is before
};

// The objects read so far, sorted by the number they had (0x18 bytes)
class __declspec(novtable) LSClass_0075aa7c {
public:
    virtual unsigned class_bits();
    virtual int FUN_006ef660(ObjectStream *stream);     // read from one, and
    virtual int FUN_006ef760(ObjectStream *stream);     // written: the numbers alone
    virtual LSClass_0075aa7c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Class_0073d004 Element;

    void FUN_006ef800(int size, int step, int free);    // MFC's SetSize
    int FUN_006efa40(const Class_0073d004 *entry);      // added in its place, which it returns

    Element *elements;
    int count;
    int room;
    int grow_by;
    int (__stdcall *field_14)(const Class_0073d004 *a, const Class_0073d004 *b);
};

// A stream over another, which it gives back with itself (0x64 bytes; vtable
// 0x73cfb0): 28 functions read and write objects through one on the stack,
// each object once and by its number after that (src/objectstream.cpp)
class __declspec(novtable) ObjectStream : public Stream {
public:
    static const Vftable vftable;

    ObjectStream *FUN_006eee00(Stream *stream);             // the constructor
    ObjectStream *FUN_006eece0();       // the same without another, which
    int FUN_006eee80(Stream *stream);           // is given then: 1 if it's open
    int FUN_006eef90();                 // closed, the stream under it too; 1 (slot 1)
    void FUN_006eeed0();                // the destructor
    ObjectStream *FUN_006eed30(unsigned flags);         // the deleting destructor (slot 0)

    // Slots 2 to 4: the other stream's, whose mode and status it then has
    int FUN_006eefe0(void *data, int *size, int offset);
    int FUN_006ef010(const void *data, int *size, int offset);
    int FUN_006ef040();

    __forceinline void construct();
    __forceinline void destruct();
    __forceinline int open(Stream *stream);
    __forceinline void end();
    __forceinline void take_state()
    {
        mode = field_30->mode;
        status = field_30->status;
    }

    bool good() const { return (mode & (MODE_READ | MODE_WRITE)) && status == 0; }

    Stream *field_30;                   // the other
    LSClass_0075aa8c field_34;          // written
    LSClass_0075aa7c field_4c;          // read
};

#endif
