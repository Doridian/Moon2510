// The world summed (worldsum.h): what the replay harness traces of it
// (hook/trace.cpp), by which the port's games are held against the original's.
// Only what all machines have alike: nothing that a player's own interface or
// picture changes, no address, and not the second random numbers, which are for
// the looks of things.
#include <initializer_list>
#include <string.h>
#include <windows.h>
#include "worldsum.h"
#include "../platform/error.h"
#include "../../src/array.h"
#include "../../src/building.h"
#include "../../src/player.h"
#include "../../src/research.h"
#include "../../src/turns.h"
#include "../../src/unit.h"

extern "C" unsigned g_world_tick;
extern "C" int g_random_state;
extern "C" int g_land_random_state;
extern "C" Class_0068fbf0 g_session_players;
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);
extern "C" int __stdcall send_line_to_players(const WCHAR *line, const WCHAR *shown, WORD players);

namespace {

class Sum {
public:
    void add(DWORD value)
    {
        sum = (sum ^ value) * 0x9e3779b1;
        sum ^= sum >> 15;
    }
    void add(const GUID &id)
    {
        DWORD parts[4];
        memcpy(parts, &id, sizeof parts);
        for (DWORD part : parts)
            add(part);
    }
    void add(const NumberArray &numbers)
    {
        add(numbers.count);
        for (int i = 0; i < numbers.count; i++)
            add(numbers.elements[i]);
    }

    DWORD sum = 2166136261u;
};

void add_object(Sum *sum, MapObject *object)
{
    unsigned kind = object->class_bits();
    sum->add(kind);
    sum->add(object->position.x | object->position.y << 16);
    sum->add(object->position.z | object->heading << 16 | object->tilt << 24);
    sum->add(object->roll | object->GetHP() << 16);
    sum->add(object->GetShield() | object->GetTemperature() << 16);
    sum->add(object->GetElectronics() | object->GetAmmo() << 16);
    if ((kind & 0x101) != 0x101)        // a unit or a building
        return;
    const CActive *unit = static_cast<const CActive *>(object);
    sum->add((unit->command ? unit->command->type : 0xffff) | unit->commands.count << 16);
    sum->add(unit->command_flags);
    sum->add(unit->command_index);
    if ((kind & 0x10101) == 0x10101)
        sum->add(static_cast<const Building *>(unit)->money);
}

void add_level_objects(Sum *sum, const Level *level)
{
    int x0 = max(level->edges.left >> 2, 0), x1 = min(level->edges.right >> 2, (LONG)GRID_WIDTH);
    int y0 = max(level->edges.top >> 2, 0), y1 = min(level->edges.bottom >> 2, (LONG)GRID_WIDTH);
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            const CellArray *cell = g_cells[y * GRID_WIDTH + x];
            if (!cell || !cell->count)
                continue;
            sum->add(y << 16 | x);
            for (int i = 0; i < cell->count; i++) {
                MapObject *object = static_cast<MapObject *>(cell->elements[i]);
                if (object && object->flags & 1)        // (it's alive)
                    add_object(sum, object);
            }
        }
    }
}

void add_part(Sum *sum, const PlayerPart *part)
{
    sum->add(part->money);
    sum->add(part->is_base);
    sum->add(part->statistics.money_by_reason[0]);      // collected
    sum->add(part->statistics.money_by_reason[2]);      // given by a script
    sum->add(part->statistics.money_by_reason[14]);     // sent to the base
}

void add_record(Sum *sum, const ProductionRecord &record)
{
    sum->add(record.record_id);
    sum->add(record.product);
    sum->add(record.kind_flags);
    sum->add(record.build_ticks);
    sum->add(record.cost);
    sum->add(record.shield);
    sum->add(record.script_id);
    for (const auto &place : record.places) {
        sum->add(place.equipment);
        sum->add(place.entry_in_equipment);
    }
}

void add_research(Sum *sum, const PlayerResearch *research)
{
    for (const NumberArray *numbers : {&research->researched_items, &research->open_items,
                                       &research->held_back_open_items, &research->held_back_items,
                                       &research->building_entries})
        sum->add(*numbers);
    for (int level = 0; level < WORLD_LEVELS; level++) {
        sum->add(research->buildings_by_level[level]);
        sum->add(research->held_back_buildings_by_level[level]);
        sum->add(research->disabled_buildings_by_level[level]);
    }
    for (const auto &entries : research->best_entries)
        sum->add(entries);
    for (const ProductionRecordArray &list : research->records) {
        sum->add(list.count);
        for (int i = 0; i < list.count; i++)
            add_record(sum, list.elements[i]);
    }
}

void add_player(Sum *sum, const Player *player)
{
    sum->add(player->research_index);
    sum->add(player->research_queue.count);
    for (int i = 0; i < player->research_queue.count; i++) {
        const ResearchQueueEntry &entry = player->research_queue.elements[i];
        sum->add(entry.item_index);
        sum->add(entry.queue_state);
        sum->add(entry.paid);
        for (int paid : entry.paid_by_part)
            sum->add(paid);
        sum->add(entry.cost);
        sum->add(entry.time_left);
        sum->add(entry.queue_number);
    }
    if (player->research)
        add_research(sum, player->research);
    sum->add(player->allies | player->lent_views << 16);
    sum->add(player->friends | player->neutrals << 16);
    sum->add(player->enemies);
    sum->add(player->alliances_offered | player->alliances_received << 16);
    sum->add(player->alliance_offer_numbers);
}

}

void moon_sum_world(WorldSums *sums)
{
    for (int level = 0; level < WORLD_LEVELS; level++) {
        Sum sum;
        if (g_levels[level]) {
            add_level_objects(&sum, g_levels[level]);
            for (int i = 0; i < 16; i++) {
                if (g_players[i] && g_players[i]->parts[level]) {
                    sum.add(i);
                    add_part(&sum, g_players[i]->parts[level]);
                }
            }
        }
        sums->levels[level] = sum.sum;
    }
    Sum shared;
    shared.add(g_world_tick);
    shared.add(g_random_state);
    shared.add(g_land_random_state);
    for (int i = 0; i < 16; i++) {
        if (g_players[i]) {
            shared.add(i);
            add_player(&shared, g_players[i]);
        }
    }
    sums->shared = shared.sum;
}

void moon_tell_worlds_differ(int index, int turn, unsigned levels)
{
    platform::log_line("the network: from turn %d on player %u's world isn't this one (tick %u, levels %#x)", turn,
                       g_session_players.elements[index].field_0, g_world_tick, levels);
    WideText name;
    g_session_players.elements[index].field_4.to_wide(&name);
    WideText line;
    line.init();
    format_wide(&line, L"The game of %s has come apart from the host's: they no longer play the same battle.",
                name.buffer->text);
    send_line_to_players(line.buffer->text, 0, 0xffff);
    line.destroy();
    name.destroy();
}
