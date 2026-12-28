// The saved games: a game written to a file and read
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
#include "../port/runtime/filefaults.h"
#include "../port/runtime/fixes.h"
#include "../port/runtime/wholesave.h"

extern "C" HINSTANCE g_instance;        // the game's module

// What a saved game is written by: 0x47, 0x53, then the version, 80.0
#define SAVED_VERSION 0x505347
static inline DWORD major(DWORD version)
{
    return LOBYTE(HIWORD(version));
}
static inline DWORD minor(DWORD version)
{
    return version & 0xff000000;
}

// --- the streams ------------------------------------------------------------

// A file opened through the index for one, or 0 without the memory
static inline IndexedFile *open(const char *file, unsigned mode)
{
    IndexedFile *stream = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    return stream ? stream->construct_opened(file, mode) : 0;
}

// A text written, its length and its characters, as src/serial.h's writes
static inline void write_string(Stream *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_word(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_word(stream, (int)0);
}
static inline void write_string(Stream *stream, const WCHAR *text)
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

extern "C" const GUID g_terrain_file_id;  // the id the terrain's file has in the index

extern "C" int LoadTerrainDat(const GUID *id);

// A name formatted (src/index.cpp)
extern "C" ByteText *join_path(ByteText *out, const char *directory,
                               const char *name, va_list arguments);

// A string resource, inline
static inline void load(ByteText *out, unsigned id, char *text)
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
static inline void in_directory(ByteText *out, unsigned id, const char *format,
                                va_list arguments)
{
    char directory_text[256];
    char name_text[256];
    ByteText directory;
    ByteText name;
    load(&directory, id & 0xffffff00, directory_text);
    if (format && *format) {
        join_path(out, directory.buffer->text, format, arguments);
        drop(directory);
    } else {
        load(&name, id, name_text);
        join_path(out, directory.buffer->text, name.buffer->text, arguments);
        drop(name);
        drop(directory);
    }
}

// The same as it's returned by value (src/names.h)
extern "C" ByteText *resource_name(ByteText *out, unsigned id,
                                   const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    char text[256];
    ByteText directory;
    ByteText name;
    const char *form = format;
    load(&directory, id & 0xffffff00, text);
    if (form && *form) {
        join_path(out, directory.buffer->text, form, ARGUMENTS_AFTER(format));
        directory.release();
        return out;
    }
    load(&name, id, text);
    join_path(out, directory.buffer->text, name.buffer->text, ARGUMENTS_AFTER(format));
    drop(name);
    directory.release();
    return out;
}

// The id the index has for such a name, or the null one. The entry's
// reference is given up while its id is still pointed at
extern "C" const GUID *file_id_in_directory(unsigned id, const char *format, ...)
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
        found = &g_null_id;
    } else {
        if (entry.archive_id)
            found = &entry.archive_id->id;
        else
            found = &g_null_id;
        ArchiveId *held = entry.archive_id;
        if (held && --held->references == 0 && held)
            held->deleting_destructor(1);
        entry.entry_name.release();
    }
    name.release();
    return found;
}

// What the index has for such a name (NameIndex::stamp_of), 0 when there's none
extern "C" __int64 find_file_stamp(unsigned id, const char *format, ...)
{
    TAKE_ARGUMENTS(format)
    ByteText name;
    in_directory(&name, id, format, ARGUMENTS_AFTER(format));
    __int64 found = g_index.stamp_of(name.buffer->text);
    name.release();
    return found;
}

// Whether the index has a value for a file
static inline bool is_in_index(const char *name)
{
    return g_index.stamp_of(name) != 0;
}

// The terrain the game was saved with loaded, and its numbers read; 0
// without the terrain
extern "C" int read_terrain_and_rates(Stream *stream)
{
    int value;
    ByteText name;
    name.init();
    read_string(stream, &name);
    if (!LoadTerrainDat(file_id_in_directory(0x1104, g_empty_text, name.buffer->text))) {
        name.release();
        return 0;
    }
    read_field(stream, &value);
    g_resource_load = value;
    read_field(stream, &value);
    g_money_per_load = value;
    read_field(stream, &value);
    int divisor = value;
    if (divisor == 0)
        divisor = 1;
    g_artefact_respawn_divide = divisor;
    read_field(stream, &value);
    g_research_divisor = value;
    if (value <= 0)
        g_research_divisor = 1;
    read_field(stream, &value);
    g_research_cost_divisor = value > 0 ? value : 1;
    name.release();
    return 1;
}

// Both written
extern "C" int write_terrain_and_rates(Stream *stream)
{
    ByteText name;
    g_index.name_of_id(&name, &g_terrain_file_id);
    bare(&name);
    write_string(stream, name.buffer->text);
    write_word(stream, g_resource_load);
    write_word(stream, g_money_per_load);
    write_word(stream, g_artefact_respawn_divide);
    write_word(stream, g_research_divisor);
    write_word(stream, g_research_cost_divisor);
    name.release();
    return 1;
}

// --- the header -------------------------------------------------------------

// A parameter file's id and value in the index, by its name in
// g_parameters's list; whether it has a value
extern "C" bool find_parameter_file(const ByteText *name, GUID *id, int *value);

// The header written: the version, the title, the time it was saved, its
// level's name and time, the parameter files' names, ids and values, the
// terrain's id, how many players there are, and the levels' names, ids and
// edges
extern "C" void write_save_header(Stream *stream, const WCHAR *text)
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
    make_saved_game_title(&name, &time);
    write_string(stream, name.buffer->text);
    write_word(stream, time);
    int count = g_parameters.loaded_files.count;
    write_word(stream, count);
    int i;
    for (i = 0; i < count; i++) {
        GUID id;
        int value;
        write_string(stream, g_parameters.loaded_files.elements[i].buffer->text);
        find_parameter_file(&g_parameters.loaded_files.elements[i], &id, &value);
        stream->write(&id, sizeof id);
        write_word(stream, value);
    }
    Stream *volatile result = stream->write(&g_terrain_file_id, sizeof(GUID));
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
            g_index.name_of_id(&path, &g_levels[i]->header.land_id);
            file.ref(&path);
            drop(path);
            bare(&file);
            write_string(stream, file.buffer->text);
            stream->write(&g_levels[i]->header.land_id, sizeof(GUID));
            if (!((SavedRect *)&g_levels[i]->edges)->write(stream))
                stream->status = STATUS_MISUSE;
        }
    }
    drop(title);
    file.release();
    name.release();
}

// The arrays the header is read into; their destructors are in src/setup.cpp
extern "C" SavedRectangleArray g_loaded_level_edges;  // the game's
extern "C" SavedRectangleArray g_checked_level_edges;  // the load dialog's
extern "C" IdArray g_saved_level_ids;
extern "C" ByteTextArrayInUse g_saved_level_names;
extern "C" BYTE g_load_game_statics;        // bit 0: each is made
extern "C" BYTE g_check_saved_game_statics;
extern "C" BYTE g_read_save_header_statics;  // bit 0: g_saved_level_names, bit 1: g_saved_level_ids
extern "C" void destruct_loaded_level_edges();
extern "C" void destruct_checked_level_edges();
extern "C" void destruct_saved_level_ids();
extern "C" void destruct_saved_level_names();

// What read_save_header finds
enum {
    SAVED_GOOD = 0,
    SAVED_OTHER_LEVEL = 1,              // a level's file isn't the one it was saved with
    SAVED_OTHER_VERSION = 2,            // another version's, or not one at all
    SAVED_NO_LEVEL = 3                  // a level's file is missing
};

// The header read: the title, the first level's name that's missing or another one, the
// terrain's id, how many levels, their edges, and how many players
extern "C" BYTE read_save_header(Stream *stream, WideText *title,
                                 ByteText *missing, GUID *id, int *levels,
                                 SavedRectangleArray *edges, int *players)
{
    EmptyRect edge;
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
        make_once(g_saved_level_names, g_read_save_header_statics, 1, destruct_saved_level_names);
        make_once(g_saved_level_ids, g_read_save_header_statics, 2, destruct_saved_level_ids);
        empty_array(g_saved_level_names);
        empty_array(g_saved_level_ids);
        stream->read(id, sizeof *id);
        stream->read(players, sizeof *players);
        stream->read(&found, sizeof found);
        *levels = found;
        for (i = 0; i < found; i++) {
            read_string(stream, &name);
            stream->read(&level, sizeof level);
            if (!edge.read(stream))
                stream->status = STATUS_MISUSE;
            int at = g_saved_level_names.count;
            g_saved_level_names.set_size(at + 1, -1, 1);
            g_saved_level_names.elements[at].ref(&name);
            at = g_saved_level_ids.count;
            g_saved_level_ids.set_size(at + 1, -1, 1);
            g_saved_level_ids.elements[at] = level;
            at = edges->count;
            edges->set_size(at + 1, -1, 1);
            edges->elements[at] = edge;
        }
        for (i = 0; i < found; i++) {
            if (!find_file_stamp(0x1301, g_empty_text, g_saved_level_names.elements[i].buffer->text)) {
                missing->ref(&g_saved_level_names.elements[i]);
                empty_array(g_saved_level_names);
                empty_array(g_saved_level_ids);
                drop(name);
                drop(played);
                parameters.release();
                return SAVED_NO_LEVEL;
            }
        }
        for (i = 0; i < found; i++) {
            const GUID *want = &g_saved_level_ids.elements[i];
            if (memcmp(file_id_in_directory(0x1301, g_empty_text,
                                            g_saved_level_names.elements[i].buffer->text),
                       want, sizeof *want)) {
                missing->ref(&g_saved_level_names.elements[i]);
                empty_array(g_saved_level_names);
                empty_array(g_saved_level_ids);
                drop(name);
                drop(played);
                parameters.release();
                return SAVED_OTHER_LEVEL;
            }
        }
        empty_array(g_saved_level_names);
        empty_array(g_saved_level_ids);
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
extern "C" BYTE check_saved_game(const char *file, ByteText *missing)
{
    ObjectStream stream;
    stream.construct_on(open(file, MODE_READ | 0x6000));
    if (!stream.good()) {
        missing->assign(file);
        stream.destruct_called();
        return SAVED_NO_LEVEL;
    }
    make_once(g_checked_level_edges, g_check_saved_game_statics, 1, destruct_checked_level_edges);
    WideText title;
    title.init();
    empty_array(g_checked_level_edges);
    GUID id;
    int levels;
    int players;
    BYTE found = read_save_header(&stream, &title, missing, &id, &levels, &g_checked_level_edges, &players);
    drop(title);
    stream.destruct_called();
    return found;
}

// When a game was saved; 0 if its file can't be opened
extern "C" int read_save_time(const char *file, SYSTEMTIME *saved)
{
    int version;
    ObjectStream stream;
    stream.construct_on(open(file, MODE_READ | 0x6000));
    WideText title;
    title.init();
    if (!stream.good()) {
        drop(title);
        stream.destruct_called();
        return 0;
    }
    read_field(&stream, &version);
    read_wide_string(&stream, &title);
    stream.read(saved, sizeof *saved);
    drop(title);
    stream.destruct_called();
    return 1;
}

// Its title too
extern "C" int read_save_time_and_title(const char *file, SYSTEMTIME *saved, WideText *title)
{
    int version;
    ObjectStream stream;
    stream.construct_on(open(file, MODE_READ | 0x6000));
    if (!stream.good()) {
        stream.destruct_called();
        return 0;
    }
    read_field(&stream, &version);
    read_wide_string(&stream, title);
    stream.read(saved, sizeof *saved);
    stream.destruct_called();
    return 1;
}

// --- the game ---------------------------------------------------------------

extern "C" int g_level_in_file;
extern "C" int g_is_one_level_file;
extern "C" int g_all_due_next_tick;

extern "C" void forget_object_under_mouse();
extern "C" void FUN_00479fc0_twin();
extern "C" int write_campaign(Stream *stream);                  // the scripts written, and
extern "C" int write_map_view(Stream *stream);                  // others of the game's
extern "C" int write_views(Stream *stream);

// A file copied, and its name put into the index
extern "C" int copy_indexed_file(const char *to, const char *from);

// A path as text, made where it's handed over (saved_game_number lets it go)
struct Path : public ByteText {
    inline Path(const char *text) { make(text); }
    inline Path(const Path &other) { copy(&other); }
};

// A saved game's number from its path, or -1
extern "C" int saved_game_number(Path path);

// A level, a player or the game as the counted object it is
template <class T>
static inline CountedObject *counted(T *object)
{
    return (CountedObject *)object;
}

void moon_note_mods(const char *file);  // the player's mods, after the save's end (port/runtime/mods.h)

extern "C" int save_game_called(const char *file, const WCHAR *title, int keeps_copy)
{
    if (!title || !file)
        return 0;
    forget_object_under_mouse();
    FUN_00479fc0_twin();
    ObjectStream stream;
    stream.construct_on(open(file, MODE_WRITE | 0x6000));
    if (!stream.good()) {
        stream.destruct_called();
        return 0;
    }
    GUID id;
    g_loaded_game_version = SAVED_VERSION;
    if (CoCreateGuid(&id))
        stream.status = STATUS_FAILED;
    else
        stream.write_header(&id, 0, SAVED_VERSION, 0);
    // A network game is saved while it's played: packed less, in half the time. But not the header
    // before: the index packs that again, always at the usual level, to know where it ends
    // (NameIndex::add_file)
    if (moon_saves_whole)
        stream.mode = stream.stream->mode = (stream.mode & ~MODE_LEVEL) | 0x1000;
    stream.restart_zlib();
    g_is_one_level_file = 0;
    g_level_in_file = 0;
    write_save_header(&stream, title);
    write_word(&stream, g_game_state);
    write_terrain_and_rates(&stream);
    write_campaign(&stream);
    for (Level **level = g_levels; level < g_levels + 4; level++)
        stream.write_object(counted(*level));
    stream.write_object(counted(g_current_level));
    for (Player **player = g_players; player < g_players + 16; player++)
        stream.write_object(counted(*player));
    write_word(&stream, g_world_tick);
    if (!g_all_level_edges.write(&stream))
        stream.status = STATUS_MISUSE;
    write_word(&stream, g_all_due_next_tick);
    moon_world_written(&stream);
    stream.write_object(counted(g_interface));
    write_map_view(&stream);
    write_views(&stream);
    moon_write_left_out(&stream);
    stream.own_finish();
    if (keeps_copy) {
        int number = saved_game_number(file);
        if (number != -1) {
            ByteText kept;
            kept.init();
            ByteText last;
            last.init();
            saved_game_path(&last, 999999);
            if (is_in_index(last.buffer->text)) {
                saved_game_path(&kept, number + 100000);
                copy_indexed_file(kept.buffer->text, last.buffer->text);
            }
            drop(last);
            kept.release();
        }
    }
    stream.destruct_called();
    moon_note_game(file);
    moon_note_mods(file);
    return 1;
}

// --- loading ----------------------------------------------------------------

extern "C" void draw_screen(int still);

extern "C" int read_campaign(Stream *stream);                   // what save_game_called's
extern "C" int read_map_view(Stream *stream);                   // three write, read
extern "C" int read_views(Stream *stream);

// The value the index has for a file, or 0
static inline int value_of(const char *file)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(file, &entry)) {
        entry.destruct();
        return 0;
    }
    int value = entry.value;
    entry.destruct();
    return value;
}

static inline void step_progress()
{
    Dialog *window = g_progress_window;
    if (window) {
        float before = g_progress_done;
        g_progress_done = g_progress_shares[0] + g_progress_done;
        int now = (int)g_progress_done;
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

static inline int cells_wide(RECT level)
{
    return (level.right - level.left) >> 2;
}
static inline int cells_high(RECT level)
{
    return (level.bottom - level.top) >> 2;
}

// The shares made of the parts' weights, and none for a terrain that's there
// already (FUN_0055efb0 does the same with its own weights)
extern "C" void share_progress(const GUID *terrain, int levels,
                               const SavedRectangleArray *edges, int players)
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
    memset(g_progress_shares, 0, PROGRESS_PARTS * sizeof *g_progress_shares);
    if (g_game_state == GAME_NONE) {
        g_progress_shares[0] = 0;
        counted[0] = 0;
    }
    if (!memcmp(&g_terrain_file_id, terrain, sizeof *terrain)) {
        g_progress_shares[1] = 0;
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
        g_progress_shares[0] = shares[0];
    if (memcmp(&g_terrain_file_id, terrain, sizeof *terrain))
        g_progress_shares[1] = shares[1];
    g_progress_done = 0;
    // (the original multiplies by the reciprocals, all but the players')
    KeptFloat a_level = 1.0f / levels;
    g_progress_shares[2] = shares[2] * a_level;
    g_progress_shares[3] = shares[3] * a_level;
    float a_cell = 1.0f / cells;
    g_progress_shares[4] = shares[4] * a_cell;
    g_progress_shares[5] = shares[5] / players;
    g_progress_shares[6] = a_cell * shares[6] * 0.5f;
    g_progress_shares[7] = shares[7] * a_level;
    g_progress_shares[8] = shares[8] * a_level * 0.5f;
    g_progress_shares[9] = shares[9] * a_level * 0.5f;
    g_progress_shares[10] = shares[10] * a_level;
    g_progress_shares[11] = a_level * shares[11];
}

// The same for a level from its .lnd: a whole mission's (number 0) goes with
// two tunnels more, unless the scripts said how many levels there will be
// (g_progress_level_count), and none is made again after the first
extern "C" void share_level_progress(const GUID *terrain, const RECT *, int number)
{
    int count = g_progress_level_count;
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
    memset(g_progress_shares, 0, PROGRESS_PARTS * sizeof *g_progress_shares);
    if (!memcmp(&g_terrain_file_id, terrain, sizeof *terrain)) {
        g_progress_shares[1] = 0;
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
    if (memcmp(&g_terrain_file_id, terrain, sizeof *terrain)) {
        there = count_levels();
        g_progress_shares[1] = shares[1];
    }
    g_progress_done = 0;
    g_progress_level_count = 0;
    there += count * 2;
    // (by the reciprocals, as above)
    KeptFloat a_level = 1.0f / count;
    g_progress_shares[2] = shares[2] * a_level;
    g_progress_shares[3] = shares[3] * a_level;
    g_progress_shares[4] = shares[4] * a_level;
    g_progress_shares[7] = a_level * shares[7];
    KeptFloat a_half = 1.0f / (there * 2);
    g_progress_shares[8] = shares[8] * a_half;
    g_progress_shares[9] = a_half * shares[9];
    KeptFloat a_whole = 1.0f / there;
    g_progress_shares[10] = shares[10] * a_whole;
    g_progress_shares[11] = a_whole * shares[11];
}

// The progress window's title, unless it keeps its own, and a hundredth more
static inline void title_progress(const WCHAR *title)
{
    Dialog *window = g_progress_window;
    if (window && !DAT_00788cb0) {
        window->set_text(0x56b, title);
        window = g_progress_window;
    }
    ((ProgressBar *)window->control(0x56c))->set_value((int)(g_progress_done += 1.0f));
    draw_screen(0);
}

extern "C" void set_progress_title(const WCHAR *title)
{
    title_progress(title);
}


static bool is_damaged(const char *file)
{
    IndexedFile packed;
    moon_no_fault();
    packed.construct_opened(file, MODE_READ | 0x6000);
    bool is_whole = moon_unpacks(&packed);
    packed.destruct_called();
    if (!is_whole)
        moon_file_refused(file);
    return !is_whole;
}

extern "C" int load_game_called(const char *file, int takes_copy)
{
    if (is_damaged(file))
        return 0;
    make_once(g_loaded_level_edges, g_load_game_statics, 1, destruct_loaded_level_edges);
    ByteText missing;
    missing.init();
    WideText title;
    title.init();
    empty_array(g_loaded_level_edges);
    ObjectStream stream;
    stream.construct_on(open(file, MODE_READ | 0x6000));
    g_loaded_game_version = value_of(file);
    show_progress(g_empty_wide_text, 0);
    if (stream.good()) {
        g_is_one_level_file = 0;
        g_level_in_file = 0;
        GUID terrain;
        int levels;
        int players;
        BYTE found = read_save_header(&stream, &title, &missing, &terrain, &levels, &g_loaded_level_edges,
                                    &players);
        if (found == SAVED_GOOD || found == SAVED_OTHER_LEVEL) {
            title_progress(title.buffer->text);
            share_progress(&terrain, levels, &g_loaded_level_edges, players);
            int state;
            read_field(&stream, &state);
            if (g_game_state != GAME_NONE) {
                destroy_all(CALLS_DESTROY);
                g_world_tick = 0;
                set_up_views(4, 0);
                g_cameras_move = 0;
                state_changes(4);
                run_tick_thread(0);
                set_frame_rates(g_greatest_frame_rate, 5);
                g_game_state = GAME_NONE;
            }
            moon_own_mends_again();
            step_progress();
            if (read_terrain_and_rates(&stream)) {
                read_campaign(&stream);
                Level **level;
                Player **player;
                for (level = g_levels; level < g_levels + 4; level++)
                    stream.read_object((CountedObject **)level);
                stream.read_object((CountedObject **)&g_current_level);
                for (player = g_players; player < g_players + 16; player++)
                    stream.read_object((CountedObject **)player);
                read_field(&stream, &g_world_tick);
                if (!g_all_level_edges.read(&stream))
                    stream.status = STATUS_MISUSE;
                read_field(&stream, &g_all_due_next_tick);
                stream.read_object((CountedObject **)&g_interface);
                read_map_view(&stream);
                moon_hold_what_was_read(file, &stream);
                Level *current = g_current_level;
                for (level = g_levels; level < g_levels + 4; level++) {
                    if (*level) {
                        make_level_cameras(*level);
                        if (!g_map_level)
                            show_map_level(*level);
                        g_current_level = *level;
                        g_current_level->finish_loading();
                    }
                }
                g_current_level = current;
                for (player = g_players; player < g_players + 16; player++)
                    if (*player)
                        (*player)->put_lists_from_save();
                if (g_interface)
                    g_interface->begin_game();
                for (int i = 0; i < 16; i++)
                    if (g_players[i])
                        set_race_banner(g_players[i]);
                hide_progress_called();
                set_up_views(state, 1);
                g_cameras_move = state < 4;
                state_changes(state);
                set_frame_rates(g_greatest_frame_rate, state == 2 ? 1 : 5);
                run_tick_thread(1);
                g_game_state = state;
                read_views(&stream);
                const int is_whole = moon_read_left_out(file, &stream);
                stream.own_finish();
                redraw_map_area(-1, -1, -1, -1, -1, 1);
                if (g_interface)
                    g_interface->interface_shown();
                set_tick_rate(g_ticks_a_second);
                if (takes_copy) {
                    int number = saved_game_number(file);
                    if (number != -1) {
                        ByteText kept;
                        kept.init();
                        ByteText last;
                        last.init();
                        saved_game_path(&kept, number + 100000);
                        if (is_in_index(kept.buffer->text)) {
                            saved_game_path(&last, 999999);
                            copy_indexed_file(last.buffer->text, kept.buffer->text);
                        }
                        drop(last);
                        kept.release();
                    }
                }
                if (g_view_index >= 0 && g_view_index <= 2 && g_views[g_view_index])
                    bring_view_to(current, g_views[g_view_index], 0);
                stream.destruct_called();
                drop(title);
                missing.release();
                return is_whole;
            }
        }
    }
    hide_progress_called();
    stream.destruct_called();
    drop(title);
    missing.release();
    return 0;
}

// --- the saved games' names -------------------------------------------------

// A string whose format is a key of the language table
extern "C" void format_language_text(WideText *out, const char *key, ...);

extern "C" const char g_number_format[];  // "%d"
extern "C" const char g_saved_game_path_format[];  // a saved game's path: the directory, its number and the
                                        // extension
extern "C" const WCHAR DAT_00763e24[];   // between the level's name and the time
extern "C" const char g_save_load_min_sec_format_key[];  // the time's keys: minutes and seconds,
extern "C" const char g_save_load_hour_min_sec_format_key[];  // and hours before them

// The player whose part the interface shows
static inline Player *shown()
{
    return g_interface->get_part()->player;
}

// The title for a saved game: the name of the level it's on (the first, or
// the one the shown player has a base's part in), and the ticks in it, -1
// unless it's the first
extern "C" void make_saved_game_title(WideText *out, int *time)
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
        const char *key = g_levels[level]->name_key.buffer->text;
        if (key)
            look_up_text(out, key);
        else {
            WideText none;
            none.init();
            out->ref(&none);
            none.release();
        }
        if (level == 0)
            *time = g_levels[0]->mission_ticks;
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
extern "C" void make_timed_game_title(WideText *out)
{
    int time;
    make_saved_game_title(out, &time);
    if (time != -1) {
        WideText text;
        text.init();
        int hours = time / 72000;
        if (hours > 0)
            format_language_text(&text, g_save_load_hour_min_sec_format_key, hours, time / 1200 % 60, time
                                 / 20 % 60);
        else
            format_language_text(&text, g_save_load_min_sec_format_key, time / 1200 % 60, time / 20 % 60);
        WideText joined;
        WideText named;
        out->ref(join_wide_texts(&joined, join_wide_text_and_characters(&named, out, DAT_00763e24), &text));
        drop(joined);
        named.release();
        text.release();
    }
}

// A saved game's number from its path, or -1
extern "C" int saved_game_number(Path path)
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
    if (sscanf(path.buffer->text, g_number_format, &number) == 1) {
        int found = number;
        path.release();
        return found;
    }
    path.release();
    return -1;
}

// A saved game deleted, with the copy of the last one loaded kept for it (its
// number and 100000)
static inline int remove_saved(const char *file)
{
    int gone = delete_file_called(file);
    if (gone) {
        int number = saved_game_number(file);
        if (number != -1 && number < 100000) {
            ByteText copy;
            copy.init();
            saved_game_path(&copy, number + 100000);
            delete_file_called(copy.buffer->text);
            copy.release();
        }
    }
    return gone;
}

extern "C" int remove_saved_game(const char *file)
{
    return remove_saved(file);
}

extern "C" ByteText g_saved_game_extension;  // the extension, with its dot
extern "C" void destruct_saved_game_extension();  // and its destructor (src/setup.cpp)
extern "C" BYTE g_saved_game_path_statics;  // bit 0: g_saved_game_extension is made

// Set to share another's buffer, the count read again once it's
// stored, which volatile is for
template <class Text>
static inline void share(Text &string, const Text *other)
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
static inline void read_extension(ByteText &string, char *text)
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
extern "C" void saved_game_path(ByteText *out, int number)
{
    char text[256];
    ByteText directory;
    directory.init();
    if (!(g_saved_game_path_statics & 1)) {
        g_saved_game_path_statics |= 1;
        g_saved_game_extension.init();
        atexit(destruct_saved_game_extension);
    }
    read_extension(g_saved_game_extension, text);
    in_players(directory);
    format_bytes(out, g_saved_game_path_format, directory.buffer->text, number,
                 g_saved_game_extension.buffer->text);
    directory.release();
}

// --- the game's own saves ---------------------------------------------------

extern "C" WideText g_autosave_title_text;    // the autosave's title,
extern "C" WideText g_autosave_name_text;     // its first part, and the message shown
extern "C" WideText g_autosave_message_text;
extern "C" BYTE g_saved_texts_made;         // bits 0 to 2: each is made, from the last
extern "C" void destruct_autosave_title_text();
extern "C" void destruct_autosave_name_text();
extern "C" void destruct_autosave_message_text();
extern "C" const char g_autosave_message_key[];  // the message's key
extern "C" const char g_autosave_name_key[];  // the first part's key
extern "C" const WCHAR g_colon_text[];       // between the two

extern "C" int show_message(const WCHAR *text);              // a message shown

// A function's static string made the first time
static inline void make_once(ByteText &string, BYTE &made, BYTE bit,
                             void (*destroyed)())
{
    if (!(made & bit)) {
        made |= bit;
        string.init();
        atexit(destroyed);
    }
}
static inline void make_once(WideText &string, BYTE &made, BYTE bit,
                             void (*destroyed)())
{
    if (!(made & bit)) {
        made |= bit;
        string.init();
        atexit(destroyed);
    }
}

// The game saved by itself, number 99999; not in the states 2 and 3
extern "C" int autosave_game()
{
    ByteText file;
    file.init();
    make_once(g_autosave_message_text, g_saved_texts_made, 1, destruct_autosave_message_text);
    make_once(g_autosave_name_text, g_saved_texts_made, 2, destruct_autosave_name_text);
    make_once(g_autosave_title_text, g_saved_texts_made, 4, destruct_autosave_title_text);
    if (g_game_state == 2 || g_game_state == GAME_EDITOR) {
        file.release();
        return 0;
    }
    if (g_autosave_message_text.buffer->length == 0) {
        look_up_text(&g_autosave_message_text, g_autosave_message_key);
        look_up_text(&g_autosave_name_text, g_autosave_name_key);
    }
    make_timed_game_title(&g_autosave_title_text);
    WideText joined;
    WideText named;
    share(g_autosave_title_text,
          join_wide_texts(&joined, join_wide_text_and_characters(&named, &g_autosave_name_text, g_colon_text),
                          &g_autosave_title_text));
    drop(joined);
    named.release();
    saved_game_path(&file, 99999);
    show_message(g_autosave_message_text.buffer->text);
    int saved = save_game_called(file.buffer->text, g_autosave_title_text.buffer->text, 1);
    file.release();
    return saved;
}

extern "C" ByteText g_end_mission_save_extension;  // the extension again
extern "C" BYTE g_save_at_mission_end_statics;
extern "C" void destruct_end_mission_save_extension();
extern "C" const char g_end_mission_name_prefix_key[];  // the title's first part's key

// The game saved as a mission ends, by the mission's number and 40000
extern "C" int save_at_mission_end(int mission)
{
    char text[256];
    int time;
    make_once(g_end_mission_save_extension, g_save_at_mission_end_statics, 1,
              destruct_end_mission_save_extension);
    ByteText file;
    file.init();
    ByteText directory;
    directory.init();
    WideText title;
    title.init();
    WideText level;
    level.init();
    read_extension(g_end_mission_save_extension, text);
    in_players(directory);
    format_bytes(&file, g_saved_game_path_format, directory.buffer->text, mission + 40000,
                 g_end_mission_save_extension.buffer->text);
    make_saved_game_title(&level, &time);
    look_up_text(&title, g_end_mission_name_prefix_key);
    title.append(level.buffer->text);
    int saved = save_game_called(file.buffer->text, title.buffer->text, 1);
    drop(level);
    drop(title);
    drop(directory);
    file.release();
    return saved;
}

extern "C" ByteText g_quick_save_extension;  // the extension once more
extern "C" BYTE g_save_quick_game_statics;
extern "C" void destruct_quick_save_extension();
extern "C" const char g_quick_save_number_format[];  // a number's format
extern "C" const char g_quick_save_name_prefix_key[];  // the title's first part's key

// A quick save's path, by its slot
static inline void slot_path(ByteText *file, const ByteText *directory, int slot)
{
    format_bytes(file, g_quick_save_number_format, slot + 20000);
    ByteText joined;
    ByteText named;
    file->ref(join_strings(&joined, join_strings(&named, directory, file), &g_quick_save_extension));
    drop(joined);
    drop(named);
}

// The game saved quickly, in the first of four slots that's free; the slot
// after it is emptied then, so that the oldest goes next
extern "C" int save_quick_game()
{
    char text[256];
    int taken[4];
    make_once(g_quick_save_extension, g_save_quick_game_statics, 1, destruct_quick_save_extension);
    ByteText directory;
    directory.init();
    ByteText file;
    file.init();
    WideText title;
    title.init();
    read_extension(g_quick_save_extension, text);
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
    make_timed_game_title(&now);
    look_up_text(&title, g_quick_save_name_prefix_key);
    title.append(now.buffer->text);
    now.release();
    int saved = save_game_called(file.buffer->text, title.buffer->text, 1);
    drop(title);
    drop(file);
    directory.release();
    return saved;
}
