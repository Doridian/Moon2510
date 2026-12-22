// The buildings (Class_0072c744, src/building.h): the small functions the
// rest of the game asks them through, their mines' loads and money, their
// production's queue, switching them on and off, the sources they find, and
// adding and removing themselves in their player's part; and the arrays
// they use.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "mission.h"
#include "transport.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_0072c740 = 0;

// Ticks a second (20)
extern "C" int DAT_00740f20;
// The resources in a load, and what a load is worth
extern "C" int DAT_0074119c;
extern "C" int DAT_007411a0;
// What a unit costs by its distance (0x433130)
extern "C" Type_00741130 DAT_00741130[8];
extern "C" Type_00741130 DAT_00741190;
// A direction's tangents, by 1/256 (0 to 256: 0 to 0x20)
extern "C" int DAT_00757140[257];
// By cell, how dark it is (0 to 255: 0x423020 gives more the lower it is)
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];

// --- its points -------------------------------------------------------------

// A direction rounded to an eighth of a turn, as the game has it inline
static __forceinline void round_direction(int *direction)
{
    if ((*direction & 0x1f) < 0xf)
        *direction = (BYTE)*direction & 0xe0;
    else
        *direction = (BYTE)(((BYTE)*direction & 0xe0) + 0x20);
}

int Class_0072c744::FUN_0041d0b0()
{
    return field_fc == 0x24;
}

void Class_0072c744::FUN_0041d0c0(int a, Type_004127b0 *point)
{
    if (field_fc == 0x24) {
        point->copy(field_24);
        return;
    }
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(a + 0x18, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
}

void Class_0072c744::FUN_0041d150(Type_004127b0 *point)
{
    if (field_fc == 0x24) {
        point->field_0 = field_24.field_0;
        point->field_2 = field_24.field_2;
        point->field_4 = field_14->field_17c[0] + field_24.field_4;
        return;
    }
    point->copy(field_104);
}

int Class_0072c744::FUN_0041d1b0()
{
    if (field_fc == 0x24)
        return (WORD)field_14->field_17c[0] + field_24.field_4;
    return (WORD)field_14->field_17c[0] + field_104.field_4;
}

void Class_0072c744::FUN_0041d2f0(int a, Type_004127b0 *point)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(a + 0x1c, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
}

void Class_0072c744::FUN_0042d630(Type_004127b0 *point, int slot)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(slot + 4, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
}

void Class_0072c744::FUN_00423b40(Type_004127b0 *point, int *direction)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(0x30, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
    *direction = field_14->field_1e0[0x30].field_6;
    *direction += field_2a;
}

void Class_0072c744::FUN_00423d90(Type_004127b0 *point, int *direction)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(0x14, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
    *direction = field_14->field_1e0[0x14].field_6;
    *direction += field_2a;
}

void Class_0072c744::FUN_0042e7a0(Type_004127b0 *point, int *direction, int slot)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(slot + 0x14, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
    *direction = field_14->field_1e0[slot + 0x14].field_6;
    *direction += field_2a;
    round_direction(direction);
}

__forceinline void Class_0072c744::exit_at(const Type_004127b0 *position, int direction,
                                           Type_004127b0 *point, int *out)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(0x30, direction, &offset);
    point->copy(*position);
    point->add(offset);
    *out = (BYTE)(field_14->field_1e0[0x30].field_6 + direction);
}

void Class_0072c744::FUN_00434580(const Type_004127b0 *position, int direction,
                                  Type_004127b0 *point, int *out)
{
    exit_at(position, direction, point, out);
}

void Class_0072c744::FUN_00434600(Type_004127b0 *point, int *direction)
{
    exit_at(&field_24, field_2a, point, direction);
}

int Class_0072c744::FUN_0041a3f0()
{
    if (field_fc == 0x24)
        return 8;
    return values()->field_8;
}

void Class_0072c744::FUN_004346e0(Type_004127b0 *position)
{
    position->copy(field_1d8);
}

void Class_0072c744::FUN_0041b270(const Type_004127b0 *position, const BYTE *directions)
{
    FUN_00477700(position, directions, 3);
    FUN_0041aef0(1, 0);
}

// --- who sees it ------------------------------------------------------------

void Class_0072c744::FUN_0041b440(int a)
{
    FUN_00410520(a);
    show();
}

void Class_0072c744::FUN_0041b4b0(int a)
{
    FUN_00410560(a);
    show();
}

void Class_0072c744::FUN_0041b370(int now)
{
    field_c3 <<= 4;
    if (field_132 && !now) {
        field_132--;
        return;
    }
    field_132 = 30;
    if ((field_bc & DAT_0078b094) && !(field_58 & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_bc = field_58;
    Class_00733b90 *part = FUN_00477690();
    field_58 = part->field_22 | part->field_20;
    show();
}

// The side whose entry it is: its group's
static __forceinline int entry_side(unsigned id)
{
    return DAT_00767ac0.field_4.field_4[id >> 16].field_4;
}

// --- in its player's part ---------------------------------------------------

void Class_0072c744::FUN_0041b990(int a)
{
    Class_00733b90 *part = FUN_00477690();
    if (part->field_8->field_2c != entry_side(field_c))
        return;
    if (field_fc == 0x14 || field_fc == 0x15 || field_fc == 0x16 || field_fc == 0x17) {
        Class_0072c744 *carrier = field_154;
        FUN_00477690()->FUN_004cbf60(carrier, this, !a);
    } else if (field_fc != 0x1a && field_fc != 0x24 && field_fc != 0x23 && field_fc != 0x1b
               && (field_fc != 0x19 || (field_24.field_4 & 0xe000) != 0x2000)) {
        if (field_f8 == -1)
            field_f8 = FUN_00477690()->FUN_004cdc20(this);
        FUN_00477690()->FUN_004cbae0(this);
    } else if (field_fc == 0x1b) {
        FUN_00477690()->FUN_004cc640(this);
    }
}

void Class_0072c744::FUN_0041baa0(int a)
{
    Class_00733b90 *part = FUN_00477690();
    if (part->field_8->field_2c != entry_side(field_c))
        return;
    if (field_fc == 0x14 || field_fc == 0x15 || field_fc == 0x16 || field_fc == 0x17
        || (field_fc == 0x24 && (field_120 & 0x10)
            && (values()->field_7c == 0x14 || values()->field_7c == 0x15
                || values()->field_7c == 0x16 || values()->field_7c == 0x17))) {
        Class_0072c744 *carrier = field_154;
        FUN_00477690()->FUN_004cc020(carrier, this);
    } else if (field_fc != 0x1a
               && (field_fc != 0x24 || ((field_120 & 0x10) && values()->field_7c != 0x1b))
               && field_fc != 0x23 && field_fc != 0x1b
               && (field_fc != 0x19 || (field_24.field_4 & 0xe000) != 0x2000)) {
        if (field_f8 != -1) {
            FUN_00477690()->FUN_004ce070(this, field_f8);
            field_f8 = -1;
        }
        FUN_00477690()->FUN_004cbca0(this);
    } else if (field_fc == 0x1b
               || (field_fc == 0x24 && (field_120 & 0x10) && values()->field_7c == 0x1b)) {
        FUN_00477690()->FUN_004cc6f0(this);
    }
}

int Class_0072c744::FUN_00417cb0(int id)
{
    if (!FUN_0040c020(id))
        return 0;
    field_fc = values()->field_7c;
    field_150 = 0;
    FUN_004180b0();
    FUN_00417d00();
    return 1;
}

void Class_0072c744::FUN_0041a7a0(int a)
{
    field_150 = 0x23;
    field_260 = a;
    field_1a0 = 0;
    field_114 = 1;
}

// --- the buildings it carries -----------------------------------------------

int Class_0072c744::FUN_0041ea40()
{
    if (field_158.field_8 >= values()->field_e0)
        return 0;
    if (field_134) {
        if (field_134->field_fc == 0x1a) {
            if (field_134->field_4 & 2)
                return 0;
            clear(field_134, DAT_0072c740);
            return 1;
        }
        return 1;
    }
    return field_138 + field_158.field_8 < values()->field_e0;
}

int Class_0072c744::FUN_0041ef80()
{
    return field_158.field_8 >= values()->field_e0;
}

int Class_0072c744::FUN_0042efe0()
{
    return field_158.field_8;
}

Held<Class_0072c744> Class_0072c744::FUN_0041f150(int *index)
{
    return FUN_0041efa0(index, &field_24);
}

int Class_0072c744::FUN_004203c0()
{
    if (field_9a == 0x400 && !(field_4 & 0x40))
        return 0;
    if (field_fc != 2 && field_fc != 0x17)
        return field_16c;
    int amount = values()->field_e4;
    if (field_158.field_8 > 0)
        amount += static_cast<Class_0072c744 *>(field_158.field_4[0])->values()->field_e4
                  * field_158.field_8;
    return amount;
}

void Class_0072c744::FUN_00420420(int percent)
{
    field_150 = 0;
    field_198 = 10;
    field_19c = (unsigned)(field_190 * percent) / 100;
    field_1a0 = 0;
    set_frame(2, (int)((field_14->frames(2) - 1) * percent) / 100);
}

int Class_0072c744::FUN_00422d30()
{
    Class_0072c744 *source = this;
    while (!source->field_174) {
        if (!source->field_10c || source->field_10c == source)
            return 0;
        source = source->field_10c;
    }
    return source->field_188 + source->field_180;
}

int Class_0072c744::FUN_00422d70()
{
    Class_0072c744 *source = this;
    while (!source->field_174) {
        if (!source->field_10c || source->field_10c == source)
            return 0;
        source = source->field_10c;
    }
    return source->field_18c + source->field_184;
}

void Class_0072c744::FUN_00425590()
{
    if (FUN_0041fbb0(1)) {
        field_118 = 0;
        return;
    }
    if (field_fc == 3) {
        field_11c = 30;
        return;
    }
    FUN_00410840();
    field_11c = 80;
}

int Class_0072c744::FUN_004225f0(int a, int b)
{
    if (field_fc == 0x24)
        return 0;
    return FUN_0040d780(a, b);
}

int Class_0072c744::FUN_0042aff0()
{
    return field_fc == 0x1a;
}

// What loads of resources are worth
static __forceinline int worth(int loads)
{
    return DAT_007411a0 * loads;
}

// --- the mines and their loads ----------------------------------------------

int Class_0072c744::FUN_00423470(Type_004127b0 *point)
{
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int x0 = field_24.tile_x();
    int y0 = field_24.tile_y();
    int left = x0 - 3;
    if (left < edges.left)
        left = edges.left;
    int top = y0 - 3;
    if (top < edges.top)
        top = edges.top;
    int right = x0 + 3;
    if (right >= edges.right)
        right = edges.right - 1;
    int bottom = y0 + 3;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int x = left; x <= right; x++)
        for (int y = top; y <= bottom; y++)
            if (DAT_009bc8b8[y][x] > 0) {
                point->field_0 = x;
                point->field_2 = y;
                return 1;
            }
    return 0;
}

int Class_0072c744::FUN_00423530(int x, int y)
{
    int resources = 0;
    if (field_150 == 2)
        return 0;
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - 3;
    if (left < edges.left)
        left = edges.left;
    int top = y - 3;
    if (top < edges.top)
        top = edges.top;
    int right = x + 3;
    if (right >= edges.right)
        right = edges.right - 1;
    int bottom = y + 3;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int i = left; i <= right; i++)
        for (int j = top; j <= bottom; j++)
            resources += DAT_009bc8b8[j][i];
    return resources;
}

int Class_0072c744::FUN_00423600()
{
    return FUN_00423530(field_24.tile_x(), field_24.tile_y());
}

int Class_0072c744::FUN_00423620()
{
    int resources = FUN_00423530(field_24.tile_x(), field_24.tile_y());
    int loads;
    if (resources % DAT_0074119c)
        loads = resources / DAT_0074119c + 1;
    else
        loads = resources / DAT_0074119c;
    return DAT_007411a0 * loads;
}

int Class_0072c744::FUN_004236e0()
{
    if (field_1f8) {
        if (DAT_00767a50 <= field_1fc + 400)
            return 0;
        field_1f8 = 0;
    }
    return field_150 == 0 && FUN_005463a0_s33(0);
}

void Class_0072c744::FUN_004237b0(Class_00730aec *object)
{
    object->field_2a = field_14->field_1e0[8].field_6;
    FUN_00630160_s34(object, 0);
    FUN_00423850(1);
}

int Class_0072c744::FUN_004237e0()
{
    if (field_1f8) {
        if (DAT_00767a50 > field_1fc + 400)
            field_1f8 = 0;
        else
            return 0;
    }
    return field_150 == 0;
}

void Class_0072c744::FUN_00423820()
{
    field_1f8 = 1;
    field_1fc = DAT_00767a50;
}

void Class_0072c744::FUN_00423840()
{
    field_1f8 = 0;
}

int Class_0072c744::FUN_004239b0(int a)
{
    return !field_214;
}

void Class_0072c744::FUN_004239c0(BYTE a)
{
    field_214 = a;
    if (values()->field_f4 & 0x20)
        field_150 = 4;
}

void Class_0072c744::FUN_004239f0(int a)
{
    field_214 = 0;
}

int Class_0072c744::FUN_00423a00(int a)
{
    if (!field_114)
        return 0;
    if ((field_fc == 0xb || field_fc == 0x20) && !FUN_00477690()->field_124)
        return 0;
    if (!(values()->field_f4 & 0x20))
        return 1;
    if (a == 1)
        return field_34[1] >= (int)(field_14->frames(1) - 1);
    return field_34[1] <= 0;
}

int Class_0072c744::FUN_00423aa0()
{
    return field_114;
}

int Class_0072c744::FUN_00423ab0()
{
    if (values()->field_144 == 2)
        return field_34[1] == field_14->frames(1) - 1;
    return field_114;
}

void Class_0072c744::FUN_00423af0()
{
    if (field_21c + field_218 >= values()->field_108 && FUN_00477690()->field_124)
        FUN_00477690()->FUN_004ce220(this);
}

void Class_0072c744::FUN_00423730()
{
    if (DAT_009bc8b8[field_200.field_2][field_200.field_0] <= 0 && !FUN_00423470(&field_200)) {
        field_150 = 2;
        FUN_004107d0(0x16, &field_24, 0);
        FUN_0041d460();
        FUN_004157b0();
        return;
    }
    field_150 = 1;
    field_1a0 = values()->field_f8;
}

void Class_0072c744::FUN_00423d00(int enabled)
{
    if (field_fc != 0xb && field_fc != 0x20)
        return;
    if (!enabled) {
        if (field_fc == 0x20)
            field_150 = 2;
        if (field_110) {
            FUN_0041d460();
            FUN_004157b0();
        }
    } else {
        if (field_fc == 0x20 && field_150 == 2 && FUN_00423470(&field_200))
            field_150 = 1;
        if (!field_110) {
            FUN_0041d550();
            FUN_004157b0();
        }
    }
}

int Class_0072c744::FUN_00423ed0()
{
    if (field_218 >= values()->field_108) {
        field_218 -= values()->field_108;
        field_28c = 0;
        return values()->field_108;
    }
    int amount = field_218;
    field_218 = 0;
    field_28c = 0;
    return amount;
}

void Class_0072c744::FUN_00423f10(int amount)
{
    int all = field_218 += amount;
    Class_00733b90 *part = FUN_00477690();
    part->field_134.field_0[0] += all;
    FUN_00423f50();
}

int Class_0072c744::FUN_004240e0()
{
    int amount = field_290 - FUN_00477690()->field_8->field_88;
    if (amount < 0)
        amount = 0;
    return amount;
}

// --- its production ---------------------------------------------------------

int Class_0072c744::FUN_0042ea00()
{
    return field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7;
}

Class_00732cc0 *Class_0072c744::FUN_0042ec60(int id)
{
    Class_00732cc0 *record = 0;
    if (field_fc == 5 || field_fc == 0x21) {
        record = FUN_00477690()->field_8->field_58->FUN_0052d300(id);
        if (!record) {
            if (field_fc == 6 || field_fc == 0x21)
                record = FUN_00477690()->field_8->field_58->FUN_0052d2b0(id);
        }
    } else if (field_fc == 6)
        record = FUN_00477690()->field_8->field_58->FUN_0052d2b0(id);
    else
        record = FUN_00477690()->field_8->field_58->FUN_0052d350(id);
    return record;
}

int Class_0072c744::FUN_0042ed10()
{
    return field_1cc == 1;
}

void Class_0072c744::FUN_0042ed20()
{
    if (field_150 == 1 && field_1bc != -1 && field_1c0 && field_1c4 > 0) {
        FUN_00477690()->FUN_004c91c0(field_1c4);
        field_1c4 = 0;
    }
}

Class_0073d150 *Class_0072c744::FUN_0042ed70()
{
    if ((field_150 == 5 || field_150 == 6 || field_150 == 7) && field_1d0
        && (field_1d0->FUN_00404110() & 0xc00101) == 0xc00101)
        return field_1d0;
    return 0;
}

int Class_0072c744::FUN_0042edb0(int id)
{
    if (field_1c8 == -1)
        return 0;
    int count = 0;
    for (int i = field_1a8.field_8 - 1; i >= field_1c8; i--)
        if (field_1a8.field_4[i] == id)
            count++;
    return count;
}

int Class_0072c744::FUN_0042ee00(int id)
{
    int count = 0;
    for (int i = 0; i < field_1a8.field_8; i++)
        if (field_1a8.field_4[i] == id)
            count++;
    return count;
}

int Class_0072c744::FUN_0042ee30()
{
    return field_1bc;
}

int Class_0072c744::FUN_0042ee40()
{
    if (field_1bc == -1)
        return -1;
    return FUN_0042ec60(field_1bc)->field_10;
}

int Class_0072c744::FUN_0042ee60()
{
    return field_1bc != -1 ? field_1a0 : -1;
}

int Class_0072c744::FUN_0042ee80()
{
    if (FUN_00477690()->field_8->FUN_0062f630() && field_1c0 && !field_1c4
        && field_1f0 > FUN_00477690()->field_8->FUN_004734c0())
        return 1;
    return 0;
}

// --- what it shoots ---------------------------------------------------------

int Class_0072c744::FUN_0042f840(int a)
{
    if (a & 0x10)
        return values()->field_b8;
    return values()->field_c0;
}

void Class_0072c744::FUN_0042f5b0(int a)
{
    field_1a0 = 90;
    field_224 = a;
    field_150 = 0x2a;
}

// --- the rest ---------------------------------------------------------------

void Class_0072c744::FUN_0042ff80(Class_0072c744 *building)
{
    hold(field_294, building);
}

Class_0072c744 *Class_0072c744::FUN_00430d00()
{
    return field_294;
}

void Class_0072c744::FUN_004303b0(int a)
{
    if (field_14->frames(1) > 1) {
        field_150 = 8;
        set_frame(1, field_14->frames(1) - 1);
    } else {
        field_150 = 0x1d;
    }
}

int Class_0072c744::FUN_00434680()
{
    Class_00730a1c *player = FUN_00477690()->field_8;
    return player->FUN_00473090(this);
}

int Class_0072c744::FUN_004346a0()
{
    Class_00730a1c *player = FUN_00477690()->field_8;
    return player->FUN_00473190(this) / DAT_00740f20;
}

void Class_0072c744::FUN_004346c0(int a)
{
    field_2e8 = a;
}

int Class_0072c744::FUN_004346d0()
{
    return field_2e8;
}

__forceinline int Class_0072c744::has_parts()
{
    if (field_fc != 0x1a && field_fc != 0x24) {
        for (int i = 0; i < 4; i++)
            if (values()->field_6c[i] && !(values()->field_6c[i] & 0x40000000))
                return 1;
        if (FUN_00410c90() || field_a4)
            return 1;
    }
    return 0;
}

int Class_0072c744::FUN_00434710()
{
    return has_parts();
}

void Class_0072c744::FUN_0042f5e0(int a)
{
    if (field_fc == 8)
        FUN_00431a80();
    if (has_parts() || FUN_00411280())
        FUN_004157b0();
}

int Class_0072c744::FUN_00434a10()
{
    return field_150 == 0x26;
}

int Class_0072c744::FUN_00434a20()
{
    return field_150;
}

int Class_0072c744::FUN_00434a30()
{
    return field_1a0 * 100 / 18000;
}

int Class_0072c744::FUN_00434b00()
{
    return field_2ef;
}

int Class_0072c744::FUN_00434b10(int a)
{
    FUN_00477690()->FUN_004ce360(this, 0);
    return 1;
}

int Class_0072ccf0::FUN_00438150(Class_0073d150 *object, Class_0073d150 *other)
{
    if (other) {
        for (int i = 0; i < field_8; i++)
            if (field_4[i].field_0 == object && field_4[i].field_4 == other)
                return i;
    } else {
        for (int i = 0; i < field_8; i++)
            if (field_4[i].field_0 == object)
                return i;
    }
    return -1;
}

int Class_0072c744::FUN_004315d0(Class_0073d150 *object)
{
    if (field_2ac.find(object) != -1 || field_2c0.find(object) != -1
        || field_2d4.FUN_00438150(object, 0) != -1)
        return 1;
    return 0;
}

int __stdcall FUN_004389c0(const int *element, int value)
{
    return *element < value;
}

Class_0072cd70 *Class_0072cd70::FUN_004381b0()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    field_14 = FUN_004389c0;
    set_vftable(this, &vftable);
    return this;
}

Type_004127b0 *Type_004127b0::FUN_0042cb30(const Type_004127b0 *other)
{
    field_0 = other->field_0;
    field_2 = other->field_2;
    field_4 = other->field_4;
    return this;
}

void Type_004127b0::FUN_00418d30(const Type_004127b0 *other)
{
    field_0 += other->field_0;
    field_2 += other->field_2;
    field_4 += other->field_4;
}

// --- the arrays ------------------------------------------------------------

Class_0072cd50 *Class_0072cd50::FUN_004388f0()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0072cd60 *Class_0072cd60::FUN_00438910()
{
    return empty();
}

Type_00437b30 *Type_00437b30::FUN_00437b30()
{
    field_0 = 0;
    field_10.field_4 = 0;
    field_10.field_10 = 0;
    field_10.field_c = 0;
    field_10.field_8 = 0;
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &Class_0072cd70::vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    return this;
}

// --- distances --------------------------------------------------------------

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// The game's distance: the longer side and half the shorter
static __forceinline int distance(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

// --- more of its points -----------------------------------------------------

// A point of its mesh's slots: the middle of its tile
__forceinline void Class_0072c744::tile_at(int slot, Type_004127b0 *point, int *direction)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(slot, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
    point->field_0 = (point->field_0 & 0xff00) + 0x80;
    point->field_2 = (point->field_2 & 0xff00) + 0x80;
    *direction = (BYTE)(field_14->field_1e0[slot].field_6 + field_2a);
    round_direction(direction);
}

void Class_0072c744::FUN_0042ffd0(Type_004127b0 *point, int *direction)
{
    tile_at(0x2e, point, direction);
}

void Class_0072c744::FUN_00430090(Type_004127b0 *point, int *direction)
{
    tile_at(0x2f, point, direction);
}

void Class_0072c744::FUN_004310b0(Type_004127b0 *point, int *direction)
{
    tile_at(0x30, point, direction);
}

__forceinline int Class_0072c744::nearest(int first, const Type_004127b0 *from,
                                          Type_004127b0 *point)
{
    Type_004127b0 offset(0, 0, 0);
    int found = 0;
    int shortest = 0x7fffffff;
    for (int i = 0; i < 4; i++) {
        field_14->FUN_005f0100(first + i, field_2a, &offset);
        Type_004127b0 at(field_24.field_0 + offset.field_0, field_24.field_2 + offset.field_2,
                         field_24.field_4 + offset.field_4);
        int length = distance(magnitude(from->field_0 - at.field_0),
                              magnitude(from->field_2 - at.field_2));
        if (length < shortest) {
            shortest = length;
            found = i;
            point->copy(at);
        }
    }
    return found;
}

int Class_0072c744::FUN_0041d1f0(const Type_004127b0 *from, Type_004127b0 *point)
{
    return nearest(0x18, from, point);
}

int Class_0072c744::FUN_0041d360(const Type_004127b0 *from, Type_004127b0 *point)
{
    return nearest(0x1c, from, point);
}

// --- the entries of others --------------------------------------------------

int Class_0072c744::FUN_0042f060()
{
    if (field_fc != 0x14 && field_fc != 0x15)
        return Class_0072b6fc::FUN_004151b0();
    Type_00550230 *shot = entry_values(field_224);
    return FUN_00410b80(5) + values()->field_11c + shot[0x74 / 4].word;
}

int Class_0072c744::FUN_0042eff0()
{
    if (field_fc != 0x14 && field_fc != 0x15)
        return Class_0072b6fc::FUN_00415120();
    unsigned base = entry_values(field_224)[0x84 / 4].word;
    return FUN_00410b80(2) * base / 100 + base;
}

int Class_0072c744::FUN_0042f3b0(int x, int y, int a)
{
    int length = distance(magnitude(x - field_24.tile_x()), magnitude(y - field_24.tile_y()));
    Type_00550230 *shot = entry_values(field_224);
    if (length <= FUN_00410b80(5) + values()->field_11c + (int)shot[0x74 / 4].word) {
        field_22c = 1;
        field_230.field_0 = (x << 8) + 0x80;
        field_230.field_2 = (y << 8) + 0x80;
        field_230.field_4 = DAT_0099c8b8[y][x];
        return 1;
    }
    return 0;
}

void Class_0072c744::FUN_004318f0(int id, int count)
{
    FUN_00477690()->FUN_004c90d0(entry_values(id)[0x10 / 4].word * count, 0xc);
}

// --- its walls --------------------------------------------------------------

void Class_0072c744::FUN_0042b000()
{
    Type_0042b000 sides = values()->field_134;
    if (sides.sides == 0xf) {
        FUN_0041a7d0(field_24.tile_x(), field_24.tile_y(), field_24.layer(), field_2a);
        return;
    }
    int side = sides.sides & 1 ? 2 : sides.sides & 2 ? 3 : !(sides.sides & 4);
    FUN_0042b0e0(1, ((field_2a >> 6) + side) % 4);
}

void Class_0072c744::FUN_0042b080()
{
    Type_0042b000 sides = values()->field_134;
    if (sides.sides == 0xf)
        return;
    int side = sides.sides & 1 ? 0 : sides.sides & 2 ? 1 : sides.sides & 4 ? 2 : 3;
    FUN_0042b0e0(0, ((field_2a >> 6) + side) % 4);
}

// --- its lists of buildings -----------------------------------------------

void Class_0072c744::FUN_0041eae0(int x, int y)
{
    field_138--;
    int count = field_13c.field_8;
    for (int i = 0; i < count; i++) {
        if (x == field_13c.field_4[i].field_0 && y == field_13c.field_4[i].field_2) {
            int move = field_13c.field_8 - (i + 1);
            Type_004127b0 *gone = &field_13c.field_4[i];
            for (int n = 1; n--; gone++)
                ;
            if (move)
                memcpy(&field_13c.field_4[i], &field_13c.field_4[i + 1],
                       move * sizeof(Type_004127b0));
            field_13c.field_8--;
            FUN_004157b0();
            return;
        }
    }
}

void Class_0072c744::FUN_0041ee30(Class_0072c744 *building)
{
    for (int i = 0; i < field_158.field_8; i++) {
        if (field_158.field_4[i] == building) {
            building->FUN_0041d6a0(0);
            List<Inline>::remove_at(&field_158, i);
            if (building->field_fc == 0x16 || building->field_fc == 0x17) {
                field_16c -= building->field_16c;
                Class_0072c744 *source = field_174 ? this : field_10c;
                if (source && (source->field_fc == 1 || source->field_fc == 2)) {
                    source->field_180 -= building->field_16c;
                    source->FUN_0041f170();
                }
            }
            FUN_004157b0();
            return;
        }
    }
}

// --- on and off -------------------------------------------------------------

void Class_0072c744::FUN_0041b8b0()
{
    if (field_114)
        FUN_0041d6a0(0);
    FUN_0041b990(0);
    if (field_fc == 9 || field_fc == 0x1f || field_fc == 0x20) {
        if (FUN_00423470(&field_200)) {
            field_150 = 1;
            field_1a0 = values()->field_f8;
        } else {
            field_150 = 2;
            FUN_0041d460();
            FUN_004157b0();
            return;
        }
    }
    if (field_fc != 0x16 && field_fc != 0x17) {
        if (field_fc != 0x22) {
            if (FUN_0041fbb0(1))
                field_118 = 0;
        } else if (values()->field_d4 == 0) {
            FUN_0041d6a0(1);
            field_118 = 0;
        } else {
            FUN_0041d6a0(0);
            field_118 = 0;
        }
    }
}

void Class_0072c744::FUN_0041d460()
{
    field_110 = 0;
    if (field_fc == 0x1a) {
        FUN_0041d6a0(0);
        return;
    }
    if (field_174) {
        FUN_004229e0(1, 1);
    } else {
        if (field_fc == 1 || field_fc == 2 || field_fc == 3 || field_fc == 4) {
            if (field_10c)
                field_10c->FUN_004229e0(0, 1);
        } else if (field_fc == 0x16 || field_fc == 0x17) {
            if (field_154)
                field_154->FUN_0041ee30(this);
        } else if (field_10c) {
            field_10c->FUN_00422620(this);
        }
        hold(field_10c, (Class_0072c744 *)0);
    }
    if (field_fc != 0x24 && field_fc != 0x23)
        FUN_0041d6a0(0);
}

void Class_0072c744::FUN_0041d550()
{
    field_110 = 1;
    if (field_fc == 0x1a) {
        if (!(field_4 & 8))
            FUN_0041d6a0(1);
    } else if (field_fc == 0x16 || field_fc == 0x17) {
        if (field_154) {
            Class_00733b90 *part = field_154->FUN_00477690();
            if (FUN_00477690() == part && !(field_4 & 8)
                && field_154->field_158.field_8 < field_154->values()->field_e0)
                field_154->FUN_0041ec10(this);
        }
    } else if (field_fc == 0x22) {
        if (!(field_4 & 8)) {
            Type_00417cb0 *own = values();
            if (own->field_7c != 0x1a && own->field_7c != 1 && own->field_7c != 2
                && own->field_7c != 3 && own->field_7c != 4 && own->field_7c != 0x16
                && own->field_7c != 0x17 && !own->field_d4) {
                FUN_0041d6a0(1);
                field_118 = 0;
            }
        }
    } else if (!(field_4 & 8) && field_fc != 0x24 && field_fc != 0x23 && FUN_0041fbb0(1)) {
        field_118 = 0;
    }
}

void Class_0072c744::FUN_00421990()
{
    if (!field_174) {
        if (field_10c && field_fc != 0x16 && field_fc != 0x17)
            field_10c->FUN_00422620(this);
        if ((field_fc == 1 || field_fc == 2 || field_fc == 3 || field_fc == 4) && field_10c)
            field_10c->FUN_004229e0(0, 1);
        hold(field_10c, (Class_0072c744 *)0);
        field_118 = 0;
        FUN_0041d6a0(0);
    } else {
        FUN_004229e0(1, 1);
        field_174 = 0;
        FUN_0041d6a0(0);
    }
}

void Class_0072c744::FUN_00434a60(int number)
{
    if (FUN_00477690()->FUN_004cfa60(number) && number != field_2ef)
        return;
    if (field_2ef != -1) {
        FUN_00477690()->FUN_004cfa80(field_2ef, 0);
        field_2ef = -1;
    }
    if (FUN_00477690()->FUN_004cfa80(number, 1)) {
        field_2ef = number;
        if (field_114 && field_110 && !(field_4 & 8))
            FUN_00477690()->FUN_004cfb30(number, 1);
    }
}

// --- its sources ------------------------------------------------------------

int Class_0072c744::FUN_0041f9e0(int amount)
{
    if (!amount)
        return 1;
    if (field_188 + field_180 >= field_184 + field_18c + amount)
        return 1;
    if (field_18c >= amount)
        return 1;
    int i = -1;
    while (List<ByDestructor>::next_live(field_178, i)) {
        Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
        if (building.field_0->field_fc == 4 && building.field_0->field_110
            && building.field_0->has_stock())
            return 1;
    }
    return 0;
}

Held<Class_0072c744> Class_0072c744::FUN_0041efa0(int *index, const Type_004127b0 *position)
{
    if (field_68) {
        Class_0072bcd4 **sources = FUN_00477690()->FUN_004c82d0();
        int kind = values()->field_7c;
        int source = kind == 1 || kind == 2 || kind == 3;
        while (List<ByDestructor>::next_live(*sources, *index)) {
            Held<Class_0072c744> building((Class_0072c744 *)(*sources)->field_4[*index]);
            if ((source && building.field_0->FUN_004204b0(position))
                || (!source && building.field_0->FUN_00420680(position)))
                return building;
        }
    }
    return Held<Class_0072c744>(DAT_0072c740, 0);
}

int Class_0072c744::FUN_004204b0(const Type_004127b0 *position)
{
    int x = magnitude(position->field_0 - field_24.field_0);
    int y = magnitude(position->field_2 - field_24.field_2);
    if ((unsigned)(distance(x, y) >> 8) <= values()->field_ec)
        return 1;
    if (field_174) {
        int i = -1;
        while (List<ByDestructor>::next_live(field_178, i)) {
            Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
            if (building.field_0 != this
                && (building.field_0->field_fc == 1 || building.field_0->field_fc == 2
                    || building.field_0->field_fc == 3)
                && building.field_0->FUN_004204b0(position))
                return 1;
        }
    }
    return 0;
}

int Class_0072c744::FUN_00420680(const Type_004127b0 *position)
{
    int x = magnitude(position->field_0 - field_24.field_0);
    int y = magnitude(position->field_2 - field_24.field_2);
    if ((unsigned)(distance(x, y) >> 8) <= values()->field_e8)
        return 1;
    if (field_174) {
        int i = -1;
        while (List<ByDestructor>::next_live(field_178, i)) {
            Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
            if (building.field_0 != this && (field_fc == 1 || field_fc == 2 || field_fc == 3)
                && building.field_0->FUN_00420680(position))
                return 1;
        }
    }
    return 0;
}

// --- a direction for those of kind 0x17 -------------------------------------

void Class_0072c744::FUN_00423250(int angle, int a)
{
    if (field_174 && !a) {
        int i = -1;
        while (List<Inline>::next_live_at(field_178, i))
            ((Class_0072c744 *)field_178->field_4[i])->FUN_00423250(angle, 1);
    }
    if (field_fc == 2) {
        int count = field_158.field_8;
        for (int i = 0; i < count; i++)
            ((Class_0072c744 *)field_158.field_4[i])->FUN_00423250(angle, 1);
    } else if (field_fc == 0x17) {
        FUN_004233c0(angle);
    }
}

void Class_0072c744::FUN_004233c0(int angle)
{
    if (angle > 0x46 && angle <= 0xd2) {
        if (field_150 == 0x22 || field_150 == 0x21) {
            field_150 = 0x1e;
            field_1f4 = angle - field_2a;
        } else if (field_150 != 0x1e && FUN_005463a0(0)) {
            BYTE turn = angle - field_2a;
            if (turn != FUN_005463a0(0)->field_2a && field_60 > 0)
                field_60 >>= 1;
            FUN_005463a0(0)->FUN_0045ea60(turn);
        }
    } else if (field_150 != 0x22 && field_150 != 0x21) {
        field_150 = 0x21;
    }
}

// --- its loads --------------------------------------------------------------

Held<Class_00730aec> Class_0072c744::FUN_00423670()
{
    Held<Class_00730aec> object(FUN_005463a0_s33(0));
    if (object.field_0) {
        FUN_005463a0_s35(0);
        FUN_00423730();
        object.field_0->field_2a = 0;
    }
    return object;
}

Held<Class_00730aec> Class_0072c744::FUN_00423e10(int *amount)
{
    if (field_218 >= values()->field_108) {
        field_218 -= values()->field_108;
        *amount = values()->field_108;
    } else {
        *amount = field_218;
        field_218 = 0;
    }
    field_28c = 0;
    Held<Class_00730aec> object(FUN_005463a0_s33(0));
    if (object.field_0) {
        FUN_005463a0_s35(0);
        object.field_0->field_2a = 0;
    }
    field_150 = 0x19;
    return object;
}

void Class_0072c744::FUN_00423850(int loads)
{
    if (values()->field_f4 & 0x11) {
        field_1a0 = field_14->frames(1);
        set_frame(1, 0);
        field_150 = 3;
    } else if (field_fc == 0xa || field_fc == 0x1f) {
        field_20c += loads;
        if (!field_208) {
            field_208 = 1;
            field_210 = values()->field_104;
            field_1e8 = DAT_007411a0 / (unsigned)values()->field_104;
            field_1ec = 0;
        }
        field_150 = 0;
    } else {
        if (!field_218)
            FUN_004157b0();
        field_218 += DAT_007411a0 * loads;
        int amount = DAT_007411a0 * loads;
        FUN_00477690()->field_134.field_0[0] += amount;
        field_150 = 0;
        if (field_218 + field_21c >= values()->field_108 && FUN_00477690()->field_124)
            FUN_00477690()->FUN_004ce220(this);
    }
}

__forceinline void Class_0072c744::count_sent(int amount)
{
    Class_00733b90 *part = FUN_00477690();
    part->field_134.field_0[14] += amount;
    part->field_134.field_0[4] += amount;
}

int Class_0072c744::FUN_00423bc0()
{
    int sent = 0;
    if (field_21c > 0) {
        if (field_21c >= values()->field_108) {
            field_21c -= values()->field_108;
            count_sent(values()->field_108);
            sent = values()->field_108;
        } else {
            sent = field_21c;
            count_sent(field_21c);
            field_21c = 0;
        }
    }
    if (sent < values()->field_108) {
        if (field_218 >= values()->field_108 - sent) {
            field_218 -= values()->field_108 - sent;
            count_sent(values()->field_108 - sent);
            sent = values()->field_108;
        } else {
            sent += field_218;
            count_sent(field_218);
            field_218 = 0;
        }
    }
    FUN_004157b0();
    return sent;
}

// --- its units --------------------------------------------------------------

void Class_0072c744::FUN_00433000(int *all, int *idle)
{
    *all = 0;
    *idle = 0;
    int i = -1;
    while (List<Inline>::next_live(field_2a4, i)) {
        ++*all;
        if (!field_2a4->field_4[i]->FUN_0049bd90_s251())
            ++*idle;
    }
}

void Class_0072c744::FUN_00431170(Class_0072b6fc *object)
{
    if (!field_2a4) {
        Class_0072cd60 *made = (Class_0072cd60 *)FUN_006f32e0(sizeof(Class_0072cd60));
        field_2a4 = made ? made->empty() : 0;
    }
    Class_0072cd60 *units = field_2a4;
    int index = units->field_8;
    units->FUN_0056cee0(index + 1, -1, 1);
    hold(units->field_4[index], object);
    field_2a8 = object->field_10[0xc4 / 4];
}

// --- the rest ---------------------------------------------------------------

unsigned __stdcall FUN_0042ff60(unsigned a, int b)
{
    if (!b)
        return a & 0xffff0000;
    return (a & 0xffff0000) + 1;
}

// The middle of a tile
void Class_0072c744::FUN_0041a4c0(int x, int y, int a, Type_004127b0 *point)
{
    point->field_0 = (x << 8) + 0x80;
    point->field_2 = (y << 8) + 0x80;
    point->field_4 = 0;
}

Class_0072b6a0 *Class_0072b6a0::FUN_00431550()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}

int Class_0072c744::FUN_004273f0()
{
    int frame;
    switch (field_150) {
    case 0x25:
        field_1a0++;
        if (field_1a0 >= 18000) {
            field_1a0 = 18000;
            field_150 = 0x26;
            FUN_004157b0();
        } else if (field_1a0 >= 9000) {
            FUN_004157b0();
        }
        break;
    case 0x27:
        frame = field_34[2];
        if (frame < field_14->frames(2) - 1) {
            set_frame(2, frame + 1);
        } else {
            set_frame(2, 0);
            FUN_00434770(field_2ec[0], field_2ec[1], field_2ec[2]);
            field_1a0 = 0;
            field_150 = 0x25;
        }
        break;
    }
    return 0;
}

void Class_0072c744::FUN_0042fab0()
{
    BYTE kept = field_1c;
    Class_0072b6fc::FUN_00411e70();
    field_1c = kept;
    if (field_fc == 1 || field_fc == 2 || field_fc == 3 || field_fc == 4) {
        if (field_110 && FUN_0041fbb0(1))
            field_118 = 0;
    } else if (field_fc == 0x16 || field_fc == 0x17 || field_fc == 0x14 || field_fc == 0x15) {
        if (field_110 && field_154) {
            Class_00733b90 *part = field_154->FUN_00477690();
            if (FUN_00477690() == part
                && field_154->field_158.field_8 < field_154->values()->field_e0)
                field_154->FUN_0041ec10(this);
        }
        if ((field_fc == 0x14 || field_fc == 0x15) && field_110 && FUN_0041fbb0(1))
            field_118 = 0;
    } else if (field_fc == 0x1a) {
        if (field_110)
            FUN_0041d6a0(1);
    } else if (field_110 && FUN_0041fbb0(1)) {
        field_118 = 0;
    }
}

void Class_0072c744::FUN_00430400(int a)
{
    clear(field_1d0, DAT_0072c740);
    FUN_00430770();
    if (field_fc == 5 || field_fc == 0x21 || field_fc == 6 || field_fc == 7) {
        int count = field_14->field_14 >> 16 & 0xff;
        if (count && count > 1) {
            field_150 = 8;
            set_frame(1, field_14->frames(1) - 1);
            FUN_004778a0(4);
        } else {
            field_150 = 9;
        }
    } else {
        if ((field_150 == 5 || field_150 == 0x1a || field_150 == 8 || field_150 == 0x1d)
            && field_294 && field_298) {
            field_294->field_150 = 0;
            field_298 = 0;
        }
        int count = field_14->field_14 >> 16 & 0xff;
        if (count && count > 1 && field_150 != 8 && (field_fc != 0x1e || field_150 != 0x1d)) {
            field_150 = 8;
            set_frame(1, field_14->frames(1) - 1);
        } else {
            field_150 = 0;
        }
    }
}

// --- the buildings joined to another ----------------------------------------

void Class_0072c744::FUN_00430ba0(Class_0072c744 *building)
{
    Type_004127b0 point(0, 0, 0);
    int direction;
    Class_0072c744 *old = field_294;
    if (building == old)
        return;
    hold(field_294, building);
    FUN_00410c40(&point, &direction);
    int x = point.tile_x();
    int y = point.tile_y();
    int layer = point.layer();
    if (!field_114)
        return;
    if (old) {
        if (building) {
            if (old->field_114) {
                if (building->field_114)
                    return;
                DAT_008dc8a0[y][x] &= ~0x40000;
            } else {
                if (!building->field_114)
                    return;
                DAT_008dc8a0[y][x] |= 0x40000;
            }
        } else {
            if (!old->field_114)
                return;
            DAT_008dc8a0[y][x] &= ~0x40000;
        }
    } else {
        if (!building)
            return;
        if (!building->field_114)
            return;
        DAT_008dc8a0[y][x] |= 0x40000;
    }
    RECT tiles = {x, y, x + 1, y + 1};
    FUN_00477690()->FUN_004c82b0()->FUN_00561180(&tiles, layer);
}

// --- the turrets it carries, in turn ----------------------------------------

void Class_0072c744::FUN_0042f0c0(int x, int y, int a)
{
    if (field_fc == 0xe || field_fc == 0xf) {
        if (!field_158.field_8)
            return;
        Class_0072c744 *turret = (Class_0072c744 *)field_158.field_4[0];
        if (turret->FUN_0042f3b0(x, y, a)) {
            Held<Class_0073d150> first(field_158.field_4[0]);
            List<Inline>::remove_at(&field_158, 0);
            add(&field_158, first.field_0);
        }
    } else if (field_154 && FUN_0042f3b0(x, y, a)) {
        field_154->FUN_0042f250(this);
    }
}

void Class_0072c744::FUN_0042f250(Class_0072c744 *building)
{
    int count = field_158.field_8;
    for (int i = 0; i < count; i++) {
        if (building == field_158.field_4[i]) {
            if (i != count - 1) {
                Held<Class_0073d150> moved(field_158.field_4[i]);
                List<Inline>::remove_at(&field_158, i);
                add(&field_158, moved.field_0);
            }
            return;
        }
    }
}

// --- more of its units ------------------------------------------------------

void Class_0072c744::FUN_00431220(Class_0072b6fc *object)
{
    int i = -1;
    while (List<Inline>::next_live(field_2a4, i)) {
        if (field_2a4->field_4[i] == object) {
            List<Inline>::remove(field_2a4, i);
            return;
        }
    }
}

Class_0072b6fc *Class_0072c744::FUN_00432d30()
{
    Class_0072b6fc *found = 0;
    int shortest = 0x7fffffff;
    int i = -1;
    while (List<ByDestructor>::next_live_at(field_2a4, i)) {
        if (field_2a4->field_4[i]->FUN_0049bd90_s251())
            continue;
        Class_0072b6fc *unit = field_2a4->field_4[i];
        Type_004127b0 at(unit->field_24.field_0, unit->field_24.field_2, unit->field_24.field_4);
        int y = magnitude(field_24.field_2 - at.field_2);
        int x = magnitude(field_24.field_0 - at.field_0);
        int length = distance(x, y);
        if (length < shortest) {
            shortest = length;
            found = unit;
        }
    }
    return found;
}

int Class_0072c744::FUN_00433130(const Type_00433130 *unit)
{
    const Type_004127b0 *position = &unit->field_0->field_24;
    Type_004127b0 at(position->field_0, position->field_2, position->field_4);
    int y = magnitude(field_24.field_2 - at.field_2);
    int x = magnitude(field_24.field_0 - at.field_0);
    int length = distance(x, y);
    if (unit->field_4) {
        if (length < 0xa00)
            return DAT_00741190.field_0;
        return DAT_00741190.field_4 * (length - 0xa00) / 0xf600 + DAT_00741190.field_8
               + DAT_00741190.field_0;
    }
    if (length < 0xa00)
        return DAT_00741130[field_2a0 * 3 + unit->field_8].field_0;
    int i = field_2a0 * 3 + unit->field_8;
    return DAT_00741130[i].field_4 * (length - 0xa00) / 0xf600 + DAT_00741130[i].field_8
           + DAT_00741130[i].field_0;
}

void Class_0072c744::FUN_00431650(Class_0073d150 *other, Class_0073d150 *object)
{
    int index = field_2d4.FUN_00438150(object, other);
    if (index != -1)
        field_2d4.remove_at(index);
}

__forceinline void Type_00437b30::construct()
{
    field_0 = 0;
    field_10.FUN_00431550();
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &Class_0072cd70::vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
}

__forceinline void Type_00437b30::construct(Class_0073d150 *object)
{
    field_10.field_4 = 0;
    field_10.field_10 = 0;
    field_10.field_c = 0;
    field_10.field_8 = 0;
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &Class_0072cd70::vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    field_0 = object;
    if (field_0)
        ++field_0->field_8;
}

__forceinline void Type_00437b30::destroy()
{
    set_vftable(&field_10, &Class_0072b6b0::vftable);
    if (field_10.field_4) {
        FUN_0071e2bc(field_10.field_4);
        field_10.field_4 = 0;
    }
    set_vftable(&field_10, &Class_0072b394::vftable);
    if (field_0)
        field_0->give_up();
}

__forceinline void Type_00437b30::let_go()
{
    set_vftable(&field_10, &Class_0072b6b0::vftable);
    if (field_10.field_4) {
        FUN_005f0340(field_10.field_4, field_10.field_8);
        FUN_0071e2bc(field_10.field_4);
        field_10.field_4 = 0;
    }
    ((Class_0072b6b0 *)&field_10)->FUN_00431d00();
    if (field_0)
        field_0->give_up();
}

void Class_0072c744::FUN_004313d0(Class_0073d150 *object, unsigned tick, int a)
{
    if (field_2ac.find(object) != -1 || field_2c0.find(object) != -1
        || field_2d4.FUN_00438150(object, 0) != -1)
        return;
    Room<Type_00437b30> waiting;
    waiting->construct();
    hold(waiting->field_0, (Class_0073d150 *)object);
    waiting->field_4 = a;
    waiting->field_8 = 0;
    if (tick == -1)
        waiting->field_c = DAT_00767a50;
    else
        waiting->field_c = tick;
    if (FUN_00431940(object))
        field_2ac.FUN_00437d20(waiting.operator->());
    else
        field_2c0.FUN_00437d20(waiting.operator->());
    waiting->destroy();
}

// --- its production records changed -----------------------------------------

void Class_0072c744::FUN_0042f650(int id, int other, BYTE change)
{
    if (field_fc != 6 && field_fc != 0x21 && field_fc != 5 && field_fc != 7)
        return;
    if (change) {
        if (change == 2 && field_fc != 0x21) {
            FUN_0042f650(id, other, 0);
        } else if (change == 2 || change == 1) {
            if (field_150 == 1 && id == field_1bc) {
                Class_00732cc0 *record = FUN_0042ec60(field_1bc);
                field_1f0 = record->field_14;
                if (field_1ec > field_1f0) {
                    int back = field_1ec - field_1f0;
                    FUN_00477690()->FUN_004c90d0(back, 6);
                    field_1ec = field_1f0;
                }
                if (field_1c0 && field_1c4 > 0) {
                    FUN_00477690()->FUN_004c91c0(field_1c4);
                    field_1c4 = 0;
                }
                if (field_1a4) {
                    field_1a0 += record->field_10 - field_1a4;
                    if (field_1a0 > record->field_10)
                        field_1a0 = record->field_10;
                    else if (field_1a0 < 0)
                        field_1a0 = 0;
                    field_1a4 = record->field_10;
                }
                if ((field_1c0 != 0) != (record->field_c >> 4 & 1))
                    field_1c0 = record->field_c & 0x10;
            }
        }
    } else {
        if (field_150 == 1 && id == field_1bc) {
            FUN_00477690()->FUN_004c90d0(field_1ec, 6);
            if (field_1c0 && field_1c4 > 0) {
                FUN_00477690()->FUN_004c91c0(field_1c4);
                field_1c4 = 0;
            }
            field_150 = 9;
            if (field_1cc == 1)
                field_1c8++;
            else
                field_1a8.remove_at(field_1c8);
        }
        int i = 0;
        while (i < field_1a8.field_8) {
            if (field_1a8.field_4[i] == id) {
                field_1a8.remove_at(i);
                if (i < field_1c8)
                    field_1c8--;
            } else {
                i++;
            }
        }
    }
}

// --- the sources and what they supply ---------------------------------------

int Class_0072c744::FUN_0041fbb0(int unless_on)
{
    if (field_fc != 0x16 && field_fc != 0x17) {
        if (!field_68)
            return 0;
        if (!unless_on || !field_114) {
            if (field_fc != 1 && field_fc != 2 && field_fc != 3 && field_fc != 4
                && !values()->field_d4) {
                FUN_0041d6a0(1);
                return 1;
            }
            int index = -1;
            Held<Class_0072c744> source(DAT_0072c740, 0);
        next:
            {
                Held<Class_0072c744> found(FUN_0041efa0(&index, &field_24));
                source = found;
            }
            if (source.field_0) {
                if (field_fc != 4 && !source.field_0->FUN_0041f9e0(values()->field_d4))
                    goto next;
                source.field_0->FUN_0041fef0(this);
                if (field_fc == 1 || field_fc == 2 || field_fc == 3) {
                    for (;;) {
                        Held<Class_0072c744> other(FUN_0041efa0(&index, &field_24));
                        if (!other.field_0)
                            goto done;
                        other.field_0->FUN_004200e0(source.field_0);
                        Class_0072bcd4 **sources = field_68->FUN_004c82d0();
                        List<ByDeleting>::remove_at(*sources, index);
                        if ((*sources)->field_8 == 0)
                            FUN_0056d130(sources);
                        index--;
                    }
                }
            } else {
                if (field_fc != 1 && field_fc != 2) {
                    field_118 = 1;
                    if (field_fc == 3)
                        field_11c = 30;
                    else
                        field_11c = 80;
                    FUN_0041d6a0(0);
                    return 0;
                }
                FUN_0041d6a0(1);
                field_174 = 1;
                field_180 = field_16c;
                field_184 = 0;
                field_18c = 0;
                field_188 = 0;
                hold(field_10c, (Class_0072c744 *)0);
                field_68->FUN_004c82e0(this);
            }
        done:;
        }
    }
    return 1;
}

void Class_0072c744::FUN_0041fef0(Class_0072c744 *building)
{
    hold(building->field_10c, this);
    if (building->field_fc == 1 || building->field_fc == 2 || building->field_fc == 3
        || building->field_fc == 4) {
        if (!field_178)
            field_178 = new_array(field_178);
        add(field_178, building);
        building->FUN_0041d6a0(1);
        if (building->field_fc == 1 || building->field_fc == 2)
            field_180 += building->field_16c;
    } else {
        if (!field_17c)
            field_17c = new_array(field_17c);
        add(field_17c, building);
        building->FUN_0041d6a0(1);
        field_184 += building->values()->field_d4;
    }
    FUN_0041f170();
}

void Class_0072c744::FUN_004200e0(Class_0072c744 *source)
{
    int i = -1;
    field_174 = 0;
    hold(field_10c, (Class_0072c744 *)0);
    source->FUN_0041fef0(this);
    while (List<ByDestructor>::next_live(field_178, i)) {
        hold(((Class_0072c744 *)field_178->field_4[i])->field_10c, (Class_0072c744 *)0);
        source->FUN_0041fef0((Class_0072c744 *)field_178->field_4[i]);
    }
    empty(field_178);
    i = -1;
    while (List<ByDestructor>::next_live(field_17c, i)) {
        hold(((Class_0072c744 *)field_17c->field_4[i])->field_10c, (Class_0072c744 *)0);
        source->FUN_0041fef0((Class_0072c744 *)field_17c->field_4[i]);
    }
    if (field_17c) {
        set_size(field_17c, 0, (ByDestructor *)0);
        if (field_17c)
            delete_array(field_17c);
        field_17c = 0;
    }
}

void Class_0072c744::FUN_0041ec10(Class_0072c744 *building)
{
    if (field_134
        && (field_134 == building
            || (field_134->field_fc == 0x1a
                && field_134->field_24.tile_x() == building->field_24.tile_x()
                && field_134->field_24.tile_y() == building->field_24.tile_y())))
        clear(field_134, DAT_0072c740);
    for (int i = 0; i < field_158.field_8; i++)
        if (field_158.field_4[i] == building)
            return;
    insert_at(&field_158, 0, building);
    if (building->field_fc == 0x16 || building->field_fc == 0x17) {
        building->FUN_0041d6a0(1);
        field_16c += building->field_16c;
        Class_0072c744 *source = field_174 ? this : field_10c;
        if (source && (source->field_fc == 1 || source->field_fc == 2)) {
            source->field_180 += building->field_16c;
            source->FUN_0041f170();
        }
    }
    FUN_004157b0();
}

void Class_0072c744::FUN_00422620(Class_0072c744 *building)
{
    if (building->field_fc == 1 || building->field_fc == 2 || building->field_fc == 3
        || building->field_fc == 4) {
        int i = -1;
        while (List<Inline>::next_live_at(field_178, i)) {
            if (field_178->field_4[i] == building) {
                List<ByDestructor>::remove(field_178, i);
                if (building->field_110 && building->field_114 && building->field_fc == 4) {
                    if (building->field_150 == 0x28)
                        field_18c -= building->field_198;
                    else if (building->field_150 == 0x29)
                        field_188 -= building->field_198;
                }
                break;
            }
        }
    } else {
        int i = -1;
        while (List<Inline>::next_live_at(field_17c, i)) {
            if (field_17c->field_4[i] == building) {
                List<ByDeleting>::remove(field_17c, i);
                if (building->field_110 && building->field_114)
                    field_184 -= building->values()->field_d4;
                break;
            }
        }
    }
    FUN_0041f170();
}

// Another source asked for: not when it's stopped or gone
__forceinline int Class_0072c744::find_source()
{
    return !(field_4 & 8) && field_110 && !(field_120 & 0x10) && FUN_0041fbb0(0);
}

// Off, until it looks for a source again
__forceinline void Class_0072c744::lose_source()
{
    FUN_0041d6a0(0);
    field_118 = 1;
    if (field_fc == 1 || field_fc == 2)
        field_11c = 0;
    else
        field_11c = 1;
    hold(field_10c, (Class_0072c744 *)0);
}

void Class_0072c744::FUN_004229e0(int a, int b)
{
    if (!field_68)
        return;
    Class_0072bcd4 *sources = 0;
    Class_0072bcd4 *users = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(field_178, i)) {
        Class_0073d150 *building = field_178->field_4[i];
        if (!sources)
            sources = new_array(sources);
        add(sources, building);
    }
    i = -1;
    while (List<ByDeleting>::next_live(field_17c, i)) {
        Class_0073d150 *building = field_17c->field_4[i];
        if (!users)
            users = new_array(users);
        add(users, building);
    }
    empty(field_178);
    empty(field_17c);
    if (b)
        field_68->FUN_004c8520(this);
    field_174 = 0;
    if (!a && !find_source()) {
        FUN_0041d6a0(0);
        field_118 = 1;
        field_11c = 1;
    }
    i = -1;
    while (List<ByDeleting>::next_live(sources, i)) {
        Held<Class_0072c744> building((Class_0072c744 *)sources->field_4[i]);
        if (building.field_0->field_fc == 1 || building.field_0->field_fc == 2) {
            hold(building.field_0->field_10c, (Class_0072c744 *)0);
            if (!building.field_0->find_source())
                building.field_0->lose_source();
            List<ByDeleting>::remove(sources, i);
            i--;
        }
    }
    i = -1;
    while (List<ByDeleting>::next_live(sources, i)) {
        Held<Class_0072c744> building((Class_0072c744 *)sources->field_4[i]);
        hold(building.field_0->field_10c, (Class_0072c744 *)0);
        if (!building.field_0->find_source())
            building.field_0->lose_source();
    }
    empty(sources);
    int lost = 0;
    i = -1;
    while (List<ByDeleting>::next_live(users, i)) {
        Held<Class_0072c744> building((Class_0072c744 *)users->field_4[i]);
        hold(building.field_0->field_10c, (Class_0072c744 *)0);
        if (!building.field_0->find_source()) {
            building.field_0->FUN_0041d6a0(0);
            building.field_0->field_118 = 1;
            building.field_0->field_11c = lost % 10 + 2;
            hold(building.field_0->field_10c, (Class_0072c744 *)0);
            lost++;
        }
    }
    empty(users);
}

void Class_0072c744::FUN_00423020(int percent, int inner)
{
    if (field_fc == 2 || field_fc == 0x17) {
        field_170 = percent;
        field_16c = (unsigned)(((0xff - DAT_0078b09c[field_24.field_2 >> 10][field_24.field_0 >> 10])
                                * 60 / 0xff + 40) * values()->field_e4 * percent) / 10000;
    }
    if (field_fc == 2) {
        int count = field_158.field_8;
        int i;
        for (i = 0; i < count; i++) {
            ((Class_0072c744 *)field_158.field_4[i])->FUN_00423020(percent, 1);
            field_16c += ((Class_0072c744 *)field_158.field_4[i])->field_16c;
        }
        if (field_174 && !inner) {
            int before = field_180;
            field_180 = field_16c;
            i = -1;
            while (List<ByDestructor>::next_live(field_178, i)) {
                Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
                building.field_0->FUN_00423020(percent, 1);
                if (building.field_0->field_fc == 1 || building.field_0->field_fc == 2)
                    field_180 += building.field_0->field_16c;
            }
            if (field_180 != before)
                FUN_0041f170();
        }
    }
}

void Class_0072c744::FUN_0041f170()
{
    int i;
    int count;
    if (field_180 >= field_184) {
    over:
        count = 0;
        i = -1;
        while (List<ByDeleting>::next_live(field_178, i)) {
            Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
            if (building.field_0->field_fc == 4 && building.field_0->field_110
                && !(building.field_0->field_4 & 8)
                && building.field_0->field_19c < building.field_0->field_190)
                count++;
        }
        field_188 = 0;
        field_18c = 0;
        if (count > 0) {
            int more = field_180 - field_184;
            field_18c = more;
            int share = more / count;
            int rest = more - share * count;
            i = -1;
            while (List<ByDeleting>::next_live(field_178, i)) {
                Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
                if (building.field_0->field_fc == 4 && building.field_0->field_110
                    && !(building.field_0->field_4 & 8)) {
                    if (building.field_0->field_19c < building.field_0->field_190) {
                        building.field_0->FUN_0041d6a0(1);
                        building.field_0->field_150 = 0x28;
                        building.field_0->field_198 = share + rest;
                        rest = 0;
                    } else {
                        building.field_0->FUN_0041d6a0(1);
                        building.field_0->field_150 = 0;
                        building.field_0->field_198 = 0;
                    }
                }
            }
        }
    } else {
        count = 0;
        i = -1;
        while (List<ByDeleting>::next_live(field_178, i)) {
            Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
            if (building.field_0->field_fc == 4 && building.field_0->field_110
                && !(building.field_0->field_4 & 8) && building.field_0->field_19c > 0
                && (building.field_0->has_charge() || building.field_0->field_150 == 0x29))
                count++;
        }
        field_188 = 0;
        field_18c = 0;
        if (count <= 0) {
            int off = 0;
            i = -1;
            while (List<Inline>::next_live(field_17c, i)) {
                if (field_180 - field_184 >= 0)
                    break;
                Held<Class_0072c744> building((Class_0072c744 *)field_17c->field_4[i]);
                if (building.field_0->field_110 && building.field_0->field_114) {
                    List<ByDeleting>::remove(field_17c, i);
                    i--;
                    field_184 -= building.field_0->values()->field_d4;
                    hold(building.field_0->field_10c, (Class_0072c744 *)0);
                    building.field_0->FUN_0041d6a0(0);
                    building.field_0->field_118 = 1;
                    building.field_0->field_11c = off++ % 20 + 40;
                }
            }
            if (field_180 >= field_184)
                goto over;
        } else {
            int lacking = field_184 - field_180;
            field_188 = lacking;
            int share = lacking / count;
            int rest = lacking - share * count;
            i = -1;
            while (List<ByDeleting>::next_live(field_178, i)) {
                Held<Class_0072c744> building((Class_0072c744 *)field_178->field_4[i]);
                if (building.field_0->field_fc == 4 && building.field_0->field_110
                    && !(building.field_0->field_4 & 8)) {
                    if (building.field_0->field_19c > 0
                        && (building.field_0->has_charge()
                            || building.field_0->field_150 == 0x29)) {
                        building.field_0->FUN_0041d6a0(1);
                        building.field_0->field_150 = 0x29;
                        building.field_0->field_198 = share + rest;
                        rest = 0;
                    } else {
                        building.field_0->FUN_0041d6a0(1);
                        building.field_0->field_150 = 0;
                        building.field_0->field_198 = 0;
                    }
                }
            }
        }
    }
}

// --- its states -------------------------------------------------------------

void Class_0072c744::FUN_00422480(int a, int b)
{
    if (field_fc == 0x24 && field_24.field_4 > field_260 + 0x1e) {
        field_150 = 0x23;
        field_1a0 = 0;
        field_114 = 1;
        field_4 &= ~2;
        return;
    }
    int id = values()->field_2c;
    if (id != -1) {
        Type_00550230 *blast = entry_values(id);
        if ((blast[0].word & 0x10004) == 0x10004 && blast[0x38 / 4].word != 0) {
            if (!(field_120 & 4)) {
                field_4 &= ~2;
                FUN_00477960();
                field_120 |= 4;
                if (field_120 & 8) {
                    field_120 &= ~8;
                    FUN_004157b0();
                }
                field_122 = blast[0x3c / 4].word + blast[0x40 / 4].word;
                field_25c = blast[0x40 / 4].word;
                field_264 = b << 16 | (WORD)a;
                if (field_fc == 0x24) {
                    WORD x = field_24.field_0;
                    WORD y = field_24.field_2;
                    field_104.field_0 = x;
                    field_104.field_2 = y;
                    field_104.field_4 = DAT_0099c8b8[y >> 8][x >> 8] + field_14->field_17c[0];
                }
            }
            return;
        }
    }
    Class_0072b6fc::FUN_00477900(a, b);
}

// How full it is, as its third animation's frame
__forceinline void Class_0072c744::show_stock()
{
    if (field_1a0-- > 0)
        return;
    field_1a0 = 0x28;
    int frame = (unsigned)(field_19c * field_14->frames(2)) / (unsigned)field_190;
    if (frame >= field_14->frames(2))
        frame = field_14->frames(2) - 1;
    set_frame(2, frame);
}

int Class_0072c744::FUN_004255d0()
{
    switch (field_150) {
    case 0x28:
        if ((unsigned)field_19c < (unsigned)field_190) {
            field_19c += field_198;
            show_stock();
        } else {
            field_19c = field_190;
            if (field_10c) {
                field_150 = 0;
                field_10c->FUN_0041f170();
            }
        }
        break;
    case 0x29:
        if (field_19c > 0) {
            field_19c -= field_198;
            if (field_19c <= 0) {
                field_19c = 0;
                if (field_10c) {
                    field_150 = 0;
                    field_10c->FUN_0041f170();
                }
            }
            show_stock();
        }
        break;
    }
    return 0;
}

int Class_0072c744::FUN_00428430()
{
    if (field_150 == 0x23 || field_150 == 0x24) {
        int down = field_1a0 * 7;
        if (field_24.field_4 - down <= field_260) {
            if (field_150 != 0x24) {
                FUN_0041a7d0(field_24.tile_x(), field_24.tile_y(), 0, field_2a);
                field_150 = 0x24;
            }
            Type_004127b0 point(field_24.field_0, field_24.field_2, field_260);
            FUN_00477700(&point, &field_2a, 3);
            FUN_0041aef0(0, down);
            field_114 = 0;
            FUN_004778d0(0, 0);
        } else {
            field_1a0++;
            Type_004127b0 point(field_24.field_0, field_24.field_2, field_24.field_4 - down);
            FUN_00477700(&point, &field_2a, 3);
            FUN_0041aef0(0, field_1a0 * 7);
            if (field_24.field_4 - field_260 <= 0x1e && field_150 != 0x24) {
                FUN_0041a7d0(field_24.tile_x(), field_24.tile_y(), 0, field_2a);
                field_150 = 0x24;
            }
        }
    }
    return 0;
}

int Class_0072c744::FUN_004280d0()
{
    int i;
    if (field_284) {
        field_284 = 0;
        for (i = 0; i < 2; i++)
            if (field_270[i] && field_278[i] && FUN_0042dcf0(field_270[i]))
                FUN_0042d6a0(field_270[i]);
    }
    if (field_150 == 0xe) {
        for (i = 0; i < 2; i++) {
            if (field_280 & (1 << i)) {
                if (field_270[i] && field_278[i]) {
                    if (!FUN_0042d020(i)) {
                        field_280 &= ~(1 << i);
                        if (!field_280)
                            field_150 = 0;
                    }
                } else
                    field_150 = 0;
            }
        }
    }
    return 0;
}

// --- the two of its kind (0x1b) it's joined to ------------------------------

// Another no longer joined to it, or with none given both of them
__forceinline void Class_0072c744::unjoin(Class_0072c744 *other)
{
    int i;
    if (!other) {
        for (i = 0; i < 2; i++)
            clear(field_270[i], DAT_0072c740);
        return;
    }
    for (i = 0; i < 2; i++) {
        if (field_270[i] == other) {
            clear(field_270[i], DAT_0072c740);
            return;
        }
    }
}

// The first of the two places that's free, or 2
__forceinline int Class_0072c744::free_place()
{
    int i;
    for (i = 0; i < 2; i++)
        if (!field_270[i])
            break;
    return i;
}

__forceinline int Class_0072c744::is_joined(Class_0072c744 *other)
{
    for (int i = 0; i < 2; i++)
        if (field_270[i] == other)
            return 1;
    return 0;
}

__forceinline int Class_0072c744::distance_to(Class_0072c744 *other)
{
    Type_004127b0 at(other->field_24.field_0, other->field_24.field_2, other->field_24.field_4);
    int y = magnitude(field_24.field_2 - at.field_2);
    int x = magnitude(field_24.field_0 - at.field_0);
    return distance(x, y);
}

void Class_0072c744::FUN_0042bc20(Class_0072c744 *other, int close)
{
    if (!(field_4 & 2) || !other || !(other->field_4 & 2))
        return;
    Type_004127b0 at(other->field_24.field_0, other->field_24.field_2, other->field_24.field_4);
    if (!close) {
        int y = magnitude(field_24.field_2 - at.field_2);
        int x = magnitude(field_24.field_0 - at.field_0);
        if (distance(x, y) > 0x500)
            return;
    }
    if (FUN_0042dcf0(other))
        return;
    int place = other->free_place();
    if (place == 2)
        return;
    hold(other->field_270[place], this);
    place = free_place();
    if (place != 2) {
        hold(field_270[place], other);
        if (field_114 && other->field_114)
            FUN_0042c0d0(other, 1, 0);
    } else
        other->unjoin(this);
}

void Class_0072c744::FUN_0042d6a0(Class_0072c744 *other)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (field_270[i] == other) {
            if (field_278[i])
                FUN_0042c0d0(field_270[i], 0, 0);
            field_270[i]->unjoin(this);
            unjoin(field_270[i]);
            return;
        }
    }
    for (i = 0; i < 2; i++) {
        if (!field_270[i]) {
            for (int j = 0; j < 2; j++) {
                if (!other->field_270[j]) {
                    if (distance_to(other) <= 0x500 && !FUN_0042dab0(other))
                        FUN_0042bc20(other, 1);
                    return;
                }
            }
            return;
        }
    }
}

// Whether a building's player lets another's part see it: the part's player's
// +0x30 and this part's players (+0x24)
__forceinline int Class_0072c744::shares_with(Class_0072b6fc *other)
{
    Class_00733b90 *theirs = other->FUN_00477690();
    Class_00733b90 *part = FUN_00477690();
    if (!theirs)
        return 0;
    int shared = theirs->field_8->field_30 & part->field_20;
    return shared;
}

void Class_0072c744::FUN_0042d920(int x, int y, int other_x, int other_y)
{
    if (x != -1) {
        Held<Class_0072c744> found(0, 0);
        FUN_00549010(x, y, 0, (Class_0073d150 **)&found.field_0);
        if (found.field_0) {
            if ((found.field_0->FUN_00404110() & 0x10101) == 0x10101
                && found.field_0->field_fc == 0x1b && shares_with(found.field_0)) {
                if (!is_joined(found.field_0))
                    FUN_0042d6a0(found.field_0);
            }
        }
    }
    if (other_x != -1) {
        Held<Class_0072c744> found(0, 0);
        FUN_00549010(other_x, other_y, 0, (Class_0073d150 **)&found.field_0);
        if (found.field_0) {
            if ((found.field_0->FUN_00404110() & 0x10101) == 0x10101
                && found.field_0->field_fc == 0x1b && shares_with(found.field_0))
                FUN_0042d6a0(found.field_0);
        }
    }
}

// --- the building beside a tile that can carry one ---------------------------

extern "C" Class_0072c744 *__stdcall FUN_00429ca0(Class_0072c744 *building, int x, int y,
                                                  int layer)
{
    Held<Class_0072c744> found(0, 0);
    int i = 0;
    for (;;) {
        Class_0072c744 *carrier;
        int at_x;
        int at_y;
        switch (i) {
        case 0:
            at_x = x;
            at_y = y - 1;
            break;
        case 1:
            at_x = x;
            at_y = y + 1;
            break;
        case 2:
            at_x = x - 1;
            at_y = y;
            break;
        case 3:
            at_x = x + 1;
            at_y = y;
            break;
        default:
            at_x = x;
            at_y = y;
            break;
        }
        FUN_00549010(at_x, at_y, layer, (Class_0073d150 **)&found.field_0);
        if (!found.field_0)
            goto next;
        if ((found.field_0->FUN_00404110() & 0x10101) != 0x10101)
            goto next;
        if (found.field_0->FUN_00477690() != building->FUN_00477690())
            goto next;
        if (found.field_0->field_c == building->field_c)
            carrier = found.field_0->field_154;
        else if (found.field_0->values()->field_dc == building->field_c)
            carrier = found.field_0;
        else
            goto next;
        if (carrier && carrier->field_158.field_8 < carrier->values()->field_e0)
            return carrier;
    next:
        if (++i >= 4)
            return 0;
    }
}

BYTE Class_0072c744::FUN_00429c40(const Type_004127b0 *position)
{
    Class_0072c744 *carrier = FUN_00429ca0(this, position->field_0, position->field_2,
                                           position->field_4);
    if (carrier)
        return carrier->FUN_0041e4c0(this, position->field_0, position->field_2,
                                     position->field_4, 0, 0);
    return 0;
}

// --- the weather it makes ---------------------------------------------------

// The direction of a line, 256 a turn: 0 up the map, 0x40 along it
static __forceinline int direction_of(int x, int y)
{
    if (y == 0)
        return x < 0 ? 0xc0 : 0x40;
    if (x == 0)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return DAT_00757140[(y << 8) / x] + 0x40;
            return 0x80 - DAT_00757140[(x << 8) / y];
        }
        if (x > -y)
            return (0x40 - DAT_00757140[-((y << 8) / x)]) & 0xff;
        return DAT_00757140[-((x << 8) / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - DAT_00757140[-((y << 8) / x)];
        return DAT_00757140[-((x << 8) / y)] + 0x80;
    }
    if (x < y)
        return DAT_00757140[(y << 8) / x] + 0xc0;
    return 0x100 - DAT_00757140[(x << 8) / y];
}

void Class_0072c744::FUN_00434770(int x, int y, int kind)
{
    switch (kind) {
    case 0:
        FUN_00477690()->FUN_004c82b0()->FUN_00567ee0(x, y, 30, 300, 2000, 300, 10);
        break;
    case 1:
        FUN_00477690()->FUN_004c82b0()->FUN_00567f10(x, y, 30, 300, 2000, 300, 10);
        break;
    case 2:
        FUN_00477690()->FUN_004c82b0()->FUN_00567f80(x, y, 30, 300, 1200, 300, 10, 2, 5);
        break;
    case 3:
        FUN_00477690()->FUN_004c82b0()->FUN_00567fc0(x, y, 30, 300, 1200, 300, 2, 5, -1, -1);
        break;
    case 4: {
        x -= field_24.tile_x();
        y -= field_24.tile_y();
        int direction = direction_of(x, y);
        FUN_00477690()->FUN_004c82b0()->FUN_00568000(300, 1200, 300, 10, direction);
        break;
    }
    case 5:
        FUN_00477690()->FUN_004c82b0()->FUN_00568030(x, y);
        break;
    }
}

// --- the tile before its door cleared ---------------------------------------

void Class_0072c744::FUN_00433ad0(const Type_004127b0 *position)
{
    Type_004127b0 point(0, 0, 0);
    int length;
    int direction;
    if (field_fc == 8) {
        Type_004127b0 offset(0, 0, 0);
        field_14->FUN_005f0100(0x30, field_2a, &offset);
        point.copy(field_24);
        if (offset.field_0 != 0x8000)
            point.add(offset);
        length = 4;
        direction = field_2a;
    } else {
        if (makes_units())
            length = 4;
        else
            length = 3;
        if (field_fc == 0x1d) {
            int turned = field_2a;
            Type_004127b0 offset;
            field_14->FUN_005f0100(0x30, turned, &offset);
            point.FUN_00413220(&field_24);
            point.FUN_00418d30(&offset);
            direction = field_2a;
        } else
            FUN_005e4480_s331(&point, &direction);
        if (field_fc == 0x19 && (field_24.field_4 & 0xe000) == 0x2000) {
            int x = point.tile_x();
            int y = point.tile_y();
            const RECT *edges = &FUN_00477690()->FUN_004c82b0()->field_8;
            FUN_004341e0(x, y, field_24.layer(), direction, edges, position);
            return;
        }
    }
    int x = point.tile_x();
    int y = point.tile_y();
    const RECT *edges = &FUN_00477690()->FUN_004c82b0()->field_8;
    FUN_00433cb0(x, y, field_24.layer(), direction, length, field_fc == 7, edges, position);
}

// --- the vehicle it lets out ------------------------------------------------

// A command to move to the position its +0x1d4 holds, for the vehicle
__forceinline Class_0072dd94 *Class_0072c744::send_away(Class_0072b6fc *vehicle)
{
    Class_0072dd94 *command = make_command(7);
    command->field_10[0] = (BYTE)field_1d8.field_0;
    command->field_10[1] = (BYTE)field_1d8.field_2;
    command->field_10[2] = (BYTE)field_1d8.field_4;
    vehicle->FUN_005463a0_s346(command);
    return command;
}

void Class_0072c744::FUN_00430150(Class_0072b6fc *vehicle)
{
    FUN_00430770();
    if (makes_units()) {
        Class_0072dd94 *command = send_away(vehicle);
        field_1d0->FUN_005e4480_s329(this, 1);
        release(command);
    } else if (field_fc == 0x19 || field_fc == 0x10) {
        if (field_1d4) {
            field_1d4 = 0;
            BYTE holds = DAT_008dc8a0[field_1d8.field_2][field_1d8.field_0]
                             >> (field_1d8.field_4 + 4) * 3 & 7;
            if (holds == 4)
                FUN_00433ad0(&field_1d8);
            release(send_away(vehicle));
        }
        field_1d0->FUN_005e4480_s329(this, 0);
    }
    clear(field_1d0, DAT_0072c740);
    if (field_14->frames(1) > 1) {
        field_150 = 8;
        set_frame(1, field_14->frames(1) - 1);
        if (field_fc != 0x10 && field_fc != 0x19)
            FUN_004778a0(4);
    } else if (field_fc != 5 && field_fc != 0x21 && field_fc != 6 && field_fc != 7) {
        field_298 = 0;
        field_150 = 0;
    } else
        field_150 = 9;
}

// --- the transport for its money --------------------------------------------

void Class_0072c744::FUN_00423f50()
{
    if (field_218 < values()->field_108)
        return;
    field_28c = values()->field_108;
    if (values()->field_144 == 1) {
        if (field_288)
            return;
        Class_0073933c *transport = (Class_0073933c *)
            FUN_00475550(values()->field_110, FUN_00477690(), 1);
        if (field_288)
            field_288->give_up();
        field_288 = transport;
        transport->FUN_0054b6f0(FUN_00477df0());
        field_288->FUN_00556d20(this);
        set_frame(1, 0);
        field_150 = 0x10;
    } else if (values()->field_144 == 2) {
        if (!FUN_005463a0_s33(0)) {
            Class_0072b6fc *load = (Class_0072b6fc *)FUN_00475550(values()->field_100, 0, 1);
            load->field_2a = field_14->field_1e0[8].field_6;
            FUN_00630160_s34(load, 0);
            set_frame(1, 0);
            field_150 = 0x18;
            release(load);
        }
        FUN_00477690()->FUN_004ce2c0(this);
    } else
        FUN_00477690()->FUN_004ce2c0(this);
}

// --- a unit's place among those waiting -------------------------------------

void Class_0072c744::FUN_00431740(Class_0073d150 *other, Class_0072b6fc *object, int a)
{
    int i = field_2d4.FUN_00438150(object, other);
    if (i != -1)
        field_2d4.let_go_at(i);
    if (!(object->field_4 & 2) || !(object->field_4 & 4))
        return;
    if (object->FUN_00477690() != FUN_00477690())
        return;
    Room<Type_00437b30> waiting;
    waiting->construct(object);
    waiting->field_c = a;
    waiting->field_8 = 0;
    field_2ac.FUN_00437d20(waiting.operator->());
    waiting->destroy();
}

void Class_0072c744::FUN_00432ea0()
{
    int count = field_2ac.field_8;
    int i = 0;
    while (i < count) {
        Class_0072b6fc *object = (Class_0072b6fc *)field_2ac.field_4[i].field_0;
        if ((object->field_4 & 2) && (object->field_4 & 4)) {
            Class_00733b90 *part = FUN_00477690();
            if (object->FUN_00477690() == part) {
                i++;
                continue;
            }
        }
        field_2ac.remove_at(i);
        count--;
    }
}

// --- switched on and off ----------------------------------------------------

// Bit 18 of the tile at its door (slot 330) set or cleared, and the tile shown
__forceinline void Class_0072c744::mark_door(int on)
{
    Type_004127b0 point(0, 0, 0);
    int direction;
    FUN_00410c40(&point, &direction);
    int x = point.tile_x();
    int y = point.tile_y();
    int layer = point.layer();
    if (on)
        DAT_008dc8a0[y][x] |= 0x40000;
    else
        DAT_008dc8a0[y][x] &= ~0x40000;
    RECT tiles = {x, y, x + 1, y + 1};
    FUN_00477690()->FUN_004c82b0()->FUN_00561180(&tiles, layer);
}

void Class_0072c744::FUN_0041d6a0(int on)
{
    if (on) {
        if (!field_114) {
            FUN_00477830(0x10);
            if (field_fc == 0x1a && field_150 == 0x14)
                FUN_00477830(0x20);
            if (field_c6 == 1)
                FUN_00477de0(0xff);
            {
                for (int i = 0; i < 2; i++)
                    if (field_124[i])
                        field_124[i]->FUN_00546170();
            }
            if (field_fc == 0x1b) {
                for (int i = 0; i < 2; i++)
                    if (field_270[i] && field_270[i]->field_114)
                        FUN_0042c0d0(field_270[i], 1, 0);
            }
            if (field_fc == 0x10) {
                if (field_294 && field_294->field_114)
                    mark_door(1);
                Class_0072bcd4 **list = FUN_00477690()->FUN_004cb610();
                int i = -1;
                while (List<ByDestructor>::next_live(*list, i)) {
                    Class_0072c744 *building = (Class_0072c744 *)(*list)->field_4[i];
                    if (building != this && building->field_fc == 0x10
                        && building->field_294 == this && building->field_114) {
                        Type_004127b0 point(0, 0, 0);
                        int direction;
                        building->FUN_00410c40(&point, &direction);
                        int x = point.tile_x();
                        int y = point.tile_y();
                        int layer = point.layer();
                        DAT_008dc8a0[y][x] |= 0x40000;
                        Type_0041dee0 tiles;
                        building->FUN_00477690()->FUN_004c82b0()->FUN_00561180(
                            tiles.FUN_0041dee0(x, y, x + 1, y + 1), layer);
                    }
                }
            }
            if (field_fc == 0x19) {
                Type_004127b0 point(0, 0, 0);
                int direction;
                FUN_00410c40(&point, &direction);
                int x = point.tile_x();
                int y = point.tile_y();
                int layer = point.layer();
                BYTE apart = ~(DAT_008dc8a0[y][x] >> 18) & 1;
                if (apart && field_294 && field_294->field_114) {
                    DAT_008dc8a0[y][x] |= 0x40000;
                    RECT tiles = {x, y, x + 1, y + 1};
                    FUN_00477690()->FUN_004c82b0()->FUN_00561180(&tiles, layer);
                }
            }
            if (field_fc == 0xc)
                FUN_00477690()->FUN_004c9660(this);
            if (field_fc == 0xd && (BYTE)field_2ef != 0xff)
                FUN_00477690()->FUN_004cfb30(field_2ef, 1);
            if (field_fc == 1 || field_fc == 2 || field_fc == 4 || field_fc == 3)
                FUN_00477690()->FUN_004cc910(this, 1);
        }
    } else if (field_114) {
        FUN_00477880(0x10);
        if (field_fc == 0x1a && field_150 == 0x14)
            FUN_00477880(0x20);
        {
            for (int i = 0; i < 2; i++)
                if (field_124[i])
                    field_124[i]->FUN_00546130();
        }
        if (field_fc == 0x1b) {
            for (int i = 0; i < 2; i++)
                if (field_270[i] && field_270[i]->field_114)
                    FUN_0042c0d0(field_270[i], 0, 0);
        }
        if (field_fc == 0x10) {
            if (field_294 && field_294->field_114)
                mark_door(0);
            Class_0072bcd4 **list = FUN_00477690()->FUN_004cb610();
            int i = -1;
            while (List<Inline>::next_live(*list, i)) {
                Class_0072c744 *building = (Class_0072c744 *)(*list)->field_4[i];
                if (building != this && building->field_fc == 0x10
                    && building->field_294 == this && building->field_114)
                    building->mark_door(0);
            }
        }
        if (field_fc == 0x19) {
            Type_004127b0 point(0, 0, 0);
            int direction;
            FUN_00410c40(&point, &direction);
            int x = point.tile_x();
            int y = point.tile_y();
            int layer = point.layer();
            if (DAT_008dc8a0[y][x] & 0x40000) {
                DAT_008dc8a0[y][x] &= ~0x40000;
                RECT tiles = {x, y, x + 1, y + 1};
                FUN_00477690()->FUN_004c82b0()->FUN_00561180(&tiles, layer);
            }
        }
        if (field_fc == 0xc)
            FUN_00477690()->FUN_004c9680(this);
        if (field_fc == 0xd && (BYTE)field_2ef != 0xff)
            FUN_00477690()->FUN_004cfb30(field_2ef, 0);
        if (field_fc == 1 || field_fc == 2 || field_fc == 4 || field_fc == 3)
            FUN_00477690()->FUN_004cc910(this, 0);
    }
    field_114 = on;
}

extern "C" int FUN_00468ec0();
// By tile, bit 15 where a wall stands (0x41ce60)
extern "C" WORD DAT_007e80a0[256][256];
extern "C" int DAT_00745420;
extern "C" void *__stdcall FUN_00460670(unsigned size);

// --- its footprint on the map -----------------------------------------------

void Class_0072c744::FUN_0041a410(int on, int x, int y, int direction)
{
    unsigned cells = FUN_00546c20(direction);
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    cells &= 0xffff;
    int what = on ? 4 : 0;
    int cell = 0x8000;
    for (int down = 0; down < 4; down++) {
        for (int along = 0; along < 4; along++) {
            if (cells & cell) {
                POINT tile;
                tile.y = down - up + y;
                tile.x = along - left + x;
                DWORD *flags = &DAT_008dc8a0[tile.y][tile.x];
                *flags = *flags & ~0x7000 | what << 12;
            }
            cell >>= 1;
        }
    }
}

void Class_0072c744::FUN_0041b2a0(int a)
{
    if (field_fc == 0x24)
        return;
    int x = field_24.tile_x();
    int y = field_24.tile_y();
    int layer = field_24.layer();
    unsigned print = FUN_00546c20(field_2a);
    unsigned left = print >> 30;
    unsigned up = print >> 28 & 3;
    unsigned cells = print & 0xffff;
    unsigned cell = 0x8000;
    FUN_0049bd90_s81();
    for (int down = 0; down < 4; down++) {
        for (int along = 0; along < 4; along++) {
            if (cells & cell)
                FUN_00547ad0(0x40, along - (int)left + x, down - (int)up + y, layer, a);
            cell >>= 1;
        }
    }
}

// The players that see the cells around its own, with slot 44's
WORD Class_0072c744::FUN_0042f4c0(Type_004127b0 position)
{
    WORD players = FUN_00477df0();
    int x = position.field_0 >> 10;
    int y = position.field_2 >> 10;
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - 1 < edges.left >> 2 ? edges.left >> 2 : x - 1;
    int right = x + 1 < edges.right >> 2 ? x + 1 : (edges.right - 1) >> 2;
    int top = y - 1 < edges.top >> 2 ? edges.top >> 2 : y - 1;
    int bottom = y + 1 >= edges.bottom >> 2 ? (edges.bottom - 1) >> 2 : y + 1;
    for (int row = top; row <= bottom; row++) {
        WORD *cell = &DAT_008880a0[row * GRID_WIDTH + left];
        for (int column = left; column <= right; column++)
            players |= *cell++;
    }
    return players;
}

void Class_0072c744::FUN_0041ce60()
{
    FUN_0040cf00();
    if (FUN_00468ec0())
        FUN_0041b8b0();
    int i;
    if (field_fc == 0x24) {
        int x = field_24.tile_x();
        int y = field_24.tile_y();
        FUN_0041a410(1, x, y, field_2a);
        if (field_4 & 4) {
            int cell = 0x8000;
            unsigned cells = FUN_00546c20(field_2a);
            int up = cells >> 28 & 3;
            int left = cells >> 30;
            cells &= 0xffff;
            for (int down = 0; down < 4; down++)
                for (int along = 0; along < 4; along++) {
                    if (cell & cells) {
                        DAT_007e80a0[down - up + y][along - left + x] |= 0x8000;
                    }
                    cell >>= 1;
                }
        }
    } else if ((field_4 & 4) && field_fc != 0x23)
        FUN_00547380(4, -1, -1, -1, -1);
    if (field_fc == 0x1b && (field_4 & 4)) {
        for (i = 0; i < 2; i++)
            if (field_270[i] && field_278[i])
                FUN_0042c0d0(field_270[i], 1, 1);
    }
    if (field_fc == 0x19) {
        Type_004127b0 point(0, 0, 0);
        int direction;
        FUN_00410c40(&point, &direction);
        DWORD *tile = &DAT_008dc8a0[point.tile_y()][point.tile_x()];
        if (!(*tile & 0x40000) && field_114 && field_294 && field_294->field_114)
            *tile |= 0x40000;
    }
    if (field_fc == 0x10 && field_114 && field_294 && field_294->field_114) {
        Type_004127b0 point(0, 0, 0);
        int direction;
        FUN_00410c40(&point, &direction);
        DAT_008dc8a0[point.tile_y()][point.tile_x()] |= 0x40000;
    }
}

// --- removed, and given to another player -----------------------------------

// A wall (kind 0x24) destroyed as slot 300 does, counted for a part that did
// it, and gone
__forceinline void Class_0072c744::destroy_wall(Class_00733b90 *part)
{
    if ((FUN_00404110() & 0xc00101) == 0xc00101) {
        int player = FUN_00477690()->field_1c;
        part->field_134.field_ac[player]++;
    } else if ((FUN_00404110() & 0x10101) == 0x10101) {
        int kind = values()->field_7c;
        if (kind != 0x1b && (field_fc != 0x19 || (field_24.field_4 & 0xe000) != 0x2000)
            && kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15) {
            int player = FUN_00477690()->field_1c;
            part->field_134.field_6c[player]++;
        }
    }
    if (field_4 & 2)
        FUN_00476a20(0);
}

__forceinline void Class_0072c744::drop_source()
{
    Class_0072c744 *source = field_10c;
    field_10c = 0;
    if (source)
        source->give_up();
}

void Class_0072c744::FUN_0042f870()
{
    BYTE bits = field_1c;
    Class_0072b6fc::FUN_00411e50();
    field_1c = bits;
    if (field_fc == 1 || field_fc == 2 || field_fc == 3 || field_fc == 4) {
        if (field_174) {
            FUN_004229e0(1, 1);
            FUN_0041d6a0(0);
            return;
        }
        if (field_10c)
            field_10c->FUN_004229e0(0, 1);
        drop_source();
    } else if (field_fc == 0x16 || field_fc == 0x17 || field_fc == 0x14 || field_fc == 0x15) {
        if (field_154)
            field_154->FUN_0041ee30(this);
        if (field_fc != 0x14 && field_fc != 0x15)
            return;
        if (field_10c)
            field_10c->FUN_00422620(this);
        drop_source();
    } else if (field_fc == 0x24) {
        ++field_8;
        FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
        destroy_wall(FUN_00477690());
        give_up();
        return;
    } else if (field_fc != 0x1a) {
        if (field_10c)
            field_10c->FUN_00422620(this);
        drop_source();
    }
    FUN_0041d6a0(0);
}

// The game's random number below n
static __forceinline int random(int n)
{
    DAT_00757134 = DAT_00757134 * 214013 + 2531011;
    return ((DAT_00757134 >> 16) & 0x7fff) % n;
}

// To be destroyed in so many ticks (0x422480 does it)
__forceinline void Class_0072c744::doom(int ticks)
{
    field_120 |= 2;
    field_122 = ticks;
}

void Class_0072c744::FUN_00422170()
{
    int count = field_158.field_8;
    int i;
    for (i = 0; i < count; i++)
        ((Class_0072c744 *)field_158.field_4[i])->doom(random(0xf0));
    Class_0072bcd4 **list = FUN_00477690()->FUN_004cb620();
    int k = -1;
    while (List<ByDeleting>::next_live(*list, k)) {
        Class_0072c744 *building = (Class_0072c744 *)(*list)->field_4[k];
        if (building->field_154 == this)
            building->doom(random(0xf0));
    }
    list = FUN_00477690()->FUN_004cb630();
    k = -1;
    while (List<ByDestructor>::next_live(*list, k)) {
        Class_0072c744 *made = (Class_0072c744 *)((Class_0072c744 *)(*list)->field_4[k])->field_238;
        if (made && (made->FUN_00404110() & 0x10101) == 0x10101 && made->field_154 == this) {
            if (made->field_4 & 4)
                made->doom(random(0xf0));
            else
                ((Class_0072c744 *)(*list)->field_4[k])->doom(random(0xf0));
        }
    }
}

// --- the ammunition's units ordered (kind 8) ---------------------------------

int Class_0072c744::FUN_00425db0()
{
    if (field_1a0-- > 0)
        return 0;
    field_1a0 = 0x28;
    FUN_00432ea0();
    if (field_2ac.field_8 <= 0)
        return 0;
    Class_0072b6fc *unit = FUN_00432d30();
    int i;
    if (unit) {
        if (FUN_00432bd0(unit)) {
            unsigned now = DAT_00767a50;
            if (FUN_00433130((Type_00433130 *)field_2ac.field_4) + field_2ac.field_4[0].field_c < now
                || FUN_00433270()) {
                Class_0072dd94 *command = make_command(0x2e);
                unit->FUN_005463a0_s346(command);
                field_1a0 = 100;
                release(command);
            }
        } else
            field_1a0 = 0x50;
        return 0;
    }
    field_1a0 = 0x50;
    i = -1;
    Type_00455890 *units = (Type_00455890 *)&field_2a4;
    if (units->field_0 && !units->FUN_00455890(&i))
        FUN_0056d130(&units->field_0);
    if (units->field_0)
        return 0;
    Class_0072bcd4 **list = FUN_00477690()->FUN_004cb610();
    int k = -1;
    for (;;) {
        if (!List<ByDestructor>::next_live(*list, k))
            return 0;
        Class_0072c744 *building = (Class_0072c744 *)(*list)->field_4[k];
        if (building->field_fc != 8)
            continue;
        units = (Type_00455890 *)&building->field_2a4;
        i = -1;
        if (units->field_0 && !units->FUN_00455890(&i))
            FUN_0056d130(&units->field_0);
        if (units->field_0)
            break;
    }
    int count = field_2ac.field_8;
    for (int n = 0; n < count; n++) {
        Type_00437b30 *waiting = &field_2ac.field_4[n];
        if (waiting->field_0 && (waiting->field_0->field_4 & 2))
            ((Class_0072c744 *)(*list)->field_4[k])->FUN_004313d0(waiting->field_0,
                                                                  waiting->field_c,
                                                                  waiting->field_4);
    }
    field_2ac.remove_all();
    return 0;
}

// --- put on the map ---------------------------------------------------------

void Class_0072c744::FUN_0041b520()
{
    Class_00733b90 *part = FUN_00477690();
    int own = part->field_8->field_2c == entry_side(field_c);
    int can_run = 1;
    field_12c = 0;
    if (values()->field_d0 != -1) {
        Type_004127b0 offset(0, 0, 0);
        for (int i = 0; i < 2; i++) {
            field_14->FUN_005f0100(i + 0x24, field_2a, &offset);
            if ((short)offset.field_0 != -0x8000 && !field_124[i] && DAT_00745420 != 3) {
                field_12c = 1;
                Type_004127b0 point(field_24.field_0 + offset.field_0,
                                    field_24.field_2 + offset.field_2,
                                    field_24.field_4 + offset.field_4);
                Class_007367d0 *made = (Class_007367d0 *)FUN_00460670(0xac);
                made = made ? made->FUN_00544f50() : 0;
                if (field_124[i])
                    field_124[i]->give_up();
                field_124[i] = made;
                made->FUN_004768f0(values()->field_d0);
                field_130 = FUN_00477df0();
                field_124[i]->FUN_0054b6f0(field_130);
                field_124[i]->FUN_005460e0();
                field_124[i]->FUN_00546130();
                field_124[i]->FUN_00477700(&point, &field_2a, 1);
            }
        }
    }
    if ((field_24.field_4 & 0xe000) == 0x2000 && field_fc == 0x19)
        FUN_00410bf0(1);
    if (field_fc == 9 || field_fc == 0x1f || field_fc == 0x20) {
        if (FUN_00423470(&field_200)) {
            field_150 = 1;
            field_1a0 = values()->field_f8;
        } else {
            field_150 = 2;
            FUN_0041d460();
            FUN_004157b0();
            can_run = 0;
        }
    }
    if (field_fc != 0x16 && field_fc != 0x17 && can_run) {
        if (own) {
            if (!FUN_0041fbb0(1))
                goto on;
        } else {
            if (field_fc == 1 || field_fc == 2 || field_fc == 3 || field_fc == 4
                || values()->field_d4 != 0)
                FUN_0041d6a0(0);
            else
                FUN_0041d6a0(1);
        }
        field_118 = 0;
    }
on:
    if ((field_fc == 0x16 || field_fc == 0x17 || field_fc == 0x14 || field_fc == 0x15)
        && field_154) {
        Class_0072c744 *carrier = field_154;
        part = FUN_00477690();
        if (part == carrier->FUN_00477690()
            && field_154->field_158.field_8 < field_154->values()->field_e0)
            field_154->FUN_0041ec10(this);
    }
    if (field_fc == 0x14 && field_150 == 0xd)
        FUN_00477690()->FUN_004ce360(this, 0);
    if (field_fc == 6 || field_fc == 0x21 || field_fc == 5 || field_fc == 7 || field_fc == 8
        || field_fc == 0x19 || field_fc == 0x10 || field_fc == 0x1d)
        FUN_00433ad0(&field_1d8);
    FUN_0041b990(0);
    if (field_fc == 0x1d && FUN_00477690()->field_8->field_170)
        FUN_00477690()->field_8->field_170->FUN_004157b0();
    if (!own) {
        field_100 = field_fc;
        field_fc = 0x22;
        FUN_004180b0();
        FUN_004157b0();
    }
}

void Class_0072c744::FUN_0042e010(Class_00733b90 *player, int b)
{
    int i;
    if (field_fc == 0x24) {
        ++field_8;
        FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
        destroy_wall(player);
        give_up();
        return;
    }
    FUN_00421990();
    if ((field_fc == 0x16 || field_fc == 0x17 || field_fc == 0x14 || field_fc == 0x15)
        && field_154)
        field_154->FUN_0041ee30(this);
    int count = field_158.field_8;
    for (i = 0; i < count; i++)
        ((Class_0072c744 *)field_158.field_4[i])->FUN_00410030(player, b);
    if (makes_units()) {
        if (field_150 == 1 && field_1bc != -1 && field_1c0 && field_1c4 > 0) {
            FUN_00477690()->FUN_004c91c0(field_1c4);
            field_1c4 = 0;
        }
        field_150 = 0;
        field_1a8.FUN_006c5cd0(0, -1, 1);
        set_frame(1, 0);
    }
    if (field_fc == 0x1b) {
        for (i = 0; i < 2; i++) {
            if (field_270[i]) {
                if (field_278[i])
                    FUN_0042c0d0(field_270[i], 0, 0);
                field_270[i]->unjoin(this);
                unjoin(field_270[i]);
            }
        }
    }
    if (field_fc == 0xd && field_2ef != -1) {
        FUN_00477690()->FUN_004cfa80(field_2ef, 0);
        field_2ef = -1;
    }
    FUN_0041baa0(1);
    if (field_fc == 8) {
        int k = -1;
        while (List<ByDeleting>::next_live(field_2a4, k))
            ((Class_007377f4 *)field_2a4->field_4[k])->FUN_0054dd60(this);
        empty(field_2a4);
        FUN_00477690()->FUN_004cec10(this, &field_2ac);
        FUN_00477690()->FUN_004cec10(this, &field_2c0);
        field_2ac.FUN_00438ab0(0, -1, 1);
        field_2c0.FUN_00438ab0(0, -1, 1);
    }
    if (field_fc == 0x1a)
        FUN_00477690()->FUN_004cc440(this);
    FUN_00410030(player, b);
    field_2f0 = 0;
    int side = FUN_00477690()->field_8->field_2c;
    int own = entry_side(field_c);
    if (values()->field_7c == 0x1a && field_238
        && (field_238->FUN_00404110() & 0x10101) == 0x10101) {
        Class_00730aec *held = field_238;
        if (!(held->field_4 & 4))
            held->FUN_004776b0(FUN_00477690());
    }
    if (side == own || values()->field_7c == 0x1a || field_fc == 0x24) {
        if (field_fc == 0x22) {
            FUN_004180b0();
            field_fc = field_100;
            FUN_004180b0();
            FUN_004157b0();
        }
        if ((field_fc == 0x16 || field_fc == 0x17 || field_fc == 0x14 || field_fc == 0x15)
            && field_154) {
            Class_00733b90 *carrier = field_154->FUN_00477690();
            if (FUN_00477690() == carrier && field_110 && !(field_4 & 8)
                && field_154->field_158.field_8 < field_154->values()->field_e0)
                field_154->FUN_0041ec10(this);
        }
        if (field_fc != 0x16 && field_fc != 0x17) {
            if (field_fc == 0x1a) {
                FUN_0041d6a0(1);
                field_118 = 0;
            } else if (field_110 && field_fc != 0x23 && field_fc != 0x24 && FUN_0041fbb0(1))
                field_118 = 0;
        }
        count = field_158.field_8;
        for (i = 0; i < count; i++) {
            Class_0072c744 *building = (Class_0072c744 *)field_158.field_4[i];
            if (building->field_fc != 0x16 && building->field_fc != 0x17 && building->field_110
                && building->FUN_0041fbb0(1))
                ((Class_0072c744 *)field_158.field_4[i])->field_118 = 0;
        }
    } else {
        if (field_fc != 0x22) {
            field_100 = field_fc;
            field_fc = 0x22;
            FUN_004180b0();
            FUN_004157b0();
        }
        if (values()->field_7c == 0x1a || values()->field_7c == 1 || values()->field_7c == 2
            || values()->field_7c == 3 || values()->field_7c == 4 || values()->field_7c == 0x16
            || values()->field_7c == 0x17 || values()->field_d4 != 0)
            FUN_0041d6a0(0);
        else
            FUN_0041d6a0(1);
        field_118 = 0;
    }
    FUN_0041b990(1);
}


// --- ammunition for its weapons, and the units' ------------------------------

// Whether an object is a weapon that isn't full
static __forceinline int lacks(Class_00730aec *object)
{
    return (object->FUN_00404110() & 0x102) == 0x102
        && (((Class_0072d8d4 *)object)->field_72 & 1)
        && object->field_10[0x88 / 4] - ((Class_0072d8d4 *)object)->field_80;
}

// The best its player has of the ammunition the weapon takes, or -1
__forceinline int Class_0072c744::ammunition(int id)
{
    Class_00735134 *research = FUN_00477690()->field_8->field_58;
    return research->FUN_0052bff0(id);
}

// Whether the building has any for an object: always, but for one of kind
// 0x14 its player knows no ammunition for
int Class_0072c744::FUN_00431940(Class_0073d150 *object)
{
    if ((object->FUN_00404110() & 0x10101) == 0x10101
        && ((Class_0072c744 *)object)->field_fc == 0x14)
        return ammunition(((Class_0072c744 *)object)->field_224) != -1;
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = ((Class_0072c744 *)object)->FUN_005463a0(i);
        if (!weapon)
            continue;
        if (lacks(weapon) && ammunition(((Class_0072d8d4 *)weapon)->field_7c) != -1)
            return 1;
        weapon = weapon->FUN_005463a0(0);
        if (weapon && lacks(weapon) && ammunition(((Class_0072d8d4 *)weapon)->field_7c) != -1)
            return 1;
    }
    return 1;
}

// 0x42fe60's for one that isn't full
__forceinline void Class_0072c744::fill(Class_0072d8d4 *weapon)
{
    int id = ammunition(((Class_0072d8d4 *)weapon)->field_7c);
    if (id == -1)
        return;
    int count = weapon->field_10[0x88 / 4] - weapon->field_80;
    Type_00550230 *values = entry_values(id);
    int cost = values[0x10 / 4].word * count;
    if (values[0x10 / 4].word > 0 && FUN_00477690()->field_48 < cost) {
        unsigned money = FUN_00477690()->field_48;
        count = money / values[0x10 / 4].word;
        cost = values[0x10 / 4].word * count;
        if (!count) {
            Class_0072b6fc::FUN_00414ea0(weapon);
            return;
        }
    }
    if (count > 0) {
        FUN_00477690()->FUN_004c9110(cost, 12);
        weapon->FUN_0044ccf0(id, count);
    }
}

// A weapon filled up, or as far as the player's money goes; where it buys
// none the base's 0x414ea0 is told
void Class_0072c744::FUN_0042fe60(Class_0072d8d4 *weapon)
{
    if (field_fc != 8) {
        Class_0072b6fc::FUN_00414ea0(weapon);
        return;
    }
    fill(weapon);
}

// What a weapon lacks of its ammunition, paid for and put in it: all of it, or
// as much as the money buys
__forceinline void Class_0072c744::refill(Class_0072d8d4 *weapon)
{
    if (!lacks(weapon))
        return;
    int id = ammunition(weapon->field_7c);
    if (id == -1)
        return;
    int count = weapon->field_10[0x88 / 4] - weapon->field_80;
    Type_00550230 *values = entry_values(id);
    int cost = values[0x10 / 4].word * count;
    if (FUN_00477690()->field_48 >= cost) {
        FUN_00477690()->FUN_004c9110(cost, 12);
        weapon->FUN_0044ccf0(id, count);
    } else if (values[0x10 / 4].word > 0) {
        unsigned money = FUN_00477690()->field_48;
        count = money / values[0x10 / 4].word;
        if (count > 0) {
            cost = values[0x10 / 4].word * count;
            if (FUN_00477690()->field_48 >= cost) {
                FUN_00477690()->FUN_004c9110(cost, 12);
                weapon->FUN_0044ccf0(id, count);
            }
        }
    }
}

// The same for each it has
void Class_0072c744::FUN_0042fbc0()
{
    if (field_fc == 8) {
        for (int i = 0; i < 4; i++) {
            Class_00730aec *weapon = FUN_005463a0(i);
            if (!weapon)
                continue;
            if (lacks(weapon))
                fill((Class_0072d8d4 *)weapon);
            weapon = weapon->FUN_005463a0(0);
            if (weapon && lacks(weapon))
                fill((Class_0072d8d4 *)weapon);
        }
    } else if (FUN_00414fe0())
        FUN_00477690()->FUN_004ce360(this, 1);
}

// And a unit's, by a building that supplies it (0x4a7ef0)
void Class_0072c744::FUN_00433760(Class_0072b6fc *unit)
{
    if ((unit->FUN_00404110() & 0x8c00101) == 0x8c00101) {
        Class_00735bc4 *flyer = (Class_00735bc4 *)unit;
        int count = flyer->field_10[0xd0 / 4] - flyer->field_198;
        if (count) {
            int id = flyer->field_10[0xcc / 4];
            Type_00550230 *values = entry_values(id);
            int cost = values[0x10 / 4].word * count;
            if (FUN_00477690()->field_48 >= cost) {
                FUN_00477690()->FUN_004c9110(cost, 12);
                flyer->FUN_00533de0(id, count);
            } else if (values[0x10 / 4].word > 0) {
                unsigned money = FUN_00477690()->field_48;
                count = money / values[0x10 / 4].word;
                if (count > 0) {
                    cost = values[0x10 / 4].word * count;
                    if (FUN_00477690()->field_48 >= cost) {
                        FUN_00477690()->FUN_004c9110(cost, 12);
                        flyer->FUN_00533de0(id, count);
                    }
                }
            }
        }
    }
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = unit->FUN_005463a0(i);
        if (weapon) {
            refill((Class_0072d8d4 *)weapon);
            weapon = weapon->FUN_005463a0(0);
            if (weapon)
                refill((Class_0072d8d4 *)weapon);
        }
    }
}
