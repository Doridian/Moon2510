// The computer player's plans in a level (src/ai.h): its tick, what it
// means to build and where it would fit, and the console's commands for it.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ai.h"
#include "player.h"
#include "part.h"
#include "unit.h"
#include "building.h"
#include "vehicle.h"
#include "weapon.h"
#include "command.h"
#include "lists.h"
#include "game.h"
#include "mission.h"
#include "levels.h"
#include "scripterror.h"
#include "string.h"
#include "console.h"
#include "script.h"
#include "params.h"
#include "transport.h"
#include "views.h"
#include "angles.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"
#include "objectkind.h"

// --- the console's commands -----------------------------------------------------

extern "C" const char DAT_00749898[];   // the three commands' names
extern "C" const char DAT_0074988c[];
extern "C" const char DAT_0074987c[];
extern "C" const char DAT_0074a528[];   // two numbers
extern "C" const char DAT_0074a530[];   // the AI's +0x1c4 and +0x1c8, shown
extern "C" const char DAT_007498bc[];   // three numbers
extern "C" const char LSDAT_00763d7c[]; // the scripts' ending
extern "C" int DAT_009d2970;            // whether the three commands were added

extern "C" int __cdecl print_console(const char *format, ...);

extern "C" void FUN_00578250()
{
    DAT_009d6978.field_2004 = DAT_009d6978.field_2008 = 0;
}

void PartAi::FUN_0058e010(int bits, int set)
{
    if (set)
        features |= bits & 0xfffffff2;
    else
        features &= ~(bits & 0xfffffff2);
}

static __forceinline void enable_features(PlayerPart *part, unsigned features, int enable)
{
    if (DAT_00749874) {
        if (enable) {
            part->get_ai()->features |= features & 0xfffffff2;
            return;
        }
        part->get_ai()->features &= ~(features & 0xfffffff2);
        return;
    }
    ReportScriptError_I(DAT_007498a8, part, features);
}

static __forceinline PlayerPart *part_of(int number)
{
    if (number >= 0 && number <= 15)
        return g_players[number]->part_in(level_index(g_current_level));
    return 0;
}

// AIEnableFeatures' for a player by its number
extern "C" int __stdcall FUN_005783a0(const char *text)
{
    int number, features, enable;
    if (sscanf(text, DAT_007498bc, &number, &features, &enable) == 3) {
        PlayerPart *part = part_of(number);
        if (part) {
            enable_features(part, features, enable);
            return 1;
        }
    }
    return 0;
}

// A player's AI's features in a level shown
extern "C" int __stdcall FUN_0058e050(const char *text)
{
    int level, number;
    if (sscanf(text, DAT_0074a528, &level, &number) == 2 && g_players[number]) {
        PlayerPart *part = g_players[number]->part_in(level);
        if (part) {
            print_console(DAT_0074a530, part->get_ai()->features,
                          part->get_ai()->field_1c8);
            return 1;
        }
    }
    return 0;
}


static __forceinline void set_script(PlayerPart *part, const char *name)
{
    PartAi *ai = part->get_ai();
    ByteText path;
    path.init();
    path.assign(DAT_007498c8);
    path.append(name);
    path.append(LSDAT_00763d7c);
    LoadedScript *script = load_script_by_path(path.buffer->text);
    Type_006ce670_0 owner;
    owner.player = ai->part;
    ai->field_2c8 = start_script_copy(script, owner);
    FUN_006ce4f0(ai->field_2c8);
    if (script)
        script->release_reference();
    path.release();
}

// SetAIScript's for a player by its number, in a level: the script's name
// follows the two numbers
extern "C" void __stdcall FUN_0058db80(const char *text)
{
    int number, level;
    sscanf(text, DAT_0074a528, &level, &number);
    const char *name = text;
    while (*name && (*name >= '0' && *name <= '9' || *name == ','))
        name++;
    Player *player = g_players[number];
    set_script(player->part_in(level), name);
}

static __forceinline int add_commands()
{
    int added = Command().FUN_006f0b40(DAT_00749898, FUN_0058db80)->add();
    if (!added)
        return 0;
    added = Command().FUN_006f1080(DAT_0074988c, FUN_005783a0)->add();
    if (!added)
        return 0;
    added = Command().FUN_006f1080(DAT_0074987c, FUN_0058e050)->add();
    if (!added)
        return 0;
    return 1;
}

extern "C" void FUN_00578260()
{
    if (add_commands())
        DAT_009d2970 = 1;
    else
        DAT_009d2970 = 0;
}

// --- where buildings fit ----------------------------------------------------------

// A bit a tile, by y * 256 + x: taken by a building or one ordered, with
// room to pass (0x57cbd0)
extern "C" unsigned DAT_009d4978[256 * 256 / 32];
extern "C" int DAT_009da988;            // whether those tiles are shown

static __forceinline int is_taken(int tile)
{
    return DAT_009d4978[tile >> 5] & 1 << (tile & 31);
}

static __forceinline int can_stand(Building *building, const Position *position,
                                   int direction)
{
    return building->FUN_00428600(position, direction, 0);
}

// Whether a building can stand at a point, turned as it has to be
// (DAT_009da990), and off the tiles taken: what 0x428600 says
extern "C" int __stdcall FUN_0057e240(Building *building, const int *x, const int *y)
{
    Inline_004127b0 position;
    position.field_0 = *x;
    position.field_2 = *y;
    position.field_4 = 0;
    int result = can_stand(building, (Position *)&position, 0);
    DAT_009da990 = 0;
    if (building->building_kind == BUILDING_WATER_BASE && !result) {
        DAT_009da990 = 1;
        result = can_stand(building, (Position *)&position, 1);
        if (!result) {
            DAT_009da990 = 2;
            result = can_stand(building, (Position *)&position, 2);
            if (!result) {
                DAT_009da990 = 3;
                result = can_stand(building, (Position *)&position, 3);
            }
        }
    }
    if (result)
        for (int dx = -3; dx <= 3; dx++)
            for (int dy = -3; dy <= 3; dy++)
                if (building->FUN_00548850(dx, dy) && is_taken((*y + dy) * 256 + *x + dx))
                    return 0;
    if (result == 1 && building->building_kind == BUILDING_ENERGY_TRANSMITTER)
        result = 0;
    return result;
}

// A building and the one it's for
struct Type_0057e380 {
    Building *field_0;
    Building *field_4;
};

// What 0x41e4c0 says of a point for them
extern "C" int __stdcall FUN_0057e380(const Type_0057e380 *pair, const int *x, const int *y)
{
    return pair->field_0->FUN_0041e4c0(pair->field_4, *x, *y, 0, 0, 0);
}

// --- its features -------------------------------------------------------------------

void PartAi::FUN_00588000()
{
    for (int i = 0; i < field_1f8.count; i++) {
        Type_0058f7a0 *order = &field_1f8.elements[i];
        if (!order->field_0)
            part->player->FUN_00471870((UnitCommand *)order->field_4, part);
        else
            ((CActive *)order->field_0)->give_command(
                (UnitCommand *)order->field_4);
    }
    if (field_1f8.elements) {
        Type_0058f7a0 *gone = field_1f8.elements;
        for (int count = field_1f8.count; count; count--, gone++)
            gone->destruct();
        deallocate(field_1f8.elements);
        field_1f8.elements = 0;
    }
    field_1f8.count = field_1f8.room = 0;
}


void PartAi::FUN_005881b0()
{
    if (part && part->get_ai()->features & 1) {
        features &= ~1;
        Player *owner = part->player;
        if (owner && !g_interface->field_334) {
            WideText text;
            text.init();
            translate(&text, DAT_00749d64, owner->FUN_0046de30(), LAST_TEXT);
            // the cast goes when the dialogs take UTF-16
            show_message_box(text.buffer->text, 0, 0, 0, 0, 0, 1);
            text.release();
        }
    }
}

// --- its builders and mounts --------------------------------------------------------

// The entry's +0x98: a unit's kind of movement is its bits 3 to 5
struct Movement {
    unsigned field_0 : 3;
    unsigned kind : 3;
    unsigned field_6 : 26;
};

static __forceinline unsigned movement_of(MapObject *unit)
{
    return ((Movement *)&unit->entry_values[0x98 / 4])->kind;
}

CountedObject *PartAi::FUN_0057afd0(const PlacedObject *building)
{
    if (part->player->race == RACE_LC) {
        // Not a builder: only whether there's room, for as many as it takes
        if (building->field_54) {
            if (field_e8 + 1 <= 6)
                return (CountedObject *)1;
        } else if (field_e8 + 3 <= 6)
            return (CountedObject *)3;
        return 0;
    }
    for (int i = 0; i < min(field_48.count, 1); i++) {
        ScriptedUnit *unit = (ScriptedUnit *)field_48.elements[i];
        if (!unit->field_fc.object && !unit->command) {
            int layer = unit->position.z >> 13;
            int y = high_byte(unit->position.y);
            int x = high_byte(unit->position.x);
            const unsigned &kind = movement_of(unit);
            const BYTE &number = DAT_0089c8a0[layer][kind & 1][y][x];
            Counted *region
                = (number ? DAT_0089a0a0[y / 16 + layer * 16][x / 16].elements[number - 1]
                          : Type_0063b4f0()).region;
            if (region)
                return field_48.elements[i];
            List<Inline>::remove_at(&field_48, i);
            i--;
        }
    }
    return 0;
}

static __forceinline int is_mount_802(MapObject *object)
{
    return (object->class_bits() & 0x802) == 0x802;
}

void PartAi::FUN_0058dd80(Building *unit)
{
    if (!(unit->flags & 2))
        return;
    for (int slot = 0; slot < 4; slot++) {
        unsigned first, second;
        int number = unit->ai_number;
        part->player->FUN_0046def0()->FUN_00576f50(
            unit, slot, &first, &second, ((number & 0xffff) + ((number >> 16) + slot)) % 2 ? 2 : 1);
        MapObject *mount = unit->child(slot);
        if (mount && is_mount_802(mount))
            continue;
        MapObject *upper = 0;
        if (mount && (upper = mount->child(0)) != 0 && is_mount_802(upper))
            continue;
        if (first != -1 && (!mount || mount->entry_id != first)) {
            UnitCommand *command = make_command(0x157);
            command->parameters[0] = 1;
            if (second != -1 && (!upper || upper->entry_id != second))
                command->parameters[0] |= 2;
            command->parameters[1] = slot;
            command->field_1c = first;
            command->field_20 = second;
            hold(command->target_object, (CountedObject *)unit);
            unit->player_part()->FUN_004c96e0(command);
            release(command);
        } else if (second != -1 && (!upper || upper->entry_id != second)) {
            UnitCommand *command = make_command(0x157);
            command->parameters[0] = 2;
            command->parameters[1] = slot;
            command->field_1c = second;
            hold(command->target_object, (CountedObject *)unit);
            unit->player_part()->FUN_004c96e0(command);
            release(command);
        }
    }
}

// --- what it means to build -----------------------------------------------------------

// The elements made and let go of by calls, as the inline SetSize and
// InsertAt here have them
static __forceinline void construct_plans(Type_0058f470 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_0057d380();
}
static __forceinline void destroy_plans(Type_0058f470 *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void set_size_plans(Class_0073ab80 *array, int size)
{
    if (size == 0) {
        if (array->elements) {
            destroy_plans(array->elements, array->count);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
    } else if (!array->elements) {
        array->elements = (Type_0058f470 *)allocate_cleared(size * sizeof(Type_0058f470));
        construct_plans(array->elements, size);
        array->count = array->room = size;
    } else if (size <= array->room) {
        if (size > array->count)
            construct_plans(&array->elements[array->count], size - array->count);
        else if (array->count > size)
            destroy_plans(&array->elements[size], array->count - size);
        array->count = size;
    } else {
        int grow = array->grow_by;
        if (grow == 0) {
            grow = array->count / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < array->room + grow ? array->room + grow : size;
        Type_0058f470 *data = (Type_0058f470 *)allocate_cleared(room * sizeof(Type_0058f470));
        memcpy(data, array->elements, array->count * sizeof(Type_0058f470));
        construct_plans(&data[array->count], size - array->count);
        deallocate(array->elements);
        array->elements = data;
        array->count = size;
        array->room = room;
    }
}

// MFC's InsertAt with a count of one
static __forceinline void insert_plan(Class_0073ab80 *array, int index,
                                      const Type_0058f470 &plan)
{
    int old_size = array->count;
    if (index >= old_size)
        array->resize(index + 1);
    else {
        array->resize(old_size + 1);
        destroy_plans(&array->elements[old_size], 1);
        FUN_0071eb10(&array->elements[index + 1], &array->elements[index],
                     (old_size - index) * sizeof *array->elements);
        construct_plans(&array->elements[index], 1);
    }
    int count = 1;
    for (; count; count--) {
        (index++ + array->elements)->FUN_0058fda0(plan);
    }
}

Type_0058f470 *PartAi::FUN_0057ceb0(int priority)
{
    int index = field_1d0.count;
    if (!priority) {
        set_size_plans(&field_1d0, index + 1);
        memset((void *)&field_1d0.elements[index], 0, sizeof(Type_0058f470));
        return &field_1d0.elements[index];
    }
    Type_0058f470 plan;
    memset((void *)&plan, 0, sizeof plan);
    if (index > 0) {
        insert_plan(&field_1d0, 1, plan);
        memset((void *)&field_1d0.elements[1], 0, sizeof plan);
        return &field_1d0.elements[1];
    }
    insert_plan(&field_1d0, 0, plan);
    memset((void *)&field_1d0.elements[0], 0, sizeof plan);
    return &field_1d0.elements[0];
}

static __forceinline Building *building_at(ObjectArray **list, int index)
{
    return static_cast<Building *>((*list)->elements[index]);
}

static __forceinline Building *numbered(PlayerPart *part, int number)
{
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Building *building = building_at(list, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

// Whether the player may build a kind of building
static __forceinline int may_build(PartAi *ai, int kind)
{
    if (ai->building_name(kind)) {
        int entry = g_parameters.find_entry(ai->building_name(kind));
        if (ai->part->FUN_004cf900()->FUN_0052e210(entry) >= 0)
            return 1;
    }
    return 0;
}

static __forceinline void swap_plans(Type_0058f470 &a, Type_0058f470 &b)
{
    Type_0058f470 moved(a);
    a = b;
    b = moved;
}

// The first of a kind's numbers none of the part's buildings has
static __forceinline int free_number(PartAi *ai, int kind)
{
    int number = kind << 16;
    while (numbered(ai->part, number))
        number++;
    return number;
}

int PartAi::want_building(int kind, int number, int c, int d, int priority)
{
    if (!may_build(this, kind))
        return 0;
    for (int i = 0; i < field_1d0.count; i++) {
        Type_0058f470 *plan = &field_1d0.elements[i];
        if ((plan->field_8 == number
             || number == -1
                 && (plan->field_4 == kind || plan->field_4 == 4 && kind == 1
                     || plan->field_4 == 1 && kind == 4))
            && plan->field_0 == 0) {
            if (priority == 0xff && i && field_1d0.count > 1) {
                swap_plans(field_1d0.elements[i], field_1d0.elements[1]);
            }
            return 1;
        }
    }
    if (number == -1)
        number = free_number(this, kind);
    Type_0058f470 *plan = FUN_0057ceb0(priority);
    plan->field_8 = number;
    plan->field_0 = 0;
    plan->field_4 = kind;
    plan->field_18 = 0;
    plan->field_10 = c;
    plan->field_14 = d;
    return 1;
}

// --- its tick ---------------------------------------------------------------------------

// The number of the part's buildings of a kind, by the AI's numbers for them
static __forceinline int buildings_of_kind(PlayerPart *part, int kind)
{
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int count = 0;
    int i = -1;
    while (list->next(&i))
        if ((building_at(&list->array, i)->ai_number & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

static __forceinline int its_turn(PlayerPart *part, unsigned tick)
{
    return (unsigned)part->get_level()->field_40 % 200 == tick;
}

int PartAi::FUN_0057a430(int a)
{
    if (!(features & 1))
        return 1;
    if (features & 8) {
        if (part->player->field_4c != 2) {
            features = 1;
            field_1c8 = 0x80000000;
        }
        features &= ~8;
        if (!(part->get_level()->header.starting_points[part->player_number].field_4 & 1))
            features &= ~0x100000;
    }
    if (part->player->field_4c == 2 && features & 0x100000)
        FUN_00582160();
    if (part->player->field_4c != 2) {
        if (its_turn(part, 25))
            FUN_0057c510(0);
        if (its_turn(part, 75) && features & 0x20000000) {
            ObjectArray **list = part->buildings_slot();
            int i = -1;
            while (List<ByDeleting>::next_live_at(*list, i))
                FUN_0058dd80(building_at(list, i));
        }
        if (its_turn(part, 125)) {
            if (ai_flags & 2 && features & 0x800) {
                int count = buildings_of_kind(part, 0xf);
                PlayerPart *enemy = FUN_00580650();
                int wanted = enemy ? enemy->get_ai()->FUN_005785a0(0xf) : 0;
                if (!wanted)
                    wanted = 1;
                if (count < wanted)
                    want_building(0xf, -1, -1, -1, 0);
            }
            if (features & 0x1000)
                part->player->FUN_0046def0()->FUN_00573ed0();
        }
        if (its_turn(part, 175) && features & 2)
            for (int role = 0; role < 16; role++)
                part->player->FUN_0046def0()->FUN_005759f0(role, 1);
    }
    return 1;
}

// --- its end ------------------------------------------------------------------------------

static __forceinline void delete_elements(CountedObject **elements, int count)
{
    for (; count; count--, elements++)
        ((Type_00404820 *)elements)->FUN_00404820(0);
}
static __forceinline void delete_elements(Type_0058edd0 *elements, int count)
{
    for (; count; count--, elements++)
        ((Type_00404820 *)elements)->FUN_00404820(0);
}
static __forceinline void delete_elements(Type_0058f070 *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

template <class A, class Template>
static __forceinline void destruct(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        delete_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

void PartAi::destruct()
{
    set_vftable(this, &vftable);
    part = 0;
    RunningScript *script = field_2c8;
    if (script) {
        script->FUN_006ce200();
        deallocate(script);
    }
    field_2c8 = 0;
    ((SortedNumberArray *)&field_2b0)->destruct();
    field_20c.destruct();
    field_1f8.destruct();
    field_1e4.destruct();
    field_1d0.destruct();
    field_1b0.destruct();
    field_19c.destruct();
    field_188.destruct();
    field_174.destruct();
    field_160.destruct();
    field_14c.destruct();
    field_12c.destruct();
    field_118.destruct();
    field_104.destruct();
    field_f0.destruct();
    field_d4.destruct();
    field_c0.destruct();
    ::destruct(&field_ac, (Class_0072b374 *)0);
    ::destruct(&field_98, (Class_00733ca0 *)0);
    ::destruct(&field_84, (Class_00733ca0 *)0);
    ::destruct(&field_70, (Class_00733ca0 *)0);
    ::destruct(&field_5c, (Class_00733ca0 *)0);
    ::destruct(&field_48, (Class_00733ca0 *)0);
    ::destruct(&field_30, (Class_0073abc0 *)0);
    ::destruct(&field_1c, (Class_0073abb0 *)0);
    ::destruct(&field_8, (Class_0073abb0 *)0);
    Class_0073d16c::destruct();
}

// --- what it lacks -------------------------------------------------------------------------

// Its buildings of a kind, by the AI's numbers for them, inline
static __forceinline int live_of_kind(PlayerPart *part, int kind)
{
    ObjectArray **list = part->buildings_slot();
    int count = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(*list, i))
        if ((building_at(list, i)->ai_number & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

static __forceinline int size_of(ObjectArray *list)
{
    return list ? list->count : 0;
}

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    g_random_state = g_random_state * 214013 + 2531011;
    return (g_random_state >> 16) & 0x7fff;
}

void PartAi::FUN_00580830()
{
    if (!(features & 0x80000))
        return;
    if (part->player->race == RACE_LC) {
        if (may_build(this, 0x17) && buildings_of_kind(part, 0x17) < 4)
            want_building(0x17, -1, 0xff, -1, 0);
    } else if (may_build(this, 0x17)) {
        if (live_of_kind(part, 0x17) < 1)
            want_building(0x17, -1, 0xff, -1, 0);
        else {
            Building *building = numbered(part, 0x170000);
            if (building && building->FUN_0042efe0() < 4) {
                Type_0058f470 *plan = FUN_0057ceb0(0);
                plan->field_0 = 1;
                plan->field_8 = 0x170000;
                plan->field_18 = 4;
            }
        }
    }
}

// The same as may_build, the search inline
static __forceinline int may_build_inline(PartAi *ai, int kind)
{
    if (ai->building_name(kind)) {
        int entry = g_parameters.find_entry(ai->building_name(kind));
        if (ai->part->FUN_004cf900()->index_of(entry) >= 0)
            return 1;
    }
    return 0;
}

void PartAi::FUN_0057c160()
{
    if (!(features & 0x40000000))
        return;
    int count = buildings_of_kind(part, 0x11)
        + (buildings_of_kind(part, 0x12) + buildings_of_kind(part, 0x13)
           + buildings_of_kind(part, 0x14)) * 2
        + buildings_of_kind(part, 0x15) + buildings_of_kind(part, 0x16);
    if (size_of(*part->buildings_slot()) > count * 2) {
        int kind = next_random() % 6 + 0x11;
        if (may_build(this, kind)) {
            want_building(kind, -1, -1, -1, 0);
            return;
        }
        for (int i = 0; i < 6; i++)
            if (may_build_inline(this, i + 0x11)) {
                want_building(i + 0x11, -1, -1, -1, 0);
                return;
            }
    }
}

extern "C" void __stdcall FUN_005488c0(int x, int y, int layer, CountedObject **out);

// A tile shown while they are
static __forceinline void show_tile(int x, int y)
{
    if (DAT_009da988)
        g_tiles[y][x] = g_tiles[y][x] & 0xf87fffff | 0x400000;
}

// An enemy kept in its field_ac, unless it's there
static __forceinline void add_enemy(PartAi *ai, CountedObject *object)
{
    for (int i = 0; i < ai->field_ac.count; i++)
        if (object == ai->field_ac.elements[i])
            return;
    add(&ai->field_ac, object);
}

void PartAi::FUN_0057be70(Building *building)
{
    int building_x = high_byte(building->position.x);
    int building_y = high_byte(building->position.y);
    for (int dx = -3; dx < 3; dx++)
        for (int dy = -3; dy < 3; dy++) {
            if (!building->FUN_00548850(dx, dy))
                continue;
            for (int by_x = -2; by_x <= 2; by_x++)
                for (int by_y = -2; by_y <= 2; by_y++) {
                    int x = building_x + dx + by_x;
                    int y = building_y + dy + by_y;
                    show_tile(x, y);
                    CountedObject *object = 0;
                    FUN_005488c0(x, y, 0, &object);
                    if (object && IS_A(object, OBJECT_ACTIVE)) {
                        PlayerPart *part = ((MapObject *)object)->player_part();
                        if (this->part->is_enemy(part)) {
                            add_enemy(this, object);
                            if (field_1c8 & 2)
                                for (int i = 0; i < 6; i++)
                                    if (may_build_inline(this, i + 0x11)) {
                                        want_building(i + 0x11, i + 0x11,
                                                      high_byte(building->position.x),
                                                      high_byte(building->position.y), 0);
                                        break;
                                    }
                        }
                    }
                    if (object)
                        object->give_up();
                }
        }
}

// The part's building of a number, or 0, the walk out of line
static __forceinline Building *numbered_by_call(PlayerPart *part, int number)
{
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i)) {
        Building *building = building_at(&list->array, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

// A position in tiles
static __forceinline void tile_at(Position *point, const Position &position)
{
    point->x = position.x;
    point->y = position.y;
    point->x = high_byte(point->x);
    point->y = high_byte(point->y);
    point->z = 0;
}

void PartAi::FUN_00578850(Position *point)
{
    Building *building;
    if (!(building = numbered_by_call(part, 0x10000))
        && !(building = numbered_by_call(part, 0x80000))
        && !(building = numbered_by_call(part, 0x60000))) {
        ObjectArray **list = part->buildings_slot();
        int first = -1;
        if (List<ByDeleting>::next_live_at(*list, first)) {
            tile_at(point, building_at(list, first)->position);
            return;
        }
        for (int i = 0; i < field_48.count; i++)
            if (!(field_48.elements[i]->flags & 2)) {
                List<ByDeleting>::remove_at(&field_48, i);
                i--;
            }
    if (field_48.count == 0) {
        Level *level = part->get_level();
        int number = part->player_number;
        int x, y;
        if (level->header.starting_points[number].field_4 & 1) {
            x = level->header.starting_points[number].field_0 + level->edges.left;
            y = level->header.starting_points[number].field_1 + level->edges.top;
        } else {
            x = (level->edges.left + level->edges.right) / 2;
            y = (level->edges.top + level->edges.bottom) / 2;
        }
        point->x = x;
        point->y = y;
        point->z = 0;
    } else
        tile_at(point, ((MapObject *)field_48.elements[0])->position);
    } else
        tile_at(point, building->position);
}

// How many of a role it has ordered and wants, and its builders
static __forceinline int role_count(PartAi *ai, int role)
{
    int have = ai->field_c0.count;
    int ordered = 0;
    int i;
    for (i = 0; i < ai->field_30.count; i++)
        if (ai->field_30.elements[i].field_4 == role)
            ordered++;
    for (i = 0; i < ai->field_1e4.count; i++)
        if (ai->field_1e4.elements[i].field_4 == role)
            ordered++;
    return ordered + have;
}

// MFC's Add, inline
template <class A, class E>
static __forceinline void add_plain(A *array, const E &entry)
{
    int index = array->count;
    array_set_size(array, index + 1);
    array->elements[index] = entry;
}

// A unit of a role wanted
static __forceinline void want_unit(PartAi *ai, int role)
{
    Type_0057d6b0 unit;
    unit.field_4 = role;
    unit.field_0 = -1;
    add_plain(&ai->field_1e4, unit);
}

void PartAi::FUN_00580330()
{
    if (!(ai_flags & 2))
        return;
    if (part->player->FUN_0046def0()->FUN_005759f0(0xc, 0) == -1)
        return;
    int i;
    for (i = 0; i < field_c0.count; i++)
        if (!(field_c0.elements[i]->flags & 2)) {
            List<Inline>::remove_at(&field_c0, i);
            i--;
        }
    int wanted = (size_of(*part->buildings_slot()) + 8) / 8;
    if (!(features & 0x10000))
        return;
    if (role_count(this, 0xc) < wanted)
        want_unit(this, 0xc);
}

// --- the regions about a building ----------------------------------------------------------

extern "C" Class_0073ac10 DAT_009d0950; // the regions the present search has seen
extern "C" BYTE DAT_009d0948;           // bit 0: that map ended

// Whether there's a way from one region to another
extern "C" WORD __stdcall region_distance(Counted *from, Counted *to);

extern "C" void FUN_0057eb20()
{
    if (!(DAT_009d0948 & 1)) {
        DAT_009d0948 |= 1;
        DAT_009d0950.destruct();
    }
}

extern "C" void FUN_0057eae0()
{
    set_vftable(&DAT_009d0950, &Class_0073ac10::vftable);
    DAT_009d0950.field_4 = 0;
    DAT_009d0950.field_8 = 17;
    DAT_009d0950.field_c = 0;
    DAT_009d0950.field_10 = 0;
    DAT_009d0950.field_14 = 0;
    DAT_009d0950.field_18 = 10;
    atexit(FUN_0057eb20);
}

Class_0073ac10 *Class_0073ac10::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The region of the first kind of movement a tile is in, or 0
static __forceinline Counted *region_at(int x, int y, int layer)
{
#ifdef PORT
    int number = region_number_at(x, y, layer, 0);
#else
    int number = DAT_0089c8a0[layer][0][y][x];
#endif
    return (number ? DAT_0089a0a0[y / 16 + layer * 16][x / 16].elements[number - 1]
                   : Type_0063b4f0()).region;
}

// Whether a region can be come to from the tiles in a building's row and
// column (0: there's nowhere to go, so yes)
extern "C" int __stdcall FUN_0057ebb0(const Building *building, Counted *target)
{
    if (!target)
        return 1;
    if (!building)
        return 0;
    int x = high_byte(building->position.x);
    int y = high_byte(building->position.y);
    int layer = building->position.z >> 13;
    for (int column = x - 3; column < x + 3; column++) {
        Counted *region = region_at(column, y, layer);
        if (region && !DAT_009d0950.lookup(region)) {
            if (region == target || region_distance(region, target))
                return 1;
            DAT_009d0950.at(region) = 0;
        }
    }
    for (int row = y - 3; row < y + 3; row++) {
        Counted *region = region_at(x, row, layer);
        if (region == target)
            return 1;
        if (region && !DAT_009d0950.lookup(region)) {
            if (region_distance(region, target))
                return 1;
            DAT_009d0950.at(region) = 0;
        }
    }
    return 0;
}

// --- the tiles taken ------------------------------------------------------------------------

static __forceinline void set_taken(int tile)
{
    unsigned *word = &DAT_009d4978[tile >> 5];
    *word = *word | 1 << (tile & 31);
}

// A macro: as an inline function VC6 works the sums out once, not twice
#define TAKE_TILE(x, y)                                                                     \
    {                                                                                       \
        show_tile(x, y);                                                                    \
        set_taken((y) * 256 + (x));                                                         \
    }

void PartAi::mark_building_tiles(Building *building, int x, int y, int a)
{
    int count = 0;
    int dx, dy;
    for (dx = -3; dx < 3; dx++)
        for (dy = -3; dy < 3; dy++)
            if (building->FUN_00548850(dx, dy))
                count++;
    if (count == 1) {
        // one tile: those about it
        for (dx = -3; dx < 3; dx++)
            for (dy = -3; dy < 3; dy++)
                if (building->FUN_00548850(dx, dy))
                    for (int i = -1; i <= 1; i++)
                        for (int j = -1; j <= 1; j++)
                            TAKE_TILE(x + dx + i, y + dy + j)
        return;
    }
    int is_4 = a == 4;
    int is_6 = a == 6;
    int is_8 = a == 8;
    int wide = (is_6 || is_8) && part->player->race == RACE_UCS;
    for (dx = -3; dx < 3; dx++)
        for (dy = -3; dy < 3; dy++) {
            if (!building->FUN_00548850(dx, dy))
                continue;
            int i, j;
            if (is_4) {
                for (i = 0; i <= 1; i++)
                    for (j = -1; j <= 0; j++)
                        TAKE_TILE(x + dx + i, y + dy + j)
            } else if (wide) {
                for (i = -4; i <= 4; i++)
                    for (j = -4; j <= 4; j++)
                        TAKE_TILE(x + dx + i, y + dy + j)
            } else if (is_6) {
                for (j = -2; j <= 2; j++)
                    TAKE_TILE(x + dx, y + dy + j)
            } else if (is_8) {
                if (building->building_kind == BUILDING_MINE_LC) {
                    set_taken((y + dy) * 256 + x + dx);
                } else
                    for (j = -2; j <= 2; j++)
                        TAKE_TILE(x + dx, y + dy + j)
            } else
                for (i = -2; i <= 2; i++)
                    for (j = -2; j <= 2; j++)
                        TAKE_TILE(x + dx + i, y + dy + j)
        }
}

// Whether a tile a building would stand on is taken
static __forceinline int is_blocked(Building *building, int x, int y)
{
    for (int dx = -3; dx <= 3; dx++)
        for (int dy = -3; dy <= 3; dy++)
            if (building->FUN_00548850(dx, dy) && is_taken((y + dy) * 256 + x + dx))
                return 1;
    return 0;
}

// The resources in the 7 by 7 tiles about a point a mine can stand at, and
// the point moved, a tile at a time, while that takes in a row with some
// for one with none; 0 if it can't stand there
extern "C" int __stdcall FUN_0057e3b0(Building *building, int *x, int *y)
{
    Inline_004127b0 position;
    position.field_0 = *x;
    position.field_2 = *y;
    position.field_4 = 0;
    if (!building->FUN_00428600((Position *)&position, 0, 0))
        return 0;
    int sum = 0;
    int i;
    for (i = *x - 3; i <= *x + 3; i++)
        for (int j = *y - 3; j <= *y + 3; j++)
            sum += g_resources[j][i];
    for (;;) {
        int lost = 0, gained = 0, left = 0, right = 0;
        for (i = -3; i <= 3; i++) {
            lost += g_resources[*y - 3][*x + i];
            gained += g_resources[*y + 4][*x + i];
        }
        position.field_0 = *x;
        position.field_2 = *y + 1;
        if (lost == 0 && gained > 0
            && building->FUN_00428600((Position *)&position, 0, 0)
            && !is_blocked(building, *x, *y + 1)) {
            ++*y;
            continue;
        }
        lost = 0;
        gained = 0;
        for (i = -3; i <= 3; i++) {
            gained += g_resources[*y - 4][*x + i];
            lost += g_resources[*y + 3][*x + i];
        }
        position.field_2 = *y - 1;
        if (gained > 0 && lost == 0
            && building->FUN_00428600((Position *)&position, 0, 0)
            && !is_blocked(building, *x, *y - 1)) {
            --*y;
            continue;
        }
        for (i = -3; i <= 3; i++) {
            left += g_resources[*y + i][*x - 3];
            right += g_resources[*y + i][*x + 4];
        }
        position.field_0 = *x + 1;
        position.field_2 = *y;
        if (left == 0 && right > 0
            && building->FUN_00428600((Position *)&position, 0, 0)
            && !is_blocked(building, *x + 1, *y)) {
            ++*x;
            continue;
        }
        lost = 0;
        gained = 0;
        for (i = -3; i <= 3; i++) {
            gained += g_resources[*y + i][*x - 4];
            lost += g_resources[*y + i][*x + 3];
        }
        position.field_0 = *x - 1;
        if (gained > 0 && lost == 0
            && building->FUN_00428600((Position *)&position, 0, 0)
            && !is_blocked(building, *x - 1, *y)) {
            --*x;
            continue;
        }
        break;
    }
    if (is_blocked(building, *x, *y))
        return 0;
    return sum;
}

// --- its builders, transporters and defences ----------------------------------------------------

// The region of a unit's kind of movement it's in, or 0
static __forceinline Counted *region_of(MapObject *unit)
{
    int layer = unit->position.z >> 13;
    int y = high_byte(unit->position.y);
    int x = high_byte(unit->position.x);
    const unsigned &kind = movement_of(unit);
    const BYTE &number = DAT_0089c8a0[layer][kind & 1][y][x];
    return (number ? DAT_0089a0a0[y / 16 + layer * 16][x / 16].elements[number - 1]
                   : Type_0063b4f0()).region;
}

// Two held objects changed about
static __forceinline void swap_held(CountedObject *&a, CountedObject *&b)
{
    Held_0073d150 moved;
    moved.field_0 = a;
    if (moved.field_0)
        ++moved.field_0->references;
    assign_held(a, b);
    assign_held(b, moved.field_0);
}

// How many of a role are ordered and wanted, and how many it has
static __forceinline int role_count(PartAi *ai, int role, const VehicleArray &owned)
{
    int have = owned.count;
    int ordered = 0;
    int i;
    for (i = 0; i < ai->field_30.count; i++)
        if (ai->field_30.elements[i].field_4 == role)
            ordered++;
    for (i = 0; i < ai->field_1e4.count; i++)
        if (ai->field_1e4.elements[i].field_4 == role)
            ordered++;
    return ordered + have;
}

static __forceinline int ordered_count(PartAi *ai, int role)
{
    int ordered = 0;
    int i;
    for (i = 0; i < ai->field_30.count; i++)
        if (ai->field_30.elements[i].field_4 == role)
            ordered++;
    for (i = 0; i < ai->field_1e4.count; i++)
        if (ai->field_1e4.elements[i].field_4 == role)
            ordered++;
    return ordered;
}

// A unit of a role wanted, SetSize out of line
static __forceinline void add_called(Class_0073ab70 *array, const Type_0057d6b0 &unit)
{
    int index = array->count;
    array->resize(index + 1);
    array->elements[index] = unit;
}
static __forceinline void add_unit(PartAi *ai, int role, int kind)
{
    Type_0057d6b0 unit;
    unit.field_4 = role;
    unit.field_0 = kind;
    add_called(&ai->field_1e4, unit);
}

// MFC's RemoveAt with a count of one, as a function given the array (as a
// member, src/lists.h's, VC6 takes other registers here)
template <class A>
static __forceinline void remove_plain(A *array, int index)
{
    int move = array->count - (index + 1);
    CountedObject **gone = &array->elements[index];
    for (int count = 1; count; count--, gone++)
        ByDestructor::let_go(gone);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

void PartAi::FUN_0057fc50()
{
    int count = 0;
    for (int i = 0; i < field_48.count; i++) {
        if (!(field_48.elements[i]->flags & 2) || field_48.elements[i]->flags & 0x4000000) {
            remove_plain(&field_48, i);
            i--;
        } else if (region_of((MapObject *)field_48.elements[i]))
            count++;
        else if (i == 0 && field_48.count > 1) {
            // The first is the one 0x57afd0 tries: another in its place
            swap_held(field_48.elements[0], field_48.elements[1]);
            i = -1;
        }
    }
    if (features & 0x8000 && ai_flags & 2 && ordered_count(this, 7) + count < 2)
        want_unit(this, 7);
}

void PartAi::FUN_00581a30()
{
    int units = 0;
    for (int unit = 0; unit < field_14c.count; unit++)
        units += ((UnitList *)field_14c.elements[unit])->units.count;
    units += FUN_00586250(&field_1b0) + FUN_00586250(&field_188) + FUN_00586250(&field_174);
    int wanted = (units + 9) / 10;
    int count = buildings_of_kind(part, 0x10);
    if (count) {
        if (features & 0x100 && role_count(this, 6, field_84) < 2) {
            add_unit(this, 6, 0x10);
            ai_flags &= ~8;
        } else
            ai_flags |= 8;
        int i;
        // (the original's: the one moved down to a removed one's place isn't
        // looked at)
        for (i = 0; i < field_84.count; i++)
            if (!(field_84.elements[i]->flags & 2))
                List<ByDestructor>::remove_at(&field_84, i);
    }
    if (features & 0x80 && count < (wanted + 4) / 5) {
        want_building(0x10, -1, -1, -1, 0);
        ai_flags &= ~4;
        return;
    }
    ai_flags |= 4;
}

static __forceinline int at_most(int value, int limit)
{
    return value < limit ? value : limit;
}

// Its enemy's part in the level (0x580650, inline)
static __forceinline PlayerPart *enemy_of(PartAi *ai)
{
    if (ai->field_ec >= 0 && ai->features & 0x8000000) {
        Level *level = ai->part->get_level();
        Player *enemy = g_players[ai->field_ec];
        return enemy->part_in(level_index(level));
    }
    return 0;
}

void PartAi::FUN_00581de0()
{
    if (features & 0x1000000) {
        int count = buildings_of_kind(part, 0xb) + buildings_of_kind(part, 0xd);
        int wanted = 0;
        PlayerPart *enemy = enemy_of(this);
        if (enemy) {
            wanted = at_most(enemy->get_ai()->FUN_005785a0(0xd), 2)
                + enemy->get_ai()->FUN_005785a0(0xb);
        }
        if (!wanted)
            wanted = 1;
        if (count < wanted) {
            want_building(0xd, -1, -1, -1, 0);
            want_building(0xb, -1, -1, -1, 0);
        }
    }
    if (features & 0x2000000) {
        int count = buildings_of_kind(part, 0xc) + buildings_of_kind(part, 0xd);
        int wanted = 0;
        PlayerPart *enemy = enemy_of(this);
        if (enemy) {
            wanted = enemy->get_ai()->FUN_005785a0(0xd)
                + enemy->get_ai()->FUN_005785a0(0xc);
        }
        if (wanted <= 1)
            wanted = 2;
        if (count < wanted) {
            want_building(0xd, -1, -1, -1, 0);
            want_building(0xc, -1, -1, -1, 0);
        }
    }
    if (features & 0x4000000) {
        int count = buildings_of_kind(part, 0xe);
        int wanted = 0;
        PlayerPart *enemy = FUN_00580650();
        if (enemy)
            wanted = enemy->get_ai()->FUN_005785a0(0xe);
        if (count < wanted)
            want_building(0xe, -1, -1, -1, 0);
    }
}

// What a building of its or a unit aims at, kept in its field_ac
static __forceinline CountedObject *aim_of(CountedObject *unit)
{
    return ((CActive *)unit)->FUN_0040de10();
}

static __forceinline int is_unit_101(CountedObject *object)
{
    return IS_A(object, OBJECT_ACTIVE);
}

// The best shield the part's player has for a building
static __forceinline int shield_for(PlayerPart *part, Building *building)
{
    return part->player->get_research()->FUN_0052d690(building->entry_id);
}

void PartAi::FUN_0057c510(int a)
{
    if (!(features & 0x2000))
        return;
    if (!a)
        set_size(&field_ac, 0, (ByDeleting *)0);
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Building *building = building_at(list, i);
        FUN_0057be70(building);
        CountedObject *aim = building->FUN_0040de10();
        if (aim && is_unit_101(aim)) {
            if (field_1c8 & 0x40) {
                int shield = shield_for(part, building);
                if (shield != building->shield_entry) {
                    UnitCommand *command = make_command(0x158);
                    command->field_18 = shield;
                    hold(command->target_object, (CountedObject *)building);
                    building->player_part()->FUN_004c96e0(command);
                    release(command);
                }
            }
            add_enemy(this, aim);
        }
    }
    for (i = 0; i < field_5c.count; i++) {
        CountedObject *aim = aim_of(field_5c.elements[i]);
        if (aim && is_unit_101(aim))
            add_enemy(this, aim);
    }
    for (i = 0; i < field_48.count; i++) {
        CountedObject *aim = aim_of(field_48.elements[i]);
        if (aim && is_unit_101(aim))
            add_enemy(this, aim);
    }
    if (field_ac.count > 0) {
        // The first attacked by its groups
        UnitCommand *command = make_command(COMMAND_ATTACK);
        command->parameters[0] = 0;
        command->parameters[1] = 0;
        command->parameters[2] = 0;
        hold(command->target_object, field_ac.elements[0]);
        if (part->player->field_4c != 2) {
            UnitListArray **groups = part->FUN_004cc930();
            int n = -1;
            while (List<ByDeleting>::next_live_at(*groups, n))
                if ((*groups)->elements[n]->native_flags & 0x40000000)
                    (*groups)->elements[n]->FUN_004c2820(command);
        } else if (field_188.count) {
            int n;
            for (n = 0; n < field_188.count; n++)
                field_188.elements[n]->FUN_004c2820(command);
            if (a)
                for (n = 0; n < field_14c.count; n++)
                    field_14c.elements[n]->FUN_004c2820(command);
        }
        release(command);
    }
    for (i = 0; i < field_104.count; i++)
        if (field_188.count > i + 1) {
            UnitCommand *command = make_command(COMMAND_MOVE);
            command->parameters[0] = (BYTE)field_104.elements[i].x;
            command->parameters[1] = (BYTE)field_104.elements[i].y;
            command->parameters[2] = (BYTE)field_104.elements[i].z;
            field_188.elements[i + 1]->give_command(command);
            release(command);
        }
}

// --- a level gone -------------------------------------------------------------------------------

static __forceinline int is_in(CountedObject *object, Level *level)
{
    return ((CActive *)object)->player_part()->get_level() == level;
}

// The objects of an array that are in the level let go of
template <class A, class Release>
static __forceinline void forget(A *array, Level *level, Release *)
{
    int i = 0;
    while (i < array->count) {
        if (array->elements[i] && is_in(array->elements[i], level))
            List<Release>::remove_at(array, i);
        else
            i++;
    }
}

static __forceinline void remove_order(Class_0073ab60 *array, int index)
{
    int move = array->count - (index + 1);
    Type_0058f7a0 *gone = &array->elements[index];
    for (int count = 1; count; count--, gone++)
        gone->~Type_0058f7a0();
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

void PartAi::FUN_00579ca0(Level *level)
{
    forget(&field_48, level, (ByDeleting *)0);
    forget(&field_5c, level, (ByDeleting *)0);
    forget(&field_70, level, (ByDeleting *)0);
    forget(&field_84, level, (ByDestructor *)0);
    forget(&field_98, level, (ByDestructor *)0);
    forget(&field_ac, level, (ByDestructor *)0);
    forget(&field_c0, level, (ByDestructor *)0);
    forget(&field_d4, level, (Inline *)0);
    int i = 0;
    while (i < field_1f8.count) {
        if (field_1f8.elements[i].field_0 && is_in(field_1f8.elements[i].field_0, level)
            || field_1f8.elements[i].field_4
                && ((UnitCommand *)field_1f8.elements[i].field_4)->target_object
                && ((CActive *)((UnitCommand *)field_1f8.elements[i].field_4)->target_object)
                    ->player_part()
                && is_in(((UnitCommand *)field_1f8.elements[i].field_4)->target_object, level))
            remove_order(&field_1f8, i);
        else
            i++;
    }
    i = 0;
    while (i < field_20c.count) {
        if (field_20c.elements[i] && ((CActive *)field_20c.elements[i])->player_part()
            && is_in(field_20c.elements[i], level))
            List<Inline>::remove_at(&field_20c, i);
        else
            i++;
    }
}

// --- places looked for ---------------------------------------------------------------------------

// The search begun from a tile
static __forceinline void begin_search(int tile)
{
    DAT_009d6978.field_2008 = 0;
    memset(&DAT_009d8988, 0, sizeof DAT_009d8988);
    DAT_009d6978.field_2004 = 0x800;
    DAT_009d6978.field_0[0x800] = tile;
}

static __forceinline void search_on(int x, int y)
{
    int tile = y * 256 + x;
    if (!DAT_009d8988.has(tile)) {
        DAT_009d8988.add(tile);
        DAT_009d6978.put(y << 16 | x);
    }
}

// The tiles about a tile to try next, in the level's
static __forceinline void search_about(int x, int y, const RECT &tiles)
{
    if (x < tiles.right)
        search_on(x + 1, y);
    if (x > tiles.left)
        search_on(x - 1, y);
    if (y < tiles.bottom)
        search_on(x, y + 1);
    if (y > tiles.top)
        search_on(x, y - 1);
    if (x < tiles.right && y < tiles.bottom)
        search_on(x + 1, y + 1);
    if (x > tiles.left && y < tiles.bottom)
        search_on(x - 1, y + 1);
    if (x < tiles.right && y > tiles.top)
        search_on(x + 1, y - 1);
    if (x > tiles.left && y > tiles.top)
        search_on(x - 1, y - 1);
}

static __forceinline RECT inside(Level *level)
{
    RECT tiles;
    int edge = level->border;
    tiles.left = level->edges.left + edge;
    tiles.right = level->edges.right - edge;
    tiles.top = level->edges.top + edge;
    tiles.bottom = level->edges.bottom - edge;
    return tiles;
}

int PartAi::FUN_00582f30(Building *object, int x, int y, int *out_x, int *out_y,
                         int (__stdcall *right)(Building *object, const int *x,
                                                const int *y),
                         int reached)
{
    DAT_009da990 = 0;
    RECT tiles = inside(part->get_level());
    FUN_005786b0();
    int from = y << 16 | x;
    for (int pass = 1; pass >= 0; pass--) {
        begin_search(from);
        do {
            int tile = DAT_009d6978.take();
            x = tile & 0xffff;
            y = tile >> 16;
            if (pass != 0 && !region_at(x, y, 0) && (g_tiles[y][x] & 0x7000) != 0x4000)
                continue;
            if (right(object, &x, &y)) {
                int comes = 0;
                if (part->player->race == RACE_LC)
                    comes = 1;
                for (int i = 0; i < field_48.count; i++) {
                    if (!(field_48.elements[i]->flags & 2))
                        continue;
                    // (the original's: both are the tile's own, not the builder's)
                    Counted *own = region_at(x, y, 0);
                    if (!own)
                        continue;
                    Counted *region = region_at(x, y, 0);
                    if (region && (own == region || region_distance(own, region))) {
                        comes = 1;
                        break;
                    }
                }
                if (!reached || comes) {
                    *out_x = x;
                    *out_y = y;
                    return 1;
                }
            }
            search_about(x, y, tiles);
        } while (DAT_009d6978.field_2004 != DAT_009d6978.field_2008);
    }
    return 0;
}

// Its starting point in the level: -1 without
static __forceinline int start_x(Level *level, int number)
{
    return level->header.starting_points[number].field_4 & 1
        ? level->header.starting_points[number].field_0 + level->edges.left : -1;
}
static __forceinline int start_y(Level *level, int number)
{
    return level->header.starting_points[number].field_4 & 1
        ? level->header.starting_points[number].field_1 + level->edges.top : -1;
}

static __forceinline void mark(PartAi *ai, Building *building, int a)
{
    ai->mark_building_tiles(building, high_byte(building->position.x), high_byte(building->position.y),
                            a);
}

// The tiles taken by its buildings, those of others that it leads to and those
// ordered; the starting point too, if asked
void PartAi::FUN_0057cbd0(int a)
{
    Level *level = part->get_level();
    MissionHeader::Start *start = &level->header.starting_points[part->player_number];
    int x = start->field_4 & 1 ? start->field_0 : -1;
    if (x >= 0)
        x += level->edges.left;
    int y = start->field_4 & 1 ? start->field_1 : -1;
    if (y >= 0)
        y += level->edges.top;
    if (field_1c8 & 0x400)
        for (int dx = -2; dx < 2; dx++)
            for (int dy = -2; dy < 2; dy++)
                TAKE_TILE(x + dx, y + dy)
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Building *building = building_at(list, i);
        mark(this, building, a);
        int kind = building->building_kind;
        if (kind == 1 || kind == 2 || kind == 0xe || kind == 0xf)
            for (int n = 0; n < building->FUN_0042efe0(); n++)
                mark(this, (Building *)building->carried.elements[n], a);
    }
    ObjectArray **others = part->FUN_004cb630();
    i = -1;
    while (List<ByDeleting>::next_live_at(*others, i)) {
        Building *building = building_at(others, i);
        Building *other = (Building *)building->field_238;
        int building_x = high_byte(building->position.x);
        int building_y = high_byte(building->position.y);
        if (other)
            mark_building_tiles(other, building_x, building_y, a);
        else
            mark_building_tiles(building, building_x, building_y, a);
    }
    Class_00730a68 *orders = part->FUN_004cb650();
    for (int n = 0; n < orders->count; n++)
        if (orders->elements[n].field_8 == part && orders->elements[n].command) {
            UnitCommand *command = orders->elements[n].command;
            Building *building
                = (Building *)make_map_object(command->field_1c, part, 1);
            command = orders->elements[n].command;
            mark_building_tiles(building, command->parameters[0], command->parameters[1], a);
            release(building);
        }
}

void PartAi::LS_00580870(int *x, int *y)
{
    Level *level = part->get_level();
    *x = start_x(level, part->player_number);
    *y = start_y(level, part->player_number);
    RECT tiles = inside(level);
    begin_search(*y << 16 | *x);
    do {
        int tile = DAT_009d6978.take();
        *x = tile & 0xffff;
        *y = tile >> 16;
        int what = g_tiles[*y][*x];
        int ground = 1 << (what & 0xf);
        if ((ground & (WORD)DAT_0073a890 || ground & DAT_0073a894) && !(what & 0x7000))
            break;
        search_about(*x, *y, tiles);
    } while (DAT_009d6978.field_2004 != DAT_009d6978.field_2008);
}

int PartAi::LS_00580da0(MapObject *unit)
{
    int players = 0;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            players++;
    Level *level = part->get_level();
    int x = start_x(level, part->player_number);
    int y = start_y(level, part->player_number);
    // (the original's: the unit's place is made 256 times as large, not the tile's)
    x = unit->position.x * 256 - x;
    if (x < 0)
        x = -x;
    y = unit->position.y * 256 - y;
    if (y < 0)
        y = -y;
    int far_off = x < y ? x / 2 + y : y / 2 + x;
    return far_off <= (players > 9) * 2 + 1;
}

int PartAi::LS_00580e60(int player)
{
    Player *owner = g_players[player];
    if (!owner)
        return 0;
    if (owner->part_in(level_index(part->get_level()))) {
        CountedObject *hero = owner->FUN_004735b0(0);
        if (!hero || LS_00580da0((MapObject *)hero))
            return 0;
        for (int i = 0; i < field_98.count; i++) {
            UnitCommand *command;
            if (((CActive *)field_98.elements[i])->LS_00557310_s310()) {
                int x, y;
                LS_00580870(&x, &y);
                command = make_command(COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT);
                command->parameters[0] = (BYTE)x;
                command->parameters[1] = (BYTE)y;
            } else {
                command = make_command(COMMAND_TRANSPORTER_GET_UNIT);
                hold(command->target_object, hero);
            }
            ((CActive *)field_98.elements[i])->give_command(command);
            release(command);
        }
    }
    return 1;
}

void PartAi::LS_005820a0()
{
    int count = 0;
    for (int i = 0; i < field_98.count; i++) {
        if (!(field_98.elements[i]->flags & 2)) {
            List<Inline>::remove_at(&field_98, i);
            i--;
        } else
            count++;
    }
    if (field_1c8 & 0x200 && ai_flags & 2 && ordered_count(this, 15) + count < 4)
        want_unit(this, 15);
}

void PartAi::LS_00583d10()
{
    int count = 0;
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i))
        if (((Building *)list->array->elements[i])->ai_number >> 16 == 0x10)
            count++;
    if (!(features & 0x200) || !count)
        return;
    int number = 0;
    for (int n = 0; n < field_84.count; n++) {
        Building *building = 0;
        ListSlot *buildings = (ListSlot *)part->buildings_slot();
        int at = -1;
        while (buildings->next(&at))
            if (((Building *)buildings->array->elements[at])->ai_number == number + 0x100000) {
                building = (Building *)buildings->array->elements[at];
                break;
            }
        number = (number + 1) % count;
        if (building && ((CActive *)field_84.elements[n])->FUN_0049bd90_s253() != building) {
            UnitCommand *command = make_command(COMMAND_SET_TRANSPORTER_SUPPLY_CENTER);
            command->parameters[0] = 0;
            command->parameters[1] = 0;
            command->parameters[2] = 0;
            hold(command->target_object, (CountedObject *)building);
            ((CActive *)field_84.elements[n])->give_command(command);
            release(command);
        }
    }
}

int PartAi::LS_00586400(CActive *vehicle, UnitListArray *first,
                        UnitListArray *second)
{
    int i;
    for (i = 0; i < first->count; i++)
        if (!first->elements[i]->LS_004c56a0() && first->elements[i]->units.count
            && !(first->elements[i]->native_flags & 0x10)) {
            vehicle->set_leader(first->elements[i], 1);
            return 1;
        }
    for (i = 0; i < second->count; i++)
        if (!second->elements[i]->LS_004c56a0() && second->elements[i]->units.count) {
            vehicle->set_leader(second->elements[i], 1);
            return 1;
        }
    for (i = 0; i < second->count; i++)
        if (!second->elements[i]->LS_004c56a0()) {
            vehicle->set_leader(second->elements[i], 1);
            return 1;
        }
    for (i = 0; i < first->count; i++)
        if (!first->elements[i]->LS_004c56a0()) {
            vehicle->set_leader(first->elements[i], 1);
            return 1;
        }
    return 0;
}

// --- what's to be built --------------------------------------------------------------------------

// One plan let go of and the rest moved down
template <class Release>
static __forceinline void remove_plan(Class_0073ab80 *array, int index, Release *)
{
    int move = array->count - index - 1;
    CountedObject **gone = &array->elements[index].field_c;
    for (int count = 1; count; count--, gone++)
        Release::let_go(gone);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

// Every player's buildings in the level, and what it has ordered, taken
static __forceinline void take_all(PartAi *ai, int kind)
{
    memset(DAT_009d4978, 0, sizeof DAT_009d4978);
    for (int i = 0; i < 16; i++) {
        Player *player = g_players[i];
        if (!player)
            continue;
        PlayerPart *part = player->part_in(ai->part->get_level_index());
        if (part)
            part->get_ai()->FUN_0057cbd0(kind);
    }
    ai->FUN_0057cbd0(kind);
}

// A kind's place not found: it isn't looked for again for 16 times
static __forceinline void count_failure(int &left)
{
    if (left < 1)
        left = 16;
    else
        left--;
}

typedef int (__stdcall *Right)(Building *object, const int *x, const int *y);

int PartAi::carry_out_plans()
{
    int plans = field_1d0.count;
    for (int i = 0; i < plans; i++) {
        Type_0058f470 *plan = &field_1d0.elements[i];
        if (plan->field_0 == 1) {
            Building *building = numbered_by_call(part, plan->field_8);
            if (!building) {
                remove_plan(&field_1d0, i, (Inline *)0);
                return 1;
            }
            int entry = building->entry_values[0xdc / 4];
            if (entry == -1) {
                remove_plan(&field_1d0, i, (Inline *)0);
                return 1;
            }
            Building *made = (Building *)make_map_object(entry, part, 1);
            if (!FUN_0057afd0(made)) {
                release(made);
                return 1;
            }
            if (building->FUN_0042efe0() >= plan->field_18) {
                remove_plan(&field_1d0, i, (Inline *)0);
                release(made);
                return 1;
            }
            int wanted = plan->field_18 - building->FUN_0042efe0();
            int asked = 0;
            for (int n = 0; n < field_1c.count; n++)
                if (field_1c.elements[n].field_c == plan->field_8 && --wanted == 0) {
                    asked = 1;
                    break;
                }
            if (asked) {
                release(made);
                continue;
            }
            Type_0057e380 pair;
            pair.field_0 = building;
            pair.field_4 = made;
            int x = high_byte(building->position.x);
            int y = high_byte(building->position.y);
            take_all(this, plan->field_8 >> 16);
            int out_x, out_y;
            if (field_220[plan->field_4] == 0
                && FUN_00582f30((Building *)&pair, x, y, &out_x, &out_y, (Right)FUN_0057e380, 1)) {
                FUN_0057ae90(plan->field_8, (WORD)out_x, (WORD)out_y);
                release(made);
                continue;
            }
            count_failure(field_220[plan->field_4]);
            remove_plan(&field_1d0, i, (Inline *)0);
            release(made);
            return 1;
        } else if (plan->field_0 == 0) {
            int entry = g_parameters.find_entry(building_name(plan->field_4));
            if (numbered_by_call(part, plan->field_8)) {
                remove_plan(&field_1d0, i, (ByDestructor *)0);
                return 1;
            }
            int ordered = 0;
            for (int n = 0; n < field_8.count; n++)
                if (field_8.elements[n].field_c == plan->field_8) {
                    ordered = 1;
                    break;
                }
            if (ordered)
                continue;
            Building *made = (Building *)make_map_object(entry, part, 1);
            if (!FUN_0057afd0(made)) {
                release(made);
                return 1;
            }
            Inline_004127b0 point;
            if (plan->field_10 != -1 && plan->field_14 != -1) {
                point.field_0 = plan->field_10;
                point.field_2 = plan->field_14;
                // The second race's kind 1 stands on its tile either way
                if (plan->field_4 == 1 && part->player->race == RACE_ED) {
                    point.field_0--;
                    point.field_4 = 0;
                    DAT_009da990 = 0;
                    if (can_stand(made, (Position *)&point, 0)) {
                        FUN_0057b1c0(point.field_0, point.field_2, entry, plan->field_8);
                        release(made);
                        return 1;
                    }
                    point.field_0 = plan->field_10;
                    point.field_2 = plan->field_14 + 1;
                    DAT_009da990 = 1;
                    if (can_stand(made, (Position *)&point, 1)) {
                        FUN_0057b1c0(point.field_0, point.field_2, entry, plan->field_8);
                        release(made);
                        return 1;
                    }
                }
            } else if (plan->field_8 >> 16 == 7 && plan->field_8 - 0x70000 > 0) {
                // The kind 7 by the kind 6 of its number
                Building *building = numbered_by_call(part, plan->field_8 - 0x10000);
                if (building) {
                    point.field_0 = high_byte(building->position.x);
                    point.field_2 = high_byte(building->position.y);
                } else
                    FUN_00578850((Position *)&point);
            } else if (field_1c8 & 4) {
                Level *level = part->get_level();
                int number = part->player_number;
                if (level->header.starting_points[number].field_4 & 1) {
                    point.field_0 = level->header.starting_points[number].field_0 + level->edges.left;
                    point.field_2 = level->header.starting_points[number].field_1 + level->edges.top;
                } else {
                    point.field_0 = (level->edges.right + level->edges.left) / 2;
                    point.field_2 = (level->edges.bottom + level->edges.top) / 2;
                }
                point.field_4 = 0;
            } else
                FUN_00578850((Position *)&point);
            if (DAT_009da988) {
                for (int x = 0; x < 256; x++)
                    for (int y = 0; y < 256; y++)
                        g_tiles[y][x] &= 0xf83fffff;
            }
            take_all(this, plan->field_8 >> 16);
            if (field_220[plan->field_4] == 0) {
                Right right;
                if (made->building_kind == BUILDING_MINE || made->building_kind == BUILDING_MINE_LC
                    || made->building_kind == BUILDING_MINE_TRANSPORT_LC)
                    right = (Right)FUN_0057e3b0;
                else
                    right = (Right)FUN_0057e240;
                int out_x, out_y;
                if (FUN_00582f30(made, point.field_0, point.field_2, &out_x, &out_y, right, 1)) {
                    FUN_0057b1c0(out_x, out_y, entry, plan->field_8);
                    release(made);
                    return 1;
                }
            }
            count_failure(field_220[plan->field_4]);
            remove_plan(&field_1d0, i, (Inline *)0);
            release(made);
            return 1;
        }
    }
    return 0;
}

// --- what brings money in ------------------------------------------------------------------------

static __forceinline int count_of_kind(PlayerPart *part, int kind)
{
    int count = 0;
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i))
        if (building_at(&list->array, i)->ai_number >> 16 == kind)
            count++;
    return count;
}

// The same of those that say so (0x423600)
static __forceinline int working_of_kind(PlayerPart *part, int kind)
{
    int count = 0;
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i))
        if (building_at(&list->array, i)->ai_number >> 16 == kind
            && building_at(&list->array, i)->FUN_00423600())
            count++;
    return count;
}

// As many as its enemy has of the kinds 8 and 7, two at least and three for
// the third race; one without a unit for the others
static __forceinline int wanted_mines(PartAi *ai)
{
    int wanted;
    PlayerPart *enemy = ai->FUN_00580650();
    if (!enemy)
        wanted = 2;
    else {
        wanted = enemy->get_ai()->FUN_005785a0(8);
        wanted += enemy->get_ai()->FUN_005785a0(7);
        if (wanted < 2)
            wanted = 2;
    }
    if (wanted < 3 && ai->part->player->race == RACE_LC)
        wanted = 3;
    if (ai->part->player->race != RACE_LC && ai->field_5c.count == 0)
        wanted = 1;
    return wanted;
}

// A command about a building, at no place
static __forceinline UnitCommand *command_about(int type, Building *building)
{
    UnitCommand *command = make_command(type);
    command->parameters[0] = 0;
    command->parameters[1] = 0;
    command->parameters[2] = 0;
    hold(command->target_object, (CountedObject *)building);
    return command;
}

// One to a unit
static __forceinline void send_to(CountedObject *unit, int type, Building *building)
{
    UnitCommand *command = command_about(type, building);
    ((CActive *)unit)->give_command(command);
    release(command);
}

// And to one in a list, looked up once the command is made
static __forceinline void send_to(const VehicleArray &units, int index, int type,
                                  Building *building)
{
    UnitCommand *command = command_about(type, building);
    ((CActive *)units.elements[index])->give_command(command);
    release(command);
}

void PartAi::FUN_00581020()
{
    int i;
    switch (part->player->race) {
    case 3:
        if (features & 0x10) {
            if (working_of_kind(part, 8) < wanted_mines(this)) {
                want_building(8, -1, 0xff, -1, 0);
                ai_flags = ai_flags & ~1 | 2;
                return;
            }
        }
        ai_flags |= 3;
        return;
    case 2: {
        int mines = working_of_kind(part, 6);
        int refineries = count_of_kind(part, 7);
        if (features & 0x10) {
            if (mines < wanted_mines(this)) {
                want_building(6, -1, -1, -1, 0xff);
                ai_flags &= ~1;
            }
            if (mines && refineries)
                ai_flags |= 1;
            int ordered = 0;
            for (i = 0; i < field_8.count; i++)
                if (field_8.elements[i].field_c >> 16 == 7)
                    ordered++;
            if (ordered + refineries < mines) {
                want_building(7, -1, -1, -1, 0xff);
                ai_flags &= ~1;
            }
        }
        // (the original's: the one moved down to a removed one's place isn't
        // looked at)
        for (i = 0; i < field_5c.count; i++)
            if (!(field_5c.elements[i]->flags & 2))
                List<ByDestructor>::remove_at(&field_5c, i);
        if (features & 0x20) {
            if (ordered_count(this, 0) + field_5c.count < refineries * 2) {
                add_unit(this, 0, 7);
                ai_flags &= ~2;
            } else if (field_5c.count > 0)
                ai_flags |= 2;
        } else
            ai_flags |= 2;
        if (!(features & 0x40) || mines < 1 || refineries < 1)
            return;
        int mine = 0;
        int refinery = 0;
        for (i = 0; i < field_5c.count; i++) {
            Building *from = numbered_by_call(part, mine + 0x60000);
            Building *to = numbered_by_call(part, refinery + 0x70000);
            mine = (mine + 1) % mines;
            refinery = (refinery + 1) % refineries;
            if (((CActive *)field_5c.elements[i])->FUN_0049bd90_s209() != to)
                send_to(field_5c, i, 0x1c, to);
            if (((CActive *)field_5c.elements[i])->FUN_0049bd90_s204() != from)
                send_to(field_5c, i, 0x1a, from);
        }
        return;
    }
    case 1: {
        int refineries = count_of_kind(part, 7);
        if (features & 0x10 && refineries < wanted_mines(this)) {
            want_building(7, -1, 0xff, -1, 0);
            ai_flags &= ~1;
        } else
            ai_flags |= 1;
        for (i = 0; i < field_5c.count; i++)
            if (!(field_5c.elements[i]->flags & 2))
                List<ByDeleting>::remove_at(&field_5c, i);
        if (features & 0x20) {
            if (ordered_count(this, 1) + field_5c.count < refineries * 4) {
                add_unit(this, 1, 7);
                ai_flags &= ~2;
            } else if (field_5c.count > 0)
                ai_flags |= 2;
        } else
            ai_flags |= 2;
        if (!(features & 0x40) || refineries < 1)
            return;
        int refinery = 0;
        for (i = 0; i < field_5c.count; i++) {
            Building *to = numbered_by_call(part, refinery + 0x70000);
            refinery = (refinery + 1) % refineries;
            if (((CActive *)field_5c.elements[i])->FUN_0049bd90_s183() != to)
                send_to(field_5c, i, 0x1c, to);
        }
        return;
    }
    }
}

// --- the groups sent out -------------------------------------------------------------------------

// Something of the enemy's in the level: a building of a kind (any for -1),
// the first of the list, or 0
static __forceinline Building *enemy_building(PartAi *ai, int kind)
{
    Player *enemy = g_players[ai->field_ec];
    Level *level = ai->part->get_level();
    if (!enemy)
        return 0;
    ListSlot *list =
        (ListSlot *)enemy->part_in(level_index(level))->buildings_slot();
    int i = -1;
    while (list->next(&i)) {
        Building *building = building_at(&list->array, i);
        if (building->building_kind == kind || kind < 0)
            return building;
    }
    return 0;
}

// A group's command, and that it's on its way
static __forceinline void send_groups(UnitListArray *groups, UnitCommand *command)
{
    for (int i = 0; i < groups->count; i++)
        if (groups->elements[i]->units.count) {
            groups->elements[i]->give_command(command);
            groups->elements[i]->native_flags |= 0x10;
        }
}

static __forceinline void tell_groups(UnitListArray *groups, int type)
{
    UnitCommand *command = make_command(type);
    for (int i = 0; i < groups->count; i++)
        if (groups->elements[i]->units.count)
            groups->elements[i]->give_command(command);
    release(command);
}

// Whether the first of some groups has its share of units
static __forceinline int is_full(const UnitListArray *groups, int most, int share)
{
    return groups->count && groups->elements[0]->units.count >= most / share;
}

// Of no use on the first pass if there's no way to it
static __forceinline Building *if_reached(Building *target, Counted *region,
                                          int pass)
{
    if (pass && (!region || !FUN_0057ebb0(target, region)))
        return 0;
    return target;
}

static __forceinline void to_tile(UnitCommand *command, const Building *target)
{
    command->parameters[0] = high_byte(target->position.x);
    command->parameters[1] = high_byte(target->position.y);
    command->parameters[2] = (BYTE)(target->position.z >> 13);
}

extern "C" int __stdcall FUN_00565a50(int x, int y, int layer, int *to_x, int *to_y, int *to_layer,
                                      unsigned kind);

void PartAi::FUN_0057f040()
{
    if (!(features & 0x4000))
        return;
    FUN_0057e850();
    FUN_00580b30();
    if (field_ec < 0)
        return;
    int share = 1;
    if (features & 0x10000000)
        share = 2;
    int at_limit = 0;
    if (part->player->LS_0054c0a0()) {
        Player *player = part->player;
        int limit = player->FUN_006320b0();
        if (player->FUN_004734c0() < limit / 10)
            at_limit = 1;
    }
    if ((is_full(&field_14c, field_140, share) || is_full(&field_174, field_148, share)
         || is_full(&field_160, field_144, share))
            && (!(next_random() & 7) || features & 0x10000000)
        || at_limit) {
        DAT_009d0950.remove_all();
        Counted *region = 0;
        UnitList *group = field_14c.elements[0];
        if (group->units.count) {
            int layer = group->FUN_004c6770();
            int y = group->FUN_004c6750();
            int x = group->FUN_004c6730();
            region = region_at(x, y, layer);
        }
        while (field_20c.count && !(field_20c.elements[0]->flags & 2))
            List<ByDestructor>::remove_at(&field_20c, 0);
        // First only what the first group can come to, then anything
        Building *target = 0;
        for (int pass = 1; pass >= 0; pass--) {
            if (target)
                break;
            if (field_20c.count)
                target = if_reached((Building *)field_20c.elements[0], region, pass);
            // (the original's: with kinds to look for, that one isn't kept)
            for (int i = 0; i < field_2b0.count; i++) {
                target = if_reached(enemy_building(this, field_2b0.elements[i]), region, pass);
                if (target)
                    break;
            }
            if (!target)
                target = enemy_building(this, 1);
            target = if_reached(target, region, pass);
            if (!target)
                target = enemy_building(this, 2);
            target = if_reached(target, region, pass);
            if (!target)
                target = enemy_building(this, -1);
            target = if_reached(target, region, pass);
        }
        if (!target) {
            // One of its units
            Player *enemy = g_players[field_ec];
            Level *level = part->get_level();
            if (enemy) {
                VehicleArray **units = enemy->part_in(level_index(level))->FUN_004cd390();
                int i = -1;
                if (List<ByDestructor>::next_live(*units, i))
                    target = (Building *)(*units)->elements[0];
            }
        }
        if (target) {
            UnitCommand *command = make_command(COMMAND_MOVE);
            to_tile(command, target);
            field_2a8.x = command->parameters[0];
            field_2a8.y = command->parameters[1];
            field_2a8.z = command->parameters[2];
            send_groups(&field_14c, command);
            send_groups(&field_174, command);
            send_groups(&field_160, command);
            if (features & 0x10000000) {
                UnitCommand *second = make_command(COMMAND_MOVE);
                to_tile(second, target);
                send_groups(&field_188, second);
                send_groups(&field_1b0, second);
                send_groups(&field_19c, second);
                release(second);
            }
            release(command);
        }
        features &= ~0x10000000;
    }
    if (field_1c8 & 0x400 && !LS_00580e60(field_ec) && !LS_00580e60(part->player_number)) {
        // Its enemy's hero or its own not fetched: an ally's, else anyone's
        int fetched = 0;
        int i;
        for (i = 0; i < 16; i++) {
            Player *player = g_players[i];
            if (!player)
                continue;
            PlayerPart *part = player->part_in(level_index(this->part->get_level()));
            if (part && this->part->player->field_48 & part->player->player_bit
                && (fetched = LS_00580e60(i)) != 0)
                break;
        }
        if (fetched)
            for (i = 0; i < 16; i++) {
                Player *player = g_players[i];
                if (player && player->part_in(level_index(part->get_level()))
                    && LS_00580e60(i))
                    break;
            }
    }
    if (field_14c.count && field_14c.elements[0]->units.count
        && field_2a8.x != (WORD)0x8000) {
        int x = field_14c.elements[0]->FUN_004c6730();
        int y = field_14c.elements[0]->FUN_004c6750();
        int layer = field_14c.elements[0]->FUN_004c6770();
        int to_x = (short)field_2a8.x;
        int to_y = (short)field_2a8.y;
        int to_layer = (short)field_2a8.z;
        int there = FUN_00565a50(x, y, layer, &to_x, &to_y, &to_layer, 0);
        Inline_004127b0 home;
        FUN_00578850((Position *)&home);
        to_x = home.field_0;
        to_y = home.field_2;
        to_layer = home.field_4;
        int back = FUN_00565a50(x, y, layer, &to_x, &to_y, &to_layer, 0);
        if (there < back) {
            int far_off = length_of(magnitude(to_x - x), magnitude(to_y - y),
                                    magnitude(to_layer - layer));
            if (far_off > 5) {
                tell_groups(&field_14c, 0x4a);
                return;
            }
        }
    }
    tell_groups(&field_14c, 0x4b);
}

// --- its tick ------------------------------------------------------------------------------------

extern "C" unsigned DAT_00749878;       // what of the computer player runs, a bit each

static __forceinline int its_turn(PlayerPart *part, unsigned every, unsigned tick)
{
    return (unsigned)part->get_level()->field_40 % every == tick;
}

// The units some groups at home have room for
static __forceinline int room_in(const UnitListArray *groups, int most)
{
    int room = 0;
    for (int i = 0; i < groups->count; i++)
        if (!(groups->elements[i]->native_flags & 0x10))
            room += most - groups->elements[i]->units.count;
    return room;
}

static __forceinline int called_count(PartAi *ai, int role)
{
    int called = 0;
    for (int i = 0; i < ai->field_1e4.count; i++)
        if (ai->field_1e4.elements[i].field_4 == role)
            called++;
    return called;
}

// A unit wanted for a role while fewer are ordered than there's room for,
// one at a time
static __forceinline void want_up_to(PartAi *ai, int role, int wanted)
{
    if (ordered_count(ai, role) < wanted && !called_count(ai, role))
        add_unit(ai, role, -1);
}

static __forceinline int may_make(PartAi *ai, int role, unsigned bit)
{
    return ai->part->player->FUN_0046def0()->FUN_005759f0(role, 0) != -1
           && DAT_00749878 & bit && ai->ai_flags & 2;
}

static __forceinline void make_groups(PartAi *ai)
{
    ai->features &= ~4;
    ai->FUN_00579230(&ai->field_14c, 3);
    ai->FUN_00579230(&ai->field_160, 3);
    ai->FUN_00579230(&ai->field_174, 1);
    ai->FUN_00579230(&ai->field_188, 1);
    ai->FUN_00579230(&ai->field_19c, 1);
    ai->FUN_00579230(&ai->field_1b0, 0);
}

// How many of the groups that a role's unit goes with have units and lack it
#define LACKING(count_, role, has)                                                      \
    int count_ = 0;                                                                     \
    int n;                                                                              \
    if (!part->player->FUN_0046def0()->FUN_00577000(role)) {                            \
        for (n = 0; n < field_14c.count; n++)                                           \
            if (!field_14c.elements[n]->has() && field_14c.elements[n]->units.count)     \
                count_++;                                                               \
    } else {                                                                            \
        for (n = 0; n < field_160.count; n++)                                           \
            if (!field_160.elements[n]->has() && field_160.elements[n]->units.count)     \
                count_++;                                                               \
    }

void PartAi::FUN_00582160()
{
    if (!DAT_00749878)
        return;
    int i;
    if (field_1c8 & 1 && (unsigned)part->get_level()->field_40 >= 3) {
        // The units it began with
        field_1c8 &= ~1;
        VehicleArray **units = part->FUN_004cd390();
        i = -1;
        while (List<ByDeleting>::next_live_at(*units, i))
            assign_made_unit((CActive *)(*units)->elements[i], 0);
        part->player->FUN_0046def0()->FUN_00576e90();
    }
    if (features & 4)
        make_groups(this);
    if (field_2c8)
        FUN_006ce4f0(field_2c8);
    if (field_1c8 & 0x400)
        for (i = 0; i < field_98.count; i++) {
            if (!((CActive *)field_98.elements[i])->LS_00557310_s310())
                continue;
            UnitCommand *current = (UnitCommand *)((ScriptedUnit *)field_98.elements[i])->field_fc.object;
            if (current)
                current->references++;
            if (!current || current->type != COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT) {
                int x, y;
                LS_00580870(&x, &y);
                UnitCommand *command = make_command(COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT);
                command->parameters[0] = (BYTE)x;
                command->parameters[1] = (BYTE)y;
                ((CActive *)field_98.elements[i])->give_command(command);
                release(command);
            }
            if (current)
                release(current);
        }
    FUN_00588000();
    if (its_turn(part, 200, 25) && DAT_00749878 & 1)
        FUN_0057c510(0);
    if (its_turn(part, field_2a4, 50) && DAT_00749878 & 2)
        FUN_0057f040();
    if (its_turn(part, 200, 65) && DAT_00749878 & 4 && ai_flags & 2
        && features & 0x20000000) {
        ListSlot *list = (ListSlot *)part->buildings_slot();
        i = -1;
        while (list->next(&i))
            FUN_0058dd80(building_at(&list->array, i));
    }
    if (its_turn(part, 200, 10) && DAT_00749878 & 8)
        FUN_00581020();
    if (its_turn(part, 20, 5) && DAT_00749878 & 0x10)
        for (i = 0; i < field_1e4.count; i++)
            if (FUN_0057b690(-1, field_1e4.elements[i].field_0, field_1e4.elements[i].field_4)) {
                int move = field_1e4.count - i - 1;
                if (move)
                    memcpy(&field_1e4.elements[i], &field_1e4.elements[i + 1],
                           move * sizeof *field_1e4.elements);
                field_1e4.count--;
                i--;
            }
    if (its_turn(part, 200, 125) && DAT_00749878 & 0x20) {
        LS_00583d10();
        if (ai_flags & 2)
            FUN_00581a30();
    }
    if (its_turn(part, 200, 150) && DAT_00749878 & 0x40 && ai_flags & 2) {
        if (features & 0x800 && FUN_005785a0(0xf) < FUN_005806b0())
            want_building(0xf, -1, -1, -1, 0);
        if (features & 0x1000)
            part->player->FUN_0046def0()->FUN_00573ed0();
    }
    if (its_turn(part, 200, 175) && DAT_00749878 & 0x80) {
        FUN_0057fc50();
        FUN_00580330();
        FUN_00580070();
        FUN_00586280();
        LS_005820a0();
        FUN_00580830();
    }
    if (its_turn(part, 200, 185) && DAT_00749878 & 0x100)
        FUN_00581de0();
    if (its_turn(part, 20, 10) && DAT_00749878 & 0x200)
        carry_out_plans();
    if (its_turn(part, 200, 198) && DAT_00749878 & 0x400 && ai_flags & 2)
        FUN_0057c160();
    // The groups' units
    if (features & 0x200000 && may_make(this, 8, 0x800)) {
        int room = room_in(&field_14c, field_140);
        want_up_to(this, 8, room + room_in(&field_188, field_140));
    }
    if (features & 0x400000 && may_make(this, 0xd, 0x1000)) {
        int room = room_in(&field_174, field_148);
        want_up_to(this, 0xd, room + room_in(&field_1b0, field_148));
    }
    if (features & 0x800000 && may_make(this, 0xb, 0x2000)) {
        int room = room_in(&field_160, field_144);
        want_up_to(this, 0xb, room + room_in(&field_19c, field_144));
    }
    // What goes with them (the original's: the first of these never has its turn)
    if (its_turn(part, 10, 10) && features & 0x20000 && may_make(this, 2, 0x4000)) {
        LACKING(lacking, 2, FUN_0049bd90_s134)
        want_up_to(this, 2, lacking);
    }
    if (its_turn(part, 20, 15) && features & 0x40000 && may_make(this, 3, 0x8000)) {
        LACKING(lacking, 3, FUN_0049bd90_s133)
        want_up_to(this, 3, lacking);
    } else if (its_turn(part, 20, 8) && features & 0x40000 && may_make(this, 4, 0x8000)) {
        LACKING(lacking, 3, FUN_0049bd90_s132)
        want_up_to(this, 4, lacking);
    } else if (its_turn(part, 20, 11) && field_1c8 & 0x100 && may_make(this, 0xe, 0x8000)) {
        LACKING(lacking, 0xe, LS_004c56a0)
        if (ordered_count(this, 0xe) < lacking && !called_count(this, 0xe))
            want_unit(this, 0xe);
    }
    if (its_turn(part, 400, 191) && DAT_00749878 & 0x80) {
        part->player->FUN_0046def0()->FUN_005759f0(8, 1);
        part->player->FUN_0046def0()->FUN_005759f0(0xd, 1);
        part->player->FUN_0046def0()->FUN_005759f0(0xb, 1);
    }
}

// --- a unit added --------------------------------------------------------------------------------

static __forceinline void add_held(VehicleArray *array, CountedObject *object)
{
    int index = array->count;
    array->FUN_0056cee0(index + 1, -1, 1);
    hold(array->elements[index], object);
}

// The order a unit comes from, by who makes it: its place, or -1
static __forceinline int order_of(PartAi *ai, CountedObject *maker)
{
    for (int i = 0; i < ai->field_30.count; i++)
        if (ai->field_30.elements[i].field_0 == maker)
            return i;
    return -1;
}

static __forceinline void remove_unit_order(PartAi *ai, CountedObject *maker)
{
    int index = order_of(ai, maker);
    if (index == -1)
        return;
    Type_0058f070 *order = &ai->field_30.elements[index];
    int move = ai->field_30.count - index - 1;
    order->~Type_0058f070();
    if (move)
        memcpy(&ai->field_30.elements[index], &ai->field_30.elements[index + 1],
               move * sizeof *ai->field_30.elements);
    ai->field_30.count--;
}

// What finds the resources a miner starts at (src/ai.cpp)
extern "C" int __stdcall FUN_005850f0(int unused, const int *x, const int *y);

void PartAi::assign_made_unit(CActive *vehicle, CountedObject *maker)
{
    if (field_1c8 & 1)
        return;
    if (part->player->field_4c != 2) {
        if (maker)
            add_held(&field_d4, vehicle);
        return;
    }
    if (features & 4)
        make_groups(this);
    int index;
    if (IS_A(vehicle, OBJECT_BUILDER))
        add_held(&field_48, vehicle);
    else if (IS_A(vehicle, OBJECT_REPAIR_VEHICLE)) {
        if (vehicle->LS_00557310_s245() || vehicle->LS_00557310_s244())
            LS_00586400(vehicle, &field_14c, &field_188);
        else
            add_held(&field_c0, vehicle);
    } else if (IS_A(vehicle, OBJECT_MINELAYER))
        add_held(&field_70, vehicle);
    else if ((vehicle->class_bits() & 0x4c00101) == 0x4c00101) {
        add_held(&field_5c, vehicle);
        int x, y;
        if (FUN_00582f30(0, high_byte(vehicle->position.x),
                         high_byte(vehicle->position.y), &x, &y, (Right)FUN_005850f0, 0)) {
            UnitCommand *command = make_command(COMMAND_SET_HARVEST_POINT);
            command->parameters[0] = (BYTE)x;
            command->parameters[1] = (BYTE)y;
            command->parameters[2] = 0;
            if (command->target_object)
                command->target_object->give_up();
            command->target_object = 0;
            vehicle->give_command(command);
            release(command);
        }
        index = order_of(this, maker);
        if (index == -1)
            return;
        Building *building = numbered_by_call(part, field_30.elements[index].field_14);
        if (building)
            send_to(vehicle, 0x1c, building);
    } else if (IS_A(vehicle, OBJECT_SUPPLY_VEHICLE)) {
        add_held(&field_84, vehicle);
        index = order_of(this, maker);
        if (index == -1)
            return;
        Building *building = numbered_by_call(part, field_30.elements[index].field_14);
        if (building)
            send_to(vehicle, 0x2d, building);
    } else if (IS_A(vehicle, OBJECT_CARRIER)) {
        add_held(&field_5c, vehicle);
        index = order_of(this, maker);
        if (index == -1)
            return;
        Building *mine = 0;
        ListSlot *list = (ListSlot *)part->buildings_slot();
        int i = -1;
        while (list->next(&i)) {
            Building *building = building_at(&list->array, i);
            if ((building->building_kind == BUILDING_MINE
                || building->building_kind == BUILDING_MINE_LC
                || building->building_kind == BUILDING_MINE_TRANSPORT_LC)
                && building->FUN_00423600()) {
                mine = building;
                break;
            }
        }
        Building *building = numbered_by_call(part, field_30.elements[index].field_14);
        if (building)
            send_to(vehicle, 0x1c, building);
        if (mine)
            send_to(vehicle, 0x1a, mine);
    } else if (IS_A(vehicle, OBJECT_TRANSPORTER))
        add_held(&field_98, vehicle);
    else {
        MapObject *mount = vehicle->child(0);
        if (mount && (mount->class_bits() & 0x802) == 0x802) {
            switch (vehicle->entry_values[0x98 / 4] >> 3 & 7) {
            case 0:
            case 1:
                if (!FUN_00583ca0(vehicle, &field_14c, &field_188))
                    FUN_00583e10(vehicle, &field_14c, &field_188);
                break;
            case 2:
                if (!FUN_00583ca0(vehicle, &field_174, &field_1b0))
                    FUN_00583e10(vehicle, &field_174, &field_1b0);
                break;
            case 3:
            case 4:
            case 5:
                if (!FUN_00583ca0(vehicle, &field_160, &field_19c))
                    FUN_00583e10(vehicle, &field_160, &field_19c);
                break;
            }
        } else if (!(vehicle->entry_values[0x98 / 4] & 0x1000)) {
            switch (vehicle->entry_values[0x98 / 4] >> 3 & 7) {
            case 0:
            case 1:
                FUN_00583bf0(&field_14c, &field_188, vehicle, field_140);
                break;
            case 2:
                FUN_00583bf0(&field_174, &field_1b0, vehicle, field_148);
                break;
            case 3:
            case 4:
            case 5:
                FUN_00583bf0(&field_160, &field_19c, vehicle, field_144);
                break;
            }
        }
    }
    remove_unit_order(this, maker);
}
