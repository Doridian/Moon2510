// The saved games (0x464da0 to 0x4679b0): a game written to a file and read
// back, the header the load dialog reads too, and the files' names and
// titles. The game's classes write and read themselves; this is the order.
#include <windows.h>
#include <objbase.h>
#include <stdio.h>
#include <stdlib.h>
#include "player.h"
#include "game.h"
#include "mission.h"
#include "params.h"
#include "stream.h"
#include "serial.h"
#include "collection.h"
#include "view.h"
#include "progress.h"
#include "state.h"
#include "saved.h"
#include "names.h"
#include "playerdir.h"
#include "arrays.h"
#include "port.h"

extern "C" HINSTANCE DAT_00a6a104;      // the game's module
extern "C" const char DAT_00759e7c[];   // ""

// What a saved game is written by: 0x47, 0x53, then the version, 80.0 (the
// first game's was 0.17, and neither reads the other's)
#define SAVED_VERSION 0x505347
static __forceinline DWORD major(DWORD version)
{
    return LOBYTE(HIWORD(version));
}
static __forceinline DWORD minor(DWORD version)
{
    return version & 0xff000000;
}

// --- the streams ------------------------------------------------------------

// A file opened through the index for one, or 0 without the memory
static __forceinline Class_0073d0b4 *open(const char *file, unsigned mode)
{
    Class_0073d0b4 *stream = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    return stream ? stream->FUN_006f5730(file, mode) : 0;
}

// A text written, its length and its characters, as src/serial.h's writes
static __forceinline void write_string(Class_0073d078 *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_word(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_word(stream, (int)0);
}
static __forceinline void write_string(Class_0073d078 *stream, const WCHAR *text)
{
    if (text) {
        int length = lstrlenW(text);
        write_word(stream, length);
        if (length)
            write_bytes(stream, text, length * sizeof(WCHAR));
    } else
        write_word(stream, (int)0);
}

// --- the files the game is made of ------------------------------------------

extern "C" const GUID DAT_0091c8a8;     // the id the terrain's file has in the index

extern "C" int __stdcall LoadTerrainDat(const GUID *id);

// A name formatted (src/index.cpp)
extern "C" Type_006fe590 *__stdcall FUN_006f5e50(Type_006fe590 *out, const char *directory,
                                                 const char *name, va_list arguments);

// A string resource, inline
static __forceinline void load(Type_006fe590 *out, unsigned id, char *text)
{
    unsigned length = LoadStringA(DAT_00a6a104, id, text, 255);
    out->FUN_006fe590(length);
    Type_006fe590::Buffer *buffer = out->field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

// A name in one of the game's directories, formatted: the resource with the
// low byte cleared is the directory, and the name the format's, or the id's
// own resource without one
static __forceinline void in_directory(Type_006fe590 *out, unsigned id, const char *format,
                                       va_list arguments)
{
    char directory_text[256];
    char name_text[256];
    Type_006fe590 directory;
    Type_006fe590 name;
    load(&directory, id & 0xffffff00, directory_text);
    if (format && *format) {
        FUN_006f5e50(out, directory.field_0->field_c, format, arguments);
        drop(directory);
    } else {
        load(&name, id, name_text);
        FUN_006f5e50(out, directory.field_0->field_c, name.field_0->field_c, arguments);
        drop(name);
        drop(directory);
    }
}

// The same as it's returned by value (src/names.h)
extern "C" Type_006fe590 *__cdecl FUN_00462c40(Type_006fe590 *out, unsigned id,
                                               const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    char text[256];
    Type_006fe590 directory;
    Type_006fe590 name;
    const char *form = format;
    load(&directory, id & 0xffffff00, text);
    if (form && *form) {
        FUN_006f5e50(out, directory.field_0->field_c, form, ARGUMENTS_AFTER(format));
        directory.release();
        return out;
    }
    load(&name, id, text);
    FUN_006f5e50(out, directory.field_0->field_c, name.field_0->field_c, ARGUMENTS_AFTER(format));
    drop(name);
    directory.release();
    return out;
}

// The id the index has for such a name, or the null one. The entry's
// reference is given up while its id is still pointed at
extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    Type_006fe590 name;
    in_directory(&name, id, format, ARGUMENTS_AFTER(format));
    const GUID *found;
    Type_006f67d0 entry;
    const char *text = name.field_0->field_c;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(text, &entry)) {
        if (entry.field_14)
            entry.field_14->FUN_00462c20();
        entry.field_c.release();
        found = &DAT_00730960;
    } else {
        if (entry.field_14)
            found = &entry.field_14->field_8;
        else
            found = &DAT_00730960;
        Class_0073d0c8 *held = entry.field_14;
        if (held && --held->field_4 == 0 && held)
            held->FUN_006ffca0(1);
        entry.field_c.release();
    }
    name.release();
    return found;
}

// What the index has for such a name (0x6f77c0), 0 when there's none
extern "C" __int64 __cdecl FUN_00466910(unsigned id, const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    Type_006fe590 name;
    in_directory(&name, id, format, ARGUMENTS_AFTER(format));
    __int64 found = DAT_00759f58.FUN_006f77c0(name.field_0->field_c);
    name.release();
    return found;
}

// Whether the index has a value for a file
static __forceinline bool is_in_index(const char *name)
{
    return DAT_00759f58.FUN_006f77c0(name) != 0;
}

// The terrain the game was saved with loaded, and its numbers read; 0
// without the terrain
extern "C" int __stdcall FUN_00465d30(Class_0073d078 *stream)
{
    int value;
    Type_006fe590 name;
    name.init();
    FUN_006ff0e0(stream, &name);
    if (!LoadTerrainDat(FUN_00465e80(0x1104, DAT_00759e7c, name.field_0->field_c))) {
        name.release();
        return 0;
    }
    read_field(stream, &value);
    DAT_0074119c = value;
    read_field(stream, &value);
    DAT_007411a0 = value;
    read_field(stream, &value);
    int divisor = value;
    if (divisor == 0)
        divisor = 1;
    DAT_0074112c = divisor;
    read_field(stream, &value);
    DAT_00748e98 = value;
    if (value <= 0)
        DAT_00748e98 = 1;
    read_field(stream, &value);
    DAT_00748e9c = value > 0 ? value : 1;
    name.release();
    return 1;
}

// Both written
extern "C" int __stdcall FUN_00466090(Class_0073d078 *stream)
{
    Type_006fe590 name;
    DAT_00759f58.FUN_006f7a70(&name, &DAT_0091c8a8);
    bare(&name);
    write_string(stream, name.field_0->field_c);
    write_word(stream, DAT_0074119c);
    write_word(stream, DAT_007411a0);
    write_word(stream, DAT_0074112c);
    write_word(stream, DAT_00748e98);
    write_word(stream, DAT_00748e9c);
    name.release();
    return 1;
}

// --- the header -------------------------------------------------------------

// A parameter file's id and value in the index, by its name in
// DAT_00767ac0's list; whether it has a value
extern "C" bool __stdcall FUN_004b9f90(const Type_006fe590 *name, GUID *id, int *value);

// The header written: the version, the title, the time it was saved, its
// level's name and time, the parameter files' names, ids and values, the
// terrain's id, how many players there are, and the levels' names, ids and
// edges
extern "C" void __stdcall FUN_00466e10(Class_0073d078 *stream, const WCHAR *text)
{
    SYSTEMTIME now;
    int time;
    LSType_00715ff0 name;
    name.init();
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 title;
    title.make(text);
    write_word(stream, (DWORD)SAVED_VERSION);
    write_string(stream, title.field_0->field_c);
    GetLocalTime(&now);
    stream->FUN_006f4990(&now, sizeof now);
    FUN_00467360(&name, &time);
    write_string(stream, name.field_0->field_c);
    write_word(stream, time);
    int count = DAT_00767ac0.field_2c.field_8;
    write_word(stream, count);
    int i;
    for (i = 0; i < count; i++) {
        GUID id;
        int value;
        write_string(stream, DAT_00767ac0.field_2c.field_4[i].field_0->field_c);
        FUN_004b9f90(&DAT_00767ac0.field_2c.field_4[i], &id, &value);
        stream->FUN_006f4990(&id, sizeof id);
        write_word(stream, value);
    }
    Class_0073d078 *volatile result = stream->FUN_006f4990(&DAT_0091c8a8, sizeof(GUID));
    int players = 0;
    for (i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            players++;
    write_word(stream, players);
    int levels = 0;
    for (i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            levels++;
    write_word(stream, levels);
    for (i = 0; i < 4; i++) {
        if (DAT_00767aac[i]) {
            Type_006fe590 path;
            DAT_00759f58.FUN_006f7a70(&path, &DAT_00767aac[i]->field_48.field_4);
            file.ref(&path);
            drop(path);
            bare(&file);
            write_string(stream, file.field_0->field_c);
            stream->FUN_006f4990(&DAT_00767aac[i]->field_48.field_4, sizeof(GUID));
            if (!((Type_006ffa90 *)&DAT_00767aac[i]->field_8)->FUN_006ffaf0(stream))
                stream->field_8 = STATUS_MISUSE;
        }
    }
    drop(title);
    file.release();
    name.release();
}

// The arrays the header is read into; their destructors are in src/setup.cpp
extern "C" Class_007309b0 DAT_007679b0;     // the game's
extern "C" Class_007309b0 DAT_00767960;     // the load dialog's
extern "C" Class_007309d0 DAT_00767978;
extern "C" Class_007309e0 DAT_00767990;
extern "C" BYTE DAT_007679c4;               // bit 0: each is made
extern "C" BYTE DAT_00767974;
extern "C" BYTE DAT_007679a4;               // bit 0: DAT_00767990, bit 1: DAT_00767978
extern "C" void FUN_00465550();
extern "C" void FUN_00466cf0();
extern "C" void FUN_00466ae0();
extern "C" void FUN_00466b20();

// What FUN_00466270 finds
enum {
    SAVED_GOOD = 0,
    SAVED_OTHER_LEVEL = 1,              // a level's file isn't the one it was saved with
    SAVED_OTHER_VERSION = 2,            // another version's, or not one at all
    SAVED_NO_LEVEL = 3                  // a level's file is missing
};

// The header read: the title, the first level's name that's missing or another one, the
// terrain's id, how many levels, their edges, and how many players
extern "C" BYTE __stdcall FUN_00466270(Class_0073d078 *stream, LSType_00715ff0 *title,
                                       Type_006fe590 *missing, GUID *id, int *levels,
                                       Class_007309b0 *edges, int *players)
{
    Inline_006ffa90 edge;
    GUID level;
    GUID file;
    SYSTEMTIME saved;
    int value;
    int time;
    DWORD version;
    int count;
    Type_006fe590 parameters;
    parameters.init();
    count = 0;
    LSType_00715ff0 played;
    played.init();
    Type_006fe590 name;
    name.init();
    *id = DAT_0073ded8;
    *levels = 0;
    empty_array(*edges);
    *players = 0;
    stream->FUN_006f4590(&version, sizeof version);
    LS_00716a40(stream, title);
    if (major(version) < major(SAVED_VERSION) || major(version) > major(SAVED_VERSION)
        || (major(version) == major(SAVED_VERSION) && minor(version) > minor(SAVED_VERSION))) {
        drop(name);
        drop(played);
        parameters.release();
        return SAVED_OTHER_VERSION;
    }
    if (major(version) == major(SAVED_VERSION) && minor(version) <= minor(SAVED_VERSION)) {
        int i;
        stream->FUN_006f4590(&saved, sizeof saved);
        LS_00716a40(stream, &played);
        stream->FUN_006f4590(&time, sizeof time);
        stream->FUN_006f4590(&count, sizeof count);
        for (i = 0; i < count; i++) {
            FUN_006ff0e0(stream, &parameters);
            stream->FUN_006f4590(&file, sizeof file);
            stream->FUN_006f4590(&value, sizeof value);
        }
        int found = 0;
        make_once(DAT_00767990, DAT_007679a4, 1, FUN_00466b20);
        make_once(DAT_00767978, DAT_007679a4, 2, FUN_00466ae0);
        empty_array(DAT_00767990);
        empty_array(DAT_00767978);
        stream->FUN_006f4590(id, sizeof *id);
        stream->FUN_006f4590(players, sizeof *players);
        stream->FUN_006f4590(&found, sizeof found);
        *levels = found;
        for (i = 0; i < found; i++) {
            FUN_006ff0e0(stream, &name);
            stream->FUN_006f4590(&level, sizeof level);
            if (!edge.FUN_006ffa90(stream))
                stream->field_8 = STATUS_MISUSE;
            int at = DAT_00767990.field_8;
            DAT_00767990.FUN_004095a0(at + 1, -1, 1);
            DAT_00767990.field_4[at].ref(&name);
            at = DAT_00767978.field_8;
            DAT_00767978.FUN_004741c0(at + 1, -1, 1);
            DAT_00767978.field_4[at] = level;
            at = edges->field_8;
            edges->FUN_0046afc0(at + 1, -1, 1);
            edges->field_4[at] = edge;
        }
        for (i = 0; i < found; i++) {
            if (!FUN_00466910(0x1301, DAT_00759e7c, DAT_00767990.field_4[i].field_0->field_c)) {
                missing->ref(&DAT_00767990.field_4[i]);
                empty_array(DAT_00767990);
                empty_array(DAT_00767978);
                drop(name);
                drop(played);
                parameters.release();
                return SAVED_NO_LEVEL;
            }
        }
        for (i = 0; i < found; i++) {
            const GUID *want = &DAT_00767978.field_4[i];
            if (memcmp(FUN_00465e80(0x1301, DAT_00759e7c,
                                    DAT_00767990.field_4[i].field_0->field_c),
                       want, sizeof *want)) {
                missing->ref(&DAT_00767990.field_4[i]);
                empty_array(DAT_00767990);
                empty_array(DAT_00767978);
                drop(name);
                drop(played);
                parameters.release();
                return SAVED_OTHER_LEVEL;
            }
        }
        empty_array(DAT_00767990);
        empty_array(DAT_00767978);
        drop(name);
        drop(played);
        parameters.release();
        return SAVED_GOOD;
    }
    drop(name);
    drop(played);
    parameters.release();
    return SAVED_OTHER_VERSION;
}

// Whether a file can be loaded: what FUN_00466270 finds; the file's own name
// where it can't be opened
extern "C" BYTE __stdcall FUN_00466bc0(const char *file, Type_006fe590 *missing)
{
    Class_0073cfb0 stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    if (!stream.good()) {
        missing->assign(file);
        stream.FUN_006eeed0();
        return SAVED_NO_LEVEL;
    }
    make_once(DAT_00767960, DAT_00767974, 1, FUN_00466cf0);
    LSType_00715ff0 title;
    title.init();
    empty_array(DAT_00767960);
    GUID id;
    int levels;
    int players;
    BYTE found = FUN_00466270(&stream, &title, missing, &id, &levels, &DAT_00767960, &players);
    drop(title);
    stream.FUN_006eeed0();
    return found;
}

// When a game was saved; 0 if its file can't be opened
extern "C" int __stdcall FUN_00466d30(const char *file, SYSTEMTIME *saved)
{
    int version;
    Class_0073cfb0 stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    LSType_00715ff0 title;
    title.init();
    if (!stream.good()) {
        drop(title);
        stream.FUN_006eeed0();
        return 0;
    }
    read_field(&stream, &version);
    LS_00716a40(&stream, &title);
    stream.FUN_006f4590(saved, sizeof *saved);
    drop(title);
    stream.FUN_006eeed0();
    return 1;
}

// Its title too
extern "C" int __stdcall LS_004685c0(const char *file, SYSTEMTIME *saved, LSType_00715ff0 *title)
{
    int version;
    Class_0073cfb0 stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    if (!stream.good()) {
        stream.FUN_006eeed0();
        return 0;
    }
    read_field(&stream, &version);
    LS_00716a40(&stream, title);
    stream.FUN_006f4590(saved, sizeof *saved);
    stream.FUN_006eeed0();
    return 1;
}

// --- the game ---------------------------------------------------------------

extern "C" int DAT_00767a2c;
extern "C" int DAT_00767b28;
extern "C" int DAT_00767b34;

extern "C" void FUN_005fcbc0();
extern "C" void FUN_004a7da0();
extern "C" int __stdcall FUN_005712c0(Class_0073d078 *stream);  // the scripts written, and
extern "C" int __stdcall FUN_005695a0(Class_0073d078 *stream);  // others of the game's
extern "C" int __stdcall FUN_0064e960(Class_0073d078 *stream);

// A file copied, and its name put into the index
extern "C" int __stdcall FUN_006f6230(const char *to, const char *from);

// A path as text, made where it's handed over (FUN_00467620 lets it go)
struct Path : public Type_006fe590 {
    __forceinline Path(const char *text) { make(text); }
    __forceinline Path(const Path &other) { copy(&other); }
};

// A saved game's number from its path, or -1
extern "C" int __stdcall FUN_00467620(Path path);

// A level, a player or the game as the counted object it is
template <class T>
static __forceinline Class_0073d150 *counted(T *object)
{
    return (Class_0073d150 *)object;
}

extern "C" int __stdcall FUN_004655d0(const char *file, const WCHAR *title, int a)
{
    if (!title || !file)
        return 0;
    FUN_005fcbc0();
    FUN_004a7da0();
    Class_0073cfb0 stream;
    stream.FUN_006eee00(open(file, MODE_WRITE | 0x6000));
    if (!stream.good()) {
        stream.FUN_006eeed0();
        return 0;
    }
    GUID id;
    DAT_00767a4c = SAVED_VERSION;
    if (CoCreateGuid(&id))
        stream.field_8 = STATUS_FAILED;
    else
        stream.FUN_006f5d30(&id, 0, SAVED_VERSION, 1);
    DAT_00767b28 = 0;
    DAT_00767a2c = 0;
    FUN_00466e10(&stream, title);
    write_word(&stream, DAT_00745420);
    FUN_00466090(&stream);
    FUN_005712c0(&stream);
    for (Class_0073a940 **level = DAT_00767aac; level < DAT_00767aac + 4; level++)
        stream.FUN_006ef0b0(counted(*level));
    stream.FUN_006ef0b0(counted(DAT_00767abc));
    for (Class_00730a1c **player = DAT_00767a6c; player < DAT_00767a6c + 16; player++)
        stream.FUN_006ef0b0(counted(*player));
    write_word(&stream, DAT_00767a50);
    if (!DAT_00767a58.FUN_006ffaf0(&stream))
        stream.field_8 = STATUS_MISUSE;
    write_word(&stream, DAT_00767b34);
    stream.FUN_006ef0b0(counted(DAT_00767a68));
    FUN_005695a0(&stream);
    FUN_0064e960(&stream);
    stream.FUN_006eef90();
    if (a) {
        int number = FUN_00467620(file);
        if (number != -1) {
            Type_006fe590 kept;
            kept.init();
            Type_006fe590 last;
            last.init();
            FUN_00467760(&last, 999999);
            if (is_in_index(last.field_0->field_c)) {
                FUN_00467760(&kept, number + 100000);
                FUN_006f6230(kept.field_0->field_c, last.field_0->field_c);
            }
            drop(last);
            kept.release();
        }
    }
    stream.FUN_006eeed0();
    return 1;
}

// --- loading ----------------------------------------------------------------

extern "C" void __stdcall FUN_005d7010(int a);

extern "C" int __stdcall FUN_00571140(Class_0073d078 *stream);  // what FUN_004655d0's
extern "C" int __stdcall FUN_00569510(Class_0073d078 *stream);  // three write, read
extern "C" int __stdcall FUN_0064e860(Class_0073d078 *stream);
extern "C" int __stdcall FUN_0056b430(int a, int b, int c, int d, int e, int f);
extern "C" int __stdcall FUN_00654380(Class_0073a940 *level, Class_0073c828 *view, int a);

// The value the index has for a file, or 0
static __forceinline int value_of(const char *file)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) {
        entry.FUN_00408670();
        return 0;
    }
    int value = entry.field_10;
    entry.FUN_00408670();
    return value;
}

static __forceinline void step_progress()
{
    Class_0073b1bc *window = DAT_00767a28;
    if (window) {
        float before = DAT_007679f0;
        DAT_007679f0 = DAT_007679f4[0] + DAT_007679f0;
        int now = (int)DAT_007679f0;
        if (now != (int)before) {
            if (now > 100)
                now = 100;
            ((Class_0073b5e8 *)window->FUN_0062a140(0x56c))->FUN_00630d40(now);
            FUN_005d7010(0);
        }
    }
}

// What a part of the loading takes of the progress window's hundredths, one
// for each: the terrain, then the levels' parts
enum { PROGRESS_PARTS = 12 };

static __forceinline int cells_wide(RECT level)
{
    return (level.right - level.left) >> 2;
}
static __forceinline int cells_high(RECT level)
{
    return (level.bottom - level.top) >> 2;
}

// The shares made of the parts' weights, and none for a terrain that's there
// already (0x55bf50 does the same with its own weights)
extern "C" void __stdcall FUN_00469c60(const GUID *terrain, int levels,
                                       const Class_007309b0 *edges, int players)
{
    float weights[PROGRESS_PARTS] = {
        1.0f, 1.5f, 0.7f, 1.0f, 1.8f, 0.4f, 1.0f, 0.8f, 1.0f, 0.7f, 0.5f, 0.9f
    };
    int cells = 0;
    for (int i = 0; i < edges->field_8; i++)
        cells += cells_wide(edges->field_4[i]) * cells_high(edges->field_4[i]);
    if (cells == 0 || players == 0 || levels == 0)
        return;
    float shares[PROGRESS_PARTS];
    int counted[PROGRESS_PARTS];
    int part;
    for (part = 0; part < PROGRESS_PARTS; part++)
        shares[part] = 0;
    for (part = 0; part < PROGRESS_PARTS; part++)
        counted[part] = 1;
    memset(DAT_007679f4, 0, PROGRESS_PARTS * sizeof *DAT_007679f4);
    if (DAT_00745420 == 4) {
        DAT_007679f4[0] = 0;
        counted[0] = 0;
    }
    if (!memcmp(&DAT_0091c8a8, terrain, sizeof *terrain)) {
        DAT_007679f4[1] = 0;
        counted[1] = 0;
    }
    float sum = 0;
    for (part = 0; part < PROGRESS_PARTS; part++)
        if (counted[part])
            sum += weights[part];
    if (sum == 0)
        return;
    for (part = 0; part < PROGRESS_PARTS; part++)
        if (counted[part])
            shares[part] = 100.0f / sum * weights[part];
    if (DAT_00745420 != 4)
        DAT_007679f4[0] = shares[0];
    if (memcmp(&DAT_0091c8a8, terrain, sizeof *terrain))
        DAT_007679f4[1] = shares[1];
    DAT_007679f0 = 0;
    // (Lost Souls multiplies by the reciprocals, all but the players')
    float a_level = 1.0f / levels;
    DAT_007679f4[2] = shares[2] * a_level;
    DAT_007679f4[3] = shares[3] * a_level;
    float a_cell = 1.0f / cells;
    DAT_007679f4[4] = shares[4] * a_cell;
    DAT_007679f4[5] = shares[5] / players;
    DAT_007679f4[6] = a_cell * shares[6] * 0.5f;
    DAT_007679f4[7] = shares[7] * a_level;
    DAT_007679f4[8] = shares[8] * a_level * 0.5f;
    DAT_007679f4[9] = shares[9] * a_level * 0.5f;
    DAT_007679f4[10] = shares[10] * a_level;
    DAT_007679f4[11] = a_level * shares[11];
}

// The same for a level from its .lnd: a whole mission's (number 0) goes with
// two tunnels more, unless the scripts said how many levels there will be
// (LSDAT_00763cfc), and none is made again after the first
extern "C" void __stdcall FUN_00469ed0(const GUID *terrain, const RECT *, int number)
{
    int count = LSDAT_00763cfc;
    float shares[PROGRESS_PARTS];
    int counted[PROGRESS_PARTS];
    int part;
    float weights[PROGRESS_PARTS] = {
        0.0f, 1.5f, 0.7f, 1.0f, 1.8f, 0.0f, 0.0f, 0.8f, 1.0f, 0.7f, 0.5f, 0.9f
    };
    if (count == 0)
        return;
    for (part = 0; part < PROGRESS_PARTS; part++)
        shares[part] = 0;
    for (part = 0; part < PROGRESS_PARTS; part++)
        counted[part] = 1;
    memset(DAT_007679f4, 0, PROGRESS_PARTS * sizeof *DAT_007679f4);
    if (!memcmp(&DAT_0091c8a8, terrain, sizeof *terrain)) {
        DAT_007679f4[1] = 0;
        counted[1] = 0;
    }
    counted[0] = 0;
    counted[5] = 0;
    counted[6] = 0;
    if (count <= 0)
        count = number > 0 ? 3 : 1;
    float left = 100.0f - count;
    float sum = 0;
    for (part = 0; part < PROGRESS_PARTS; part++)
        if (counted[part])
            sum += weights[part];
    if (sum == 0)
        return;
    for (part = 0; part < PROGRESS_PARTS; part++)
        if (counted[part])
            shares[part] = left / sum * weights[part];
    int there = 0;
    if (memcmp(&DAT_0091c8a8, terrain, sizeof *terrain)) {
        there = count_levels();
        DAT_007679f4[1] = shares[1];
    }
    DAT_007679f0 = 0;
    LSDAT_00763cfc = 0;
    there += count * 2;
    // (by the reciprocals, as above)
    float a_level = 1.0f / count;
    DAT_007679f4[2] = shares[2] * a_level;
    DAT_007679f4[3] = shares[3] * a_level;
    DAT_007679f4[4] = shares[4] * a_level;
    DAT_007679f4[7] = a_level * shares[7];
    float a_half = 1.0f / (there * 2);
    DAT_007679f4[8] = shares[8] * a_half;
    DAT_007679f4[9] = a_half * shares[9];
    float a_whole = 1.0f / there;
    DAT_007679f4[10] = shares[10] * a_whole;
    DAT_007679f4[11] = a_whole * shares[11];
}

// The progress window's title, unless it keeps its own, and a hundredth more
static __forceinline void title_progress(const WCHAR *title)
{
    Class_0073b1bc *window = DAT_00767a28;
    if (window && !DAT_00767b38) {
        window->FUN_0062af90(0x56b, title);
        window = DAT_00767a28;
    }
    ((Class_0073b5e8 *)window->FUN_0062a140(0x56c))->FUN_00630d40((int)(DAT_007679f0 += 1.0f));
    FUN_005d7010(0);
}

extern "C" void __stdcall FUN_00469bf0(const WCHAR *title)
{
    title_progress(title);
}

extern "C" const WCHAR LSDAT_0077ae2c[];        // ""

extern "C" int __stdcall FUN_00464da0(const char *file, int a)
{
    make_once(DAT_007679b0, DAT_007679c4, 1, FUN_00465550);
    Type_006fe590 missing;
    missing.init();
    LSType_00715ff0 title;
    title.init();
    empty_array(DAT_007679b0);
    Class_0073cfb0 stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    DAT_00767a4c = value_of(file);
    show_progress(LSDAT_0077ae2c, 0);
    if (stream.good()) {
        DAT_00767b28 = 0;
        DAT_00767a2c = 0;
        GUID terrain;
        int levels;
        int players;
        BYTE found = FUN_00466270(&stream, &title, &missing, &terrain, &levels, &DAT_007679b0,
                                    &players);
        if (found == SAVED_GOOD || found == SAVED_OTHER_LEVEL) {
            title_progress(title.field_0->field_c);
            FUN_00469c60(&terrain, levels, &DAT_007679b0, players);
            int state;
            read_field(&stream, &state);
            if (DAT_00745420 != 4) {
                destroy_all(CALLS_DESTROY);
                DAT_00767a50 = 0;
                FUN_00658e90(4, 0);
                DAT_009dcd60 = 0;
                FUN_00697de0(4);
                FUN_0040af20(0);
                FUN_0040b2c0(DAT_00740f18, 5);
                DAT_00745420 = 4;
            }
            step_progress();
            if (FUN_00465d30(&stream)) {
                FUN_00571140(&stream);
                Class_0073a940 **level;
                Class_00730a1c **player;
                for (level = DAT_00767aac; level < DAT_00767aac + 4; level++)
                    stream.FUN_006ef240((Class_0073d150 **)level);
                stream.FUN_006ef240((Class_0073d150 **)&DAT_00767abc);
                for (player = DAT_00767a6c; player < DAT_00767a6c + 16; player++)
                    stream.FUN_006ef240((Class_0073d150 **)player);
                read_field(&stream, &DAT_00767a50);
                if (!DAT_00767a58.FUN_006ffa90(&stream))
                    stream.field_8 = STATUS_MISUSE;
                read_field(&stream, &DAT_00767b34);
                stream.FUN_006ef240((Class_0073d150 **)&DAT_00767a68);
                FUN_00569510(&stream);
                Class_0073a940 *current = DAT_00767abc;
                for (level = DAT_00767aac; level < DAT_00767aac + 4; level++) {
                    if (*level) {
                        FUN_006589d0(*level);
                        if (!DAT_009d08c4)
                            FUN_00569ad0(*level);
                        DAT_00767abc = *level;
                        DAT_00767abc->FUN_0055e7b0();
                    }
                }
                DAT_00767abc = current;
                for (player = DAT_00767a6c; player < DAT_00767a6c + 16; player++)
                    if (*player)
                        (*player)->FUN_0046ce30();
                if (DAT_00767a68)
                    DAT_00767a68->FUN_0047cfa0();
                for (int i = 0; i < 16; i++)
                    if (DAT_00767a6c[i])
                        FUN_005d9090(DAT_00767a6c[i]);
                hide_progress_called();
                FUN_00658e90(state, 1);
                DAT_009dcd60 = state < 4;
                FUN_00697de0(state);
                FUN_0040b2c0(DAT_00740f18, state == 2 ? 1 : 5);
                FUN_0040af20(1);
                DAT_00745420 = state;
                FUN_0064e860(&stream);
                stream.FUN_006eef90();
                FUN_0056b430(-1, -1, -1, -1, -1, 1);
                if (DAT_00767a68)
                    DAT_00767a68->FUN_0047d370();
                FUN_0040b260(DAT_00740f20);
                if (a) {
                    int number = FUN_00467620(file);
                    if (number != -1) {
                        Type_006fe590 kept;
                        kept.init();
                        Type_006fe590 last;
                        last.init();
                        FUN_00467760(&kept, number + 100000);
                        if (is_in_index(kept.field_0->field_c)) {
                            FUN_00467760(&last, 999999);
                            FUN_006f6230(last.field_0->field_c, kept.field_0->field_c);
                        }
                        drop(last);
                        kept.release();
                    }
                }
                if (DAT_009dc90c >= 0 && DAT_009dc90c <= 2 && DAT_00a3d22c[DAT_009dc90c])
                    FUN_00654380(current, DAT_00a3d22c[DAT_009dc90c], 0);
                stream.FUN_006eeed0();
                drop(title);
                missing.release();
                return 1;
            }
        }
    }
    hide_progress_called();
    stream.FUN_006eeed0();
    drop(title);
    missing.release();
    return 0;
}

// --- the saved games' names -------------------------------------------------

// A string whose format is a key of the language table
extern "C" void __cdecl FUN_00407fa0(LSType_00715ff0 *out, const char *key, ...);

// A file deleted, and its name taken out of the index: 1 if there was one
extern "C" int __stdcall FUN_006f6150(const char *name);

extern "C" const char DAT_00740cb0[];   // "%d"
extern "C" const char DAT_00745528[];   // a saved game's path: the directory, its number and the
                                        // extension
extern "C" const WCHAR LSDAT_00763e24[];   // between the level's name and the time
extern "C" const char DAT_00745538[];   // the time's keys: minutes and seconds,
extern "C" const char DAT_00745558[];   // and hours before them

// The player whose part the interface shows
static __forceinline Class_00730a1c *shown()
{
    return DAT_00767a68->FUN_0047e0a0()->field_8;
}

// The title for a saved game: the name of the level it's on (the first, or
// the one the shown player has a base's part in), and the ticks in it, -1
// unless it's the first
extern "C" void __stdcall FUN_00467360(LSType_00715ff0 *out, int *time)
{
    int level;
    for (level = 0; level < 4; level++)
        if (DAT_00767aac[level]) {
            if (level == 0)
                break;
            if (DAT_00767a68 && shown()->FUN_0046ded0(level)
                && shown()->FUN_0046ded0(level)->field_24 == 1)
                break;
        }
    if (level < 4) {
        const char *key = DAT_00767aac[level]->field_18.field_0->field_c;
        if (key)
            look_up_text(out, key);
        else {
            LSType_00715ff0 none;
            none.init();
            out->ref(&none);
            none.release();
        }
        if (level == 0)
            *time = DAT_00767aac[0]->field_40;
        else
            *time = -1;
        return;
    }
    Type_006fe590 none;
    none.init();
    LSType_00715ff0 wide;
    none.LS_00717dd0(&wide);
    out->ref(&wide);
    drop(wide);
    none.release();
}

// The same with the time after it, in hours, minutes and seconds
extern "C" void __stdcall FUN_004674a0(LSType_00715ff0 *out)
{
    int time;
    FUN_00467360(out, &time);
    if (time != -1) {
        LSType_00715ff0 text;
        text.init();
        int hours = time / 72000;
        if (hours > 0)
            FUN_00407fa0(&text, DAT_00745558, hours, time / 1200 % 60, time / 20 % 60);
        else
            FUN_00407fa0(&text, DAT_00745538, time / 1200 % 60, time / 20 % 60);
        LSType_00715ff0 joined;
        LSType_00715ff0 named;
        out->ref(LS_00716de0(&joined, LS_00716ea0(&named, out, LSDAT_00763e24), &text));
        drop(joined);
        named.release();
        text.release();
    }
}

// A saved game's number from its path, or -1
extern "C" int __stdcall FUN_00467620(Path path)
{
    int at = path.FUN_006ff580('\\', -1);
    if (at != -1) {
        Type_006fe590 name;
        path.ref(path.FUN_006ff390(&name, at + 1));
        name.release();
    }
    at = path.FUN_006ff580('.', -1);
    if (at != -1) {
        Type_006fe590 name;
        path.ref(path.FUN_006ff440(&name, at));
        name.release();
    }
    int number;
    if (sscanf(path.field_0->field_c, DAT_00740cb0, &number) == 1) {
        int found = number;
        path.release();
        return found;
    }
    path.release();
    return -1;
}

// A saved game deleted, with the copy of the last one loaded kept for it (its
// number and 100000)
static __forceinline int remove_saved(const char *file)
{
    int gone = FUN_006f6150(file);
    if (gone) {
        int number = FUN_00467620(file);
        if (number != -1 && number < 100000) {
            Type_006fe590 copy;
            copy.init();
            FUN_00467760(&copy, number + 100000);
            FUN_006f6150(copy.field_0->field_c);
            copy.release();
        }
    }
    return gone;
}

extern "C" int __stdcall FUN_004672a0(const char *file)
{
    return remove_saved(file);
}

extern "C" Type_006fe590 DAT_00767958;  // the extension, with its dot
extern "C" void FUN_004679b0();         // and its destructor (src/setup.cpp)
extern "C" BYTE DAT_0076795c;           // bit 0: DAT_00767958 is made

// Set to share another's buffer, the count read again once it's
// stored, which volatile is for
template <class Text>
static __forceinline void share(Text &string, const Text *other)
{
    typename Text::Buffer *old = string.field_0;
    if (old) {
        old->field_0--;
        if (!*(volatile unsigned *)&old->field_0)
            FUN_0071e2bc(old);
    }
    string.copy(other);
}

// The extension, once: a string resource's, cut at its last dot
static __forceinline void read_extension(Type_006fe590 &string, char *text)
{
    if (string.field_0->field_8 == 0) {
        unsigned length = LoadStringA(DAT_00a6a104, 0x1b02, text, 255);
        assign(string, text, length);
        int dot = string.FUN_006ff580('.', -1);
        if (dot != -1) {
            Type_006fe590 extension;
            share(string, string.FUN_006ff390(&extension, dot));
            extension.release();
        }
    }
}

// A saved game's path by its number (999999: the last one played)
extern "C" void __stdcall FUN_00467760(Type_006fe590 *out, int number)
{
    char text[256];
    Type_006fe590 directory;
    directory.init();
    if (!(DAT_0076795c & 1)) {
        DAT_0076795c |= 1;
        DAT_00767958.init();
        atexit(FUN_004679b0);
    }
    read_extension(DAT_00767958, text);
    in_players(directory);
    FUN_00408c50(out, DAT_00745528, directory.field_0->field_c, number,
                 DAT_00767958.field_0->field_c);
    directory.release();
}

// --- the game's own saves ---------------------------------------------------

extern "C" LSType_00715ff0 DAT_007679c8;      // the autosave's title,
extern "C" LSType_00715ff0 DAT_007679cc;      // its first part, and the message shown
extern "C" LSType_00715ff0 DAT_007679d0;
extern "C" BYTE DAT_007679d4;               // bits 0 to 2: each is made, from the last
extern "C" void FUN_00464d10();
extern "C" void FUN_00464d40();
extern "C" void FUN_00464d70();
extern "C" const char DAT_007454ec[];       // the message's key
extern "C" const char DAT_007454d4[];       // the first part's key
extern "C" const WCHAR DAT_007454d0[];       // between the two

extern "C" int __stdcall FUN_006595b0(const WCHAR *text);    // a message shown

// A function's static string made the first time
static __forceinline void make_once(Type_006fe590 &string, BYTE &made, BYTE bit,
                                    void (__cdecl *destroyed)())
{
    if (!(made & bit)) {
        made |= bit;
        string.init();
        atexit(destroyed);
    }
}
static __forceinline void make_once(LSType_00715ff0 &string, BYTE &made, BYTE bit,
                                    void (__cdecl *destroyed)())
{
    if (!(made & bit)) {
        made |= bit;
        string.init();
        atexit(destroyed);
    }
}

// The game saved by itself, number 99999; not in the states 2 and 3
extern "C" int FUN_00464b20()
{
    Type_006fe590 file;
    file.init();
    make_once(DAT_007679d0, DAT_007679d4, 1, FUN_00464d70);
    make_once(DAT_007679cc, DAT_007679d4, 2, FUN_00464d40);
    make_once(DAT_007679c8, DAT_007679d4, 4, FUN_00464d10);
    if (DAT_00745420 == 2 || DAT_00745420 == 3) {
        file.release();
        return 0;
    }
    if (DAT_007679d0.field_0->field_8 == 0) {
        look_up_text(&DAT_007679d0, DAT_007454ec);
        look_up_text(&DAT_007679cc, DAT_007454d4);
    }
    FUN_004674a0(&DAT_007679c8);
    LSType_00715ff0 joined;
    LSType_00715ff0 named;
    share(DAT_007679c8,
          LS_00716de0(&joined, LS_00716ea0(&named, &DAT_007679cc, DAT_007454d0), &DAT_007679c8));
    drop(joined);
    named.release();
    FUN_00467760(&file, 99999);
    FUN_006595b0(DAT_007679d0.field_0->field_c);
    int saved = FUN_004655d0(file.field_0->field_c, DAT_007679c8.field_0->field_c, 1);
    file.release();
    return saved;
}

extern "C" Type_006fe590 DAT_007679a8;      // the extension again
extern "C" BYTE DAT_007679ac;
extern "C" void FUN_00465d00();
extern "C" const char DAT_00745508[];       // the title's first part's key

// The game saved as a mission ends, by the mission's number and 40000
extern "C" int __stdcall FUN_00465980(int mission)
{
    char text[256];
    int time;
    make_once(DAT_007679a8, DAT_007679ac, 1, FUN_00465d00);
    Type_006fe590 file;
    file.init();
    Type_006fe590 directory;
    directory.init();
    LSType_00715ff0 title;
    title.init();
    LSType_00715ff0 level;
    level.init();
    read_extension(DAT_007679a8, text);
    in_players(directory);
    FUN_00408c50(&file, DAT_00745528, directory.field_0->field_c, mission + 40000,
                 DAT_007679a8.field_0->field_c);
    FUN_00467360(&level, &time);
    look_up_text(&title, DAT_00745508);
    title.append(level.field_0->field_c);
    int saved = FUN_004655d0(file.field_0->field_c, title.field_0->field_c, 1);
    drop(level);
    drop(title);
    drop(directory);
    file.release();
    return saved;
}

extern "C" Type_006fe590 DAT_00767950;      // the extension once more
extern "C" BYTE DAT_00767954;
extern "C" void FUN_00468030();
extern "C" const char DAT_0074559c[];       // a number's format
extern "C" const char DAT_0074557c[];       // the title's first part's key

// A quick save's path, by its slot
static __forceinline void slot_path(Type_006fe590 *file, const Type_006fe590 *directory, int slot)
{
    FUN_00408c50(file, DAT_0074559c, slot + 20000);
    Type_006fe590 joined;
    Type_006fe590 named;
    file->ref(FUN_006ff5c0(&joined, FUN_006ff5c0(&named, directory, file), &DAT_00767950));
    drop(joined);
    drop(named);
}

// The game saved quickly, in the first of four slots that's free; the slot
// after it is emptied then, so that the oldest goes next
extern "C" int FUN_004679e0()
{
    char text[256];
    int taken[4];
    make_once(DAT_00767950, DAT_00767954, 1, FUN_00468030);
    Type_006fe590 directory;
    directory.init();
    Type_006fe590 file;
    file.init();
    LSType_00715ff0 title;
    title.init();
    read_extension(DAT_00767950, text);
    in_players(directory);
    int i;
    for (i = 0; i < 4; i++) {
        slot_path(&file, &directory, i);
        if (DAT_00759f58.FUN_006f77c0(file.field_0->field_c))
            taken[i] = 1;
        else
            taken[i] = 0;
    }
    int slot = 0;
    for (i = 0; i < 4; i++) {
        if (!taken[i]) {
            slot = i;
            int next = -1;
            if (i < 3) {
                if (taken[i + 1])
                    next = i + 1;
            } else if (taken[0])
                next = 0;
            if (next != -1) {
                slot_path(&file, &directory, next);
                remove_saved(file.field_0->field_c);
            }
            break;
        }
    }
    slot_path(&file, &directory, slot);
    LSType_00715ff0 now;
    now.init();
    FUN_004674a0(&now);
    look_up_text(&title, DAT_0074557c);
    title.append(now.field_0->field_c);
    now.release();
    int saved = FUN_004655d0(file.field_0->field_c, title.field_0->field_c, 1);
    drop(title);
    drop(file);
    directory.release();
    return saved;
}
