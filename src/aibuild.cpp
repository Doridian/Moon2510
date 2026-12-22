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

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 214013 + 2531011;
    return (DAT_00757134 >> 16) & 0x7fff;
}

// --- its groups --------------------------------------------------------------------

extern "C" Class_00733594 *DAT_0073ab38;        // 0: what a slot let go of is set to

// A slot let go of by its deleting destructor (0x404820)
struct DeletingSlot {
    __forceinline DeletingSlot() : field_0(0) {}

    Class_0073d150 *field_0;
};
inline void destruct_elements(DeletingSlot *elements, int count)
{
    for (; count--; elements++)
        ((Type_00404820 *)elements)->FUN_00404820(0);
}

// The groups' array with its slots so
struct DeletingArray {
    typedef DeletingSlot Element;

    DWORD vtable;
    Element *field_4;
    int field_8;
    int field_c;
    int field_10;
};

static __forceinline Class_00733594 *make_group()
{
    Class_00733594 *group = (Class_00733594 *)FUN_006f32e0(sizeof(Class_00733594));
    return group ? group->FUN_004c12d0() : 0;
}

static __forceinline void clear_slot(Class_00733594 *&slot)
{
    Class_00733594 *none = DAT_0073ab38;
    if (slot)
        slot->give_up();
    slot = none;
}

void Class_0073ab3c::FUN_00579230(Class_00733c60 *groups, int count)
{
    if (field_44->field_8->field_48 != 2)
        return;
    int id, number;
    int i;
    for (i = count; i < groups->field_8; i++) {
        field_44->FUN_004cd620(groups->field_4[i]);
        clear_slot(groups->field_4[i]);
    }
    int old_count = groups->field_8;
    array_set_size((DeletingArray *)groups, count);
    for (i = old_count; i < groups->field_8; i++) {
        Class_00733594 *group = make_group();
        field_44->FUN_004cc940(&id, &number);
        group->FUN_004c1520(id, number);
        group->FUN_004c1820(1);
        group->FUN_004776b0(field_44);
        field_44->FUN_004cd3a0(group);
        hold(groups->field_4[i], group);
        release(group);
    }
}

// --- an object made from its names --------------------------------------------------------

extern "C" const GUID DAT_00730960;     // GUID_NULL
extern "C" Type_006fe590 *__cdecl FUN_00462c40(Type_006fe590 *out, int kind, const char *text,
                                               const char *name);
extern "C" Class_0073d150 *__stdcall FUN_00474d90(const Class_00732cc0 *record,
                                                  Class_00733b90 *part);

// A production record, let go of at the end
struct Record {
    __forceinline Record() { field_0.FUN_004b9140(); }
    __forceinline ~Record() { field_0.FUN_004b9460(); }

    Class_00732cc0 field_0;
};

// What the index holds for a name, let go of at the end
struct IndexEntry : public Type_006f67d0 {
    __forceinline IndexEntry() { FUN_006f67d0(); }
    __forceinline ~IndexEntry()
    {
        ((Type_006cde90 *)&field_14)->FUN_006cde90();
        field_c.release();
    }
};

// A file's id in the index, or the null one
static __forceinline const GUID &id_of(const char *name)
{
    IndexEntry entry;
    if (!DAT_00759f58.FUN_006f7530(name, &entry))
        return DAT_00730960;
    const GUID &id = entry.field_14 ? entry.field_14->field_8 : DAT_00730960;
    return id;
}

// An entry's values, by its id
static __forceinline DWORD *values_of(int id)
{
    return (DWORD *)DAT_00767ac0.field_4.field_4[id >> 16].entry((WORD)id)->field_18;
}

// A unit made for a player's part: its script's and its entry's names, those
// of what goes on its first two places and on those, and its shield
extern "C" Class_0073d150 *__stdcall FUN_00588800(Class_00733b90 *part, const char *script,
                                                  const char *name, const char *first,
                                                  const char *second, const char *on_first,
                                                  const char *on_second, int shield)
{
    if (!name)
        return 0;
    int id = DAT_00767ac0.FUN_004ba660(name);
    if (id == -1)
        return 0;
    Record made;
    Class_00732cc0 &record = made.field_0;
    if (script) {
        Type_006fe590 file;
        record.field_1c = id_of(FUN_00462c40(&file, 0x1801, DAT_00759e7c, script)
                                    ->field_0->field_c);
        file.release();
    }
    record.field_8 = id;
    DWORD *values = values_of(id);
    if ((values[0] & 0xc00101) != 0xc00101)
        return 0;
    record.field_18 = values[0x64 / 4] == -1 || shield < 0 ? -1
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
        int part_id = DAT_00767ac0.FUN_004ba660(first);
        if (part_id == -1)
            return 0;
        DWORD *part_values = values_of(part_id);
        if (!FUN_0052c2c0(values[0x6c / 4], part_values[0x3c / 4]))
            return 0;
        record.field_2c[0].field_0 = part_id;
        if (!part_values[0x40 / 4]) {
            if (on_first)
                return 0;
        } else {
            if (!on_first)
                return 0;
            int on_id = DAT_00767ac0.FUN_004ba660(on_first);
            if (on_id == -1)
                return 0;
            record.field_2c[0].field_4 = on_id;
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
        int part_id = DAT_00767ac0.FUN_004ba660(second);
        if (part_id == -1)
            return 0;
        DWORD *part_values = values_of(part_id);
        if (!FUN_0052c2c0(values[0x70 / 4], part_values[0x3c / 4]))
            return 0;
        record.field_2c[1].field_0 = part_id;
        if (!part_values[0x40 / 4]) {
            if (on_second)
                return 0;
        } else {
            if (!on_second)
                return 0;
            int on_id = DAT_00767ac0.FUN_004ba660(on_second);
            if (on_id == -1)
                return 0;
            record.field_2c[1].field_4 = on_id;
        }
    }
    return FUN_00474d90(&record, part);
}

// --- and put on the map ----------------------------------------------------------------

// A tile to try after the others, if it wasn't put there already
#define TRY_TILE(x, y)                                \
    if (!DAT_009d8988.has((y) * 256 + x)) {           \
        DAT_009d8988.add((y) * 256 + x);              \
        DAT_009d6978.put((y) << 16 | (x));            \
    }

int Class_0073ab3c::FUN_00583620(Class_0073d150 *object, int a, int x, int y, int *at_x,
                                 int *at_y)
{
    Class_0073a940 *level = field_44->FUN_004c82b0();
    int left = level->field_8.left + level->field_30;
    int right = level->field_8.right - level->field_30;
    int top = level->field_8.top + level->field_30;
    int bottom = level->field_8.bottom - level->field_30;
    FUN_005786b0();
    memset(&DAT_009d8988, 0, sizeof DAT_009d8988);
    DAT_009d6978.clear();
    DAT_009d6978.field_0[0x800] = x | y << 16;
    while (DAT_009d6978.field_2004 != DAT_009d6978.field_2008) {
        int tile = DAT_009d6978.take();
        int tile_x = tile & 0xffff;
        int tile_y = tile >> 16;
        ((Class_00730aec *)object)->FUN_0049bd80(tile_x, tile_y, a, 0, 1);
        if (object->field_4 & 4) {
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
    int move = array->field_8 - (index + 1);
    Type_00404820 *gone = (Type_00404820 *)&array->field_4[index];
    for (int count = 1; count--; gone = (Type_00404820 *)((typename A::Element *)gone + 1))
        gone->FUN_00404820(0);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

// A counted slot set, as hold is, all of it inline
static __forceinline void set_held(Class_0073d150 *&slot, Class_0073d150 *object)
{
    Class_0073d150 *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    if (old && --old->field_8 == 0) {
        if (old->field_4 & 1)
            old->FUN_006ffb80();
        old->FUN_006ef080(1);
    }
}

// A command kept for a building or a player to be given (0x588000)
static __forceinline void add_command(Class_0073ab3c *ai, Class_0073d150 *building,
                                      Class_0072dd94 *command)
{
    int index = ai->field_1f8.field_8;
    ai->field_1f8.resize(index + 1);
    set_held(ai->field_1f8.field_4[index].field_0, building);
    set_held(ai->field_1f8.field_4[index].field_4, (Class_0073d150 *)command);
}

// The point, and the entry of what's to be built there
static __forceinline void fill(Class_0072dd94 *command, unsigned x, unsigned y, int c, int d,
                               int entry)
{
    command->field_10[0] = (BYTE)x;
    command->field_10[1] = (BYTE)y;
    command->field_10[2] = (BYTE)c;
    command->field_10[3] = (BYTE)d;
    command->field_1c = entry;
}

void Class_0073ab3c::FUN_00585140(unsigned x, unsigned y, int c, int d, int entry,
                                  Class_0073d150 *building)
{
    if (field_44->field_8->field_48 != 2)
        return;
    int gives_up = next_random() % 17 > 12;
    Class_0072dd94 *kept;
    if (building) {
        if (gives_up) {
            for (int i = 0; i < field_1c.field_8; i++)
                if (field_1c.field_4[i].field_4.field_0 == x
                    && field_1c.field_4[i].field_4.field_2 == y) {
                    if (field_44->field_8->field_2c == 3)
                        field_e8--;
                    remove_at(&field_1c, i);
                    return;
                }
            return;
        }
        Class_0072dd94 *command = make_command(0xf9);
        fill(command, x, y, c, d, entry);
        kept = command;
        add_command(this, building, command);
    } else {
        if (gives_up) {
            FUN_005856a0(x, y);
            return;
        }
        if (field_44->field_8->field_2c == 3) {
            Class_0072dd94 *command = make_command(0x124);
            fill(command, x, y, c, d, entry);
            kept = command;
            add_command(this, 0, command);
        } else {
            Class_0072dd94 *command = make_command(0x1c);
            fill(command, x, y, c, d, entry);
            kept = command;
            for (int i = 0; i < field_8.field_8; i++)
                if (field_8.field_4[i].field_4.field_0 == x
                    && field_8.field_4[i].field_4.field_2 == y) {
                    Class_0073d150 *builder = field_8.field_4[i].field_0;
                    if (builder)
                        add_command(this, builder, command);
                    break;
                }
        }
    }
    release(kept);
}
