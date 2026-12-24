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

// --- the console's commands -----------------------------------------------------

extern "C" const char DAT_00749898[];   // the three commands' names
extern "C" const char DAT_0074988c[];
extern "C" const char DAT_0074987c[];
extern "C" const char DAT_0074a528[];   // two numbers
extern "C" const char DAT_0074a530[];   // the AI's +0x1c4 and +0x1c8, shown
extern "C" const char DAT_007498bc[];   // three numbers
extern "C" const char LSDAT_00763d7c[]; // the scripts' ending
extern "C" int DAT_009d2970;            // whether the three commands were added

extern "C" int __cdecl FUN_00619740(const char *format, ...);

extern "C" void FUN_00578250()
{
    DAT_009d6978.field_2004 = DAT_009d6978.field_2008 = 0;
}

void Class_0073ab3c::FUN_0058e010(int bits, int set)
{
    if (set)
        field_1c4 |= bits & 0xfffffff2;
    else
        field_1c4 &= ~(bits & 0xfffffff2);
}

static __forceinline void enable_features(Class_00733b90 *part, unsigned features, int enable)
{
    if (DAT_00749874) {
        if (enable) {
            part->FUN_004c8ff0()->field_1c4 |= features & 0xfffffff2;
            return;
        }
        part->FUN_004c8ff0()->field_1c4 &= ~(features & 0xfffffff2);
        return;
    }
    ReportScriptError_I(DAT_007498a8, part, features);
}

static __forceinline Class_00733b90 *part_of(int number)
{
    if (number >= 0 && number <= 15)
        return DAT_00767a6c[number]->FUN_0046ded0(level_index(DAT_00767abc));
    return 0;
}

// AIEnableFeatures' for a player by its number
extern "C" int __stdcall FUN_005783a0(const char *text)
{
    int number, features, enable;
    if (sscanf(text, DAT_007498bc, &number, &features, &enable) == 3) {
        Class_00733b90 *part = part_of(number);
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
    if (sscanf(text, DAT_0074a528, &level, &number) == 2 && DAT_00767a6c[number]) {
        Class_00733b90 *part = DAT_00767a6c[number]->FUN_0046ded0(level);
        if (part) {
            FUN_00619740(DAT_0074a530, part->FUN_004c8ff0()->field_1c4,
                         part->FUN_004c8ff0()->field_1c8);
            return 1;
        }
    }
    return 0;
}


static __forceinline void set_script(Class_00733b90 *part, const char *name)
{
    Class_0073ab3c *ai = part->FUN_004c8ff0();
    Type_006fe590 path;
    path.init();
    path.assign(DAT_007498c8);
    path.append(name);
    path.append(LSDAT_00763d7c);
    Class_0073ceec *script = FUN_006cf060(path.field_0->field_c);
    Type_006ce670_0 owner;
    owner.player = ai->field_44;
    ai->field_2c8 = FUN_006ce670(script, owner);
    FUN_006ce4f0(ai->field_2c8);
    if (script)
        script->FUN_006cef40();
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
    Class_00730a1c *player = DAT_00767a6c[number];
    set_script(player->FUN_0046ded0(level), name);
}

static __forceinline int add_commands()
{
    int added = Command().FUN_006f0b40(DAT_00749898, FUN_0058db80)->FUN_006f1480();
    if (!added)
        return 0;
    added = Command().FUN_006f1080(DAT_0074988c, FUN_005783a0)->FUN_006f1480();
    if (!added)
        return 0;
    added = Command().FUN_006f1080(DAT_0074987c, FUN_0058e050)->FUN_006f1480();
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

static __forceinline int can_stand(Class_0072c744 *building, const Type_004127b0 *position,
                                   int direction)
{
    return building->FUN_00428600(position, direction, 0);
}

// Whether a building can stand at a point, turned as it has to be
// (DAT_009da990), and off the tiles taken: what 0x428600 says
extern "C" int __stdcall FUN_0057e240(Class_0072c744 *building, const int *x, const int *y)
{
    Inline_004127b0 position;
    position.field_0 = *x;
    position.field_2 = *y;
    position.field_4 = 0;
    int result = can_stand(building, (Type_004127b0 *)&position, 0);
    DAT_009da990 = 0;
    if (building->field_fc == 7 && !result) {
        DAT_009da990 = 1;
        result = can_stand(building, (Type_004127b0 *)&position, 1);
        if (!result) {
            DAT_009da990 = 2;
            result = can_stand(building, (Type_004127b0 *)&position, 2);
            if (!result) {
                DAT_009da990 = 3;
                result = can_stand(building, (Type_004127b0 *)&position, 3);
            }
        }
    }
    if (result)
        for (int dx = -3; dx <= 3; dx++)
            for (int dy = -3; dy <= 3; dy++)
                if (building->FUN_00548850(dx, dy) && is_taken((*y + dy) * 256 + *x + dx))
                    return 0;
    if (result == 1 && building->field_fc == 3)
        result = 0;
    return result;
}

// A building and the one it's for
struct Type_0057e380 {
    Class_0072c744 *field_0;
    Class_0072c744 *field_4;
};

// What 0x41e4c0 says of a point for them
extern "C" int __stdcall FUN_0057e380(const Type_0057e380 *pair, const int *x, const int *y)
{
    return pair->field_0->FUN_0041e4c0(pair->field_4, *x, *y, 0, 0, 0);
}

// --- its features -------------------------------------------------------------------

void Class_0073ab3c::FUN_00588000()
{
    for (int i = 0; i < field_1f8.field_8; i++) {
        Type_0058f7a0 *order = &field_1f8.field_4[i];
        if (!order->field_0)
            field_44->field_8->FUN_00471870((Class_0072dd94 *)order->field_4, field_44);
        else
            ((Class_0072b6fc *)order->field_0)->FUN_005463a0_s346(
                (Class_0072dd94 *)order->field_4);
    }
    if (field_1f8.field_4) {
        Type_0058f7a0 *gone = field_1f8.field_4;
        for (int count = field_1f8.field_8; count; count--, gone++)
            gone->FUN_0058ff90();
        FUN_0071e2bc(field_1f8.field_4);
        field_1f8.field_4 = 0;
    }
    field_1f8.field_8 = field_1f8.field_c = 0;
}


void Class_0073ab3c::FUN_005881b0()
{
    if (field_44 && field_44->FUN_004c8ff0()->field_1c4 & 1) {
        field_1c4 &= ~1;
        Class_00730a1c *owner = field_44->field_8;
        if (owner && !DAT_00767a68->field_334) {
            LSType_00715ff0 text;
            text.init();
            FUN_006fead0(&text, DAT_00749d64, owner->FUN_0046de30(), LAST_TEXT);
            // the cast goes when the dialogs take UTF-16
            FUN_006279d0(text.field_0->field_c, 0, 0, 0, 0, 0, 1);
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

static __forceinline unsigned movement_of(Class_00730aec *unit)
{
    return ((Movement *)&unit->field_10[0x98 / 4])->kind;
}

Class_0073d150 *Class_0073ab3c::FUN_0057afd0(const Class_007372b8 *building)
{
    if (field_44->field_8->field_2c == 3) {
        // Not a builder: only whether there's room, for as many as it takes
        if (building->field_54) {
            if (field_e8 + 1 <= 6)
                return (Class_0073d150 *)1;
        } else if (field_e8 + 3 <= 6)
            return (Class_0073d150 *)3;
        return 0;
    }
    for (int i = 0; i < min(field_48.field_8, 1); i++) {
        Class_0073619c *unit = (Class_0073619c *)field_48.field_4[i];
        if (!unit->field_fc.field_0 && !unit->field_d4) {
            int layer = unit->field_24.field_4 >> 13;
            int y = high_byte(unit->field_24.field_2);
            int x = high_byte(unit->field_24.field_0);
            const unsigned &kind = movement_of(unit);
            const BYTE &number = DAT_0089c8a0[layer][kind & 1][y][x];
            Class_0073d168 *region
                = (number ? DAT_0089a0a0[y / 16 + layer * 16][x / 16].field_4[number - 1]
                          : Type_0063b4f0()).field_0;
            if (region)
                return field_48.field_4[i];
            List<Inline>::remove_at(&field_48, i);
            i--;
        }
    }
    return 0;
}

static __forceinline int is_mount_802(Class_00730aec *object)
{
    return (object->FUN_00404110() & 0x802) == 0x802;
}

void Class_0073ab3c::FUN_0058dd80(Class_0072c744 *unit)
{
    if (!(unit->field_4 & 2))
        return;
    for (int slot = 0; slot < 4; slot++) {
        unsigned first, second;
        int number = unit->field_2f0;
        field_44->field_8->FUN_0046def0()->FUN_00576f50(
            unit, slot, &first, &second, ((number & 0xffff) + ((number >> 16) + slot)) % 2 ? 2 : 1);
        Class_00730aec *mount = unit->FUN_005463a0(slot);
        if (mount && is_mount_802(mount))
            continue;
        Class_00730aec *upper = 0;
        if (mount && (upper = mount->FUN_005463a0(0)) != 0 && is_mount_802(upper))
            continue;
        if (first != -1 && (!mount || mount->field_c != first)) {
            Class_0072dd94 *command = make_command(0x157);
            command->field_10[0] = 1;
            if (second != -1 && (!upper || upper->field_c != second))
                command->field_10[0] |= 2;
            command->field_10[1] = slot;
            command->field_1c = first;
            command->field_20 = second;
            hold(command->field_24, (Class_0073d150 *)unit);
            unit->FUN_00477690()->FUN_004c96e0(command);
            release(command);
        } else if (second != -1 && (!upper || upper->field_c != second)) {
            Class_0072dd94 *command = make_command(0x157);
            command->field_10[0] = 2;
            command->field_10[1] = slot;
            command->field_1c = second;
            hold(command->field_24, (Class_0073d150 *)unit);
            unit->FUN_00477690()->FUN_004c96e0(command);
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
        elements->FUN_00590100(0);
}

static __forceinline void set_size_plans(Class_0073ab80 *array, int size)
{
    if (size == 0) {
        if (array->field_4) {
            destroy_plans(array->field_4, array->field_8);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
    } else if (!array->field_4) {
        array->field_4 = (Type_0058f470 *)FUN_006f32e0(size * sizeof(Type_0058f470));
        construct_plans(array->field_4, size);
        array->field_8 = array->field_c = size;
    } else if (size <= array->field_c) {
        if (size > array->field_8)
            construct_plans(&array->field_4[array->field_8], size - array->field_8);
        else if (array->field_8 > size)
            destroy_plans(&array->field_4[size], array->field_8 - size);
        array->field_8 = size;
    } else {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = size < array->field_c + grow ? array->field_c + grow : size;
        Type_0058f470 *data = (Type_0058f470 *)FUN_006f32e0(room * sizeof(Type_0058f470));
        memcpy(data, array->field_4, array->field_8 * sizeof(Type_0058f470));
        construct_plans(&data[array->field_8], size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = data;
        array->field_8 = size;
        array->field_c = room;
    }
}

// MFC's InsertAt with a count of one
static __forceinline void insert_plan(Class_0073ab80 *array, int index,
                                      const Type_0058f470 &plan)
{
    int old_size = array->field_8;
    if (index >= old_size)
        array->resize(index + 1);
    else {
        array->resize(old_size + 1);
        destroy_plans(&array->field_4[old_size], 1);
        FUN_0071eb10(&array->field_4[index + 1], &array->field_4[index],
                     (old_size - index) * sizeof *array->field_4);
        construct_plans(&array->field_4[index], 1);
    }
    int count = 1;
    for (; count; count--) {
        (index++ + array->field_4)->FUN_0058fda0(plan);
    }
}

Type_0058f470 *Class_0073ab3c::FUN_0057ceb0(int priority)
{
    int index = field_1d0.field_8;
    if (!priority) {
        set_size_plans(&field_1d0, index + 1);
        memset((void *)&field_1d0.field_4[index], 0, sizeof(Type_0058f470));
        return &field_1d0.field_4[index];
    }
    Type_0058f470 plan;
    memset((void *)&plan, 0, sizeof plan);
    if (index > 0) {
        insert_plan(&field_1d0, 1, plan);
        memset((void *)&field_1d0.field_4[1], 0, sizeof plan);
        return &field_1d0.field_4[1];
    }
    insert_plan(&field_1d0, 0, plan);
    memset((void *)&field_1d0.field_4[0], 0, sizeof plan);
    return &field_1d0.field_4[0];
}

static __forceinline Class_0072c744 *building_at(Class_0072bcd4 **list, int index)
{
    return static_cast<Class_0072c744 *>((*list)->field_4[index]);
}

static __forceinline Class_0072c744 *numbered(Class_00733b90 *part, int number)
{
    Class_0072bcd4 **list = part->FUN_004cb610();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Class_0072c744 *building = building_at(list, i);
        if (building->field_2f0 == number)
            return building;
    }
    return 0;
}

// Whether the player may build a kind of building
static __forceinline int may_build(Class_0073ab3c *ai, int kind)
{
    if (ai->FUN_0057b290(kind)) {
        int entry = DAT_00767ac0.FUN_004ba660(ai->FUN_0057b290(kind));
        if (ai->field_44->FUN_004cf900()->FUN_0052e210(entry) >= 0)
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
static __forceinline int free_number(Class_0073ab3c *ai, int kind)
{
    int number = kind << 16;
    while (numbered(ai->field_44, number))
        number++;
    return number;
}

int Class_0073ab3c::FUN_0057d390(int kind, int number, int c, int d, int priority)
{
    if (!may_build(this, kind))
        return 0;
    for (int i = 0; i < field_1d0.field_8; i++) {
        Type_0058f470 *plan = &field_1d0.field_4[i];
        if ((plan->field_8 == number
             || number == -1
                 && (plan->field_4 == kind || plan->field_4 == 4 && kind == 1
                     || plan->field_4 == 1 && kind == 4))
            && plan->field_0 == 0) {
            if (priority == 0xff && i && field_1d0.field_8 > 1) {
                swap_plans(field_1d0.field_4[i], field_1d0.field_4[1]);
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
static __forceinline int buildings_of_kind(Class_00733b90 *part, int kind)
{
    Type_00455890 *list = (Type_00455890 *)part->FUN_004cb610();
    int count = 0;
    int i = -1;
    while (list->FUN_00455890(&i))
        if ((building_at(&list->field_0, i)->field_2f0 & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

static __forceinline int its_turn(Class_00733b90 *part, unsigned tick)
{
    return (unsigned)part->FUN_004c82b0()->field_40 % 200 == tick;
}

int Class_0073ab3c::FUN_0057a430(int a)
{
    if (!(field_1c4 & 1))
        return 1;
    if (field_1c4 & 8) {
        if (field_44->field_8->field_4c != 2) {
            field_1c4 = 1;
            field_1c8 = 0x80000000;
        }
        field_1c4 &= ~8;
        if (!(field_44->FUN_004c82b0()->field_48.field_24[field_44->field_1c].field_4 & 1))
            field_1c4 &= ~0x100000;
    }
    if (field_44->field_8->field_4c == 2 && field_1c4 & 0x100000)
        FUN_00582160();
    if (field_44->field_8->field_4c != 2) {
        if (its_turn(field_44, 25))
            FUN_0057c510(0);
        if (its_turn(field_44, 75) && field_1c4 & 0x20000000) {
            Class_0072bcd4 **list = field_44->FUN_004cb610();
            int i = -1;
            while (List<ByDeleting>::next_live_at(*list, i))
                FUN_0058dd80(building_at(list, i));
        }
        if (its_turn(field_44, 125)) {
            if (field_1cc & 2 && field_1c4 & 0x800) {
                int count = buildings_of_kind(field_44, 0xf);
                Class_00733b90 *enemy = FUN_00580650();
                int wanted = enemy ? enemy->FUN_004c8ff0()->FUN_005785a0(0xf) : 0;
                if (!wanted)
                    wanted = 1;
                if (count < wanted)
                    FUN_0057d390(0xf, -1, -1, -1, 0);
            }
            if (field_1c4 & 0x1000)
                field_44->field_8->FUN_0046def0()->FUN_00573ed0();
        }
        if (its_turn(field_44, 175) && field_1c4 & 2)
            for (int role = 0; role < 16; role++)
                field_44->field_8->FUN_0046def0()->FUN_005759f0(role, 1);
    }
    return 1;
}

// --- its end ------------------------------------------------------------------------------

static __forceinline void delete_elements(Class_0073d150 **elements, int count)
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
        elements->FUN_00590080(0);
}

template <class A, class Template>
static __forceinline void destruct(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->field_4) {
        delete_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

void Class_0073ab3c::FUN_00579900()
{
    set_vftable(this, &vftable);
    field_44 = 0;
    Type_006ce670 *script = field_2c8;
    if (script) {
        script->FUN_006ce200();
        FUN_0071e2bc(script);
    }
    field_2c8 = 0;
    ((Class_0072cd70 *)&field_2b0)->FUN_00438a50();
    field_20c.FUN_0058ed40();
    field_1f8.FUN_0058fa70();
    field_1e4.FUN_0058f770();
    field_1d0.FUN_0058f6f0();
    field_1b0.FUN_0058f3e0();
    field_19c.FUN_0058f3e0();
    field_188.FUN_0058f3e0();
    field_174.FUN_0058f3e0();
    field_160.FUN_0058f3e0();
    field_14c.FUN_0058f3e0();
    field_12c.FUN_00544610();
    field_118.FUN_00544610();
    field_104.FUN_00544610();
    field_f0.FUN_00544610();
    field_d4.FUN_0058f350();
    field_c0.FUN_0058f350();
    destruct(&field_ac, (Class_0072b374 *)0);
    destruct(&field_98, (Class_00733ca0 *)0);
    destruct(&field_84, (Class_00733ca0 *)0);
    destruct(&field_70, (Class_00733ca0 *)0);
    destruct(&field_5c, (Class_00733ca0 *)0);
    destruct(&field_48, (Class_00733ca0 *)0);
    destruct(&field_30, (Class_0073abc0 *)0);
    destruct(&field_1c, (Class_0073abb0 *)0);
    destruct(&field_8, (Class_0073abb0 *)0);
    FUN_0054f920();
}

// --- what it lacks -------------------------------------------------------------------------

// Its buildings of a kind, by the AI's numbers for them, inline
static __forceinline int live_of_kind(Class_00733b90 *part, int kind)
{
    Class_0072bcd4 **list = part->FUN_004cb610();
    int count = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(*list, i))
        if ((building_at(list, i)->field_2f0 & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

static __forceinline int size_of(Class_0072bcd4 *list)
{
    return list ? list->field_8 : 0;
}

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 214013 + 2531011;
    return (DAT_00757134 >> 16) & 0x7fff;
}

void Class_0073ab3c::FUN_00580830()
{
    if (!(field_1c4 & 0x80000))
        return;
    if (field_44->field_8->field_2c == 3) {
        if (may_build(this, 0x17) && buildings_of_kind(field_44, 0x17) < 4)
            FUN_0057d390(0x17, -1, 0xff, -1, 0);
    } else if (may_build(this, 0x17)) {
        if (live_of_kind(field_44, 0x17) < 1)
            FUN_0057d390(0x17, -1, 0xff, -1, 0);
        else {
            Class_0072c744 *building = numbered(field_44, 0x170000);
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
static __forceinline int may_build_inline(Class_0073ab3c *ai, int kind)
{
    if (ai->FUN_0057b290(kind)) {
        int entry = DAT_00767ac0.FUN_004ba660(ai->FUN_0057b290(kind));
        if (ai->field_44->FUN_004cf900()->index_of(entry) >= 0)
            return 1;
    }
    return 0;
}

void Class_0073ab3c::FUN_0057c160()
{
    if (!(field_1c4 & 0x40000000))
        return;
    int count = buildings_of_kind(field_44, 0x11)
        + (buildings_of_kind(field_44, 0x12) + buildings_of_kind(field_44, 0x13)
           + buildings_of_kind(field_44, 0x14)) * 2
        + buildings_of_kind(field_44, 0x15) + buildings_of_kind(field_44, 0x16);
    if (size_of(*field_44->FUN_004cb610()) > count * 2) {
        int kind = next_random() % 6 + 0x11;
        if (may_build(this, kind)) {
            FUN_0057d390(kind, -1, -1, -1, 0);
            return;
        }
        for (int i = 0; i < 6; i++)
            if (may_build_inline(this, i + 0x11)) {
                FUN_0057d390(i + 0x11, -1, -1, -1, 0);
                return;
            }
    }
}

extern "C" void __stdcall FUN_005488c0(int x, int y, int layer, Class_0073d150 **out);

// A tile shown while they are
static __forceinline void show_tile(int x, int y)
{
    if (DAT_009da988)
        DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & 0xf87fffff | 0x400000;
}

// An enemy kept in its field_ac, unless it's there
static __forceinline void add_enemy(Class_0073ab3c *ai, Class_0073d150 *object)
{
    for (int i = 0; i < ai->field_ac.field_8; i++)
        if (object == ai->field_ac.field_4[i])
            return;
    add(&ai->field_ac, object);
}

void Class_0073ab3c::FUN_0057be70(Class_0072c744 *building)
{
    int building_x = high_byte(building->field_24.field_0);
    int building_y = high_byte(building->field_24.field_2);
    for (int dx = -3; dx < 3; dx++)
        for (int dy = -3; dy < 3; dy++) {
            if (!building->FUN_00548850(dx, dy))
                continue;
            for (int by_x = -2; by_x <= 2; by_x++)
                for (int by_y = -2; by_y <= 2; by_y++) {
                    int x = building_x + dx + by_x;
                    int y = building_y + dy + by_y;
                    show_tile(x, y);
                    Class_0073d150 *object = 0;
                    FUN_005488c0(x, y, 0, &object);
                    if (object && (object->FUN_00404110() & 0x101) == 0x101) {
                        Class_00733b90 *part = ((Class_00730aec *)object)->FUN_00477690();
                        if (field_44->is_enemy(part)) {
                            add_enemy(this, object);
                            if (field_1c8 & 2)
                                for (int i = 0; i < 6; i++)
                                    if (may_build_inline(this, i + 0x11)) {
                                        FUN_0057d390(i + 0x11, i + 0x11,
                                                     high_byte(building->field_24.field_0),
                                                     high_byte(building->field_24.field_2), 0);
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
static __forceinline Class_0072c744 *numbered_by_call(Class_00733b90 *part, int number)
{
    Type_00455890 *list = (Type_00455890 *)part->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(&list->field_0, i);
        if (building->field_2f0 == number)
            return building;
    }
    return 0;
}

// A position in tiles
static __forceinline void tile_at(Type_004127b0 *point, const Type_004127b0 &position)
{
    point->field_0 = position.field_0;
    point->field_2 = position.field_2;
    point->field_0 = high_byte(point->field_0);
    point->field_2 = high_byte(point->field_2);
    point->field_4 = 0;
}

void Class_0073ab3c::FUN_00578850(Type_004127b0 *point)
{
    Class_0072c744 *building;
    if (!(building = numbered_by_call(field_44, 0x10000))
        && !(building = numbered_by_call(field_44, 0x80000))
        && !(building = numbered_by_call(field_44, 0x60000))) {
        Class_0072bcd4 **list = field_44->FUN_004cb610();
        int first = -1;
        if (List<ByDeleting>::next_live_at(*list, first)) {
            tile_at(point, building_at(list, first)->field_24);
            return;
        }
        for (int i = 0; i < field_48.field_8; i++)
            if (!(field_48.field_4[i]->field_4 & 2)) {
                List<ByDeleting>::remove_at(&field_48, i);
                i--;
            }
    if (field_48.field_8 == 0) {
        Class_0073a940 *level = field_44->FUN_004c82b0();
        int number = field_44->field_1c;
        int x, y;
        if (level->field_48.field_24[number].field_4 & 1) {
            x = level->field_48.field_24[number].field_0 + level->field_8.left;
            y = level->field_48.field_24[number].field_1 + level->field_8.top;
        } else {
            x = (level->field_8.left + level->field_8.right) / 2;
            y = (level->field_8.top + level->field_8.bottom) / 2;
        }
        point->field_0 = x;
        point->field_2 = y;
        point->field_4 = 0;
    } else
        tile_at(point, ((Class_00730aec *)field_48.field_4[0])->field_24);
    } else
        tile_at(point, building->field_24);
}

// How many of a role it has ordered and wants, and its builders
static __forceinline int role_count(Class_0073ab3c *ai, int role)
{
    int have = ai->field_c0.field_8;
    int ordered = 0;
    int i;
    for (i = 0; i < ai->field_30.field_8; i++)
        if (ai->field_30.field_4[i].field_4 == role)
            ordered++;
    for (i = 0; i < ai->field_1e4.field_8; i++)
        if (ai->field_1e4.field_4[i].field_4 == role)
            ordered++;
    return ordered + have;
}

// MFC's Add, inline
template <class A, class E>
static __forceinline void add_plain(A *array, const E &entry)
{
    int index = array->field_8;
    array_set_size(array, index + 1);
    array->field_4[index] = entry;
}

// A unit of a role wanted
static __forceinline void want_unit(Class_0073ab3c *ai, int role)
{
    Type_0057d6b0 unit;
    unit.field_4 = role;
    unit.field_0 = -1;
    add_plain(&ai->field_1e4, unit);
}

void Class_0073ab3c::FUN_00580330()
{
    if (!(field_1cc & 2))
        return;
    if (field_44->field_8->FUN_0046def0()->FUN_005759f0(0xc, 0) == -1)
        return;
    int i;
    for (i = 0; i < field_c0.field_8; i++)
        if (!(field_c0.field_4[i]->field_4 & 2)) {
            List<Inline>::remove_at(&field_c0, i);
            i--;
        }
    int wanted = (size_of(*field_44->FUN_004cb610()) + 8) / 8;
    if (!(field_1c4 & 0x10000))
        return;
    if (role_count(this, 0xc) < wanted)
        want_unit(this, 0xc);
}

// --- the regions about a building ----------------------------------------------------------

extern "C" Class_0073ac10 DAT_009d0950; // the regions the present search has seen
extern "C" BYTE DAT_009d0948;           // bit 0: that map ended

// Whether there's a way from one region to another
extern "C" WORD __stdcall FUN_00564840(Class_0073d168 *from, Class_0073d168 *to);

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

Class_0073ac10 *Class_0073ac10::FUN_0058ff10(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The region of the first kind of movement a tile is in, or 0
static __forceinline Class_0073d168 *region_at(int x, int y, int layer)
{
    int number = DAT_0089c8a0[layer][0][y][x];
    return (number ? DAT_0089a0a0[y / 16 + layer * 16][x / 16].field_4[number - 1]
                   : Type_0063b4f0()).field_0;
}

// Whether a region can be come to from the tiles in a building's row and
// column (0: there's nowhere to go, so yes)
extern "C" int __stdcall FUN_0057ebb0(const Class_0072c744 *building, Class_0073d168 *target)
{
    if (!target)
        return 1;
    if (!building)
        return 0;
    int x = high_byte(building->field_24.field_0);
    int y = high_byte(building->field_24.field_2);
    int layer = building->field_24.field_4 >> 13;
    for (int column = x - 3; column < x + 3; column++) {
        Class_0073d168 *region = region_at(column, y, layer);
        if (region && !DAT_009d0950.lookup(region)) {
            if (region == target || FUN_00564840(region, target))
                return 1;
            DAT_009d0950.at(region) = 0;
        }
    }
    for (int row = y - 3; row < y + 3; row++) {
        Class_0073d168 *region = region_at(x, row, layer);
        if (region == target)
            return 1;
        if (region && !DAT_009d0950.lookup(region)) {
            if (FUN_00564840(region, target))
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

void Class_0073ab3c::FUN_0057b940(Class_0072c744 *building, int x, int y, int a)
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
    int wide = (is_6 || is_8) && field_44->field_8->field_2c == 1;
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
                if (building->field_fc == 0x1f) {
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
static __forceinline int is_blocked(Class_0072c744 *building, int x, int y)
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
extern "C" int __stdcall FUN_0057e3b0(Class_0072c744 *building, int *x, int *y)
{
    Inline_004127b0 position;
    position.field_0 = *x;
    position.field_2 = *y;
    position.field_4 = 0;
    if (!building->FUN_00428600((Type_004127b0 *)&position, 0, 0))
        return 0;
    int sum = 0;
    int i;
    for (i = *x - 3; i <= *x + 3; i++)
        for (int j = *y - 3; j <= *y + 3; j++)
            sum += DAT_009bc8b8[j][i];
    for (;;) {
        int lost = 0, gained = 0, left = 0, right = 0;
        for (i = -3; i <= 3; i++) {
            lost += DAT_009bc8b8[*y - 3][*x + i];
            gained += DAT_009bc8b8[*y + 4][*x + i];
        }
        position.field_0 = *x;
        position.field_2 = *y + 1;
        if (lost == 0 && gained > 0
            && building->FUN_00428600((Type_004127b0 *)&position, 0, 0)
            && !is_blocked(building, *x, *y + 1)) {
            ++*y;
            continue;
        }
        lost = 0;
        gained = 0;
        for (i = -3; i <= 3; i++) {
            gained += DAT_009bc8b8[*y - 4][*x + i];
            lost += DAT_009bc8b8[*y + 3][*x + i];
        }
        position.field_2 = *y - 1;
        if (gained > 0 && lost == 0
            && building->FUN_00428600((Type_004127b0 *)&position, 0, 0)
            && !is_blocked(building, *x, *y - 1)) {
            --*y;
            continue;
        }
        for (i = -3; i <= 3; i++) {
            left += DAT_009bc8b8[*y + i][*x - 3];
            right += DAT_009bc8b8[*y + i][*x + 4];
        }
        position.field_0 = *x + 1;
        position.field_2 = *y;
        if (left == 0 && right > 0
            && building->FUN_00428600((Type_004127b0 *)&position, 0, 0)
            && !is_blocked(building, *x + 1, *y)) {
            ++*x;
            continue;
        }
        lost = 0;
        gained = 0;
        for (i = -3; i <= 3; i++) {
            gained += DAT_009bc8b8[*y + i][*x - 4];
            lost += DAT_009bc8b8[*y + i][*x + 3];
        }
        position.field_0 = *x - 1;
        if (gained > 0 && lost == 0
            && building->FUN_00428600((Type_004127b0 *)&position, 0, 0)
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
static __forceinline Class_0073d168 *region_of(Class_00730aec *unit)
{
    int layer = unit->field_24.field_4 >> 13;
    int y = high_byte(unit->field_24.field_2);
    int x = high_byte(unit->field_24.field_0);
    const unsigned &kind = movement_of(unit);
    const BYTE &number = DAT_0089c8a0[layer][kind & 1][y][x];
    return (number ? DAT_0089a0a0[y / 16 + layer * 16][x / 16].field_4[number - 1]
                   : Type_0063b4f0()).field_0;
}

// Two held objects changed about
static __forceinline void swap_held(Class_0073d150 *&a, Class_0073d150 *&b)
{
    Held_0073d150 moved;
    moved.field_0 = a;
    if (moved.field_0)
        ++moved.field_0->field_8;
    assign_held(a, b);
    assign_held(b, moved.field_0);
}

// How many of a role are ordered and wanted, and how many it has
static __forceinline int role_count(Class_0073ab3c *ai, int role, const Class_00733c50 &owned)
{
    int have = owned.field_8;
    int ordered = 0;
    int i;
    for (i = 0; i < ai->field_30.field_8; i++)
        if (ai->field_30.field_4[i].field_4 == role)
            ordered++;
    for (i = 0; i < ai->field_1e4.field_8; i++)
        if (ai->field_1e4.field_4[i].field_4 == role)
            ordered++;
    return ordered + have;
}

static __forceinline int ordered_count(Class_0073ab3c *ai, int role)
{
    int ordered = 0;
    int i;
    for (i = 0; i < ai->field_30.field_8; i++)
        if (ai->field_30.field_4[i].field_4 == role)
            ordered++;
    for (i = 0; i < ai->field_1e4.field_8; i++)
        if (ai->field_1e4.field_4[i].field_4 == role)
            ordered++;
    return ordered;
}

// A unit of a role wanted, SetSize out of line
static __forceinline void add_called(Class_0073ab70 *array, const Type_0057d6b0 &unit)
{
    int index = array->field_8;
    array->resize(index + 1);
    array->field_4[index] = unit;
}
static __forceinline void add_unit(Class_0073ab3c *ai, int role, int kind)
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
    int move = array->field_8 - (index + 1);
    Class_0073d150 **gone = &array->field_4[index];
    for (int count = 1; count; count--, gone++)
        ByDestructor::let_go(gone);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

void Class_0073ab3c::FUN_0057fc50()
{
    int count = 0;
    for (int i = 0; i < field_48.field_8; i++) {
        if (!(field_48.field_4[i]->field_4 & 2) || field_48.field_4[i]->field_4 & 0x4000000) {
            remove_plain(&field_48, i);
            i--;
        } else if (region_of((Class_00730aec *)field_48.field_4[i]))
            count++;
        else if (i == 0 && field_48.field_8 > 1) {
            // The first is the one 0x57afd0 tries: another in its place
            swap_held(field_48.field_4[0], field_48.field_4[1]);
            i = -1;
        }
    }
    if (field_1c4 & 0x8000 && field_1cc & 2 && ordered_count(this, 7) + count < 2)
        want_unit(this, 7);
}

void Class_0073ab3c::FUN_00581a30()
{
    int units = 0;
    for (int unit = 0; unit < field_14c.field_8; unit++)
        units += ((Class_00733594 *)field_14c.field_4[unit])->field_114.field_8;
    units += FUN_00586250(&field_1b0) + FUN_00586250(&field_188) + FUN_00586250(&field_174);
    int wanted = (units + 9) / 10;
    int count = buildings_of_kind(field_44, 0x10);
    if (count) {
        if (field_1c4 & 0x100 && role_count(this, 6, field_84) < 2) {
            add_unit(this, 6, 0x10);
            field_1cc &= ~8;
        } else
            field_1cc |= 8;
        int i;
        // (the original's: the one moved down to a removed one's place isn't
        // looked at)
        for (i = 0; i < field_84.field_8; i++)
            if (!(field_84.field_4[i]->field_4 & 2))
                List<ByDestructor>::remove_at(&field_84, i);
    }
    if (field_1c4 & 0x80 && count < (wanted + 4) / 5) {
        FUN_0057d390(0x10, -1, -1, -1, 0);
        field_1cc &= ~4;
        return;
    }
    field_1cc |= 4;
}

static __forceinline int at_most(int value, int limit)
{
    return value < limit ? value : limit;
}

// Its enemy's part in the level (0x580650, inline)
static __forceinline Class_00733b90 *enemy_of(Class_0073ab3c *ai)
{
    if (ai->field_ec >= 0 && ai->field_1c4 & 0x8000000) {
        Class_0073a940 *level = ai->field_44->FUN_004c82b0();
        Class_00730a1c *enemy = DAT_00767a6c[ai->field_ec];
        return enemy->FUN_0046ded0(level_index(level));
    }
    return 0;
}

void Class_0073ab3c::FUN_00581de0()
{
    if (field_1c4 & 0x1000000) {
        int count = buildings_of_kind(field_44, 0xb) + buildings_of_kind(field_44, 0xd);
        int wanted = 0;
        Class_00733b90 *enemy = enemy_of(this);
        if (enemy) {
            wanted = at_most(enemy->FUN_004c8ff0()->FUN_005785a0(0xd), 2)
                + enemy->FUN_004c8ff0()->FUN_005785a0(0xb);
        }
        if (!wanted)
            wanted = 1;
        if (count < wanted) {
            FUN_0057d390(0xd, -1, -1, -1, 0);
            FUN_0057d390(0xb, -1, -1, -1, 0);
        }
    }
    if (field_1c4 & 0x2000000) {
        int count = buildings_of_kind(field_44, 0xc) + buildings_of_kind(field_44, 0xd);
        int wanted = 0;
        Class_00733b90 *enemy = enemy_of(this);
        if (enemy) {
            wanted = enemy->FUN_004c8ff0()->FUN_005785a0(0xd)
                + enemy->FUN_004c8ff0()->FUN_005785a0(0xc);
        }
        if (wanted <= 1)
            wanted = 2;
        if (count < wanted) {
            FUN_0057d390(0xd, -1, -1, -1, 0);
            FUN_0057d390(0xc, -1, -1, -1, 0);
        }
    }
    if (field_1c4 & 0x4000000) {
        int count = buildings_of_kind(field_44, 0xe);
        int wanted = 0;
        Class_00733b90 *enemy = FUN_00580650();
        if (enemy)
            wanted = enemy->FUN_004c8ff0()->FUN_005785a0(0xe);
        if (count < wanted)
            FUN_0057d390(0xe, -1, -1, -1, 0);
    }
}

// What a building of its or a unit aims at, kept in its field_ac
static __forceinline Class_0073d150 *aim_of(Class_0073d150 *unit)
{
    return ((Class_0072b6fc *)unit)->FUN_0040de10();
}

static __forceinline int is_unit_101(Class_0073d150 *object)
{
    return (object->FUN_00404110() & 0x101) == 0x101;
}

// The best shield the part's player has for a building
static __forceinline int shield_for(Class_00733b90 *part, Class_0072c744 *building)
{
    return part->field_8->FUN_0046dee0()->FUN_0052d690(building->field_c);
}

void Class_0073ab3c::FUN_0057c510(int a)
{
    if (!(field_1c4 & 0x2000))
        return;
    if (!a)
        set_size(&field_ac, 0, (ByDeleting *)0);
    Class_0072bcd4 **list = field_44->FUN_004cb610();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Class_0072c744 *building = building_at(list, i);
        FUN_0057be70(building);
        Class_0073d150 *aim = building->FUN_0040de10();
        if (aim && is_unit_101(aim)) {
            if (field_1c8 & 0x40) {
                int shield = shield_for(field_44, building);
                if (shield != building->field_a8) {
                    Class_0072dd94 *command = make_command(0x158);
                    command->field_18 = shield;
                    hold(command->field_24, (Class_0073d150 *)building);
                    building->FUN_00477690()->FUN_004c96e0(command);
                    release(command);
                }
            }
            add_enemy(this, aim);
        }
    }
    for (i = 0; i < field_5c.field_8; i++) {
        Class_0073d150 *aim = aim_of(field_5c.field_4[i]);
        if (aim && is_unit_101(aim))
            add_enemy(this, aim);
    }
    for (i = 0; i < field_48.field_8; i++) {
        Class_0073d150 *aim = aim_of(field_48.field_4[i]);
        if (aim && is_unit_101(aim))
            add_enemy(this, aim);
    }
    if (field_ac.field_8 > 0) {
        // The first attacked by its groups
        Class_0072dd94 *command = make_command(8);
        command->field_10[0] = 0;
        command->field_10[1] = 0;
        command->field_10[2] = 0;
        hold(command->field_24, field_ac.field_4[0]);
        if (field_44->field_8->field_4c != 2) {
            Class_00733c60 **groups = field_44->FUN_004cc930();
            int n = -1;
            while (List<ByDeleting>::next_live_at(*groups, n))
                if ((*groups)->field_4[n]->field_154 & 0x40000000)
                    (*groups)->field_4[n]->FUN_004c2820(command);
        } else if (field_188.field_8) {
            int n;
            for (n = 0; n < field_188.field_8; n++)
                field_188.field_4[n]->FUN_004c2820(command);
            if (a)
                for (n = 0; n < field_14c.field_8; n++)
                    field_14c.field_4[n]->FUN_004c2820(command);
        }
        release(command);
    }
    for (i = 0; i < field_104.field_8; i++)
        if (field_188.field_8 > i + 1) {
            Class_0072dd94 *command = make_command(7);
            command->field_10[0] = (BYTE)field_104.field_4[i].field_0;
            command->field_10[1] = (BYTE)field_104.field_4[i].field_2;
            command->field_10[2] = (BYTE)field_104.field_4[i].field_4;
            field_188.field_4[i + 1]->FUN_005463a0_s346(command);
            release(command);
        }
}

// --- a level gone -------------------------------------------------------------------------------

static __forceinline int is_in(Class_0073d150 *object, Class_0073a940 *level)
{
    return ((Class_0072b6fc *)object)->FUN_00477690()->FUN_004c82b0() == level;
}

// The objects of an array that are in the level let go of
template <class A, class Release>
static __forceinline void forget(A *array, Class_0073a940 *level, Release *)
{
    int i = 0;
    while (i < array->field_8) {
        if (array->field_4[i] && is_in(array->field_4[i], level))
            List<Release>::remove_at(array, i);
        else
            i++;
    }
}

static __forceinline void remove_order(Class_0073ab60 *array, int index)
{
    int move = array->field_8 - (index + 1);
    Type_0058f7a0 *gone = &array->field_4[index];
    for (int count = 1; count; count--, gone++)
        gone->~Type_0058f7a0();
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

void Class_0073ab3c::FUN_00579ca0(Class_0073a940 *level)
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
    while (i < field_1f8.field_8) {
        if (field_1f8.field_4[i].field_0 && is_in(field_1f8.field_4[i].field_0, level)
            || field_1f8.field_4[i].field_4
                && ((Class_0072dd94 *)field_1f8.field_4[i].field_4)->field_24
                && ((Class_0072b6fc *)((Class_0072dd94 *)field_1f8.field_4[i].field_4)->field_24)
                    ->FUN_00477690()
                && is_in(((Class_0072dd94 *)field_1f8.field_4[i].field_4)->field_24, level))
            remove_order(&field_1f8, i);
        else
            i++;
    }
    i = 0;
    while (i < field_20c.field_8) {
        if (field_20c.field_4[i] && ((Class_0072b6fc *)field_20c.field_4[i])->FUN_00477690()
            && is_in(field_20c.field_4[i], level))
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

static __forceinline RECT inside(Class_0073a940 *level)
{
    RECT tiles;
    int edge = level->field_34;
    tiles.left = level->field_8.left + edge;
    tiles.right = level->field_8.right - edge;
    tiles.top = level->field_8.top + edge;
    tiles.bottom = level->field_8.bottom - edge;
    return tiles;
}

int Class_0073ab3c::FUN_00582f30(Class_0072c744 *object, int x, int y, int *out_x, int *out_y,
                                 int (__stdcall *right)(Class_0072c744 *object, const int *x,
                                                        const int *y),
                                 int reached)
{
    DAT_009da990 = 0;
    RECT tiles = inside(field_44->FUN_004c82b0());
    FUN_005786b0();
    int from = y << 16 | x;
    for (int pass = 1; pass >= 0; pass--) {
        begin_search(from);
        do {
            int tile = DAT_009d6978.take();
            x = tile & 0xffff;
            y = tile >> 16;
            if (pass != 0 && !region_at(x, y, 0) && (DAT_008dc8a0[y][x] & 0x7000) != 0x4000)
                continue;
            if (right(object, &x, &y)) {
                int comes = 0;
                if (field_44->field_8->field_2c == 3)
                    comes = 1;
                for (int i = 0; i < field_48.field_8; i++) {
                    if (!(field_48.field_4[i]->field_4 & 2))
                        continue;
                    // (the original's: both are the tile's own, not the builder's)
                    Class_0073d168 *own = region_at(x, y, 0);
                    if (!own)
                        continue;
                    Class_0073d168 *region = region_at(x, y, 0);
                    if (region && (own == region || FUN_00564840(own, region))) {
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
static __forceinline int start_x(Class_0073a940 *level, int number)
{
    return level->field_48.field_24[number].field_4 & 1
        ? level->field_48.field_24[number].field_0 + level->field_8.left : -1;
}
static __forceinline int start_y(Class_0073a940 *level, int number)
{
    return level->field_48.field_24[number].field_4 & 1
        ? level->field_48.field_24[number].field_1 + level->field_8.top : -1;
}

static __forceinline void mark(Class_0073ab3c *ai, Class_0072c744 *building, int a)
{
    ai->FUN_0057b940(building, high_byte(building->field_24.field_0), high_byte(building->field_24.field_2),
                     a);
}

// The tiles taken by its buildings, those of others that it leads to and those
// ordered; the starting point too, if asked
void Class_0073ab3c::FUN_0057cbd0(int a)
{
    Class_0073a940 *level = field_44->FUN_004c82b0();
    Type_00568a30::Start *start = &level->field_48.field_24[field_44->field_1c];
    int x = start->field_4 & 1 ? start->field_0 : -1;
    if (x >= 0)
        x += level->field_8.left;
    int y = start->field_4 & 1 ? start->field_1 : -1;
    if (y >= 0)
        y += level->field_8.top;
    if (field_1c8 & 0x400)
        for (int dx = -2; dx < 2; dx++)
            for (int dy = -2; dy < 2; dy++)
                TAKE_TILE(x + dx, y + dy)
    Class_0072bcd4 **list = field_44->FUN_004cb610();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*list, i)) {
        Class_0072c744 *building = building_at(list, i);
        mark(this, building, a);
        int kind = building->field_fc;
        if (kind == 1 || kind == 2 || kind == 0xe || kind == 0xf)
            for (int n = 0; n < building->FUN_0042efe0(); n++)
                mark(this, (Class_0072c744 *)building->field_158.field_4[n], a);
    }
    Class_0072bcd4 **others = field_44->FUN_004cb630();
    i = -1;
    while (List<ByDeleting>::next_live_at(*others, i)) {
        Class_0072c744 *building = building_at(others, i);
        Class_0072c744 *other = (Class_0072c744 *)building->field_238;
        int building_x = high_byte(building->field_24.field_0);
        int building_y = high_byte(building->field_24.field_2);
        if (other)
            FUN_0057b940(other, building_x, building_y, a);
        else
            FUN_0057b940(building, building_x, building_y, a);
    }
    Class_00730a68 *orders = field_44->FUN_004cb650();
    for (int n = 0; n < orders->field_8; n++)
        if (orders->field_4[n].field_8 == field_44 && orders->field_4[n].field_4) {
            Class_0072dd94 *command = orders->field_4[n].field_4;
            Class_0072c744 *building
                = (Class_0072c744 *)FUN_00475550(command->field_1c, field_44, 1);
            command = orders->field_4[n].field_4;
            FUN_0057b940(building, command->field_10[0], command->field_10[1], a);
            release(building);
        }
}

void Class_0073ab3c::LS_00580870(int *x, int *y)
{
    Class_0073a940 *level = field_44->FUN_004c82b0();
    *x = start_x(level, field_44->field_1c);
    *y = start_y(level, field_44->field_1c);
    RECT tiles = inside(level);
    begin_search(*y << 16 | *x);
    do {
        int tile = DAT_009d6978.take();
        *x = tile & 0xffff;
        *y = tile >> 16;
        int what = DAT_008dc8a0[*y][*x];
        int ground = 1 << (what & 0xf);
        if ((ground & (WORD)DAT_0073a890 || ground & DAT_0073a894) && !(what & 0x7000))
            break;
        search_about(*x, *y, tiles);
    } while (DAT_009d6978.field_2004 != DAT_009d6978.field_2008);
}

int Class_0073ab3c::LS_00580da0(Class_00730aec *unit)
{
    int players = 0;
    for (int i = 0; i < 16; i++)
        if (DAT_00767a6c[i])
            players++;
    Class_0073a940 *level = field_44->FUN_004c82b0();
    int x = start_x(level, field_44->field_1c);
    int y = start_y(level, field_44->field_1c);
    // (the original's: the unit's place is made 256 times as large, not the tile's)
    x = unit->field_24.field_0 * 256 - x;
    if (x < 0)
        x = -x;
    y = unit->field_24.field_2 * 256 - y;
    if (y < 0)
        y = -y;
    int far_off = x < y ? x / 2 + y : y / 2 + x;
    return far_off <= (players > 9) * 2 + 1;
}

int Class_0073ab3c::LS_00580e60(int player)
{
    Class_00730a1c *owner = DAT_00767a6c[player];
    if (!owner)
        return 0;
    if (owner->FUN_0046ded0(level_index(field_44->FUN_004c82b0()))) {
        Class_0073d150 *hero = owner->FUN_004735b0(0);
        if (!hero || LS_00580da0((Class_00730aec *)hero))
            return 0;
        for (int i = 0; i < field_98.field_8; i++) {
            Class_0072dd94 *command;
            if (((Class_0072b6fc *)field_98.field_4[i])->LS_00557310_s310()) {
                int x, y;
                LS_00580870(&x, &y);
                command = make_command(0x33);
                command->field_10[0] = (BYTE)x;
                command->field_10[1] = (BYTE)y;
            } else {
                command = make_command(0x2f);
                hold(command->field_24, hero);
            }
            ((Class_0072b6fc *)field_98.field_4[i])->FUN_005463a0_s346(command);
            release(command);
        }
    }
    return 1;
}

void Class_0073ab3c::LS_005820a0()
{
    int count = 0;
    for (int i = 0; i < field_98.field_8; i++) {
        if (!(field_98.field_4[i]->field_4 & 2)) {
            List<Inline>::remove_at(&field_98, i);
            i--;
        } else
            count++;
    }
    if (field_1c8 & 0x200 && field_1cc & 2 && ordered_count(this, 15) + count < 4)
        want_unit(this, 15);
}

void Class_0073ab3c::LS_00583d10()
{
    int count = 0;
    Type_00455890 *list = (Type_00455890 *)field_44->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i))
        if (((Class_0072c744 *)list->field_0->field_4[i])->field_2f0 >> 16 == 0x10)
            count++;
    if (!(field_1c4 & 0x200) || !count)
        return;
    int number = 0;
    for (int n = 0; n < field_84.field_8; n++) {
        Class_0072c744 *building = 0;
        Type_00455890 *buildings = (Type_00455890 *)field_44->FUN_004cb610();
        int at = -1;
        while (buildings->FUN_00455890(&at))
            if (((Class_0072c744 *)buildings->field_0->field_4[at])->field_2f0 == number + 0x100000) {
                building = (Class_0072c744 *)buildings->field_0->field_4[at];
                break;
            }
        number = (number + 1) % count;
        if (building && ((Class_0072b6fc *)field_84.field_4[n])->FUN_0049bd90_s253() != building) {
            Class_0072dd94 *command = make_command(0x2d);
            command->field_10[0] = 0;
            command->field_10[1] = 0;
            command->field_10[2] = 0;
            hold(command->field_24, (Class_0073d150 *)building);
            ((Class_0072b6fc *)field_84.field_4[n])->FUN_005463a0_s346(command);
            release(command);
        }
    }
}

int Class_0073ab3c::LS_00586400(Class_0072b6fc *vehicle, Class_00733c60 *first,
                                Class_00733c60 *second)
{
    int i;
    for (i = 0; i < first->field_8; i++)
        if (!first->field_4[i]->LS_004c56a0() && first->field_4[i]->field_114.field_8
            && !(first->field_4[i]->field_154 & 0x10)) {
            vehicle->FUN_0040df00(first->field_4[i], 1);
            return 1;
        }
    for (i = 0; i < second->field_8; i++)
        if (!second->field_4[i]->LS_004c56a0() && second->field_4[i]->field_114.field_8) {
            vehicle->FUN_0040df00(second->field_4[i], 1);
            return 1;
        }
    for (i = 0; i < second->field_8; i++)
        if (!second->field_4[i]->LS_004c56a0()) {
            vehicle->FUN_0040df00(second->field_4[i], 1);
            return 1;
        }
    for (i = 0; i < first->field_8; i++)
        if (!first->field_4[i]->LS_004c56a0()) {
            vehicle->FUN_0040df00(first->field_4[i], 1);
            return 1;
        }
    return 0;
}

// --- what's to be built --------------------------------------------------------------------------

// One plan let go of and the rest moved down
template <class Release>
static __forceinline void remove_plan(Class_0073ab80 *array, int index, Release *)
{
    int move = array->field_8 - index - 1;
    Class_0073d150 **gone = &array->field_4[index].field_c;
    for (int count = 1; count; count--, gone++)
        Release::let_go(gone);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

// Every player's buildings in the level, and what it has ordered, taken
static __forceinline void take_all(Class_0073ab3c *ai, int kind)
{
    memset(DAT_009d4978, 0, sizeof DAT_009d4978);
    for (int i = 0; i < 16; i++) {
        Class_00730a1c *player = DAT_00767a6c[i];
        if (!player)
            continue;
        Class_00733b90 *part = player->FUN_0046ded0(ai->field_44->FUN_004c82c0());
        if (part)
            part->FUN_004c8ff0()->FUN_0057cbd0(kind);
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

typedef int (__stdcall *Right)(Class_0072c744 *object, const int *x, const int *y);

int Class_0073ab3c::FUN_0057d6b0()
{
    int plans = field_1d0.field_8;
    for (int i = 0; i < plans; i++) {
        Type_0058f470 *plan = &field_1d0.field_4[i];
        if (plan->field_0 == 1) {
            Class_0072c744 *building = numbered_by_call(field_44, plan->field_8);
            if (!building) {
                remove_plan(&field_1d0, i, (Inline *)0);
                return 1;
            }
            int entry = building->field_10[0xdc / 4];
            if (entry == -1) {
                remove_plan(&field_1d0, i, (Inline *)0);
                return 1;
            }
            Class_0072c744 *made = (Class_0072c744 *)FUN_00475550(entry, field_44, 1);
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
            for (int n = 0; n < field_1c.field_8; n++)
                if (field_1c.field_4[n].field_c == plan->field_8 && --wanted == 0) {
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
            int x = high_byte(building->field_24.field_0);
            int y = high_byte(building->field_24.field_2);
            take_all(this, plan->field_8 >> 16);
            int out_x, out_y;
            if (field_220[plan->field_4] == 0
                && FUN_00582f30((Class_0072c744 *)&pair, x, y, &out_x, &out_y, (Right)FUN_0057e380, 1)) {
                FUN_0057ae90(plan->field_8, (WORD)out_x, (WORD)out_y);
                release(made);
                continue;
            }
            count_failure(field_220[plan->field_4]);
            remove_plan(&field_1d0, i, (Inline *)0);
            release(made);
            return 1;
        } else if (plan->field_0 == 0) {
            int entry = DAT_00767ac0.FUN_004ba660(FUN_0057b290(plan->field_4));
            if (numbered_by_call(field_44, plan->field_8)) {
                remove_plan(&field_1d0, i, (ByDestructor *)0);
                return 1;
            }
            int ordered = 0;
            for (int n = 0; n < field_8.field_8; n++)
                if (field_8.field_4[n].field_c == plan->field_8) {
                    ordered = 1;
                    break;
                }
            if (ordered)
                continue;
            Class_0072c744 *made = (Class_0072c744 *)FUN_00475550(entry, field_44, 1);
            if (!FUN_0057afd0(made)) {
                release(made);
                return 1;
            }
            Inline_004127b0 point;
            if (plan->field_10 != -1 && plan->field_14 != -1) {
                point.field_0 = plan->field_10;
                point.field_2 = plan->field_14;
                // The second race's kind 1 stands on its tile either way
                if (plan->field_4 == 1 && field_44->field_8->field_2c == 2) {
                    point.field_0--;
                    point.field_4 = 0;
                    DAT_009da990 = 0;
                    if (can_stand(made, (Type_004127b0 *)&point, 0)) {
                        FUN_0057b1c0(point.field_0, point.field_2, entry, plan->field_8);
                        release(made);
                        return 1;
                    }
                    point.field_0 = plan->field_10;
                    point.field_2 = plan->field_14 + 1;
                    DAT_009da990 = 1;
                    if (can_stand(made, (Type_004127b0 *)&point, 1)) {
                        FUN_0057b1c0(point.field_0, point.field_2, entry, plan->field_8);
                        release(made);
                        return 1;
                    }
                }
            } else if (plan->field_8 >> 16 == 7 && plan->field_8 - 0x70000 > 0) {
                // The kind 7 by the kind 6 of its number
                Class_0072c744 *building = numbered_by_call(field_44, plan->field_8 - 0x10000);
                if (building) {
                    point.field_0 = high_byte(building->field_24.field_0);
                    point.field_2 = high_byte(building->field_24.field_2);
                } else
                    FUN_00578850((Type_004127b0 *)&point);
            } else if (field_1c8 & 4) {
                Class_0073a940 *level = field_44->FUN_004c82b0();
                int number = field_44->field_1c;
                if (level->field_48.field_24[number].field_4 & 1) {
                    point.field_0 = level->field_48.field_24[number].field_0 + level->field_8.left;
                    point.field_2 = level->field_48.field_24[number].field_1 + level->field_8.top;
                } else {
                    point.field_0 = (level->field_8.right + level->field_8.left) / 2;
                    point.field_2 = (level->field_8.bottom + level->field_8.top) / 2;
                }
                point.field_4 = 0;
            } else
                FUN_00578850((Type_004127b0 *)&point);
            if (DAT_009da988) {
                for (int x = 0; x < 256; x++)
                    for (int y = 0; y < 256; y++)
                        DAT_008dc8a0[y][x] &= 0xf83fffff;
            }
            take_all(this, plan->field_8 >> 16);
            if (field_220[plan->field_4] == 0) {
                Right right;
                if (made->field_fc == 9 || made->field_fc == 0x1f || made->field_fc == 0x20)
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

static __forceinline int count_of_kind(Class_00733b90 *part, int kind)
{
    int count = 0;
    Type_00455890 *list = (Type_00455890 *)part->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i))
        if (building_at(&list->field_0, i)->field_2f0 >> 16 == kind)
            count++;
    return count;
}

// The same of those that say so (0x423600)
static __forceinline int working_of_kind(Class_00733b90 *part, int kind)
{
    int count = 0;
    Type_00455890 *list = (Type_00455890 *)part->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i))
        if (building_at(&list->field_0, i)->field_2f0 >> 16 == kind
            && building_at(&list->field_0, i)->FUN_00423600())
            count++;
    return count;
}

// As many as its enemy has of the kinds 8 and 7, two at least and three for
// the third race; one without a unit for the others
static __forceinline int wanted_mines(Class_0073ab3c *ai)
{
    int wanted;
    Class_00733b90 *enemy = ai->FUN_00580650();
    if (!enemy)
        wanted = 2;
    else {
        wanted = enemy->FUN_004c8ff0()->FUN_005785a0(8);
        wanted += enemy->FUN_004c8ff0()->FUN_005785a0(7);
        if (wanted < 2)
            wanted = 2;
    }
    if (wanted < 3 && ai->field_44->field_8->field_2c == 3)
        wanted = 3;
    if (ai->field_44->field_8->field_2c != 3 && ai->field_5c.field_8 == 0)
        wanted = 1;
    return wanted;
}

// A command to a unit about a building, at no place
static __forceinline void send_to(Class_0073d150 *unit, int type, Class_0072c744 *building)
{
    Class_0072dd94 *command = make_command(type);
    command->field_10[0] = 0;
    command->field_10[1] = 0;
    command->field_10[2] = 0;
    hold(command->field_24, (Class_0073d150 *)building);
    ((Class_0072b6fc *)unit)->FUN_005463a0_s346(command);
    release(command);
}

void Class_0073ab3c::FUN_00581020()
{
    int i;
    switch (field_44->field_8->field_2c) {
    case 3:
        if (field_1c4 & 0x10) {
            if (working_of_kind(field_44, 8) < wanted_mines(this)) {
                FUN_0057d390(8, -1, 0xff, -1, 0);
                field_1cc = field_1cc & ~1 | 2;
                return;
            }
        }
        field_1cc |= 3;
        return;
    case 2: {
        int mines = working_of_kind(field_44, 6);
        int refineries = count_of_kind(field_44, 7);
        if (field_1c4 & 0x10) {
            if (mines < wanted_mines(this)) {
                FUN_0057d390(6, -1, -1, -1, 0xff);
                field_1cc &= ~1;
            }
            if (mines && refineries)
                field_1cc |= 1;
            int ordered = 0;
            for (i = 0; i < field_8.field_8; i++)
                if (field_8.field_4[i].field_c >> 16 == 7)
                    ordered++;
            if (ordered + refineries < mines) {
                FUN_0057d390(7, -1, -1, -1, 0xff);
                field_1cc &= ~1;
            }
        }
        // (the original's: the one moved down to a removed one's place isn't
        // looked at)
        for (i = 0; i < field_5c.field_8; i++)
            if (!(field_5c.field_4[i]->field_4 & 2))
                List<ByDestructor>::remove_at(&field_5c, i);
        if (field_1c4 & 0x20) {
            if (ordered_count(this, 0) + field_5c.field_8 < refineries * 2) {
                add_unit(this, 0, 7);
                field_1cc &= ~2;
            } else if (field_5c.field_8 > 0)
                field_1cc |= 2;
        } else
            field_1cc |= 2;
        if (!(field_1c4 & 0x40) || mines < 1 || refineries < 1)
            return;
        int mine = 0;
        int refinery = 0;
        for (i = 0; i < field_5c.field_8; i++) {
            Class_0072c744 *from = numbered_by_call(field_44, mine + 0x60000);
            Class_0072c744 *to = numbered_by_call(field_44, refinery + 0x70000);
            mine = (mine + 1) % mines;
            refinery = (refinery + 1) % refineries;
            if (((Class_0072b6fc *)field_5c.field_4[i])->FUN_0049bd90_s209() != to)
                send_to(field_5c.field_4[i], 0x1c, to);
            if (((Class_0072b6fc *)field_5c.field_4[i])->FUN_0049bd90_s204() != from)
                send_to(field_5c.field_4[i], 0x1a, from);
        }
        return;
    }
    case 1: {
        int refineries = count_of_kind(field_44, 7);
        if (field_1c4 & 0x10 && refineries < wanted_mines(this)) {
            FUN_0057d390(7, -1, 0xff, -1, 0);
            field_1cc &= ~1;
        } else
            field_1cc |= 1;
        for (i = 0; i < field_5c.field_8; i++)
            if (!(field_5c.field_4[i]->field_4 & 2))
                List<ByDeleting>::remove_at(&field_5c, i);
        if (field_1c4 & 0x20) {
            if (ordered_count(this, 1) + field_5c.field_8 < refineries * 4) {
                add_unit(this, 1, 7);
                field_1cc &= ~2;
            } else if (field_5c.field_8 > 0)
                field_1cc |= 2;
        } else
            field_1cc |= 2;
        if (!(field_1c4 & 0x40) || refineries < 1)
            return;
        int refinery = 0;
        for (i = 0; i < field_5c.field_8; i++) {
            Class_0072c744 *to = numbered_by_call(field_44, refinery + 0x70000);
            refinery = (refinery + 1) % refineries;
            if (((Class_0072b6fc *)field_5c.field_4[i])->FUN_0049bd90_s183() != to)
                send_to(field_5c.field_4[i], 0x1c, to);
        }
        return;
    }
    }
}

// --- the groups sent out -------------------------------------------------------------------------

// Something of the enemy's in the level: a building of a kind (any for -1),
// the first of the list, or 0
static __forceinline Class_0072c744 *enemy_building(Class_0073ab3c *ai, int kind)
{
    Class_00730a1c *enemy = DAT_00767a6c[ai->field_ec];
    Class_0073a940 *level = ai->field_44->FUN_004c82b0();
    if (!enemy)
        return 0;
    Type_00455890 *list =
        (Type_00455890 *)enemy->FUN_0046ded0(level_index(level))->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(&list->field_0, i);
        if (building->field_fc == kind || kind < 0)
            return building;
    }
    return 0;
}

// A group's command, and that it's on its way
static __forceinline void send_groups(Class_00733c60 *groups, Class_0072dd94 *command)
{
    for (int i = 0; i < groups->field_8; i++)
        if (groups->field_4[i]->field_114.field_8) {
            groups->field_4[i]->FUN_005463a0_s346(command);
            groups->field_4[i]->field_154 |= 0x10;
        }
}

static __forceinline void tell_groups(Class_00733c60 *groups, int type)
{
    Class_0072dd94 *command = make_command(type);
    for (int i = 0; i < groups->field_8; i++)
        if (groups->field_4[i]->field_114.field_8)
            groups->field_4[i]->FUN_005463a0_s346(command);
    release(command);
}

// Whether the first of some groups has its share of units
static __forceinline int is_full(const Class_00733c60 *groups, int most, int share)
{
    return groups->field_8 && groups->field_4[0]->field_114.field_8 >= most / share;
}

// Of no use on the first pass if there's no way to it
static __forceinline Class_0072c744 *if_reached(Class_0072c744 *target, Class_0073d168 *region,
                                                int pass)
{
    if (pass && (!region || !FUN_0057ebb0(target, region)))
        return 0;
    return target;
}

static __forceinline void to_tile(Class_0072dd94 *command, const Class_0072c744 *target)
{
    command->field_10[0] = high_byte(target->field_24.field_0);
    command->field_10[1] = high_byte(target->field_24.field_2);
    command->field_10[2] = (BYTE)(target->field_24.field_4 >> 13);
}

extern "C" int __stdcall FUN_00565a50(int x, int y, int layer, int *to_x, int *to_y, int *to_layer,
                                      unsigned kind);

void Class_0073ab3c::FUN_0057f040()
{
    if (!(field_1c4 & 0x4000))
        return;
    FUN_0057e850();
    FUN_00580b30();
    if (field_ec < 0)
        return;
    int share = 1;
    if (field_1c4 & 0x10000000)
        share = 2;
    int at_limit = 0;
    if (field_44->field_8->LS_0054c0a0()) {
        Class_00730a1c *player = field_44->field_8;
        int limit = player->FUN_006320b0();
        if (player->FUN_004734c0() < limit / 10)
            at_limit = 1;
    }
    if ((is_full(&field_14c, field_140, share) || is_full(&field_174, field_148, share)
         || is_full(&field_160, field_144, share))
            && (!(next_random() & 7) || field_1c4 & 0x10000000)
        || at_limit) {
        DAT_009d0950.remove_all();
        Class_0073d168 *region = 0;
        Class_00733594 *group = field_14c.field_4[0];
        if (group->field_114.field_8) {
            int layer = group->FUN_004c6770();
            int y = group->FUN_004c6750();
            int x = group->FUN_004c6730();
            region = region_at(x, y, layer);
        }
        while (field_20c.field_8 && !(field_20c.field_4[0]->field_4 & 2))
            List<ByDestructor>::remove_at(&field_20c, 0);
        // First only what the first group can come to, then anything
        Class_0072c744 *target = 0;
        for (int pass = 1; pass >= 0; pass--) {
            if (target)
                break;
            if (field_20c.field_8)
                target = if_reached((Class_0072c744 *)field_20c.field_4[0], region, pass);
            // (the original's: with kinds to look for, that one isn't kept)
            for (int i = 0; i < field_2b0.field_8; i++) {
                target = if_reached(enemy_building(this, field_2b0.field_4[i]), region, pass);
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
            Class_00730a1c *enemy = DAT_00767a6c[field_ec];
            Class_0073a940 *level = field_44->FUN_004c82b0();
            if (enemy) {
                Class_00733c50 **units = enemy->FUN_0046ded0(level_index(level))->FUN_004cd390();
                int i = -1;
                if (List<ByDestructor>::next_live(*units, i))
                    target = (Class_0072c744 *)(*units)->field_4[0];
            }
        }
        if (target) {
            Class_0072dd94 *command = make_command(7);
            to_tile(command, target);
            field_2a8.field_0 = command->field_10[0];
            field_2a8.field_2 = command->field_10[1];
            field_2a8.field_4 = command->field_10[2];
            send_groups(&field_14c, command);
            send_groups(&field_174, command);
            send_groups(&field_160, command);
            if (field_1c4 & 0x10000000) {
                Class_0072dd94 *second = make_command(7);
                to_tile(second, target);
                send_groups(&field_188, second);
                send_groups(&field_1b0, second);
                send_groups(&field_19c, second);
                release(second);
            }
            release(command);
        }
        field_1c4 &= ~0x10000000;
    }
    if (field_1c8 & 0x400 && !LS_00580e60(field_ec) && !LS_00580e60(field_44->field_1c)) {
        // Its enemy's hero or its own not fetched: an ally's, else anyone's
        int fetched = 0;
        int i;
        for (i = 0; i < 16; i++) {
            Class_00730a1c *player = DAT_00767a6c[i];
            if (!player)
                continue;
            Class_00733b90 *part = player->FUN_0046ded0(level_index(field_44->FUN_004c82b0()));
            if (part && field_44->field_8->field_48 & part->field_8->field_30
                && (fetched = LS_00580e60(i)) != 0)
                break;
        }
        if (fetched)
            for (i = 0; i < 16; i++) {
                Class_00730a1c *player = DAT_00767a6c[i];
                if (player && player->FUN_0046ded0(level_index(field_44->FUN_004c82b0()))
                    && LS_00580e60(i))
                    break;
            }
    }
    if (field_14c.field_8 && field_14c.field_4[0]->field_114.field_8
        && field_2a8.field_0 != (WORD)0x8000) {
        int x = field_14c.field_4[0]->FUN_004c6730();
        int y = field_14c.field_4[0]->FUN_004c6750();
        int layer = field_14c.field_4[0]->FUN_004c6770();
        int to_x = (short)field_2a8.field_0;
        int to_y = (short)field_2a8.field_2;
        int to_layer = (short)field_2a8.field_4;
        int there = FUN_00565a50(x, y, layer, &to_x, &to_y, &to_layer, 0);
        Inline_004127b0 home;
        FUN_00578850((Type_004127b0 *)&home);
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

static __forceinline int its_turn(Class_00733b90 *part, unsigned every, unsigned tick)
{
    return (unsigned)part->FUN_004c82b0()->field_40 % every == tick;
}

// The units some groups at home have room for
static __forceinline int room_in(const Class_00733c60 *groups, int most)
{
    int room = 0;
    for (int i = 0; i < groups->field_8; i++)
        if (!(groups->field_4[i]->field_154 & 0x10))
            room += most - groups->field_4[i]->field_114.field_8;
    return room;
}

static __forceinline int called_count(Class_0073ab3c *ai, int role)
{
    int called = 0;
    for (int i = 0; i < ai->field_1e4.field_8; i++)
        if (ai->field_1e4.field_4[i].field_4 == role)
            called++;
    return called;
}

// A unit wanted for a role while fewer are ordered than there's room for,
// one at a time
static __forceinline void want_up_to(Class_0073ab3c *ai, int role, int wanted)
{
    if (ordered_count(ai, role) < wanted && !called_count(ai, role))
        add_unit(ai, role, -1);
}

static __forceinline int may_make(Class_0073ab3c *ai, int role, unsigned bit)
{
    return ai->field_44->field_8->FUN_0046def0()->FUN_005759f0(role, 0) != -1
           && DAT_00749878 & bit && ai->field_1cc & 2;
}

static __forceinline void make_groups(Class_0073ab3c *ai)
{
    ai->field_1c4 &= ~4;
    ai->FUN_00579230(&ai->field_14c, 3);
    ai->FUN_00579230(&ai->field_160, 3);
    ai->FUN_00579230(&ai->field_174, 1);
    ai->FUN_00579230(&ai->field_188, 1);
    ai->FUN_00579230(&ai->field_19c, 1);
    ai->FUN_00579230(&ai->field_1b0, 0);
}

// How many of the groups that a role's unit goes with have units and lack it
#define LACKING(count, role, has)                                                       \
    int count = 0;                                                                      \
    int n;                                                                              \
    if (!field_44->field_8->FUN_0046def0()->FUN_00577000(role)) {                       \
        for (n = 0; n < field_14c.field_8; n++)                                         \
            if (!field_14c.field_4[n]->has() && field_14c.field_4[n]->field_114.field_8) \
                count++;                                                                \
    } else {                                                                            \
        for (n = 0; n < field_160.field_8; n++)                                         \
            if (!field_160.field_4[n]->has() && field_160.field_4[n]->field_114.field_8) \
                count++;                                                                \
    }

void Class_0073ab3c::FUN_00582160()
{
    if (!DAT_00749878)
        return;
    int i;
    if (field_1c8 & 1 && (unsigned)field_44->FUN_004c82b0()->field_40 >= 3) {
        // The units it began with
        field_1c8 &= ~1;
        Class_00733c50 **units = field_44->FUN_004cd390();
        i = -1;
        while (List<ByDeleting>::next_live_at(*units, i))
            FUN_00583fd0((Class_0072b6fc *)(*units)->field_4[i], 0);
        field_44->field_8->FUN_0046def0()->FUN_00576e90();
    }
    if (field_1c4 & 4)
        make_groups(this);
    if (field_2c8)
        FUN_006ce4f0(field_2c8);
    if (field_1c8 & 0x400)
        for (i = 0; i < field_98.field_8; i++) {
            if (!((Class_0072b6fc *)field_98.field_4[i])->LS_00557310_s310())
                continue;
            Class_0072dd94 *current = (Class_0072dd94 *)((Class_0073619c *)field_98.field_4[i])->field_fc.field_0;
            if (current)
                current->field_8++;
            if (!current || current->field_c != 0x33) {
                int x, y;
                LS_00580870(&x, &y);
                Class_0072dd94 *command = make_command(0x33);
                command->field_10[0] = (BYTE)x;
                command->field_10[1] = (BYTE)y;
                ((Class_0072b6fc *)field_98.field_4[i])->FUN_005463a0_s346(command);
                release(command);
            }
            if (current)
                release(current);
        }
    FUN_00588000();
    if (its_turn(field_44, 200, 25) && DAT_00749878 & 1)
        FUN_0057c510(0);
    if (its_turn(field_44, field_2a4, 50) && DAT_00749878 & 2)
        FUN_0057f040();
    if (its_turn(field_44, 200, 65) && DAT_00749878 & 4 && field_1cc & 2
        && field_1c4 & 0x20000000) {
        Type_00455890 *list = (Type_00455890 *)field_44->FUN_004cb610();
        i = -1;
        while (list->FUN_00455890(&i))
            FUN_0058dd80(building_at(&list->field_0, i));
    }
    if (its_turn(field_44, 200, 10) && DAT_00749878 & 8)
        FUN_00581020();
    if (its_turn(field_44, 20, 5) && DAT_00749878 & 0x10)
        for (i = 0; i < field_1e4.field_8; i++)
            if (FUN_0057b690(-1, field_1e4.field_4[i].field_0, field_1e4.field_4[i].field_4)) {
                int move = field_1e4.field_8 - i - 1;
                if (move)
                    memcpy(&field_1e4.field_4[i], &field_1e4.field_4[i + 1],
                           move * sizeof *field_1e4.field_4);
                field_1e4.field_8--;
                i--;
            }
    if (its_turn(field_44, 200, 125) && DAT_00749878 & 0x20) {
        LS_00583d10();
        if (field_1cc & 2)
            FUN_00581a30();
    }
    if (its_turn(field_44, 200, 150) && DAT_00749878 & 0x40 && field_1cc & 2) {
        if (field_1c4 & 0x800 && FUN_005785a0(0xf) < FUN_005806b0())
            FUN_0057d390(0xf, -1, -1, -1, 0);
        if (field_1c4 & 0x1000)
            field_44->field_8->FUN_0046def0()->FUN_00573ed0();
    }
    if (its_turn(field_44, 200, 175) && DAT_00749878 & 0x80) {
        FUN_0057fc50();
        FUN_00580330();
        FUN_00580070();
        FUN_00586280();
        LS_005820a0();
        FUN_00580830();
    }
    if (its_turn(field_44, 200, 185) && DAT_00749878 & 0x100)
        FUN_00581de0();
    if (its_turn(field_44, 20, 10) && DAT_00749878 & 0x200)
        FUN_0057d6b0();
    if (its_turn(field_44, 200, 198) && DAT_00749878 & 0x400 && field_1cc & 2)
        FUN_0057c160();
    // The groups' units
    if (field_1c4 & 0x200000 && may_make(this, 8, 0x800)) {
        int room = room_in(&field_14c, field_140);
        want_up_to(this, 8, room + room_in(&field_188, field_140));
    }
    if (field_1c4 & 0x400000 && may_make(this, 0xd, 0x1000)) {
        int room = room_in(&field_174, field_148);
        want_up_to(this, 0xd, room + room_in(&field_1b0, field_148));
    }
    if (field_1c4 & 0x800000 && may_make(this, 0xb, 0x2000)) {
        int room = room_in(&field_160, field_144);
        want_up_to(this, 0xb, room + room_in(&field_19c, field_144));
    }
    // What goes with them (the original's: the first of these never has its turn)
    if (its_turn(field_44, 10, 10) && field_1c4 & 0x20000 && may_make(this, 2, 0x4000)) {
        LACKING(lacking, 2, FUN_0049bd90_s134)
        want_up_to(this, 2, lacking);
    }
    if (its_turn(field_44, 20, 15) && field_1c4 & 0x40000 && may_make(this, 3, 0x8000)) {
        LACKING(lacking, 3, FUN_0049bd90_s133)
        want_up_to(this, 3, lacking);
    } else if (its_turn(field_44, 20, 8) && field_1c4 & 0x40000 && may_make(this, 4, 0x8000)) {
        LACKING(lacking, 3, FUN_0049bd90_s132)
        want_up_to(this, 4, lacking);
    } else if (its_turn(field_44, 20, 11) && field_1c8 & 0x100 && may_make(this, 0xe, 0x8000)) {
        LACKING(lacking, 0xe, LS_004c56a0)
        if (ordered_count(this, 0xe) < lacking && !called_count(this, 0xe))
            want_unit(this, 0xe);
    }
    if (its_turn(field_44, 400, 191) && DAT_00749878 & 0x80) {
        field_44->field_8->FUN_0046def0()->FUN_005759f0(8, 1);
        field_44->field_8->FUN_0046def0()->FUN_005759f0(0xd, 1);
        field_44->field_8->FUN_0046def0()->FUN_005759f0(0xb, 1);
    }
}

// --- a unit added --------------------------------------------------------------------------------

static __forceinline void add_held(Class_00733c50 *array, Class_0073d150 *object)
{
    int index = array->field_8;
    array->FUN_0056cee0(index + 1, -1, 1);
    hold(array->field_4[index], object);
}

// The order a unit comes from, by who makes it: its place, or -1
static __forceinline int order_of(Class_0073ab3c *ai, Class_0073d150 *maker)
{
    for (int i = 0; i < ai->field_30.field_8; i++)
        if (ai->field_30.field_4[i].field_0 == maker)
            return i;
    return -1;
}

static __forceinline void remove_unit_order(Class_0073ab3c *ai, Class_0073d150 *maker)
{
    int index = order_of(ai, maker);
    if (index == -1)
        return;
    Type_0058f070 *order = &ai->field_30.field_4[index];
    int move = ai->field_30.field_8 - index - 1;
    order->~Type_0058f070();
    if (move)
        memcpy(&ai->field_30.field_4[index], &ai->field_30.field_4[index + 1],
               move * sizeof *ai->field_30.field_4);
    ai->field_30.field_8--;
}

// What finds the resources a miner starts at (src/ai.cpp)
extern "C" int __stdcall FUN_005850f0(int unused, const int *x, const int *y);

void Class_0073ab3c::FUN_00583fd0(Class_0072b6fc *vehicle, Class_0073d150 *maker)
{
    if (field_1c8 & 1)
        return;
    if (field_44->field_8->field_4c != 2) {
        if (maker)
            add_held(&field_d4, vehicle);
        return;
    }
    if (field_1c4 & 4)
        make_groups(this);
    int index;
    if ((vehicle->FUN_00404110() & 0x2c00101) == 0x2c00101)
        add_held(&field_48, vehicle);
    else if ((vehicle->FUN_00404110() & 0x20c00101) == 0x20c00101) {
        if (vehicle->LS_00557310_s245() || vehicle->LS_00557310_s244())
            LS_00586400(vehicle, &field_14c, &field_188);
        else
            add_held(&field_c0, vehicle);
    } else if ((vehicle->FUN_00404110() & 0x8c00101) == 0x8c00101)
        add_held(&field_70, vehicle);
    else if ((vehicle->FUN_00404110() & 0x4c00101) == 0x4c00101) {
        add_held(&field_5c, vehicle);
        int x, y;
        if (FUN_00582f30(0, high_byte(vehicle->field_24.field_0),
                         high_byte(vehicle->field_24.field_2), &x, &y, (Right)FUN_005850f0, 0)) {
            Class_0072dd94 *command = make_command(0xd);
            command->field_10[0] = (BYTE)x;
            command->field_10[1] = (BYTE)y;
            command->field_10[2] = 0;
            if (command->field_24)
                command->field_24->give_up();
            command->field_24 = 0;
            vehicle->FUN_005463a0_s346(command);
            release(command);
        }
        index = order_of(this, maker);
        if (index == -1)
            return;
        Class_0072c744 *building = numbered_by_call(field_44, field_30.field_4[index].field_14);
        if (building)
            send_to(vehicle, 0x1c, building);
    } else if ((vehicle->FUN_00404110() & 0x1c00101) == 0x1c00101) {
        add_held(&field_84, vehicle);
        index = order_of(this, maker);
        if (index == -1)
            return;
        Class_0072c744 *building = numbered_by_call(field_44, field_30.field_4[index].field_14);
        if (building)
            send_to(vehicle, 0x2d, building);
    } else if ((vehicle->FUN_00404110() & 0x10c00101) == 0x10c00101) {
        add_held(&field_5c, vehicle);
        index = order_of(this, maker);
        if (index == -1)
            return;
        Class_0072c744 *mine = 0;
        Type_00455890 *list = (Type_00455890 *)field_44->FUN_004cb610();
        int i = -1;
        while (list->FUN_00455890(&i)) {
            Class_0072c744 *building = building_at(&list->field_0, i);
            if ((building->field_fc == 9 || building->field_fc == 0x1f || building->field_fc == 0x20)
                && building->FUN_00423600()) {
                mine = building;
                break;
            }
        }
        Class_0072c744 *building = numbered_by_call(field_44, field_30.field_4[index].field_14);
        if (building)
            send_to(vehicle, 0x1c, building);
        if (mine)
            send_to(vehicle, 0x1a, mine);
    } else if ((vehicle->FUN_00404110() & 0x40c00101) == 0x40c00101)
        add_held(&field_98, vehicle);
    else {
        Class_00730aec *mount = vehicle->FUN_005463a0(0);
        if (mount && (mount->FUN_00404110() & 0x802) == 0x802) {
            switch (vehicle->field_10[0x98 / 4] >> 3 & 7) {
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
        } else if (!(vehicle->field_10[0x98 / 4] & 0x1000)) {
            switch (vehicle->field_10[0x98 / 4] >> 3 & 7) {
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
