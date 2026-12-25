// The table at g_mission_table (src/mission.h): its elements' constructor,
// destructors and assignment, and its array's SetSize and destructor. And the
// state beside it: the campaign's script let go of, what ends a mission.
#include <windows.h>
#include <string.h>
#include "mission.h"
#include "setsize.h"
#include "script.h"

void MissionTableBase::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

MissionTableBase *MissionTableBase::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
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

TableEntry *TableEntry::FUN_00573410()
{
    start(file_name);
    start(field_4);
    start(text);
    return this;
}

void TableEntry::FUN_00573450()
{
    end(text);
    end(field_4);
    end(file_name);
}

TableEntry *TableEntry::deleting_destructor(unsigned flags)
{
    end(text);
    end(field_4);
    end(file_name);
    if (flags & 1)
        deallocate(this);
    return this;
}

TableEntry *TableEntry::FUN_00573530(const TableEntry *other)
{
    file_name.ref(&other->file_name);
    field_4.ref(&other->field_4);
    text.ref(&other->text);
    state_bits = other->state_bits;
    field_10 = other->field_10;
    field_14 = other->field_14;
    field_18 = other->field_18;
    field_1c = other->field_1c;
    int i;
    for (i = 0; i < 3; i++)
        travel_times[i] = other->travel_times[i];
    for (i = 0; i < 4; i++)
        travel_times[3 + i] = other->travel_times[3 + i];
    return this;
}

// --- the state beside it --------------------------------------------------------

extern "C" int g_ai_start_mission;      // the mission chosen; -1 for none
extern "C" int DAT_009d08d4;
extern "C" int DAT_009d08d8;            // with DAT_009d08dc, the mission ended
extern "C" int DAT_009d08dc;
extern "C" int g_levels_taking_part;    // the levels that take part, a bit each
extern "C" int g_can_choose_mission;
extern "C" int g_campaign_mesh_index;
// Only in Lost Souls
extern "C" int g_forbidden_commands;

extern "C" void FUN_00624350();
extern "C" void FUN_00465870();

// The table emptied: MFC's RemoveAll
static __forceinline void empty_table()
{
    if (g_mission_table.elements) {
        TableEntry *entry = g_mission_table.elements;
        for (int count = g_mission_table.count; count; count--, entry++)
            entry->FUN_00573450();
        deallocate(g_mission_table.elements);
        g_mission_table.elements = 0;
    }
    g_mission_table.count = g_mission_table.room = 0;
}

Type_00570bc0 *Type_00570bc0::FUN_00570bc0()
{
    g_campaign_script = 0;
    g_levels_taking_part = 0xf;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    DAT_009d08d4 = 0;
    empty_table();
    g_can_choose_mission = 0;
    g_campaign_mesh_index = 0;
    g_forbidden_commands = 0;
    FUN_00624350();
    return this;
}

void Type_00570bc0::FUN_00570c50()
{
    g_can_choose_mission = 0;
    g_campaign_mesh_index = 0;
    g_forbidden_commands = 0;
}

extern "C" int FUN_00571090()
{
    g_mission_table.set_size(0, -1, 1);
    RunningScript *script = g_campaign_script;
    if (script) {
        script->end();
        deallocate(script);
        g_campaign_script = 0;
    }
    g_levels_taking_part = 0xf;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    empty_table();
    g_can_choose_mission = 0;
    g_campaign_mesh_index = 0;
    g_forbidden_commands = 0;
    FUN_00624350();
    return 1;
}

extern "C" void FUN_005715a0()
{
    if (DAT_009d08d4) {
        DAT_009d08d4 = 0;
        FUN_00465870();
    }
}

extern "C" void FUN_005722f0()
{
    DAT_009d08dc = 1;
    DAT_009d08d8 = 0;
}

extern "C" void FUN_00572310()
{
    DAT_009d08dc = 1;
    DAT_009d08d8 = 1;
}

extern "C" void __stdcall start_chosen_mission(int mission)
{
    g_can_choose_mission = 0;
    g_ai_start_mission = mission;
}

extern "C" unsigned __stdcall FUN_005729e0(int level)
{
    return g_levels_taking_part & 1 << level;
}
