// The buildings (Class_0072c744, src/building.h): the small functions the
// rest of the game asks them through, their mines' loads and money, their
// production's queue, switching them on and off, the sources they find, and
// adding and removing themselves in their player's part; and the arrays
// they use.
#include <windows.h>
#include "building.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
extern "C" Class_0073d150 *const DAT_0072c740;

// The world's tick
extern "C" unsigned DAT_00767a50;
// Ticks a second (20)
extern "C" int DAT_00740f20;
// The resources in a load, and what a load is worth
extern "C" int DAT_0074119c;
extern "C" int DAT_007411a0;
// By tile, the resources in it, and the surface's height
extern "C" BYTE DAT_009bc8b8[256][256];
extern "C" WORD DAT_0099c8b8[256][256];
// Players' bits: 0x46fbc0 calls 0x46fa20 for the cells they had
extern "C" WORD DAT_0078b094;

// A slot let go of and set to the null object, as the game has it inline
template <class T>
static __forceinline void let_go(T *&slot, Class_0073d150 *none)
{
    if (slot)
        slot->give_up();
    slot = (T *)none;
}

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
    return field_fc == 0x23;
}

void Class_0072c744::FUN_0041d0c0(int a, Type_004127b0 *point)
{
    if (field_fc == 0x23) {
        point->copy(field_28);
        return;
    }
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(a + 0x18, field_2e, &offset);
    point->copy(field_28);
    point->add(offset);
}

void Class_0072c744::FUN_0041d150(Type_004127b0 *point)
{
    if (field_fc == 0x23) {
        point->field_0 = field_28.field_0;
        point->field_2 = field_28.field_2;
        point->field_4 = field_14->field_17c[0] + field_28.field_4;
        return;
    }
    point->copy(field_104);
}

int Class_0072c744::FUN_0041d1b0()
{
    if (field_fc == 0x23)
        return (WORD)field_14->field_17c[0] + field_28.field_4;
    return (WORD)field_14->field_17c[0] + field_104.field_4;
}

void Class_0072c744::FUN_0041d2f0(int a, Type_004127b0 *point)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(a + 0x1c, field_2e, &offset);
    point->copy(field_28);
    point->add(offset);
}

void Class_0072c744::FUN_0042d630(Type_004127b0 *point, int slot)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(slot + 4, field_2e, &offset);
    point->copy(field_28);
    point->add(offset);
}

void Class_0072c744::FUN_00423b40(Type_004127b0 *point, int *direction)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(0x30, field_2e, &offset);
    point->copy(field_28);
    point->add(offset);
    *direction = field_14->field_1e0[0x30].field_6;
    *direction += field_2e;
}

void Class_0072c744::FUN_00423d90(Type_004127b0 *point, int *direction)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(0x14, field_2e, &offset);
    point->copy(field_28);
    point->add(offset);
    *direction = field_14->field_1e0[0x14].field_6;
    *direction += field_2e;
}

void Class_0072c744::FUN_0042e7a0(Type_004127b0 *point, int *direction, int slot)
{
    Type_004127b0 offset(0, 0, 0);
    field_14->FUN_005f0100(slot + 0x14, field_2e, &offset);
    point->copy(field_28);
    point->add(offset);
    *direction = field_14->field_1e0[slot + 0x14].field_6;
    *direction += field_2e;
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
    exit_at(&field_28, field_2e, point, direction);
}

int Class_0072c744::FUN_0041a3f0()
{
    if (field_fc == 0x23)
        return 8;
    return values()->field_8;
}

void Class_0072c744::FUN_004346e0(Type_004127b0 *position)
{
    position->copy(field_1d4);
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
    field_cb <<= 4;
    if (field_132 && !now) {
        field_132--;
        return;
    }
    field_132 = 30;
    if ((field_c4 & DAT_0078b094) && !(field_60 & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_c4 = field_60;
    WORD *players = &field_60;
    *players = FUN_00477690()->field_24;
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
    } else if (field_fc != 0x1a && field_fc != 0x23 && field_fc != 0x22 && field_fc != 0x1b
               && (field_fc != 0x19 || (field_28.field_4 & ~0x1fff) != 0x2000)) {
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
    if (field_fc == 0x14 || field_fc == 0x15 || field_fc == 0x16 || field_fc == 0x17) {
        Class_0072c744 *carrier = field_154;
        FUN_00477690()->FUN_004cc020(carrier, this);
    } else if (field_fc != 0x1a && field_fc != 0x23 && field_fc != 0x22 && field_fc != 0x1b
               && (field_fc != 0x19 || (field_28.field_4 & ~0x1fff) != 0x2000)) {
        if (field_f8 != -1) {
            FUN_00477690()->FUN_004ce070(this, field_f8);
            field_f8 = -1;
        }
        FUN_00477690()->FUN_004cbca0(this);
    } else if (field_fc == 0x1b) {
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
    field_150 = 0x22;
    field_25c = a;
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
            let_go(field_134, DAT_0072c740);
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
    return FUN_0041efa0(index, &field_28);
}

int Class_0072c744::FUN_004203c0()
{
    if (field_a2 == 0x400 && !(field_4 & 0x40))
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
    if (FUN_0041fbb0()) {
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
    if (field_fc == 0x23)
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
    int x0 = field_28.tile_x();
    int y0 = field_28.tile_y();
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
    return FUN_00423530(field_28.tile_x(), field_28.tile_y());
}

int Class_0072c744::FUN_00423620()
{
    int resources = FUN_00423530(field_28.tile_x(), field_28.tile_y());
    int loads;
    if (resources % DAT_0074119c)
        loads = resources / DAT_0074119c + 1;
    else
        loads = resources / DAT_0074119c;
    return DAT_007411a0 * loads;
}

int Class_0072c744::FUN_004236e0()
{
    if (field_1f4) {
        if (DAT_00767a50 <= field_1f8 + 400)
            return 0;
        field_1f4 = 0;
    }
    return field_150 == 0 && FUN_005463a0_s33(0);
}

void Class_0072c744::FUN_004237b0(Class_00730aec *object)
{
    object->field_2e = field_14->field_1e0[8].field_6;
    FUN_00630160_s34(object, 0);
    FUN_00423850(1);
}

int Class_0072c744::FUN_004237e0()
{
    if (field_1f4) {
        if (DAT_00767a50 > field_1f8 + 400)
            field_1f4 = 0;
        else
            return 0;
    }
    return field_150 == 0;
}

void Class_0072c744::FUN_00423820()
{
    field_1f4 = 1;
    field_1f8 = DAT_00767a50;
}

void Class_0072c744::FUN_00423840()
{
    field_1f4 = 0;
}

int Class_0072c744::FUN_004239b0(int a)
{
    return !field_210;
}

void Class_0072c744::FUN_004239c0(BYTE a)
{
    field_210 = a;
    if (values()->field_f4 & 0x20)
        field_150 = 4;
}

void Class_0072c744::FUN_004239f0(int a)
{
    field_210 = 0;
}

int Class_0072c744::FUN_00423a00(int a)
{
    if (!field_114)
        return 0;
    if ((field_fc == 0xb || field_fc == 0x1f) && !FUN_00477690()->field_124)
        return 0;
    if (!(values()->field_f4 & 0x20))
        return 1;
    if (a == 1)
        return field_3c[1] >= (int)(field_14->frames(1) - 1);
    return field_3c[1] <= 0;
}

int Class_0072c744::FUN_00423aa0()
{
    return field_114;
}

int Class_0072c744::FUN_00423ab0()
{
    if (values()->field_144 == 2)
        return field_3c[1] == field_14->frames(1) - 1;
    return field_114;
}

void Class_0072c744::FUN_00423af0()
{
    if (field_218 + field_214 >= values()->field_108 && FUN_00477690()->field_124)
        FUN_00477690()->FUN_004ce220(this);
}

void Class_0072c744::FUN_00423730()
{
    if (DAT_009bc8b8[field_1fc.field_2][field_1fc.field_0] <= 0 && !FUN_00423470(&field_1fc)) {
        field_150 = 2;
        FUN_004107d0(0x16, &field_28, 0);
        FUN_0041d460();
        FUN_004157b0();
        return;
    }
    field_150 = 1;
    field_1a0 = values()->field_f8;
}

void Class_0072c744::FUN_00423d00(int enabled)
{
    if (field_fc != 0xb && field_fc != 0x1f)
        return;
    if (!enabled) {
        if (field_fc == 0x1f)
            field_150 = 2;
        if (field_110) {
            FUN_0041d460();
            FUN_004157b0();
        }
    } else {
        if (field_fc == 0x1f && field_150 == 2 && FUN_00423470(&field_1fc))
            field_150 = 1;
        if (!field_110) {
            FUN_0041d550();
            FUN_004157b0();
        }
    }
}

int Class_0072c744::FUN_00423ed0()
{
    if (field_214 >= values()->field_108) {
        field_214 -= values()->field_108;
        field_288 = 0;
        return values()->field_108;
    }
    int amount = field_214;
    field_214 = 0;
    field_288 = 0;
    return amount;
}

void Class_0072c744::FUN_00423f10(int amount)
{
    int all = field_214 += amount;
    Class_00733b90 *part = FUN_00477690();
    part->field_134 += all;
    FUN_00423f50();
}

int Class_0072c744::FUN_004240e0()
{
    int amount = field_28c - FUN_00477690()->field_8->field_84;
    if (amount < 0)
        amount = 0;
    return amount;
}

// --- its production ---------------------------------------------------------

int Class_0072c744::FUN_0042ea00()
{
    return field_fc == 6 || field_fc == 0x20 || field_fc == 5 || field_fc == 7;
}

Type_0052d3a0 *Class_0072c744::FUN_0042ec60(int id)
{
    Type_0052d3a0 *record = 0;
    if (field_fc == 5 || field_fc == 0x20) {
        record = FUN_00477690()->field_8->field_54->FUN_0052d300(id);
        if (!record) {
            if (field_fc == 6 || field_fc == 0x20)
                record = FUN_00477690()->field_8->field_54->FUN_0052d2b0(id);
        }
    } else if (field_fc == 6)
        record = FUN_00477690()->field_8->field_54->FUN_0052d2b0(id);
    else
        record = FUN_00477690()->field_8->field_54->FUN_0052d350(id);
    return record;
}

int Class_0072c744::FUN_0042ed10()
{
    return field_1c8 == 1;
}

void Class_0072c744::FUN_0042ed20()
{
    if (field_150 == 1 && field_1b8 != -1 && field_1bc && field_1c0 > 0) {
        FUN_00477690()->FUN_004c91c0(field_1c0);
        field_1c0 = 0;
    }
}

Class_0073d150 *Class_0072c744::FUN_0042ed70()
{
    if ((field_150 == 5 || field_150 == 6 || field_150 == 7) && field_1cc
        && (field_1cc->FUN_00404110() & 0xc00101) == 0xc00101)
        return field_1cc;
    return 0;
}

int Class_0072c744::FUN_0042edb0(int id)
{
    if (field_1c4 == -1)
        return 0;
    int count = 0;
    for (int i = field_1a4.field_8 - 1; i >= field_1c4; i--)
        if (field_1a4.field_4[i] == id)
            count++;
    return count;
}

int Class_0072c744::FUN_0042ee00(int id)
{
    int count = 0;
    for (int i = 0; i < field_1a4.field_8; i++)
        if (field_1a4.field_4[i] == id)
            count++;
    return count;
}

int Class_0072c744::FUN_0042ee30()
{
    return field_1b8;
}

int Class_0072c744::FUN_0042ee40()
{
    if (field_1b8 == -1)
        return -1;
    return FUN_0042ec60(field_1b8)->field_10;
}

int Class_0072c744::FUN_0042ee60()
{
    return field_1b8 != -1 ? field_1a0 : -1;
}

int Class_0072c744::FUN_0042ee80()
{
    if (FUN_00477690()->field_8->FUN_0062f630() && field_1bc && !field_1c0
        && field_1ec > FUN_00477690()->field_8->FUN_004734c0())
        return 1;
    return 0;
}

// --- what it shoots ---------------------------------------------------------

int Class_0072c744::FUN_0042f840(int a)
{
    if (a == 0x10)
        return values()->field_b8;
    return values()->field_c0;
}

void Class_0072c744::FUN_0042f5b0(int a)
{
    field_1a0 = 90;
    field_220 = a;
    field_150 = 0x29;
}

// --- the rest ---------------------------------------------------------------

void Class_0072c744::FUN_0042ff80(Class_0072c744 *building)
{
    hold(field_290, building);
}

Class_0072c744 *Class_0072c744::FUN_00430d00()
{
    return field_290;
}

void Class_0072c744::FUN_004303b0(int a)
{
    if (field_14->frames(1) > 1) {
        field_150 = 8;
        set_frame(1, field_14->frames(1) - 1);
    } else {
        field_150 = 0x1c;
    }
}

void Class_0072c744::FUN_00434680()
{
    Class_00730a1c *player = FUN_00477690()->field_8;
    player->FUN_00473090(this);
}

int Class_0072c744::FUN_004346a0()
{
    Class_00730a1c *player = FUN_00477690()->field_8;
    return player->FUN_00473190(this) / DAT_00740f20;
}

void Class_0072c744::FUN_004346c0(int a)
{
    field_2e4 = a;
}

int Class_0072c744::FUN_004346d0()
{
    return field_2e4;
}

__forceinline int Class_0072c744::has_parts()
{
    if (field_fc != 0x1a && field_fc != 0x23) {
        for (int i = 0; i < 4; i++)
            if (values()->field_6c[i] && !(values()->field_6c[i] & 0x40000000))
                return 1;
        if (FUN_00410c90() || field_ac)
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
    return field_150 == 0x25;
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
    return field_2eb;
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
    if (field_2a8.find(object) != -1 || field_2bc.find(object) != -1
        || field_2d0.FUN_00438150(object, 0) != -1)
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

// --- arrays, as the game has them inline ------------------------------------

// Let go of, an element at a time
template <class T>
static __forceinline void destruct(T **elements, int count)
{
    for (; count--; elements++)
        if (*elements)
            (*elements)->give_up();
}

// MFC's RemoveAt with a count of one, its elements let go of inline
template <class A>
static __forceinline void remove_at(A *array, int index)
{
    int move = array->field_8 - (index + 1);
    destruct(&array->field_4[index], 1);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1],
               move * sizeof *array->field_4);
    array->field_8--;
}

// The same, let go of out of line
template <class A>
static __forceinline void remove_at_call(A *array, int index)
{
    int move = array->field_8 - (index + 1);
    Class_0073d150 **gone = (Class_0073d150 **)&array->field_4[index];
    for (int count = 1; count--; gone++)
        FUN_00497010(gone);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1],
               move * sizeof *array->field_4);
    array->field_8--;
}

// Class_0072bcd4's next_live for the building's own arrays, either way
template <class A>
static __forceinline bool next_live(A **slot, int &index)
{
    if (!*slot || index >= (*slot)->field_8)
        return false;
    index++;
    while (index < (*slot)->field_8) {
        if ((*slot)->field_4[index]->field_4 & 1)
            return true;
        remove_at(*slot, index);
    }
    return false;
}

template <class A>
static __forceinline bool next_live_call(A **slot, int &index)
{
    if (!*slot || index >= (*slot)->field_8)
        return false;
    index++;
    while (index < (*slot)->field_8) {
        if ((*slot)->field_4[index]->field_4 & 1)
            return true;
        remove_at_call(*slot, index);
    }
    return false;
}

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
    field_14->FUN_005f0100(slot, field_2e, &offset);
    point->copy(field_28);
    point->add(offset);
    point->field_0 = (point->field_0 & 0xff00) + 0x80;
    point->field_2 = (point->field_2 & 0xff00) + 0x80;
    *direction = (BYTE)(field_14->field_1e0[slot].field_6 + field_2e);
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
        field_14->FUN_005f0100(first + i, field_2e, &offset);
        Type_004127b0 at(field_28.field_0 + offset.field_0, field_28.field_2 + offset.field_2,
                         field_28.field_4 + offset.field_4);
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

// An entry's values, by its id
static __forceinline Type_00550230 *entry_values(int id)
{
    return DAT_00767ac0.field_4.field_4[id >> 16].entry((WORD)id)->field_18;
}

int Class_0072c744::FUN_0042f060()
{
    if (field_fc != 0x14 && field_fc != 0x15)
        return Class_0072b6fc::FUN_004151b0();
    Type_00550230 *shot = entry_values(field_220);
    return FUN_00410b80(5) + values()->field_11c + shot[0x74 / 4].word;
}

int Class_0072c744::FUN_0042eff0()
{
    if (field_fc != 0x14 && field_fc != 0x15)
        return Class_0072b6fc::FUN_00415120();
    unsigned base = entry_values(field_220)[0x84 / 4].word;
    return FUN_00410b80(2) * base / 100 + base;
}

int Class_0072c744::FUN_0042f3b0(int x, int y, int a)
{
    int length = distance(magnitude(x - field_28.tile_x()), magnitude(y - field_28.tile_y()));
    Type_00550230 *shot = entry_values(field_220);
    if (length <= FUN_00410b80(5) + values()->field_11c + (int)shot[0x74 / 4].word) {
        field_228 = 1;
        field_22c.field_0 = (x << 8) + 0x80;
        field_22c.field_2 = (y << 8) + 0x80;
        field_22c.field_4 = DAT_0099c8b8[y][x];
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
        FUN_0041a7d0(field_28.tile_x(), field_28.tile_y(), field_28.layer(), field_2e);
        return;
    }
    int side = sides.sides & 1 ? 2 : sides.sides & 2 ? 3 : !(sides.sides & 4);
    FUN_0042b0e0(1, ((field_2e >> 6) + side) % 4);
}

void Class_0072c744::FUN_0042b080()
{
    Type_0042b000 sides = values()->field_134;
    if (sides.sides == 0xf)
        return;
    int side = sides.sides & 1 ? 0 : sides.sides & 2 ? 1 : sides.sides & 4 ? 2 : 3;
    FUN_0042b0e0(0, ((field_2e >> 6) + side) % 4);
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
            FUN_0041d6a0(0);
            remove_at(&field_158, i);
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
    if (field_fc == 9 || field_fc == 0x1e || field_fc == 0x1f) {
        if (FUN_00423470(&field_1fc)) {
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
        if (field_fc != 0x21) {
            if (FUN_0041fbb0())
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
    if (field_fc == 0x1a) {
        FUN_0041d6a0(0);
        field_110 = 0;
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
    if (field_fc != 0x23 && field_fc != 0x22)
        FUN_0041d6a0(0);
    field_110 = 0;
}

void Class_0072c744::FUN_0041d550()
{
    if (field_fc == 0x1a) {
        if (!(field_4 & 8)) {
            FUN_0041d6a0(1);
            field_110 = 1;
            return;
        }
    } else if (field_fc == 0x16 || field_fc == 0x17) {
        Class_0072c744 *carrier = field_154;
        if (carrier) {
            Class_00733b90 *part = FUN_00477690();
            if (part == carrier->FUN_00477690() && !(field_4 & 8)
                && field_154->field_158.field_8 < field_154->values()->field_e0)
                field_154->FUN_0041ec10(this);
        }
    } else if (field_fc == 0x21) {
        if (!(field_4 & 8)) {
            Type_00417cb0 *own = values();
            if (own->field_7c != 0x1a && own->field_7c != 1 && own->field_7c != 2
                && own->field_7c != 3 && own->field_7c != 4 && own->field_7c != 0x16
                && own->field_7c != 0x17 && !own->field_d4) {
                FUN_0041d6a0(1);
                field_118 = 0;
                field_110 = 1;
                return;
            }
        }
    } else if (!(field_4 & 8) && field_fc != 0x23 && field_fc != 0x22 && FUN_0041fbb0()) {
        field_118 = 0;
        field_110 = 1;
        return;
    }
    field_110 = 1;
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
    if (FUN_00477690()->FUN_004cfa60(number) && number != field_2eb)
        return;
    if (field_2eb != -1) {
        FUN_00477690()->FUN_004cfa80(field_2eb, 0);
        field_2eb = -1;
    }
    if (FUN_00477690()->FUN_004cfa80(number, 1)) {
        field_2eb = number;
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
    while (next_live_call(&field_178, i)) {
        Held<Class_0072c744> building(field_178->field_4[i]);
        if (building.field_0->field_fc == 4 && building.field_0->field_110
            && building.field_0->has_stock())
            return 1;
    }
    return 0;
}

Held<Class_0072c744> Class_0072c744::FUN_0041efa0(int *index, const Type_004127b0 *position)
{
    if (field_70) {
        Class_0072bcd4 **sources = FUN_00477690()->FUN_004c82d0();
        int kind = values()->field_7c;
        int source = kind == 1 || kind == 2 || kind == 3;
        while (next_live_call(sources, *index)) {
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
    int x = magnitude(position->field_0 - field_28.field_0);
    int y = magnitude(position->field_2 - field_28.field_2);
    if ((unsigned)(distance(x, y) >> 8) <= values()->field_ec)
        return 1;
    if (field_174) {
        int i = -1;
        while (next_live_call(&field_178, i)) {
            Held<Class_0072c744> building(field_178->field_4[i]);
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
    int x = magnitude(position->field_0 - field_28.field_0);
    int y = magnitude(position->field_2 - field_28.field_2);
    if ((unsigned)(distance(x, y) >> 8) <= values()->field_e8)
        return 1;
    if (field_174) {
        int i = -1;
        while (next_live_call(&field_178, i)) {
            Held<Class_0072c744> building(field_178->field_4[i]);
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
        while (next_live(&field_178, i))
            field_178->field_4[i]->FUN_00423250(angle, 1);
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
        if (field_150 == 0x21 || field_150 == 0x20) {
            field_150 = 0x1d;
            field_1f0 = angle - field_2e;
        } else if (field_150 != 0x1d && FUN_005463a0(0)) {
            BYTE turn = angle - field_2e;
            if (turn != FUN_005463a0(0)->field_2e && field_68 > 0)
                field_68 >>= 1;
            FUN_005463a0(0)->FUN_0045ea60(turn);
        }
    } else if (field_150 != 0x21 && field_150 != 0x20) {
        field_150 = 0x20;
    }
}

// --- its loads --------------------------------------------------------------

Held<Class_00730aec> Class_0072c744::FUN_00423670()
{
    Held<Class_00730aec> object(FUN_005463a0_s33(0));
    if (object.field_0) {
        FUN_005463a0_s35(0);
        FUN_00423730();
        object.field_0->field_2e = 0;
    }
    return object;
}

Held<Class_00730aec> Class_0072c744::FUN_00423e10(int *amount)
{
    if (field_214 >= values()->field_108) {
        field_214 -= values()->field_108;
        *amount = values()->field_108;
    } else {
        *amount = field_214;
        field_214 = 0;
    }
    field_288 = 0;
    Held<Class_00730aec> object(FUN_005463a0_s33(0));
    if (object.field_0) {
        FUN_005463a0_s35(0);
        object.field_0->field_2e = 0;
    }
    field_150 = 0x18;
    return object;
}

void Class_0072c744::FUN_00423850(int loads)
{
    if (values()->field_f4 & 0x11) {
        field_1a0 = field_14->frames(1);
        set_frame(1, 0);
        field_150 = 3;
    } else if (field_fc == 0xa || field_fc == 0x1e) {
        field_208 += loads;
        if (!field_204) {
            field_204 = 1;
            field_20c = values()->field_104;
            field_1e4 = DAT_007411a0 / (unsigned)values()->field_104;
            field_1e8 = 0;
        }
        field_150 = 0;
    } else {
        if (!field_214)
            FUN_004157b0();
        field_214 += DAT_007411a0 * loads;
        FUN_00477690()->field_134 += DAT_007411a0 * loads;
        field_150 = 0;
        if (field_214 + field_218 >= values()->field_108 && FUN_00477690()->field_124)
            FUN_00477690()->FUN_004ce220(this);
    }
}

__forceinline void Class_0072c744::count_sent(int amount)
{
    Class_00733b90 *part = FUN_00477690();
    part->field_16c += amount;
    part->field_144 += amount;
}

int Class_0072c744::FUN_00423bc0()
{
    int sent = 0;
    if (field_218 > 0) {
        if (field_218 >= values()->field_108) {
            field_218 -= values()->field_108;
            count_sent(values()->field_108);
            sent = values()->field_108;
        } else {
            sent = field_218;
            count_sent(field_218);
            field_218 = 0;
        }
    }
    if (sent < values()->field_108) {
        if (field_214 >= values()->field_108 - sent) {
            field_214 -= values()->field_108 - sent;
            count_sent(values()->field_108 - sent);
            sent = values()->field_108;
        } else {
            sent += field_214;
            count_sent(field_214);
            field_214 = 0;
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
    while (next_live(&field_2a0, i)) {
        ++*all;
        if (!field_2a0->field_4[i]->FUN_0049bd90_s251())
            ++*idle;
    }
}

void Class_0072c744::FUN_00431170(Class_0072b6fc *object)
{
    if (!field_2a0) {
        Class_0072cd60 *made = (Class_0072cd60 *)FUN_006f32e0(sizeof(Class_0072cd60));
        field_2a0 = made ? made->empty() : 0;
    }
    Class_0072cd60 *units = field_2a0;
    int index = units->field_8;
    units->FUN_0056cee0(index + 1, -1, 1);
    hold(units->field_4[index], object);
    field_2a4 = object->field_10[0xc4 / 4];
}

// --- the rest ---------------------------------------------------------------

unsigned __stdcall FUN_0042ff60(unsigned a, int b)
{
    if (!b)
        return a & 0xffff0000;
    return (a & 0xffff0000) + 1;
}

// The middle of a tile
void __stdcall FUN_0041a4c0(int x, int y, int a, Type_004127b0 *point)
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
    case 0x24:
        field_1a0++;
        if (field_1a0 >= 18000) {
            field_1a0 = 18000;
            field_150 = 0x25;
            FUN_004157b0();
        } else if (field_1a0 >= 9000) {
            FUN_004157b0();
        }
        break;
    case 0x26:
        frame = field_3c[2];
        if (frame < field_14->frames(2) - 1) {
            set_frame(2, frame + 1);
        } else {
            set_frame(2, 0);
            FUN_00434770(field_2e8[0], field_2e8[1], field_2e8[2]);
            field_1a0 = 0;
            field_150 = 0x24;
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
        if (field_110 && FUN_0041fbb0())
            field_118 = 0;
    } else if (field_fc == 0x16 || field_fc == 0x17 || field_fc == 0x14 || field_fc == 0x15) {
        if (field_110) {
            Class_0072c744 *carrier = field_154;
            if (carrier) {
                Class_00733b90 *part = FUN_00477690();
                if (part == carrier->FUN_00477690()
                    && field_154->field_158.field_8 < field_154->values()->field_e0)
                    field_154->FUN_0041ec10(this);
            }
        }
        if ((field_fc == 0x14 || field_fc == 0x15) && field_110 && FUN_0041fbb0())
            field_118 = 0;
    } else if (field_fc == 0x1a) {
        if (field_110)
            FUN_0041d6a0(1);
    } else if (field_110 && FUN_0041fbb0()) {
        field_118 = 0;
    }
}

void Class_0072c744::FUN_00430400(int a)
{
    let_go(field_1cc, DAT_0072c740);
    FUN_00430770();
    if (field_fc == 5 || field_fc == 0x20 || field_fc == 6 || field_fc == 7) {
        int count = field_14->field_14 >> 16 & 0xff;
        if (count && count > 1) {
            field_150 = 8;
            set_frame(1, field_14->frames(1) - 1);
            FUN_004778a0(4);
        } else {
            field_150 = 9;
        }
    } else {
        if ((field_150 == 5 || field_150 == 0x19 || field_150 == 8 || field_150 == 0x1c)
            && field_290 && field_294) {
            field_290->field_150 = 0;
            field_294 = 0;
        }
        int count = field_14->field_14 >> 16 & 0xff;
        if (count && count > 1 && field_150 != 8) {
            field_150 = 8;
            set_frame(1, field_14->frames(1) - 1);
        } else {
            field_150 = 0;
        }
    }
}
