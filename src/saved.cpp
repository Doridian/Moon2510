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
#include "gamestate.h"

extern "C" HINSTANCE g_instance;        // the game's module
extern "C" const char g_empty_text[];   // ""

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
static __forceinline IndexedFile *open(const char *file, unsigned mode)
{
    IndexedFile *stream = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    return stream ? stream->FUN_006f5730(file, mode) : 0;
}

// A text written, its length and its characters, as src/serial.h's writes
static __forceinline void write_string(Stream *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_word(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_word(stream, (int)0);
}
static __forceinline void write_string(Stream *stream, const WCHAR *text)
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
extern "C" ByteText *__stdcall FUN_006f5e50(ByteText *out, const char *directory,
                                            const char *name, va_list arguments);

// A string resource, inline
static __forceinline void load(ByteText *out, unsigned id, char *text)
{
    unsigned length = LoadStringA(g_instance, id, text, 255);
    out->make_buffer(length);
    ByteText::Buffer *buffer = out->buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

// A name in one of the game's directories, formatted: the resource with the
// low byte cleared is the directory, and the name the format's, or the id's
// own resource without one
static __forceinline void in_directory(ByteText *out, unsigned id, const char *format,
                                       va_list arguments)
{
    char directory_text[256];
    char name_text[256];
    ByteText directory;
    ByteText name;
    load(&directory, id & 0xffffff00, directory_text);
    if (format && *format) {
        FUN_006f5e50(out, directory.buffer->text, format, arguments);
        drop(directory);
    } else {
        load(&name, id, name_text);
        FUN_006f5e50(out, directory.buffer->text, name.buffer->text, arguments);
        drop(name);
        drop(directory);
    }
}

// The same as it's returned by value (src/names.h)
extern "C" ByteText *__cdecl resource_name(ByteText *out, unsigned id,
                                           const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    char text[256];
    ByteText directory;
    ByteText name;
    const char *form = format;
    load(&directory, id & 0xffffff00, text);
    if (form && *form) {
        FUN_006f5e50(out, directory.buffer->text, form, ARGUMENTS_AFTER(format));
        directory.release();
        return out;
    }
    load(&name, id, text);
    FUN_006f5e50(out, directory.buffer->text, name.buffer->text, ARGUMENTS_AFTER(format));
    drop(name);
    directory.release();
    return out;
}

// The id the index has for such a name, or the null one. The entry's
// reference is given up while its id is still pointed at
extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    ByteText name;
    in_directory(&name, id, format, ARGUMENTS_AFTER(format));
    const GUID *found;
    IndexRecord entry;
    const char *text = name.buffer->text;
    entry.construct();
    if (!g_index.find_file(text, &entry)) {
        if (entry.archive_id)
            entry.archive_id->release_reference();
        entry.entry_name.release();
        found = &DAT_00730960;
    } else {
        if (entry.archive_id)
            found = &entry.archive_id->field_8;
        else
            found = &DAT_00730960;
        ArchiveId *held = entry.archive_id;
        if (held && --held->references == 0 && held)
            held->deleting_destructor(1);
        entry.entry_name.release();
    }
    name.release();
    return found;
}

// What the index has for such a name (0x6f77c0), 0 when there's none
extern "C" __int64 __cdecl FUN_00466910(unsigned id, const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    ByteText name;
    in_directory(&name, id, format, ARGUMENTS_AFTER(format));
    __int64 found = g_index.stamp_of(name.buffer->text);
    name.release();
    return found;
}

// Whether the index has a value for a file
static __forceinline bool is_in_index(const char *name)
{
    return g_index.stamp_of(name) != 0;
}

// The terrain the game was saved with loaded, and its numbers read; 0
// without the terrain
extern "C" int __stdcall FUN_00465d30(Stream *stream)
{
    int value;
    ByteText name;
    name.init();
    read_string(stream, &name);
    if (!LoadTerrainDat(FUN_00465e80(0x1104, g_empty_text, name.buffer->text))) {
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
extern "C" int __stdcall FUN_00466090(Stream *stream)
{
    ByteText name;
    g_index.name_of_id(&name, &DAT_0091c8a8);
    bare(&name);
    write_string(stream, name.buffer->text);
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
// g_parameters's list; whether it has a value
extern "C" bool __stdcall FUN_004b9f90(const ByteText *name, GUID *id, int *value);

// The header written: the version, the title, the time it was saved, its
// level's name and time, the parameter files' names, ids and values, the
// terrain's id, how many players there are, and the levels' names, ids and
// edges
extern "C" void __stdcall FUN_00466e10(Stream *stream, const WCHAR *text)
{
    SYSTEMTIME now;
    int time;
    WideText name;
    name.init();
    ByteText file;
    file.init();
    WideText title;
    title.make(text);
    write_word(stream, (DWORD)SAVED_VERSION);
    write_string(stream, title.buffer->text);
    GetLocalTime(&now);
    stream->write(&now, sizeof now);
    FUN_00467360(&name, &time);
    write_string(stream, name.buffer->text);
    write_word(stream, time);
    int count = g_parameters.field_2c.count;
    write_word(stream, count);
    int i;
    for (i = 0; i < count; i++) {
        GUID id;
        int value;
        write_string(stream, g_parameters.field_2c.elements[i].buffer->text);
        FUN_004b9f90(&g_parameters.field_2c.elements[i], &id, &value);
        stream->write(&id, sizeof id);
        write_word(stream, value);
    }
    Stream *volatile result = stream->write(&DAT_0091c8a8, sizeof(GUID));
    int players = 0;
    for (i = 0; i < 16; i++)
        if (g_players[i])
            players++;
    write_word(stream, players);
    int levels = 0;
    for (i = 0; i < 4; i++)
        if (g_levels[i])
            levels++;
    write_word(stream, levels);
    for (i = 0; i < 4; i++) {
        if (g_levels[i]) {
            ByteText path;
            g_index.name_of_id(&path, &g_levels[i]->header.field_4);
            file.ref(&path);
            drop(path);
            bare(&file);
            write_string(stream, file.buffer->text);
            stream->write(&g_levels[i]->header.field_4, sizeof(GUID));
            if (!((SavedRect *)&g_levels[i]->edges)->write(stream))
                stream->status = STATUS_MISUSE;
        }
    }
    drop(title);
    file.release();
    name.release();
}

// The arrays the header is read into; their destructors are in src/setup.cpp
extern "C" Class_007309b0 DAT_007679b0;     // the game's
extern "C" Class_007309b0 DAT_00767960;     // the load dialog's
extern "C" IdArray DAT_00767978;
extern "C" Class_007309e0 DAT_00767990;
extern "C" BYTE DAT_007679c4;               // bit 0: each is made
extern "C" BYTE DAT_00767974;
extern "C" BYTE DAT_007679a4;               // bit 0: DAT_00767990, bit 1: DAT_00767978
extern "C" void FUN_00465550();
extern "C" void FUN_00466cf0();
extern "C" void FUN_00466ae0();
extern "C" void FUN_00466b20();

// What read_save_header finds
enum {
    SAVED_GOOD = 0,
    SAVED_OTHER_LEVEL = 1,              // a level's file isn't the one it was saved with
    SAVED_OTHER_VERSION = 2,            // another version's, or not one at all
    SAVED_NO_LEVEL = 3                  // a level's file is missing
};

// The header read: the title, the first level's name that's missing or another one, the
// terrain's id, how many levels, their edges, and how many players
extern "C" BYTE __stdcall read_save_header(Stream *stream, WideText *title,
                                           ByteText *missing, GUID *id, int *levels,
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
    ByteText parameters;
    parameters.init();
    count = 0;
    WideText played;
    played.init();
    ByteText name;
    name.init();
    *id = g_no_guid;
    *levels = 0;
    empty_array(*edges);
    *players = 0;
    stream->read(&version, sizeof version);
    read_wide_string(stream, title);
    if (major(version) < major(SAVED_VERSION) || major(version) > major(SAVED_VERSION)
        || (major(version) == major(SAVED_VERSION) && minor(version) > minor(SAVED_VERSION))) {
        drop(name);
        drop(played);
        parameters.release();
        return SAVED_OTHER_VERSION;
    }
    if (major(version) == major(SAVED_VERSION) && minor(version) <= minor(SAVED_VERSION)) {
        int i;
        stream->read(&saved, sizeof saved);
        read_wide_string(stream, &played);
        stream->read(&time, sizeof time);
        stream->read(&count, sizeof count);
        for (i = 0; i < count; i++) {
            read_string(stream, &parameters);
            stream->read(&file, sizeof file);
            stream->read(&value, sizeof value);
        }
        int found = 0;
        make_once(DAT_00767990, DAT_007679a4, 1, FUN_00466b20);
        make_once(DAT_00767978, DAT_007679a4, 2, FUN_00466ae0);
        empty_array(DAT_00767990);
        empty_array(DAT_00767978);
        stream->read(id, sizeof *id);
        stream->read(players, sizeof *players);
        stream->read(&found, sizeof found);
        *levels = found;
        for (i = 0; i < found; i++) {
            read_string(stream, &name);
            stream->read(&level, sizeof level);
            if (!edge.read(stream))
                stream->status = STATUS_MISUSE;
            int at = DAT_00767990.count;
            DAT_00767990.set_size(at + 1, -1, 1);
            DAT_00767990.elements[at].ref(&name);
            at = DAT_00767978.count;
            DAT_00767978.FUN_004741c0(at + 1, -1, 1);
            DAT_00767978.elements[at] = level;
            at = edges->count;
            edges->FUN_0046afc0(at + 1, -1, 1);
            edges->elements[at] = edge;
        }
        for (i = 0; i < found; i++) {
            if (!FUN_00466910(0x1301, g_empty_text, DAT_00767990.elements[i].buffer->text)) {
                missing->ref(&DAT_00767990.elements[i]);
                empty_array(DAT_00767990);
                empty_array(DAT_00767978);
                drop(name);
                drop(played);
                parameters.release();
                return SAVED_NO_LEVEL;
            }
        }
        for (i = 0; i < found; i++) {
            const GUID *want = &DAT_00767978.elements[i];
            if (memcmp(FUN_00465e80(0x1301, g_empty_text,
                                    DAT_00767990.elements[i].buffer->text),
                       want, sizeof *want)) {
                missing->ref(&DAT_00767990.elements[i]);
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

// Whether a file can be loaded: what read_save_header finds; the file's own name
// where it can't be opened
extern "C" BYTE __stdcall FUN_00466bc0(const char *file, ByteText *missing)
{
    ObjectStream stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    if (!stream.good()) {
        missing->assign(file);
        stream.FUN_006eeed0();
        return SAVED_NO_LEVEL;
    }
    make_once(DAT_00767960, DAT_00767974, 1, FUN_00466cf0);
    WideText title;
    title.init();
    empty_array(DAT_00767960);
    GUID id;
    int levels;
    int players;
    BYTE found = read_save_header(&stream, &title, missing, &id, &levels, &DAT_00767960, &players);
    drop(title);
    stream.FUN_006eeed0();
    return found;
}

// When a game was saved; 0 if its file can't be opened
extern "C" int __stdcall FUN_00466d30(const char *file, SYSTEMTIME *saved)
{
    int version;
    ObjectStream stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    WideText title;
    title.init();
    if (!stream.good()) {
        drop(title);
        stream.FUN_006eeed0();
        return 0;
    }
    read_field(&stream, &version);
    read_wide_string(&stream, &title);
    stream.read(saved, sizeof *saved);
    drop(title);
    stream.FUN_006eeed0();
    return 1;
}

// Its title too
extern "C" int __stdcall LS_004685c0(const char *file, SYSTEMTIME *saved, WideText *title)
{
    int version;
    ObjectStream stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    if (!stream.good()) {
        stream.FUN_006eeed0();
        return 0;
    }
    read_field(&stream, &version);
    read_wide_string(&stream, title);
    stream.read(saved, sizeof *saved);
    stream.FUN_006eeed0();
    return 1;
}

// --- the game ---------------------------------------------------------------

extern "C" int DAT_00767a2c;
extern "C" int DAT_00767b28;
extern "C" int DAT_00767b34;

extern "C" void FUN_005fcbc0();
extern "C" void FUN_004a7da0();
extern "C" int __stdcall FUN_005712c0(Stream *stream);          // the scripts written, and
extern "C" int __stdcall FUN_005695a0(Stream *stream);          // others of the game's
extern "C" int __stdcall FUN_0064e960(Stream *stream);

// A file copied, and its name put into the index
extern "C" int __stdcall FUN_006f6230(const char *to, const char *from);

// A path as text, made where it's handed over (FUN_00467620 lets it go)
struct Path : public ByteText {
    __forceinline Path(const char *text) { make(text); }
    __forceinline Path(const Path &other) { copy(&other); }
};

// A saved game's number from its path, or -1
extern "C" int __stdcall FUN_00467620(Path path);

// A level, a player or the game as the counted object it is
template <class T>
static __forceinline CountedObject *counted(T *object)
{
    return (CountedObject *)object;
}

extern "C" int __stdcall FUN_004655d0(const char *file, const WCHAR *title, int a)
{
    if (!title || !file)
        return 0;
    FUN_005fcbc0();
    FUN_004a7da0();
    ObjectStream stream;
    stream.FUN_006eee00(open(file, MODE_WRITE | 0x6000));
    if (!stream.good()) {
        stream.FUN_006eeed0();
        return 0;
    }
    GUID id;
    DAT_00767a4c = SAVED_VERSION;
    if (CoCreateGuid(&id))
        stream.status = STATUS_FAILED;
    else
        stream.FUN_006f5d30(&id, 0, SAVED_VERSION, 1);
    DAT_00767b28 = 0;
    DAT_00767a2c = 0;
    FUN_00466e10(&stream, title);
    write_word(&stream, g_game_state);
    FUN_00466090(&stream);
    FUN_005712c0(&stream);
    for (Level **level = g_levels; level < g_levels + 4; level++)
        stream.write_object(counted(*level));
    stream.write_object(counted(g_current_level));
    for (Player **player = g_players; player < g_players + 16; player++)
        stream.write_object(counted(*player));
    write_word(&stream, g_world_tick);
    if (!DAT_00767a58.write(&stream))
        stream.status = STATUS_MISUSE;
    write_word(&stream, DAT_00767b34);
    stream.write_object(counted(g_interface));
    FUN_005695a0(&stream);
    FUN_0064e960(&stream);
    stream.FUN_006eef90();
    if (a) {
        int number = FUN_00467620(file);
        if (number != -1) {
            ByteText kept;
            kept.init();
            ByteText last;
            last.init();
            FUN_00467760(&last, 999999);
            if (is_in_index(last.buffer->text)) {
                FUN_00467760(&kept, number + 100000);
                FUN_006f6230(kept.buffer->text, last.buffer->text);
            }
            drop(last);
            kept.release();
        }
    }
    stream.FUN_006eeed0();
    return 1;
}

// --- loading ----------------------------------------------------------------

extern "C" void __stdcall draw_screen(int a);

extern "C" int __stdcall FUN_00571140(Stream *stream);          // what FUN_004655d0's
extern "C" int __stdcall FUN_00569510(Stream *stream);          // three write, read
extern "C" int __stdcall FUN_0064e860(Stream *stream);
extern "C" int __stdcall FUN_0056b430(int a, int b, int c, int d, int e, int f);
extern "C" int __stdcall bring_view_to(Level *level, View *view, int a);

// The value the index has for a file, or 0
static __forceinline int value_of(const char *file)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(file, &entry)) {
        entry.destruct();
        return 0;
    }
    int value = entry.field_10;
    entry.destruct();
    return value;
}

static __forceinline void step_progress()
{
    Dialog *window = DAT_00767a28;
    if (window) {
        float before = DAT_007679f0;
        DAT_007679f0 = DAT_007679f4[0] + DAT_007679f0;
        int now = (int)DAT_007679f0;
        if (now != (int)before) {
            if (now > 100)
                now = 100;
            ((ProgressBar *)window->control(0x56c))->set_value(now);
            draw_screen(0);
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
extern "C" void __stdcall share_progress(const GUID *terrain, int levels,
                                         const Class_007309b0 *edges, int players)
{
    float weights[PROGRESS_PARTS] = {
        1.0f, 1.5f, 0.7f, 1.0f, 1.8f, 0.4f, 1.0f, 0.8f, 1.0f, 0.7f, 0.5f, 0.9f
    };
    int cells = 0;
    for (int i = 0; i < edges->count; i++)
        cells += cells_wide(edges->elements[i]) * cells_high(edges->elements[i]);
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
    if (g_game_state == GAME_NONE) {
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
    if (g_game_state != GAME_NONE)
        DAT_007679f4[0] = shares[0];
    if (memcmp(&DAT_0091c8a8, terrain, sizeof *terrain))
        DAT_007679f4[1] = shares[1];
    DAT_007679f0 = 0;
    // (Lost Souls multiplies by the reciprocals, all but the players')
    KeptFloat a_level = 1.0f / levels;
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
    KeptFloat a_level = 1.0f / count;
    DAT_007679f4[2] = shares[2] * a_level;
    DAT_007679f4[3] = shares[3] * a_level;
    DAT_007679f4[4] = shares[4] * a_level;
    DAT_007679f4[7] = a_level * shares[7];
    KeptFloat a_half = 1.0f / (there * 2);
    DAT_007679f4[8] = shares[8] * a_half;
    DAT_007679f4[9] = a_half * shares[9];
    KeptFloat a_whole = 1.0f / there;
    DAT_007679f4[10] = shares[10] * a_whole;
    DAT_007679f4[11] = a_whole * shares[11];
}

// The progress window's title, unless it keeps its own, and a hundredth more
static __forceinline void title_progress(const WCHAR *title)
{
    Dialog *window = DAT_00767a28;
    if (window && !DAT_00767b38) {
        window->FUN_0062af90(0x56b, title);
        window = DAT_00767a28;
    }
    ((ProgressBar *)window->control(0x56c))->set_value((int)(DAT_007679f0 += 1.0f));
    draw_screen(0);
}

extern "C" void __stdcall FUN_00469bf0(const WCHAR *title)
{
    title_progress(title);
}

extern "C" const WCHAR g_empty_wide_text[];     // ""

extern "C" int __stdcall FUN_00464da0(const char *file, int a)
{
    make_once(DAT_007679b0, DAT_007679c4, 1, FUN_00465550);
    ByteText missing;
    missing.init();
    WideText title;
    title.init();
    empty_array(DAT_007679b0);
    ObjectStream stream;
    stream.FUN_006eee00(open(file, MODE_READ | 0x6000));
    DAT_00767a4c = value_of(file);
    show_progress(g_empty_wide_text, 0);
    if (stream.good()) {
        DAT_00767b28 = 0;
        DAT_00767a2c = 0;
        GUID terrain;
        int levels;
        int players;
        BYTE found = read_save_header(&stream, &title, &missing, &terrain, &levels, &DAT_007679b0,
                                    &players);
        if (found == SAVED_GOOD || found == SAVED_OTHER_LEVEL) {
            title_progress(title.buffer->text);
            share_progress(&terrain, levels, &DAT_007679b0, players);
            int state;
            read_field(&stream, &state);
            if (g_game_state != GAME_NONE) {
                destroy_all(CALLS_DESTROY);
                g_world_tick = 0;
                FUN_00658e90(4, 0);
                DAT_009dcd60 = 0;
                FUN_00697de0(4);
                FUN_0040af20(0);
                FUN_0040b2c0(DAT_00740f18, 5);
                g_game_state = GAME_NONE;
            }
            step_progress();
            if (FUN_00465d30(&stream)) {
                FUN_00571140(&stream);
                Level **level;
                Player **player;
                for (level = g_levels; level < g_levels + 4; level++)
                    stream.read_object((CountedObject **)level);
                stream.read_object((CountedObject **)&g_current_level);
                for (player = g_players; player < g_players + 16; player++)
                    stream.read_object((CountedObject **)player);
                read_field(&stream, &g_world_tick);
                if (!DAT_00767a58.read(&stream))
                    stream.status = STATUS_MISUSE;
                read_field(&stream, &DAT_00767b34);
                stream.read_object((CountedObject **)&g_interface);
                FUN_00569510(&stream);
                Level *current = g_current_level;
                for (level = g_levels; level < g_levels + 4; level++) {
                    if (*level) {
                        FUN_006589d0(*level);
                        if (!g_map_level)
                            FUN_00569ad0(*level);
                        g_current_level = *level;
                        g_current_level->FUN_0055e7b0();
                    }
                }
                g_current_level = current;
                for (player = g_players; player < g_players + 16; player++)
                    if (*player)
                        (*player)->FUN_0046ce30();
                if (g_interface)
                    g_interface->FUN_0047cfa0();
                for (int i = 0; i < 16; i++)
                    if (g_players[i])
                        set_race_banner(g_players[i]);
                hide_progress_called();
                FUN_00658e90(state, 1);
                DAT_009dcd60 = state < 4;
                FUN_00697de0(state);
                FUN_0040b2c0(DAT_00740f18, state == 2 ? 1 : 5);
                FUN_0040af20(1);
                g_game_state = state;
                FUN_0064e860(&stream);
                stream.FUN_006eef90();
                FUN_0056b430(-1, -1, -1, -1, -1, 1);
                if (g_interface)
                    g_interface->FUN_0047d370();
                set_tick_rate(g_ticks_a_second);
                if (a) {
                    int number = FUN_00467620(file);
                    if (number != -1) {
                        ByteText kept;
                        kept.init();
                        ByteText last;
                        last.init();
                        FUN_00467760(&kept, number + 100000);
                        if (is_in_index(kept.buffer->text)) {
                            FUN_00467760(&last, 999999);
                            FUN_006f6230(last.buffer->text, kept.buffer->text);
                        }
                        drop(last);
                        kept.release();
                    }
                }
                if (g_view_index >= 0 && g_view_index <= 2 && g_views[g_view_index])
                    bring_view_to(current, g_views[g_view_index], 0);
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
extern "C" void __cdecl FUN_00407fa0(WideText *out, const char *key, ...);

// A file deleted, and its name taken out of the index: 1 if there was one
extern "C" int __stdcall FUN_006f6150(const char *name);

extern "C" const char DAT_00740cb0[];   // "%d"
extern "C" const char DAT_00745528[];   // a saved game's path: the directory, its number and the
                                        // extension
extern "C" const WCHAR LSDAT_00763e24[];   // between the level's name and the time
extern "C" const char DAT_00745538[];   // the time's keys: minutes and seconds,
extern "C" const char DAT_00745558[];   // and hours before them

// The player whose part the interface shows
static __forceinline Player *shown()
{
    return g_interface->get_part()->player;
}

// The title for a saved game: the name of the level it's on (the first, or
// the one the shown player has a base's part in), and the ticks in it, -1
// unless it's the first
extern "C" void __stdcall FUN_00467360(WideText *out, int *time)
{
    int level;
    for (level = 0; level < 4; level++)
        if (g_levels[level]) {
            if (level == 0)
                break;
            if (g_interface && shown()->part_in(level)
                && shown()->part_in(level)->is_base == 1)
                break;
        }
    if (level < 4) {
        const char *key = g_levels[level]->field_18.buffer->text;
        if (key)
            look_up_text(out, key);
        else {
            WideText none;
            none.init();
            out->ref(&none);
            none.release();
        }
        if (level == 0)
            *time = g_levels[0]->field_40;
        else
            *time = -1;
        return;
    }
    ByteText none;
    none.init();
    WideText wide;
    none.to_wide(&wide);
    out->ref(&wide);
    drop(wide);
    none.release();
}

// The same with the time after it, in hours, minutes and seconds
extern "C" void __stdcall FUN_004674a0(WideText *out)
{
    int time;
    FUN_00467360(out, &time);
    if (time != -1) {
        WideText text;
        text.init();
        int hours = time / 72000;
        if (hours > 0)
            FUN_00407fa0(&text, DAT_00745558, hours, time / 1200 % 60, time / 20 % 60);
        else
            FUN_00407fa0(&text, DAT_00745538, time / 1200 % 60, time / 20 % 60);
        WideText joined;
        WideText named;
        out->ref(LS_00716de0(&joined, LS_00716ea0(&named, out, LSDAT_00763e24), &text));
        drop(joined);
        named.release();
        text.release();
    }
}

// A saved game's number from its path, or -1
extern "C" int __stdcall FUN_00467620(Path path)
{
    int at = path.find_last('\\', -1);
    if (at != -1) {
        ByteText name;
        path.ref(path.from(&name, at + 1));
        name.release();
    }
    at = path.find_last('.', -1);
    if (at != -1) {
        ByteText name;
        path.ref(path.left(&name, at));
        name.release();
    }
    int number;
    if (sscanf(path.buffer->text, DAT_00740cb0, &number) == 1) {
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
            ByteText copy;
            copy.init();
            FUN_00467760(&copy, number + 100000);
            FUN_006f6150(copy.buffer->text);
            copy.release();
        }
    }
    return gone;
}

extern "C" int __stdcall FUN_004672a0(const char *file)
{
    return remove_saved(file);
}

extern "C" ByteText DAT_00767958;       // the extension, with its dot
extern "C" void FUN_004679b0();         // and its destructor (src/setup.cpp)
extern "C" BYTE DAT_0076795c;           // bit 0: DAT_00767958 is made

// Set to share another's buffer, the count read again once it's
// stored, which volatile is for
template <class Text>
static __forceinline void share(Text &string, const Text *other)
{
    typename Text::Buffer *old = string.buffer;
    if (old) {
        old->references--;
        if (!*(volatile unsigned *)&old->references)
            deallocate(old);
    }
    string.copy(other);
}

// The extension, once: a string resource's, cut at its last dot
static __forceinline void read_extension(ByteText &string, char *text)
{
    if (string.buffer->length == 0) {
        unsigned length = LoadStringA(g_instance, 0x1b02, text, 255);
        assign(string, text, length);
        int dot = string.find_last('.', -1);
        if (dot != -1) {
            ByteText extension;
            share(string, string.from(&extension, dot));
            extension.release();
        }
    }
}

// A saved game's path by its number (999999: the last one played)
extern "C" void __stdcall FUN_00467760(ByteText *out, int number)
{
    char text[256];
    ByteText directory;
    directory.init();
    if (!(DAT_0076795c & 1)) {
        DAT_0076795c |= 1;
        DAT_00767958.init();
        atexit(FUN_004679b0);
    }
    read_extension(DAT_00767958, text);
    in_players(directory);
    format_bytes(out, DAT_00745528, directory.buffer->text, number,
                 DAT_00767958.buffer->text);
    directory.release();
}

// --- the game's own saves ---------------------------------------------------

extern "C" WideText DAT_007679c8;             // the autosave's title,
extern "C" WideText DAT_007679cc;             // its first part, and the message shown
extern "C" WideText DAT_007679d0;
extern "C" BYTE DAT_007679d4;               // bits 0 to 2: each is made, from the last
extern "C" void FUN_00464d10();
extern "C" void FUN_00464d40();
extern "C" void FUN_00464d70();
extern "C" const char DAT_007454ec[];       // the message's key
extern "C" const char DAT_007454d4[];       // the first part's key
extern "C" const WCHAR DAT_007454d0[];       // between the two

extern "C" int __stdcall show_message(const WCHAR *text);    // a message shown

// A function's static string made the first time
static __forceinline void make_once(ByteText &string, BYTE &made, BYTE bit,
                                    void (__cdecl *destroyed)())
{
    if (!(made & bit)) {
        made |= bit;
        string.init();
        atexit(destroyed);
    }
}
static __forceinline void make_once(WideText &string, BYTE &made, BYTE bit,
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
    ByteText file;
    file.init();
    make_once(DAT_007679d0, DAT_007679d4, 1, FUN_00464d70);
    make_once(DAT_007679cc, DAT_007679d4, 2, FUN_00464d40);
    make_once(DAT_007679c8, DAT_007679d4, 4, FUN_00464d10);
    if (g_game_state == 2 || g_game_state == GAME_EDITOR) {
        file.release();
        return 0;
    }
    if (DAT_007679d0.buffer->length == 0) {
        look_up_text(&DAT_007679d0, DAT_007454ec);
        look_up_text(&DAT_007679cc, DAT_007454d4);
    }
    FUN_004674a0(&DAT_007679c8);
    WideText joined;
    WideText named;
    share(DAT_007679c8,
          LS_00716de0(&joined, LS_00716ea0(&named, &DAT_007679cc, DAT_007454d0), &DAT_007679c8));
    drop(joined);
    named.release();
    FUN_00467760(&file, 99999);
    show_message(DAT_007679d0.buffer->text);
    int saved = FUN_004655d0(file.buffer->text, DAT_007679c8.buffer->text, 1);
    file.release();
    return saved;
}

extern "C" ByteText DAT_007679a8;           // the extension again
extern "C" BYTE DAT_007679ac;
extern "C" void FUN_00465d00();
extern "C" const char DAT_00745508[];       // the title's first part's key

// The game saved as a mission ends, by the mission's number and 40000
extern "C" int __stdcall FUN_00465980(int mission)
{
    char text[256];
    int time;
    make_once(DAT_007679a8, DAT_007679ac, 1, FUN_00465d00);
    ByteText file;
    file.init();
    ByteText directory;
    directory.init();
    WideText title;
    title.init();
    WideText level;
    level.init();
    read_extension(DAT_007679a8, text);
    in_players(directory);
    format_bytes(&file, DAT_00745528, directory.buffer->text, mission + 40000,
                 DAT_007679a8.buffer->text);
    FUN_00467360(&level, &time);
    look_up_text(&title, DAT_00745508);
    title.append(level.buffer->text);
    int saved = FUN_004655d0(file.buffer->text, title.buffer->text, 1);
    drop(level);
    drop(title);
    drop(directory);
    file.release();
    return saved;
}

extern "C" ByteText DAT_00767950;           // the extension once more
extern "C" BYTE DAT_00767954;
extern "C" void FUN_00468030();
extern "C" const char DAT_0074559c[];       // a number's format
extern "C" const char DAT_0074557c[];       // the title's first part's key

// A quick save's path, by its slot
static __forceinline void slot_path(ByteText *file, const ByteText *directory, int slot)
{
    format_bytes(file, DAT_0074559c, slot + 20000);
    ByteText joined;
    ByteText named;
    file->ref(join_strings(&joined, join_strings(&named, directory, file), &DAT_00767950));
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
    ByteText directory;
    directory.init();
    ByteText file;
    file.init();
    WideText title;
    title.init();
    read_extension(DAT_00767950, text);
    in_players(directory);
    int i;
    for (i = 0; i < 4; i++) {
        slot_path(&file, &directory, i);
        if (g_index.stamp_of(file.buffer->text))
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
                remove_saved(file.buffer->text);
            }
            break;
        }
    }
    slot_path(&file, &directory, slot);
    WideText now;
    now.init();
    FUN_004674a0(&now);
    look_up_text(&title, DAT_0074557c);
    title.append(now.buffer->text);
    now.release();
    int saved = FUN_004655d0(file.buffer->text, title.buffer->text, 1);
    drop(title);
    drop(file);
    directory.release();
    return saved;
}
