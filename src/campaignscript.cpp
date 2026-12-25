// The campaign's script (docs/SCRIPTS.md) and the table of missions it
// keeps (src/mission.h): loaded, saved, a mission's level started, and the
// console's variables for them.
#include <windows.h>
#include <string.h>
#include "mission.h"
#include "script.h"
#include "serial.h"
#include "names.h"
#include "console.h"

extern "C" int g_ai_start_mission;      // the mission chosen; -1 for none
extern "C" int DAT_009d08d0;            // EndMission's value, kept
extern "C" int DAT_009d08d4;
extern "C" int DAT_009d08d8;            // with DAT_009d08dc, the mission ended
extern "C" int DAT_009d08dc;
extern "C" int g_levels_taking_part;    // the levels that take part, a bit each
extern "C" int g_computer_level;        // the level of difficulty
extern "C" int g_can_choose_mission;    // whether a mission can be chosen
extern "C" int g_campaign_mesh_index;   // the meshes the campaign shows, by number
extern "C" int g_ai_all_missions;
extern "C" int DAT_009d090c;            // whether the variables below were added
// Only in Lost Souls
extern "C" int g_forbidden_commands;

extern "C" const char DAT_007454a0[];   // the campaigns' directory
extern "C" const char g_script_file_ending[]; // the scripts' ending
extern "C" const char g_ai_start_mission_name[];  // the variables' names
extern "C" const char g_ai_available_worlds_name[];
extern "C" const char g_ai_level_name[];
extern "C" const char g_ai_all_missions_name[];

extern "C" void FUN_00624350();
extern "C" int __stdcall LoadMisAndLnd(const GUID *id, RunningScript *script, unsigned version,
                                       int index, int number);

// --- the console's variables ----------------------------------------------------

static __forceinline int add_others()
{
    int added = Command().set_variable(g_ai_available_worlds_name, (unsigned &)g_levels_taking_part)
                    ->limits(0, 15)->add();
    if (!added)
        return 0;
    added = Command().add_int(g_ai_level_name, g_computer_level)->limits(0, 2)->add();
    if (!added)
        return 0;
    added = Command().add_int(g_ai_all_missions_name, g_ai_all_missions)->limits(0, 1)->add();
    if (!added)
        return 0;
    return 1;
}

extern "C" void FUN_00570820()
{
    Command mission;
    if (mission.add_int(g_ai_start_mission_name, g_ai_start_mission)->add() && add_others())
        DAT_009d090c = 1;
    else
        DAT_009d090c = 0;
}

// --- the script -------------------------------------------------------------------

// A new string, set to the campaigns' directory
static __forceinline void start_path(ByteText &path)
{
    path.init();
    unsigned length = strlen(DAT_007454a0);
    if (path.buffer->references > 1 || path.buffer->room < length)
        path.reserve_empty(path.buffer->length + length);
    ByteText::Buffer *buffer = path.buffer;
    memcpy(buffer->text, DAT_007454a0, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

// The campaign's script started: 1
extern "C" int __stdcall FUN_00570c60(const char *name)
{
    g_can_choose_mission = 0;
    g_levels_taking_part = 0;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    DAT_009d08d4 = 0;
    g_forbidden_commands = 0;
    int i;
    for (i = 0; i < 4; i++)
        g_mission_of_level[i] = -1;
    DAT_009d0900 = -1;
    for (i = 0; i < 8; i++)
        g_campaign_timers[i] = 0x7fffffff;
    g_ai_start_mission = -1;
    g_computer_level = 1;
    ByteText path;
    start_path(path);
    path.append(name);
    path.append(g_script_file_ending);
    LoadedScript *script = load_script_by_path(path.buffer->text);
    ScriptOwner owner;
    owner.mission = 0;
    g_campaign_script = start_script_copy(script, owner);
    g_campaign_script->FUN_006ce660(0x10000);
    tick_script(g_campaign_script);
    if (script)
        script->release_reference();
    path.release();
    return 1;
}

// The title the index has for a file, or 0. The entry's reference to it is
// given up: the index holds another
static __forceinline const char *title_of(const char *file)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(file, &entry)) {
        if (entry.archive_id)
            entry.archive_id->release_reference();
        entry.entry_name.release();
        return 0;
    }
    const char *title = entry.entry_name.buffer->text;
    entry.release();
    return title;
}

// The title of an entry's script, or 0
const char *MissionTableEntry::FUN_00570e80()
{
    ByteText path;
    start_path(path);
    path.append(file_name.buffer->text);
    path.append(g_script_file_ending);
    const char *title = title_of(path.buffer->text);
    path.release();
    return title;
}

// The table emptied: MFC's RemoveAll
static __forceinline void forget_script()
{
    g_mission_table.set_size(0, -1, 1);
    RunningScript *script = g_campaign_script;
    if (script) {
        script->end();
        deallocate(script);
        g_campaign_script = 0;
    }
}

static __forceinline MissionTableBase *missions()
{
    return &g_mission_table;
}

static __forceinline void read_values(Stream *stream, int *values, int count)
{
    for (; count; count--, values++)
        read_value(stream, *values);
}

// All of it read with a game: whether the script could be
extern "C" int __stdcall FUN_00571140(Stream *stream)
{
    forget_script();
    g_levels_taking_part = 0xf;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    g_mission_table.set_size(0, -1, 1);
    g_can_choose_mission = 0;
    g_campaign_mesh_index = 0;
    g_forbidden_commands = 0;
    FUN_00624350();
    read_value(stream, DAT_009d0900);
    read_value(stream, g_can_choose_mission);
    if (!missions()->read(stream))
        stream->status = STATUS_MISUSE;
    read_values(stream, g_campaign_timers, 8);
    read_value(stream, g_ai_start_mission);
    ScriptOwner owner;
    owner.mission = 0;
    if (!read_running_script(stream, &g_campaign_script, owner))
        return 0;
    read_value(stream, g_levels_taking_part);
    read_value(stream, DAT_009d08dc);
    read_value(stream, DAT_009d08d8);
    read_value(stream, g_computer_level);
    read_values(stream, g_mission_of_level, 4);
    read_value(stream, g_campaign_mesh_index);
    read_value(stream, DAT_009d08d0);
    read_value(stream, g_forbidden_commands);
    return 1;
}

// And written
extern "C" int __stdcall FUN_005712c0(Stream *stream)
{
    write_value(stream, DAT_009d0900);
    write_value(stream, g_can_choose_mission);
    if (!missions()->write(stream))
        stream->status = STATUS_MISUSE;
    unsigned i;
    for (i = 0; i < 8; i++)
        write_value(stream, g_campaign_timers[i]);
    write_value(stream, g_ai_start_mission);
    if (!write_running_script(stream, g_campaign_script))
        return 0;
    write_value(stream, g_levels_taking_part);
    write_value(stream, DAT_009d08dc);
    write_value(stream, DAT_009d08d8);
    write_value(stream, g_computer_level);
    for (i = 0; i < 4; i++)
        write_value(stream, g_mission_of_level[i]);
    write_value(stream, g_campaign_mesh_index);
    write_value(stream, DAT_009d08d0);
    write_value(stream, g_forbidden_commands);
    return 1;
}

// --- the table --------------------------------------------------------------------

Class_0073aa3c *Class_0073aa3c::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &MissionTableBase::vftable);
    if (elements) {
        destruct_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// The entries made and destroyed where the compiler didn't go on inlining
static __forceinline void make_entries(TableEntry *entries, int count)
{
    memset((void *)entries, 0, count * sizeof(TableEntry));
    for (; count; count--, entries++)
        if (entries)
            entries->FUN_00573410();
}

static __forceinline void destroy_entries(TableEntry *entries, int count)
{
    for (; count; count--, entries++)
        entries->deleting_destructor(0);
}

// MFC's SetSize, inline (src/setsize.h)
static __forceinline void set_table_size(int size)
{
    MissionTableBase &table = g_mission_table;
    if (size == 0) {
        if (table.elements) {
            destroy_entries(table.elements, table.count);
            deallocate(table.elements);
            table.elements = 0;
        }
        table.count = table.room = 0;
    } else if (!table.elements) {
        table.elements = (TableEntry *)allocate_cleared(size * sizeof(TableEntry));
        make_entries(table.elements, size);
        table.count = table.room = size;
    } else if (size <= table.room) {
        if (size > table.count)
            make_entries(&table.elements[table.count], size - table.count);
        else if (table.count > size)
            destroy_entries(&table.elements[size], table.count - size);
        table.count = size;
    } else {
        int grow = table.grow_by;
        if (grow == 0) {
            grow = table.count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < table.room + grow ? table.room + grow : size;
        TableEntry *entries = (TableEntry *)allocate_cleared(room * sizeof(TableEntry));
        memcpy((void *)entries, table.elements, table.count * sizeof(TableEntry));
        make_entries(&entries[table.count], size - table.count);
        deallocate(table.elements);
        table.elements = entries;
        table.count = size;
        table.room = room;
    }
}

// Grown to have the index: the last one cleared, once for each that's new
extern "C" void __stdcall FUN_005715d0(int index)
{
    int before = g_mission_table.count;
    set_table_size(index + 1 >= before ? index + 1 : before);
    for (; before < index; before++) {
        g_mission_entries[index].field_1c = 0;
        g_mission_entries[index].field_10 = 0;
        int i;
        for (i = 0; i < 4; i++)
            g_mission_entries[index].travel_times[i] = 0;
        for (i = 0; i < 4; i++)
            g_mission_entries[index].travel_times[3 + i] = -1;
    }
}

int Class_0073aa3c::FUN_00572b90(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        destroy_entries(elements, this->count);
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        TableEntry entry;
        read_string(stream, &entry.file_name);
        read_string(stream, &entry.field_4);
        read_wide_string(stream, &entry.text);
        read_value(stream, entry.state_bits);
        read_value(stream, entry.field_10);
        read_value(stream, entry.field_14);
        read_value(stream, entry.field_18);
        read_value(stream, entry.field_1c);
        int j;
        for (j = 0; j < 3; j++)
            read_value(stream, entry.travel_times[j]);
        for (j = 0; j < 4; j++)
            read_value(stream, entry.travel_times[3 + j]);
        int at = this->count;
        set_size(at + 1, -1, 1);
        elements[at].FUN_00573530(&entry);
    }
    return 1;
}

// A text of bytes, its length first
static __forceinline void write_length_text(Stream *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

int Class_0073aa3c::FUN_00572da0(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        TableEntry &entry = elements[i];
        write_length_text(stream, entry.file_name.buffer->text);
        write_length_text(stream, entry.field_4.buffer->text);
        write_length_text(stream, entry.text.buffer->text);
        write_value(stream, entry.state_bits);
        write_value(stream, entry.field_10);
        write_value(stream, entry.field_14);
        write_value(stream, entry.field_18);
        write_value(stream, entry.field_1c);
        int j;
        for (j = 0; j < 3; j++)
            write_value(stream, entry.travel_times[j]);
        for (j = 0; j < 4; j++)
            write_value(stream, entry.travel_times[3 + j]);
    }
    return 1;
}

// --- a mission's level --------------------------------------------------------------

// The entry's mission loaded as the level of a number, with the script it
// names, for the player number, or -1
extern "C" void __stdcall FUN_00571f70(int level, int index, int number)
{
    if (g_mission_entries[index].file_name.is_empty())
        return;
    ByteText path;
    start_path(path);
    path.append(g_mission_entries[index].file_name.buffer->text);
    path.append(g_script_file_ending);
    LoadedScript *script = load_script_by_path(path.buffer->text);
    RunningScript *copy = 0;
    if (script) {
        ScriptOwner owner;
        owner.mission = 0;
        copy = start_script_copy(script, owner);
    }
    g_mission_of_level[level] = index;
    ByteText file;
    LoadMisAndLnd(&file_id(resource_name(&file, 0x1302, g_empty_text,
                                         g_mission_entries[index].field_4.buffer->text)
                               ->buffer->text, true),
                  copy, 0xf, level, number);
    file.release();
    if (script)
        script->release_reference();
    path.release();
}

// --- the table made as the program starts, and destroyed as it ends --------------

extern "C" BYTE DAT_009d0904;           // bit 0 once it's destroyed

extern "C" void __cdecl FUN_00570a50()
{
    if (!(DAT_009d0904 & 1)) {
        DAT_009d0904 |= 1;
        set_vftable(&g_mission_table, &MissionTableBase::vftable);
        if (g_mission_table.elements) {
            destruct_elements(g_mission_table.elements, g_mission_table.count);
            deallocate(g_mission_table.elements);
            g_mission_table.elements = 0;
        }
        set_vftable(&g_mission_table, &ArrayRoot::vftable);
    }
}

extern "C" void __cdecl FUN_00570a20()
{
    construct_array((Class_0073aa3c *)&g_mission_table);
    atexit(FUN_00570a50);
}
