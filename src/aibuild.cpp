// The computer player's objects in a level (src/ai.h): its groups made,
// objects made from their names and put on the map, and its orders given
// again.
#include <windows.h>
#include <string.h>
#include "ai.h"
#include "player.h"
#include "part.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "mission.h"
#include "index.h"
#include "params.h"
#include "research.h"
#include "window.h"
#include "names.h"
#include "commandnumbers.h"
#include "race.h"
#include "aifeatures.h"
#include "buildingkind.h"
#include "objectkind.h"

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    g_random_state = g_random_state * 214013 + 2531011;
    return (g_random_state >> 16) & 0x7fff;
}

// --- its groups --------------------------------------------------------------------

static UnitList *const g_null_unit_list = 0;          // 0: what a slot let go of is set to

// A slot let go of by its deleting destructor
struct DeletingSlot {
    __forceinline DeletingSlot() : field_0(0) {}

    CountedObject *field_0;
};
inline void destruct_elements(DeletingSlot *elements, int count)
{
    for (; count; count--, elements++)
        ((ArrayElement *)elements)->deleting_destructor(0);
}

// The groups' array with its slots so
struct DeletingArray {
    typedef DeletingSlot Element;

    const Vftable *vtable;
    Element *elements;
    int count;
    int room;
    int grow_by;
};

static __forceinline UnitList *make_group()
{
    UnitList *group = (UnitList *)allocate_cleared(sizeof(UnitList));
    return group ? group->construct() : 0;
}

static __forceinline void clear_slot(UnitList *&slot)
{
    UnitList *none = g_null_unit_list;
    if (slot)
        slot->give_up();
    slot = none;
}

void PartAi::set_group_count(UnitListArray *groups, int count)
{
    if (part->player->control != 2)
        return;
    int id, number;
    int i;
    for (i = count; i < groups->count; i++) {
        part->remove_group(groups->elements[i]);
        clear_slot(groups->elements[i]);
    }
    int old_count = groups->count;
    array_set_size((DeletingArray *)groups, count);
    for (i = old_count; i < groups->count; i++) {
        UnitList *group = make_group();
        part->name_for_new_group(&id, &number);
        group->make_numbered(id, number);
        group->start_own_script(1);
        group->set_player_part(part);
        part->add_group(group);
        hold(groups->elements[i], group);
        release(group);
    }
}

// --- an object made from its names --------------------------------------------------------

extern "C" CountedObject *__stdcall make_from_record(const ProductionRecord *record,
                                                     PlayerPart *part);

// A production record, let go of at the end
struct Record {
    __forceinline Record() { field_0.construct(); }
    __forceinline ~Record() { field_0.destruct_called(); }

    ProductionRecord field_0;
};

// What the index holds for a name, let go of at the end
struct IndexEntry : public IndexRecord {
    __forceinline IndexEntry() { construct(); }
    __forceinline ~IndexEntry()
    {
        ((HeldReference *)&archive_id)->let_go_called();
        entry_name.release();
    }
};

// A file's id in the index, or the null one
static __forceinline const GUID &id_of(const char *name)
{
    IndexEntry entry;
    if (!g_index.find_file(name, &entry))
        return g_null_id;
    const GUID &id = entry.archive_id ? entry.archive_id->id : g_null_id;
    return id;
}

// An entry's values, by its id
static __forceinline DWORD *values_of(int id)
{
    return (DWORD *)g_parameters.groups.elements[id >> 16].entry((WORD)id)->values;
}

// A unit made for a player's part: its script's and its entry's names, those
// of what goes on its first two places and on those, and its shield
extern "C" CountedObject *__stdcall make_unit_by_names(PlayerPart *part, const char *script,
                                                       const char *name, const char *first,
                                                       const char *second, const char *on_first,
                                                       const char *on_second, int shield)
{
    if (!name)
        return 0;
    int id = g_parameters.find_entry(name);
    if (id == -1)
        return 0;
    Record made;
    ProductionRecord &record = made.field_0;
    if (script) {
        ByteText file;
        record.script_id = id_of(resource_name(&file, 0x1801, g_empty_text, script)
                                    ->buffer->text);
        file.release();
    }
    record.product = id;
    DWORD *values = values_of(id);
    if ((values[0] & OBJECT_VEHICLE) != OBJECT_VEHICLE)
        return 0;
    record.shield = values[0x64 / 4] == -1 || shield < 0 ? -1
        : (int)values[0x68 / 4] < shield ? values[0x68 / 4]
                                         : shield;
    if (!values[0x6c / 4]) {
        if (first)
            return 0;
        if (on_first)
            return 0;
    } else {
        if (!first)
            return 0;
        int part_id = g_parameters.find_entry(first);
        if (part_id == -1)
            return 0;
        DWORD *part_values = values_of(part_id);
        if (!masks_match(values[0x6c / 4], part_values[0x3c / 4]))
            return 0;
        record.places[0].equipment = part_id;
        if (!part_values[0x40 / 4]) {
            if (on_first)
                return 0;
        } else {
            if (!on_first)
                return 0;
            int on_id = g_parameters.find_entry(on_first);
            if (on_id == -1)
                return 0;
            record.places[0].entry_in_equipment = on_id;
        }
    }
    if (!values[0x70 / 4]) {
        if (second)
            return 0;
        if (on_second)
            return 0;
    } else {
        if (!second)
            return 0;
        int part_id = g_parameters.find_entry(second);
        if (part_id == -1)
            return 0;
        DWORD *part_values = values_of(part_id);
        if (!masks_match(values[0x70 / 4], part_values[0x3c / 4]))
            return 0;
        record.places[1].equipment = part_id;
        if (!part_values[0x40 / 4]) {
            if (on_second)
                return 0;
        } else {
            if (!on_second)
                return 0;
            int on_id = g_parameters.find_entry(on_second);
            if (on_id == -1)
                return 0;
            record.places[1].entry_in_equipment = on_id;
        }
    }
    return make_from_record(&record, part);
}

// --- and put on the map ----------------------------------------------------------------

// A tile to try after the others, if it wasn't put there already
#define TRY_TILE(x, y)                                \
    if (!g_tiles_searched.has((y) * 256 + x)) {       \
        g_tiles_searched.add((y) * 256 + x);          \
        g_tiles_to_search.put((y) << 16 | (x));       \
    }

int PartAi::put_on_map_near(CountedObject *object, int layer, int x, int y, int *at_x,
                            int *at_y)
{
    Level *level = part->get_level();
    int left = level->edges.left + level->border;
    int right = level->edges.right - level->border;
    int top = level->edges.top + level->border;
    int bottom = level->edges.bottom - level->border;
    mark_tiles_near_buildings();
    memset(&g_tiles_searched, 0, sizeof g_tiles_searched);
    g_tiles_to_search.clear();
    g_tiles_to_search.tiles[0x800] = x | y << 16;
    while (g_tiles_to_search.read_at != g_tiles_to_search.write_at) {
        int tile = g_tiles_to_search.take();
        int tile_x = tile & 0xffff;
        int tile_y = tile >> 16;
        ((MapObject *)object)->put_at_tile(tile_x, tile_y, layer, 0, 1);
        if (object->flags & 4) {
            *at_x = tile_x;
            *at_y = tile_y;
            return 1;
        }
        if (tile_x < right) {
            TRY_TILE(tile_x + 1, tile_y)
        }
        if (tile_x > left) {
            TRY_TILE(tile_x - 1, tile_y)
        }
        if (tile_y < bottom) {
            TRY_TILE(tile_x, tile_y + 1)
        }
        if (tile_y > top) {
            TRY_TILE(tile_x, tile_y - 1)
        }
        if (tile_x < right && tile_y < bottom) {
            TRY_TILE(tile_x + 1, tile_y + 1)
        }
        if (tile_x > left && tile_y < bottom) {
            TRY_TILE(tile_x - 1, tile_y + 1)
        }
        if (tile_x < right && tile_y > top) {
            TRY_TILE(tile_x + 1, tile_y - 1)
        }
        if (tile_x > left && tile_y > top) {
            TRY_TILE(tile_x - 1, tile_y - 1)
        }
    }
    return 0;
}

// --- its orders given again ---------------------------------------------------------------

// One element of an array let go of by its deleting destructor, and the rest
// moved down (MFC's RemoveAt with a count of one)
template <class A>
static __forceinline void remove_at(A *array, int index)
{
    int move = array->count - (index + 1);
    ArrayElement *gone = (ArrayElement *)&array->elements[index];
    for (int count = 1; count--; gone = (ArrayElement *)((typename A::Element *)gone + 1))
        gone->deleting_destructor(0);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

// A counted slot set, as hold is, all of it inline
static __forceinline void set_held(CountedObject *&slot, CountedObject *object)
{
    CountedObject *old = slot;
    slot = object;
    if (object)
        ++object->references;
    if (old && --old->references == 0) {
        if (old->flags & 1)
            old->release_held();
        old->deleting_destructor(1);
    }
}

// A command kept for a building or a player to be given (PartAi::give_waiting_commands)
static __forceinline void add_command(PartAi *ai, CountedObject *building,
                                      UnitCommand *command)
{
    int index = ai->waiting_commands.count;
    ai->waiting_commands.resize(index + 1);
    set_held(ai->waiting_commands.elements[index].commanded, building);
    set_held(ai->waiting_commands.elements[index].command, (CountedObject *)command);
}

// The point, and the entry of what's to be built there
static __forceinline void fill(UnitCommand *command, unsigned x, unsigned y, int layer,
                               int direction, int entry)
{
    command->parameters[0] = (BYTE)x;
    command->parameters[1] = (BYTE)y;
    command->parameters[2] = (BYTE)layer;
    command->parameters[3] = (BYTE)direction;
    command->entry = entry;
}

void PartAi::order_failed(unsigned x, unsigned y, int layer, int direction, int entry,
                          CountedObject *building)
{
    if (part->player->control != 2)
        return;
    int gives_up = next_random() % 17 > 12;
    UnitCommand *kept;
    if (building) {
        if (gives_up) {
            for (int i = 0; i < asked_buildings.count; i++)
                if (asked_buildings.elements[i].tile.x == x
                    && asked_buildings.elements[i].tile.y == y) {
                    if (part->player->race == RACE_LC)
                        orbital_orders_load--;
                    remove_at(&asked_buildings, i);
                    return;
                }
            return;
        }
        UnitCommand *command = make_command(COMMAND_BUILDING_ADD_PART);
        fill(command, x, y, layer, direction, entry);
        kept = command;
        add_command(this, building, command);
    } else {
        if (gives_up) {
            remove_building_order(x, y);
            return;
        }
        if (part->player->race == RACE_LC) {
            UnitCommand *command = make_command(COMMAND_BUILD_FROM_ORBIT);
            fill(command, x, y, layer, direction, entry);
            kept = command;
            add_command(this, 0, command);
        } else {
            UnitCommand *command = make_command(COMMAND_BUILD);
            fill(command, x, y, layer, direction, entry);
            kept = command;
            for (int i = 0; i < ordered_buildings.count; i++)
                if (ordered_buildings.elements[i].tile.x == x
                    && ordered_buildings.elements[i].tile.y == y) {
                    CountedObject *builder = ordered_buildings.elements[i].builder;
                    if (builder)
                        add_command(this, builder, command);
                    break;
                }
        }
    }
    release(kept);
}
