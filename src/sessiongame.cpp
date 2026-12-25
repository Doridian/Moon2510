// The game a session sets up (src/sessiongame.h), read and written; and the
// program's own id, which each stream starts with.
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
extern "C" int DAT_00a3d158;            // sent with it
extern "C" const GUID g_no_guid;         // the null id

extern "C" void FUN_0063b700()
{
    g_program_id = file_id("LostSouls.exe", false);
}

static __forceinline void write_int(Stream *stream, int value)
{
    stream->write(&value, sizeof value);
}

int SessionSettings::FUN_0063b7f0(Stream *stream)
{
#ifdef PORT
    moon_write_sums(stream, this);
#endif
    stream->write(&g_program_id, sizeof g_program_id);
    write_int(stream, DAT_00a3d158);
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
    write_int(stream, field_4);
    write_int(stream, file_ids.count);
    for (i = 0; i < file_ids.count; i++) {
        GUID id = file_ids.elements[i];
        stream->write(&id, sizeof id);
    }
    return stream->good();
}

int SessionSettings::FUN_0063b960(Stream *stream)
{
#ifdef PORT
    moon_read_sums(stream);
#endif
    stream->read(&g_program_id, sizeof g_program_id);
    stream->read(&DAT_00a3d158, sizeof DAT_00a3d158);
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
    stream->read(&field_4, sizeof field_4);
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

// Which of the game's files the index hasn't got here, and its id: 1, 2 or 4
// the first three, 8 one of the field_4 next, 0x10 another; 0 when it has
// them all. Which of the first three it has is said in the bits.
int GameSetup::find_missing_file(const SessionSettings *game, unsigned *found, GUID *missing)
{
    ByteText unused;
    unused.init();
    ByteText path;
    path.init();
    *missing = g_no_guid;
    if (is_id(game->file_ids.elements[0])) {
        ByteText name;
        path.ref(path_of(&name, game->file_ids.elements[0]));
        name.release();
        name.buffer = 0;
        if (!path.buffer->length) {
            *missing = game->file_ids.elements[0];
            path.release();
            unused.release();
            return 1;
        }
        *found |= 0x10;
    }
    if (is_id(game->file_ids.elements[1])) {
        ByteText name;
        path.ref(path_of(&name, game->file_ids.elements[1]));
        name.release();
        name.buffer = 0;
        if (!path.buffer->length) {
            *missing = game->file_ids.elements[1];
            path.release();
            unused.release();
            return 2;
        }
        *found |= 0x40;
    }
    if (is_id(game->file_ids.elements[2])) {
        ByteText name;
        path.ref(path_of(&name, game->file_ids.elements[2]));
        name.release();
        name.buffer = 0;
        if (!path.buffer->length) {
            *missing = game->file_ids.elements[2];
            path.release();
            unused.release();
            return 4;
        }
        *found |= 0x20;
    }
    int i;
    for (i = 0; i < game->field_4; i++) {
        // The game asks for the id three before the one it looks up
        if (game->file_ids.elements[i] != g_no_guid) {
            ByteText name;
            g_index.name_of_id(&name, &game->file_ids.elements[i + 3]);
            path.ref(&name);
            name.release();
            name.buffer = 0;
            if (!path.buffer->length) {
                *missing = game->file_ids.elements[i + 3];
                path.release();
                unused.release();
                return 8;
            }
        }
    }
    for (i += 3; i < game->file_ids.count; i++) {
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
                return 0x10;
            }
        }
    }
    path.release();
    unused.release();
    return 0;
}
