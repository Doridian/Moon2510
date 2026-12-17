// The streams (docs/FORMATS.md, "Streams"): every file the game reads or
// writes goes through one of these. The base (vtable 0x73d078) is buffered,
// and through zlib when its mode has a level; its subclasses fill and empty
// the buffer through the slots it leaves pure: a file (0x73d08c), memory
// (0x73d0a0), and a file found through the game's index of names (0x73d0b4,
// src/files.h).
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
#include "counted.h"
#include "string.h"
#include "zlib.h"


// A vtable of the game's: only ever pointed at
struct Vftable;

// The vtable pointer, which the compiler keeps at +0 of an object with
// virtual functions. The game's constructors and destructors store their
// class's table there; ours store the same one, the original's, by its
// address (Class_<vtable>::vftable, which tools/hook.py binds).
inline void set_vftable(void *object, const Vftable *table)
{
    *(const Vftable **)object = table;
}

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
    virtual Class_0073d070 *FUN_006f71f0(unsigned flags);  // the deleting destructor
    virtual int FUN_006f3da0();         // closes: the mode and status cleared, 1

    static const Vftable vftable;

    void destruct()
    {
        set_vftable(this, &vftable);
    }

    unsigned field_4;                   // the mode (MODE_*)
    int field_8;                        // the status (STATUS_GOOD, ...)
};

// The base: a 0x200-byte buffer, and zlib's state when the mode has a level
class __declspec(novtable) Class_0073d078 : public Class_0073d070 {
public:
    // pure here (the C runtime's _purecall, 0x71f1df, in all three slots):
    // the subclass's own reading and writing of a block, at an offset when
    // the mode has MODE_SEEK (else -1), its size in and out; and its flush.
    // Each returns a status.
    virtual int FUN_0071f1df(void *data, int *size, int offset) = 0;
    virtual int FUN_0071f1df_s3(const void *data, int *size, int offset) = 0;
    virtual int FUN_0071f1df_s4() = 0;

    static const Vftable vftable;

    // The constructor, inline; 0x6f3db0 is the game's out-of-line copy
    void construct()
    {
        field_8 = 0;
        field_4 = 0;
        field_c = 0;
        set_vftable(this, &vftable);
        field_28 = 0;
        field_2c = 0;
    }
    Class_0073d078 *FUN_006f3db0();

    // The destructor, inline; 0x6f3e00 out of line
    void destruct()
    {
        set_vftable(this, &vftable);
        FUN_006f3f60();
        Class_0073d070::destruct();
    }
    void FUN_006f3e00();
    Class_0073d078 *FUN_006f3dd0(unsigned flags);  // the deleting destructor

    int FUN_006f3e20(unsigned mode, int offset, int length);  // opens
    int FUN_006f3f60();                 // finishes: flushes, ends zlib, frees; 1 if it was good
    void FUN_006f4030(int flush);       // fills the buffer
    void FUN_006f46f0(int flush);       // empties the buffer (Z_FINISH: and the subclass's flush)
    void FUN_006f4660(int offset, int origin);  // seeks (origin: 0 start, 1 here, 2 end)
    Class_0073d078 *FUN_006f4a60();     // zlib started again

    Class_0073d078 *FUN_006f4190(char *c);  // reads a byte
    // reads text up to the character (it's dropped) or size bytes, with a 0 after
    Class_0073d078 *FUN_006f4200(char *text, int size, char end);
    // reads a line of text into size bytes; flags: 1 spaces collapsed, 2
    // quotes kept whole, 4 "//" comments dropped, 8 "/* */" too; lines
    // counted in *line
    Class_0073d078 *FUN_006f4370(char *text, int size, unsigned char flags, int *line);
    Class_0073d078 *FUN_006f4590(void *data, unsigned size);  // reads (182 callers)
    Class_0073d078 *FUN_006f4910(char c);  // writes a byte
    Class_0073d078 *FUN_006f4990(const void *data, unsigned size);  // writes
    int FUN_006ef240(Class_0073d150 **object);  // an object read, into its variable
    int FUN_006ef0b0(Class_0073d150 *object);   // an object written

    // Inline: whether it's open (for reading or writing) and nothing failed
    bool good()
    {
        return (field_4 & MODE_READ || field_4 & MODE_WRITE) && !field_8;
    }

    // Inline (0x6f4370): the next byte, -1 at the end or on a failure
    int get()
    {
        if (!(field_4 & MODE_READ)) {
            if (field_4 & MODE_WRITE)
                field_8 = STATUS_MISUSE;
            return -1;
        }
        if (field_18 == field_14)
            FUN_006f4030(Z_NO_FLUSH);
        if (!good())
            return -1;
        return field_c[field_18++];
    }

    // Inline (0x6f3f60, 0x6f4a60): what's buffered written out, and zlib ended
    void end_zlib()
    {
        if (good() && (field_4 & MODE_WRITE))
            FUN_006f46f0(Z_FINISH);
        if (good() && (field_4 & MODE_READ) && (field_4 & MODE_LEVEL))
            inflate(field_28, Z_FINISH);
        if ((field_4 & MODE_READ) && field_28)
            inflateEnd(field_28);
        if ((field_4 & MODE_WRITE) && field_28)
            deflateEnd(field_28);
    }

    unsigned char *field_c;             // the buffer
    int field_10;                       // its size: 0x200
    int field_14;                       // the bytes in it (reading), its end (writing)
    int field_18;                       // the position in it
    int field_1c;                       // the stream's position at the buffer's start
    int field_20;                       // the length (reading: no more is read)
    int field_24;                       // where it starts in the subclass's data
    z_stream *field_28;                 // zlib's state, with a level
    unsigned char *field_2c;            // zlib's side of the buffer
};

// A file (0x34 bytes)
class __declspec(novtable) Class_0073d08c : public Class_0073d078 {
public:
    static const Vftable vftable;

    void construct()
    {
        Class_0073d078::construct();
        field_30 = INVALID_HANDLE_VALUE;
        set_vftable(this, &vftable);
    }
    Class_0073d08c *FUN_006f4b70();     // the constructor, out of line
    // constructed and opened (0x6f4c80)
    Class_0073d08c *FUN_006f4bf0(const char *path, unsigned mode, int offset, int length);

    void destruct()
    {
        set_vftable(this, &vftable);
        Class_0073d078::FUN_006f3f60();
        if (field_30)
            CloseHandle(field_30);
        field_30 = 0;
        Class_0073d078::destruct();
    }
    void FUN_006f4c40();                // the destructor, out of line
    Class_0073d08c *FUN_006f4ba0(unsigned flags);  // the deleting destructor (slot 0)

    // opens the file at offset (reading), length bytes of it at most (-1: all)
    int FUN_006f4c80(const char *path, unsigned mode, int offset, int length);
    // Closes, inline; 0x6f4d80 out of line (slot 1): finished, then CloseHandle
    int close()
    {
        int result = Class_0073d078::FUN_006f3f60();
        if (field_30 && CloseHandle(field_30)) {
            field_30 = 0;
            return result;
        }
        field_30 = 0;
        return 0;
    }
    int FUN_006f4d80();
    int FUN_006f4dc0(void *data, int *size, int offset);        // ReadFile (slot 2)
    int FUN_006f4f40(const void *data, int *size, int offset);  // WriteFile (slot 3)
    int FUN_006f5100();                 // FlushFileBuffers (slot 4)

    HANDLE field_30;
};

// The directories of a path made, each in turn (0x6f4c80, before it creates
// a file to write)
extern "C" int __stdcall FUN_006f5120(const char *path);

// Memory: a buffer of the caller's, grown by a step when written past its
// room (0x40 bytes)
class __declspec(novtable) Class_0073d0a0 : public Class_0073d078 {
public:
    static const Vftable vftable;

    // constructed and opened (0x6f5320)
    Class_0073d0a0 *FUN_006f5250(unsigned char **data, int *size, unsigned mode, int length, int step);

    void destruct()
    {
        set_vftable(this, &vftable);
        Class_0073d078::FUN_006f3f60();
        Class_0073d078::destruct();
    }
    void FUN_006f52f0();                // the destructor, out of line
    Class_0073d0a0 *FUN_006f5210(unsigned flags);  // the deleting destructor (slot 0)

    // opens it over *data, of *size bytes (0 if *data is); reading: length
    // bytes at most (-1: *size); step: what it grows by (0 for nothing, 0x800
    // when it starts empty). Inline in the constructor; 0x6f5320 out of line.
    bool open(unsigned char **data, int *size, unsigned mode, int length, int step)
    {
        if (!data || !size) {
            field_8 = STATUS_FAILED;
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
        return FUN_006f3e20(mode, 0, length) != 0;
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

// --- the index -------------------------------------------------------------

// An archive's id (vtable 0x73d0c8), counted
class Class_0073d0c8 {
public:
    virtual Class_0073d0c8 *FUN_006f7220(unsigned flags);  // the deleting destructor

    int field_4;                        // the references
    GUID field_8;                       // the id (docs/FORMATS.md, ".wd")
};

// What the index holds for a name (0x1c bytes; constructor inline, 0x6f67d0
// out of line): where its data is
struct Type_006f67d0 {
    BYTE field_0;                       // 1: compressed (zlib), 0x40: kept under ">" and an id
    int field_4;                        // the offset in the archive (0 for a file of its own)
    int field_8;                        // the size (-1: all of a file of its own)
    Type_006fe590 field_c;              // the name
    int field_10;
    Class_0073d0c8 *field_14;           // the archive's id, or 0
    int field_18;                       // the archive, in the index's list (+0x38)

    void init()
    {
        field_c.field_0 = 0;
        field_c.init();
        field_14 = 0;
    }
    void release()
    {
        if (field_14 && --field_14->field_4 == 0 && field_14)
            field_14->FUN_006f7220(1);
        field_c.release();
    }
};

// The game's index of the names in its archives and data directory
// (DAT_00759f58; built by 0x6f6940; docs/FORMATS.md, "The index"). Its
// fields (a map of names at +0, of ids at +0x1c, the archives at +0x38) are
// only used by the functions below, which stay the original's.
class Type_006f6940 {
public:
    // The file holding a name (an archive, or the file itself) and where in
    // it, or 0
    const char *FUN_006f7530(const char *name, Type_006f67d0 *entry);
    // A file of the directory added: an archive's members, or the file
    void FUN_006f8570(const char *directory, const char *name);
};
extern "C" Type_006f6940 DAT_00759f58;

// The data directory, which files are written to (with a "\\" after it)
extern "C" Type_006fe590 DAT_00759fb8;

// Two strings joined, into out (the string's operator +)
extern "C" Type_006fe590 *__stdcall FUN_006ff5c0(Type_006fe590 *out, const Type_006fe590 *a, const Type_006fe590 *b);

// A file found through the index (0x38 bytes): read from wherever the index
// has its name, written to the data directory and added to the index
class __declspec(novtable) Class_0073d0b4 : public Class_0073d08c {
public:
    static const Vftable vftable;

    void construct()
    {
        Class_0073d08c::construct();
        field_34.field_0 = 0;
        field_34.init();
        set_vftable(this, &vftable);
    }
    Class_0073d0b4 *FUN_006f54f0();     // the constructor, out of line
    Class_0073d0b4 *FUN_006f5730(const char *name, unsigned mode);  // constructed and opened

    void destruct()
    {
        set_vftable(this, &vftable);
        FUN_006f5bf0();
        field_34.release();
        field_34.field_0 = 0;
        Class_0073d08c::destruct();
    }
    void FUN_006f5910();                // the destructor, out of line
    Class_0073d0b4 *FUN_006f5530(unsigned flags);  // the deleting destructor (slot 0)

    // Opens a name: for reading where the index has it (an archive's member
    // with its offset, size and compression), for writing in the data
    // directory. 1 if it's open.
    int FUN_006f59d0(const char *name, unsigned mode);
    // Closes (slot 1). A file written whole is added to the index; one that
    // failed is deleted.
    int FUN_006f5bf0();

    Type_006fe590 field_34;             // the name, when written
};

#endif
