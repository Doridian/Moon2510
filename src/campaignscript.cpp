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
extern "C" int DAT_009d0910;            // the level of difficulty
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
extern "C" int __stdcall LoadMisAndLnd(const GUID *id, Type_006ce670 *script, unsigned version,
                                       int index, int number);

// --- the console's variables ----------------------------------------------------

static __forceinline int add_others()
{
    int added = Command().FUN_006f0260(DAT_0074980c, (unsigned &)DAT_009d0908)
                    ->FUN_006f1410(0, 15)->FUN_006f1480();
    if (!added)
        return 0;
    added = Command().FUN_006f0090(DAT_00749800, DAT_009d0910)->FUN_006f1410(0, 2)->FUN_006f1480();
    if (!added)
        return 0;
    added = Command().FUN_006f0090(DAT_007497f0, DAT_009d0940)->FUN_006f1410(0, 1)->FUN_006f1480();
    if (!added)
        return 0;
    return 1;
}

extern "C" void FUN_00570820()
{
    Command mission;
    if (mission.FUN_006f0090(DAT_00749820, DAT_007497ec)->FUN_006f1480() && add_others())
        DAT_009d090c = 1;
    else
        DAT_009d090c = 0;
}

// --- the script -------------------------------------------------------------------

// A new string, set to the campaigns' directory
static __forceinline void start_path(Type_006fe590 &path)
{
    path.init();
    unsigned length = strlen(DAT_007454a0);
    if (path.field_0->field_0 > 1 || path.field_0->field_4 < length)
        path.FUN_006fe660(path.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = path.field_0;
    memcpy(buffer->field_c, DAT_007454a0, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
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
    DAT_009d0910 = 1;
    Type_006fe590 path;
    start_path(path);
    path.append(name);
    path.append(LSDAT_00763d7c);
    Class_0073ceec *script = FUN_006cf060(path.field_0->field_c);
    Type_006ce670_0 owner;
    owner.mission = 0;
    DAT_009d0944 = FUN_006ce670(script, owner);
    DAT_009d0944->FUN_006ce660(0x10000);
    FUN_006ce4f0(DAT_009d0944);
    if (script)
        script->FUN_006cef40();
    path.release();
    return 1;
}

// The title the index has for a file, or 0. The entry's reference to it is
// given up: the index holds another
static __forceinline const char *title_of(const char *file)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(file, &entry)) {
        if (entry.field_14)
            entry.field_14->FUN_00462c20();
        entry.field_c.release();
        return 0;
    }
    const char *title = entry.field_c.field_0->field_c;
    entry.release();
    return title;
}

// The title of an entry's script, or 0
const char *Type_005718c0::FUN_00570e80()
{
    Type_006fe590 path;
    start_path(path);
    path.append(field_0.field_0->field_c);
    path.append(LSDAT_00763d7c);
    const char *title = title_of(path.field_0->field_c);
    path.release();
    return title;
}

// The table emptied: MFC's RemoveAll
static __forceinline void forget_script()
{
    DAT_009d0918.FUN_00573000(0, -1, 1);
    Type_006ce670 *script = DAT_009d0944;
    if (script) {
        script->FUN_006ce200();
        FUN_0071e2bc(script);
        DAT_009d0944 = 0;
    }
}

static __forceinline Class_0073aa4c *missions()
{
    return &DAT_009d0918;
}

static __forceinline void read_values(Class_0073d078 *stream, int *values, int count)
{
    for (; count; count--, values++)
        read_value(stream, *values);
}

// All of it read with a game: whether the script could be
extern "C" int __stdcall FUN_00571140(Class_0073d078 *stream)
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
        stream->field_8 = STATUS_MISUSE;
    read_values(stream, DAT_009d08e0, 8);
    read_value(stream, DAT_007497ec);
    Type_006ce670_0 owner;
    owner.mission = 0;
    if (!FUN_006ce550(stream, &DAT_009d0944, owner))
        return 0;
    read_value(stream, DAT_009d0908);
    read_value(stream, DAT_009d08dc);
    read_value(stream, DAT_009d08d8);
    read_value(stream, DAT_009d0910);
    read_values(stream, DAT_009d0930, 4);
    read_value(stream, DAT_009d092c);
    read_value(stream, DAT_009d08d0);
    read_value(stream, LSDAT_009f1b1c);
    return 1;
}

// And written
extern "C" int __stdcall FUN_005712c0(Class_0073d078 *stream)
{
    write_value(stream, DAT_009d0900);
    write_value(stream, DAT_009d0914);
    if (!missions()->FUN_00404120_s2(stream))
        stream->field_8 = STATUS_MISUSE;
    unsigned i;
    for (i = 0; i < 8; i++)
        write_value(stream, DAT_009d08e0[i]);
    write_value(stream, DAT_007497ec);
    if (!FUN_006ce5e0(stream, DAT_009d0944))
        return 0;
    write_value(stream, DAT_009d0908);
    write_value(stream, DAT_009d08dc);
    write_value(stream, DAT_009d08d8);
    write_value(stream, DAT_009d0910);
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
    if (field_4) {
        destruct_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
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
        entries->FUN_005734b0(0);
}

// MFC's SetSize, inline (src/setsize.h)
static __forceinline void set_table_size(int size)
{
    Class_0073aa4c &table = DAT_009d0918;
    if (size == 0) {
        if (table.field_4) {
            destroy_entries(table.field_4, table.field_8);
            FUN_0071e2bc(table.field_4);
            table.field_4 = 0;
        }
        table.field_8 = table.field_c = 0;
    } else if (!table.field_4) {
        table.field_4 = (TableEntry *)FUN_006f32e0(size * sizeof(TableEntry));
        make_entries(table.field_4, size);
        table.field_8 = table.field_c = size;
    } else if (size <= table.field_c) {
        if (size > table.field_8)
            make_entries(&table.field_4[table.field_8], size - table.field_8);
        else if (table.field_8 > size)
            destroy_entries(&table.field_4[size], table.field_8 - size);
        table.field_8 = size;
    } else {
        int grow = table.field_10;
        if (grow == 0) {
            grow = table.field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < table.field_c + grow ? table.field_c + grow : size;
        TableEntry *entries = (TableEntry *)FUN_006f32e0(room * sizeof(TableEntry));
        memcpy((void *)entries, table.field_4, table.field_8 * sizeof(TableEntry));
        make_entries(&entries[table.field_8], size - table.field_8);
        FUN_0071e2bc(table.field_4);
        table.field_4 = entries;
        table.field_8 = size;
        table.field_c = room;
    }
}

// Grown to have the index: the last one cleared, once for each that's new
extern "C" void __stdcall FUN_005715d0(int index)
{
    int before = DAT_009d0918.field_8;
    set_table_size(index + 1 >= before ? index + 1 : before);
    for (; before < index; before++) {
        DAT_009d091c[index].field_1c = 0;
        DAT_009d091c[index].field_10 = 0;
        int i;
        for (i = 0; i < 4; i++)
            DAT_009d091c[index].field_20[i] = 0;
        for (i = 0; i < 4; i++)
            DAT_009d091c[index].field_20[3 + i] = -1;
    }
}

int Class_0073aa3c::FUN_00572b90(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        destroy_entries(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        TableEntry entry;
        FUN_006ff0e0(stream, &entry.field_0);
        FUN_006ff0e0(stream, &entry.field_4);
        LS_00716a40(stream, &entry.field_8);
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
        int at = field_8;
        FUN_00573000(at + 1, -1, 1);
        field_4[at].FUN_00573530(&entry);
    }
    return 1;
}

// A text of bytes, its length first
static __forceinline void write_length_text(Class_0073d078 *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

int Class_0073aa3c::FUN_00572da0(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        TableEntry &entry = field_4[i];
        write_length_text(stream, entry.field_0.field_0->field_c);
        write_length_text(stream, entry.field_4.field_0->field_c);
        write_length_text(stream, entry.field_8.field_0->field_c);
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
    if (DAT_009d091c[index].field_0.is_empty())
        return;
    Type_006fe590 path;
    start_path(path);
    path.append(DAT_009d091c[index].field_0.field_0->field_c);
    path.append(LSDAT_00763d7c);
    Class_0073ceec *script = FUN_006cf060(path.field_0->field_c);
    Type_006ce670 *copy = 0;
    if (script) {
        Type_006ce670_0 owner;
        owner.mission = 0;
        copy = FUN_006ce670(script, owner);
    }
    DAT_009d0930[level] = index;
    Type_006fe590 file;
    LoadMisAndLnd(&file_id(FUN_00462c40(&file, 0x1302, DAT_00759e7c,
                                        DAT_009d091c[index].field_4.field_0->field_c)
                               ->field_0->field_c, true),
                  copy, 0xf, level, number);
    file.release();
    if (script)
        script->FUN_006cef40();
    path.release();
}

// --- the table made as the program starts, and destroyed as it ends --------------

extern "C" BYTE DAT_009d0904;           // bit 0 once it's destroyed

extern "C" void __cdecl FUN_00570a50()
{
    if (!(DAT_009d0904 & 1)) {
        DAT_009d0904 |= 1;
        set_vftable(&DAT_009d0918, &Class_0073aa4c::vftable);
        if (DAT_009d0918.field_4) {
            destruct_elements(DAT_009d0918.field_4, DAT_009d0918.field_8);
            FUN_0071e2bc(DAT_009d0918.field_4);
            DAT_009d0918.field_4 = 0;
        }
        set_vftable(&DAT_009d0918, &Class_0072b394::vftable);
    }
}

extern "C" void __cdecl FUN_00570a20()
{
    construct_array((Class_0073aa3c *)&DAT_009d0918);
    atexit(FUN_00570a50);
}
