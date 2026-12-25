// The game a session sets up (src/sessiongame.h): written and read as it's
// sent, and its files looked for on this machine. And the program's own id, which
// each of these streams starts with.
#include <windows.h>
#include "sessiongame.h"
#include "gamesetup.h"
#include "misheader.h"
#include "names.h"
#include "serial.h"
#ifdef PORT
#include "../port/runtime/samegame.h"
#endif

extern "C" GUID g_program_id;           // the program's id: another one is another version
extern "C" int g_times_state_told;      // how many times the host has told the state
extern "C" const GUID g_no_guid;         // the null id

extern "C" void construct_program_id()
{
    g_program_id = file_id("LostSouls.exe", false);
}

static __forceinline void write_int(Stream *stream, int value)
{
    stream->write(&value, sizeof value);
}

int SessionSettings::write_settings(Stream *stream)
{
#ifdef PORT
    moon_write_sums(stream, this);
#endif
    stream->write(&g_program_id, sizeof g_program_id);
    write_int(stream, g_times_state_told);
    write_int(stream, session_state);
    int i;
    for (i = 0; i < 15; i++)
        write_int(stream, players_values[i]);
    for (i = 0; i < 15; i++) {
        BYTE value = chosen_races[i];
        stream->write(&value, sizeof value);
    }
    write_int(stream, choices_size);
    if (choices_size && choices)
        stream->write(choices, choices_size);
    write_int(stream, computer_script_count);
    write_int(stream, file_ids.count);
    for (i = 0; i < file_ids.count; i++) {
        GUID id = file_ids.elements[i];
        stream->write(&id, sizeof id);
    }
    return stream->good();
}

int SessionSettings::read_settings(Stream *stream)
{
#ifdef PORT
    moon_read_sums(stream);
#endif
    stream->read(&g_program_id, sizeof g_program_id);
    stream->read(&g_times_state_told, sizeof g_times_state_told);
    stream->read(&session_state, sizeof session_state);
    int count;
    for (count = 0; count < 15; count++)
        stream->read(&players_values[count], sizeof players_values[count]);
    for (count = 0; count < 15; count++)
        stream->read(&chosen_races[count], sizeof chosen_races[count]);
    stream->read(&choices_size, sizeof choices_size);
    if (choices_size) {
        if (choices)
            deallocate(choices);
        choices = (BYTE *)allocate_cleared(choices_size);
        stream->read(choices, choices_size);
    }
    stream->read(&computer_script_count, sizeof computer_script_count);
    stream->read(&count, sizeof count);
    array_set_size(&file_ids, count);
    if (count)
        for (int i = 0; i < count; i++)
            stream->read(&file_ids.elements[i], sizeof(GUID));
    return stream->good();
}

MissionHeader *MissionHeader::copy_construct(const MissionHeader *other)
{
    mission_name.copy(&other->mission_name);
    land_id = other->land_id;
    liquid = other->liquid;
    resources_left = other->resources_left;
    land_width = other->land_width;
    land_height = other->land_height;
    header_flags = other->header_flags;
    memcpy(starting_points, other->starting_points, sizeof starting_points);
    return this;
}

static __forceinline int is_id(GUID id)
{
    return id != g_no_guid;
}

static __forceinline ByteText *path_of(ByteText *out, GUID id)
{
    g_index.name_of_id(out, &id);
    return out;
}

// The first of the game's files that this machine hasn't got: what it is
// (MISSING_*), and its id; 0 when all are there. found gets a bit for each of the
// first three that is (FOUND_*).
int GameSetup::find_missing_file(const SessionSettings *game, unsigned *found, GUID *missing)
{
    ByteText unused;
    unused.init();
    ByteText path;
    path.init();
    *missing = g_no_guid;
    if (is_id(game->file_ids.elements[FILE_KIND])) {
        ByteText name;
        path.ref(path_of(&name, game->file_ids.elements[FILE_KIND]));
        name.release();
        name.buffer = 0;
        if (!path.buffer->length) {
            *missing = game->file_ids.elements[FILE_KIND];
            path.release();
            unused.release();
            return MISSING_KIND;
        }
        *found |= FOUND_KIND;
    }
    if (is_id(game->file_ids.elements[FILE_MAP])) {
        ByteText name;
        path.ref(path_of(&name, game->file_ids.elements[FILE_MAP]));
        name.release();
        name.buffer = 0;
        if (!path.buffer->length) {
            *missing = game->file_ids.elements[FILE_MAP];
            path.release();
            unused.release();
            return MISSING_MAP;
        }
        *found |= FOUND_MAP;
    }
    if (is_id(game->file_ids.elements[FILE_LAND])) {
        ByteText name;
        path.ref(path_of(&name, game->file_ids.elements[FILE_LAND]));
        name.release();
        name.buffer = 0;
        if (!path.buffer->length) {
            *missing = game->file_ids.elements[FILE_LAND];
            path.release();
            unused.release();
            return MISSING_LAND;
        }
        *found |= FOUND_LAND;
    }
    int i;
    for (i = 0; i < game->computer_script_count; i++) {
        // (the original looks whether the id three before this one is there)
        if (game->file_ids.elements[i] != g_no_guid) {
            ByteText name;
            g_index.name_of_id(&name, &game->file_ids.elements[i + FIRST_FILE_COMPUTER]);
            path.ref(&name);
            name.release();
            name.buffer = 0;
            if (!path.buffer->length) {
                *missing = game->file_ids.elements[i + FIRST_FILE_COMPUTER];
                path.release();
                unused.release();
                return MISSING_COMPUTER;
            }
        }
    }
    for (i += FIRST_FILE_COMPUTER; i < game->file_ids.count; i++) {
        if (game->file_ids.elements[i] != g_no_guid) {
            ByteText name;
            g_index.name_of_id(&name, &game->file_ids.elements[i]);
            path.ref(&name);
            name.release();
            name.buffer = 0;
            if (!path.buffer->length) {
                *missing = game->file_ids.elements[i];
                path.release();
                unused.release();
                return MISSING_OTHER;
            }
        }
    }
    path.release();
    unused.release();
    return 0;
}
