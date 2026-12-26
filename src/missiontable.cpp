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

TableEntry *TableEntry::construct()
{
    start(script_name);
    start(mission_name);
    start(text);
    return this;
}

void TableEntry::destruct()
{
    end(text);
    end(mission_name);
    end(script_name);
}

TableEntry *TableEntry::deleting_destructor(unsigned flags)
{
    end(text);
    end(mission_name);
    end(script_name);
    if (flags & 1)
        deallocate(this);
    return this;
}

TableEntry *TableEntry::assign(const TableEntry *other)
{
    script_name.ref(&other->script_name);
    mission_name.ref(&other->mission_name);
    text.ref(&other->text);
    state_bits = other->state_bits;
    group_bits = other->group_bits;
    longitude = other->longitude;
    latitude = other->latitude;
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
extern "C" int g_last_save_is_due;
extern "C" int g_mission_end_asked_by_button;  // with g_mission_end_asked, the mission ended
extern "C" int g_mission_end_asked;
extern "C" int g_levels_taking_part;    // the levels that take part, a bit each
extern "C" int g_can_choose_mission;
extern "C" int g_campaign_mesh_index;
// Only in Lost Souls
extern "C" int g_forbidden_commands;

extern "C" void forget_shown_briefing();
extern "C" void save_restart_game();

// The table emptied: MFC's RemoveAll
static __forceinline void empty_table()
{
    if (g_mission_table.elements) {
        TableEntry *entry = g_mission_table.elements;
        for (int count = g_mission_table.count; count; count--, entry++)
            entry->destruct();
        deallocate(g_mission_table.elements);
        g_mission_table.elements = 0;
    }
    g_mission_table.count = g_mission_table.room = 0;
}

CampaignState *CampaignState::clear()
{
    g_campaign_script = 0;
    g_levels_taking_part = 0xf;
    g_mission_end_asked = 0;
    g_mission_end_asked_by_button = 0;
    g_last_save_is_due = 0;
    empty_table();
    g_can_choose_mission = 0;
    g_campaign_mesh_index = 0;
    g_forbidden_commands = 0;
    forget_shown_briefing();
    return this;
}

void CampaignState::clear_choices()
{
    g_can_choose_mission = 0;
    g_campaign_mesh_index = 0;
    g_forbidden_commands = 0;
}

extern "C" int forget_campaign()
{
    g_mission_table.set_size(0, -1, 1);
    RunningScript *script = g_campaign_script;
    if (script) {
        script->end();
        deallocate(script);
        g_campaign_script = 0;
    }
    g_levels_taking_part = 0xf;
    g_mission_end_asked = 0;
    g_mission_end_asked_by_button = 0;
    empty_table();
    g_can_choose_mission = 0;
    g_campaign_mesh_index = 0;
    g_forbidden_commands = 0;
    forget_shown_briefing();
    return 1;
}

extern "C" void save_last_when_due()
{
    if (g_last_save_is_due) {
        g_last_save_is_due = 0;
        save_restart_game();
    }
}

extern "C" void end_mission_by_script()
{
    g_mission_end_asked = 1;
    g_mission_end_asked_by_button = 0;
}

extern "C" void end_mission_by_button()
{
    g_mission_end_asked = 1;
    g_mission_end_asked_by_button = 1;
}

extern "C" void __stdcall start_chosen_mission(int mission)
{
    g_can_choose_mission = 0;
    g_ai_start_mission = mission;
}

extern "C" unsigned __stdcall is_level_taking_part(int level)
{
    return g_levels_taking_part & 1 << level;
}
