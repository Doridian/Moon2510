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

extern "C" int DAT_007497ec;            // the mission chosen; -1 for none
extern "C" int DAT_009d08d0;            // EndMission's value, kept
extern "C" int DAT_009d08d4;
extern "C" int DAT_009d08d8;            // with DAT_009d08dc, the mission ended
extern "C" int DAT_009d08dc;
extern "C" int DAT_009d0908;            // the levels that take part, a bit each
extern "C" int g_computer_level;        // the level of difficulty
extern "C" int DAT_009d0914;            // whether a mission can be chosen
extern "C" int DAT_009d092c;            // the meshes the campaign shows, by number
extern "C" int DAT_009d0940;
extern "C" int DAT_009d090c;            // whether the variables below were added
// Only in Lost Souls
extern "C" int LSDAT_009f1b1c;

extern "C" const char DAT_007454a0[];   // the campaigns' directory
extern "C" const char LSDAT_00763d7c[]; // the scripts' ending
extern "C" const char DAT_00749820[];   // the variables' names
extern "C" const char DAT_0074980c[];
extern "C" const char DAT_00749800[];
extern "C" const char DAT_007497f0[];

extern "C" void FUN_00624350();
extern "C" int __stdcall LoadMisAndLnd(const GUID *id, RunningScript *script, unsigned version,
                                       int index, int number);

// --- the console's variables ----------------------------------------------------

static __forceinline int add_others()
{
    int added = Command().FUN_006f0260(DAT_0074980c, (unsigned &)DAT_009d0908)
                    ->limits(0, 15)->add();
    if (!added)
        return 0;
    added = Command().add_int(DAT_00749800, g_computer_level)->limits(0, 2)->add();
    if (!added)
        return 0;
    added = Command().add_int(DAT_007497f0, DAT_009d0940)->limits(0, 1)->add();
    if (!added)
        return 0;
    return 1;
}

extern "C" void FUN_00570820()
{
    Command mission;
    if (mission.add_int(DAT_00749820, DAT_007497ec)->add() && add_others())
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
    DAT_009d0914 = 0;
    DAT_009d0908 = 0;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    DAT_009d08d4 = 0;
    LSDAT_009f1b1c = 0;
    int i;
    for (i = 0; i < 4; i++)
        DAT_009d0930[i] = -1;
    DAT_009d0900 = -1;
    for (i = 0; i < 8; i++)
        DAT_009d08e0[i] = 0x7fffffff;
    DAT_007497ec = -1;
    g_computer_level = 1;
    ByteText path;
    start_path(path);
    path.append(name);
    path.append(LSDAT_00763d7c);
    LoadedScript *script = load_script_by_path(path.buffer->text);
    Type_006ce670_0 owner;
    owner.mission = 0;
    DAT_009d0944 = start_script_copy(script, owner);
    DAT_009d0944->FUN_006ce660(0x10000);
    FUN_006ce4f0(DAT_009d0944);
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
    path.append(field_0.buffer->text);
    path.append(LSDAT_00763d7c);
    const char *title = title_of(path.buffer->text);
    path.release();
    return title;
}

// The table emptied: MFC's RemoveAll
static __forceinline void forget_script()
{
    DAT_009d0918.FUN_00573000(0, -1, 1);
    RunningScript *script = DAT_009d0944;
    if (script) {
        script->FUN_006ce200();
        deallocate(script);
        DAT_009d0944 = 0;
    }
}

static __forceinline Class_0073aa4c *missions()
{
    return &DAT_009d0918;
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
    DAT_009d0908 = 0xf;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    DAT_009d0918.FUN_00573000(0, -1, 1);
    DAT_009d0914 = 0;
    DAT_009d092c = 0;
    LSDAT_009f1b1c = 0;
    FUN_00624350();
    read_value(stream, DAT_009d0900);
    read_value(stream, DAT_009d0914);
    if (!missions()->FUN_00404120(stream))
        stream->status = STATUS_MISUSE;
    read_values(stream, DAT_009d08e0, 8);
    read_value(stream, DAT_007497ec);
    Type_006ce670_0 owner;
    owner.mission = 0;
    if (!FUN_006ce550(stream, &DAT_009d0944, owner))
        return 0;
    read_value(stream, DAT_009d0908);
    read_value(stream, DAT_009d08dc);
    read_value(stream, DAT_009d08d8);
    read_value(stream, g_computer_level);
    read_values(stream, DAT_009d0930, 4);
    read_value(stream, DAT_009d092c);
    read_value(stream, DAT_009d08d0);
    read_value(stream, LSDAT_009f1b1c);
    return 1;
}

// And written
extern "C" int __stdcall FUN_005712c0(Stream *stream)
{
    write_value(stream, DAT_009d0900);
    write_value(stream, DAT_009d0914);
    if (!missions()->FUN_00404120_s2(stream))
        stream->status = STATUS_MISUSE;
    unsigned i;
    for (i = 0; i < 8; i++)
        write_value(stream, DAT_009d08e0[i]);
    write_value(stream, DAT_007497ec);
    if (!FUN_006ce5e0(stream, DAT_009d0944))
        return 0;
    write_value(stream, DAT_009d0908);
    write_value(stream, DAT_009d08dc);
    write_value(stream, DAT_009d08d8);
    write_value(stream, g_computer_level);
    for (i = 0; i < 4; i++)
        write_value(stream, DAT_009d0930[i]);
    write_value(stream, DAT_009d092c);
    write_value(stream, DAT_009d08d0);
    write_value(stream, LSDAT_009f1b1c);
    return 1;
}

// --- the table --------------------------------------------------------------------

Class_0073aa3c *Class_0073aa3c::FUN_00570b10(unsigned flags)
{
    set_vftable(this, &Class_0073aa4c::vftable);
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
    Class_0073aa4c &table = DAT_009d0918;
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
    int before = DAT_009d0918.count;
    set_table_size(index + 1 >= before ? index + 1 : before);
    for (; before < index; before++) {
        g_mission_entries[index].field_1c = 0;
        g_mission_entries[index].field_10 = 0;
        int i;
        for (i = 0; i < 4; i++)
            g_mission_entries[index].field_20[i] = 0;
        for (i = 0; i < 4; i++)
            g_mission_entries[index].field_20[3 + i] = -1;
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
        read_string(stream, &entry.field_0);
        read_string(stream, &entry.field_4);
        read_wide_string(stream, &entry.field_8);
        read_value(stream, entry.field_c);
        read_value(stream, entry.field_10);
        read_value(stream, entry.field_14);
        read_value(stream, entry.field_18);
        read_value(stream, entry.field_1c);
        int j;
        for (j = 0; j < 3; j++)
            read_value(stream, entry.field_20[j]);
        for (j = 0; j < 4; j++)
            read_value(stream, entry.field_20[3 + j]);
        int at = this->count;
        FUN_00573000(at + 1, -1, 1);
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
        write_length_text(stream, entry.field_0.buffer->text);
        write_length_text(stream, entry.field_4.buffer->text);
        write_length_text(stream, entry.field_8.buffer->text);
        write_value(stream, entry.field_c);
        write_value(stream, entry.field_10);
        write_value(stream, entry.field_14);
        write_value(stream, entry.field_18);
        write_value(stream, entry.field_1c);
        int j;
        for (j = 0; j < 3; j++)
            write_value(stream, entry.field_20[j]);
        for (j = 0; j < 4; j++)
            write_value(stream, entry.field_20[3 + j]);
    }
    return 1;
}

// --- a mission's level --------------------------------------------------------------

// The entry's mission loaded as the level of a number, with the script it
// names, for the player number, or -1
extern "C" void __stdcall FUN_00571f70(int level, int index, int number)
{
    if (g_mission_entries[index].field_0.is_empty())
        return;
    ByteText path;
    start_path(path);
    path.append(g_mission_entries[index].field_0.buffer->text);
    path.append(LSDAT_00763d7c);
    LoadedScript *script = load_script_by_path(path.buffer->text);
    RunningScript *copy = 0;
    if (script) {
        Type_006ce670_0 owner;
        owner.mission = 0;
        copy = start_script_copy(script, owner);
    }
    DAT_009d0930[level] = index;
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
        set_vftable(&DAT_009d0918, &Class_0073aa4c::vftable);
        if (DAT_009d0918.elements) {
            destruct_elements(DAT_009d0918.elements, DAT_009d0918.count);
            deallocate(DAT_009d0918.elements);
            DAT_009d0918.elements = 0;
        }
        set_vftable(&DAT_009d0918, &ArrayRoot::vftable);
    }
}

extern "C" void __cdecl FUN_00570a20()
{
    construct_array((Class_0073aa3c *)&DAT_009d0918);
    atexit(FUN_00570a50);
}
