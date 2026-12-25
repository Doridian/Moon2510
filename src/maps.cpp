// The maps' files opened and written: a mission (.mis) with the land (.lnd)
// its header names, or a land alone (docs/FORMATS.md). A level reads and
// writes itself after their first numbers.
#include <windows.h>
#include <objbase.h>
#include "player.h"
#include "landfile.h"
#include "levels.h"
#include "names.h"
#include "progress.h"
#include "state.h"
#include "stream.h"
#include "string.h"
#include "port.h"

extern "C" int g_level_in_file;         // the number of the level read or written, and
extern "C" int g_is_one_level_file;     // whether one is

// The files' names, with their directories (src/names.h)
enum { NAME_LND = 0x1301, NAME_MIS = 0x1302 };

extern "C" const WCHAR g_empty_wide_text[];     // no text
extern "C" const GUID g_no_guid;        // no id

// A file opened by its id in the index, or 0 without the memory
static __forceinline IndexedFile *open(const GUID *id)
{
    IndexedFile *stream = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    return stream ? stream->construct_by_id(id, MODE_READ | 0x6000) : 0;
}

#pragma warning(disable: 4238)          // the address of a temporary

// The version asked for in a number's high word taken off it: whether it's
// the file's
static __forceinline bool same_version(unsigned magic, unsigned &version)
{
    if (version & 0xffff0000) {
        if ((version & 0xffff0000) != (magic & 0xffff0000))
            return false;
        version &= 0xffff;
    }
    return true;
}

// A mission and its land, as the level of a number: 0 the surface, beside
// the levels there are, or 1 to 3 a tunnel of 64 by 80 tiles. number is the
// player who sees it from the start. The players its header has starting
// points for are made unless they're there. 1 if it worked.
extern "C" int __stdcall LoadMisAndLnd(const GUID *id, RunningScript *script, unsigned version, int index,
                                       int number)
{
    int loaded = 0;
    MissionHeader header;
    header.construct_called();
    ObjectStream land;
    land.construct_called();
    if ((index == 0 || index == 1) && !g_progress_window)
        show_progress(g_empty_wide_text, 0);
    ObjectStream stream;
    stream.construct_on(open(id));
    unsigned magic = value_of(id);
    unsigned land_magic;
    int width;
    int height;
    int x;
    int y;
    int i;
    Level *level;
    IndexedFile *file;
    if (!read_magic(stream, magic, MAGIC_MIS_7, MAGIC_MIS_6) || !same_version(magic, version)
        || !header.ReadMisHeader(&stream, (magic & 0xffff0000) | version))
        goto end;
    if (index != 0 || g_levels[1]) {
        for (i = 0; i < 16; i++) {
            if (header.starting_points[i].start_flags & 1 && header.starting_points[i].x != -1
                && !g_players[i]) {
                if (!make_player(i, i, (int)header.starting_points[i].start_flags >> 2 & 3, 16, 0, 0, 0,
                                 true))
                    goto end;
            }
        }
    }
    file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    if (!land.attach(file ? file->construct_opened(
            Name_maps(&header.land_id).buffer->text,
            MODE_READ | 0x6000) : 0))
        goto end;
    land_magic = value_of(&header.land_id);
    if (!read_magic(land, land_magic, MAGIC_LND_4, MAGIC_LND_3))
        goto end;
    if (!land.read(&width, sizeof width)->good() || width != header.land_width
        || !land.read(&height, sizeof height)->good() || height != header.land_height)
        goto end;
    if (index > 0 && (width != 64 || height != 80 || g_levels[index]))
        goto end;
    if (index == 0) {
        if (count_levels() > (g_levels[0] != 0) && width + 64 > 256)
            goto end;
        if (g_levels[0]) {
            x = g_levels[0]->edges.left;
            y = g_levels[0]->edges.top;
            FUN_004691d0(g_levels[0], 0);
        } else if (count_levels()) {
            x = 64;
            y = 0;
        } else {
            x = 0;
            y = 0;
        }
    } else {
        x = 0;
        y = (index - 1) * 80;
    }
    level = (Level *)allocate_cleared(sizeof(Level));
    if (!level || !(level = level->FUN_0055bae0(&header, script))
        || !level->ReadLnd(&land, &header.land_id, width, height,
                           (land_magic & 0xffff0000) | version, x, y, index)) {
        change(4, CALLS_DESTROY);
        hide_progress();
        stream.destruct_called();
        land.destruct_called();
        header.mission_name.release();
        return 0;
    }
    FUN_00469000(level, index, number);
    g_is_one_level_file = 1;
    g_level_in_file = index;
    i = level->ReadMisBody(&stream, (magic & 0xffff0000) | version);
    g_is_one_level_file = 0;
    g_level_in_file = index;
    if (i)
        loaded = 1;
end:
    if (LSDAT_00788cb8 || ((index == 0 || index == 3) && !LSDAT_00788cb4))
        hide_progress();
    stream.destruct_called();
    land.destruct_called();
    header.mission_name.release();
    return loaded;
}

// The current level's number, or -1
static __forceinline int current_number()
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == g_current_level)
            return i;
    return -1;
}

#ifdef PORT
// port/platform/files.h: a map's two files take their places together, or
// neither does
extern "C" void __stdcall moon_files_together();
extern "C" int __stdcall moon_files_placed();

// 1 if they did. If not, the level and the index have the old land again
static int place_map(Level *level, const GUID &old_land, const char *land)
{
    if (moon_files_placed())
        return 1;
    level->header.land_id = old_land;
    ByteText path;
    g_index.add_file(g_data_directory.buffer->text,
                     resource_name(&path, NAME_LND, g_empty_text, land)->chars());
    path.release();
    return 0;
}
#endif

// The current level written as a mission of this name, under an id or a new
// one, and its land beside it, under the name it had or the mission's
extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, unsigned version)
{
    ByteText land;
    land.init();
    unsigned magic = MAGIC_MIS_7;
    if (version & 0xffff0000) {
        magic = (magic & 0xffff) ^ (version & 0xffff0000);
        version &= 0xffff;
    }
#ifdef PORT
    GUID old_land = g_current_level->header.land_id;
    moon_files_together();
#endif
    ObjectStream stream;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    stream.construct_on(file ? file->construct_opened(
        resource_name(TEMPORARY(Name_maps()), NAME_MIS, g_empty_text, name)->chars(),
        MODE_WRITE | 0x6000) : 0);
    GUID made;
    if (*id == g_no_guid) {
        if (CoCreateGuid(&made) != S_OK)
            stream.status = STATUS_FAILED;
        else
            stream.write_header(&made, name, magic, 1);
    } else
        stream.write_header(id, name, magic, 1);
    if (g_current_level->header.land_id == g_no_guid)
        land.assign(name);
    else {
        {
            ByteText path;
            g_index.name_of_id(&path, &g_current_level->header.land_id);
            land.ref(&path);
            path.release();
        }
        bare(&land);
    }
    int ok = g_current_level->SaveLnd(land.buffer->text, &g_no_guid, version) && stream.good();
    if (!ok) {
#ifdef PORT
        stream.status = STATUS_FAILED;  // no mission without its land
#endif
        stream.destruct_called();
#ifdef PORT
        place_map(g_current_level, old_land, land.buffer->text);
#endif
        land.release();
        return 0;
    }
    int number = current_number();
    g_is_one_level_file = 1;
    g_level_in_file = number;
    int saved = g_current_level->WriteMisBody(&stream, (magic & 0xffff0000) | version);
    g_level_in_file = current_number();
    g_is_one_level_file = 0;
#ifdef PORT
    if (!saved)
        stream.status = STATUS_FAILED;
    stream.destruct_called();
    if (!place_map(g_current_level, old_land, land.buffer->text))
        saved = 0;
#else
    stream.destruct_called();
#endif
    land.release();
    return saved;
}

#ifdef PORT
// The editor's save, the land under the map's name too: the original writes
// the land by itself first, and then both
int save_map(const char *name)
{
    GUID old_land = g_current_level->header.land_id;
    g_current_level->header.land_id = g_no_guid;
    if (SaveMisAndLnd(name, &g_no_guid, 0))
        return 1;
    g_current_level->header.land_id = old_land;
    return 0;
}
#endif

// A land alone, as the surface; 1 if it worked
extern "C" int __stdcall LoadLnd(const GUID *id, unsigned version)
{
    ObjectStream stream;
    stream.construct_on(open(id));
    unsigned magic = value_of(id);
    int width;
    int height;
    if (read_magic(stream, magic, MAGIC_LND_4, MAGIC_LND_3) && same_version(magic, version)
        && stream.read(&width, sizeof width)->good()
        && stream.read(&height, sizeof height)->good()) {
        FUN_004691d0(0, 0);
        Level *level = (Level *)allocate_cleared(sizeof(Level));
        if (level && (level = level->FUN_0055bae0(0, 0))
            && level->ReadLnd(&stream, id, width, height, (magic & 0xffff0000) | version, 0, 0, 0)) {
            FUN_00469000(level, 0, -1);
            each_level(level, 1);
            stream.destruct_called();
            return 1;
        }
        change(4, CALLS_DESTROY);
    }
    stream.destruct_called();
    return 0;
}
