// The units with a list of others (Class_00733594, src/unit.h): what's asked
// of all of them at once, their places, and what the script natives ask of
// the list through the base's slots.
#include <windows.h>
#include "unit.h"
#include "player.h"
#include "script.h"
#include "index.h"

// The null object the lists store in a slot they clear: 0, in .rdata
extern "C" Class_0073d150 *const DAT_00733590;

// The ids of the lists' own two scripts
extern "C" const GUID DAT_00748dd8;
extern "C" const GUID DAT_00748e78;

// What 0x4c5400 gives, kept until the next
extern "C" int DAT_0076cee0[7];

// Made and let go of

int Class_00733594::FUN_004c1520(int entry, int a)
{
    if (!FUN_0040c020(entry))
        return 0;
    field_154 = 8;
    field_158 = a;
    FUN_0054c020();
    return 1;
}

void Class_00733594::FUN_004c1560(int entry, int a)
{
    if (entry != (int)field_c) {
        if (FUN_0040c020(entry))
            field_158 = a;
    } else {
        field_158 = a;
    }
}

void Class_00733594::FUN_004c1820(int which)
{
    Class_0073ceec *script;
    if (which)
        script = FUN_006cf5b0(DAT_00748e78);
    else
        script = FUN_006cf5b0(DAT_00748dd8);
    field_f4 = 0;
    if (script) {
        Type_006ce670_0 owner;
        owner.unit = this;
        field_f4 = FUN_006ce670(script, owner);
        FUN_006ce230(field_f4, 3);
        script->FUN_006cef40();
    }
}

void Class_00733594::FUN_004c19a0(GUID *id)
{
    if (field_f4)
        *id = field_f4->field_8.field_0->field_c8;
    else
        *id = DAT_0073ded8;
}

void Class_00733594::FUN_004c1a00()
{
    Type_006ce670 *script = field_f4;
    if (script) {
        script->FUN_006ce200();
        FUN_0071e2bc(script);
        field_f4 = 0;
    }
    FUN_0040c3d0();
}

// What's asked of all of them

int Class_00733594::FUN_004c14c0(int a)
{
    int all = 0;
    for (int i = 0; i < field_11c; ++i) {
        Class_0072b6fc *unit = (Class_0072b6fc *)field_118[i].field_0;
        if (unit->field_4 & 2)
            all |= unit->FUN_0054b6c0(a);
    }
    return all;
}

void Class_00733594::FUN_004c2230(Class_0072dd94 *command, int b)
{
    Class_0072b6fc::FUN_0040e4b0(command, b);
}

void Class_00733594::FUN_004c2820(int a)
{
    for (int i = 0; i < field_11c; ++i)
        ((Class_0072b6fc *)field_118[i].field_0)->FUN_005463a0_s346((Class_0072dd94 *)a);
}

void Class_00733594::FUN_004c2d70(int on, int told)
{
    Class_0072b6fc::FUN_00410640(on, told);
    for (int i = 0; i < field_11c; ++i)
        ((Class_0072b6fc *)field_118[i].field_0)->FUN_00410640(on, 0);
}

// Its units' hit points, the most they can have, how many they are, and
// what slot 351 says of them, -1 if it says so of all

void Class_00733594::FUN_004c2eb0(int *hp, int *max_hp, int *count, int *ammo)
{
    *hp = 0;
    *max_hp = 0;
    *ammo = -1;
    *count = field_11c;
    for (int i = 0; i < field_11c; ++i) {
        *hp += field_118[i].field_0->GetHP();
        *max_hp += field_118[i].field_0->FUN_005463b0_s49();
        int left = ((Class_0072b6fc *)field_118[i].field_0)->FUN_00415120();
        if (left != -1) {
            if (*ammo == -1)
                *ammo = 0;
            *ammo += left;
        }
    }
}

Class_0072b6fc *Class_00733594::FUN_004c2f70()
{
    if (field_11c)
        return (Class_0072b6fc *)field_118[field_128].field_0;
    return 0;
}

// Whether a unit is in its place: +4 and +6 from the first, in its layer

int Class_00733594::FUN_004c37c0(int index)
{
    Type_004c25a0 *element = &field_118[index];
    Class_00730aec *unit = element->field_0;
    Class_00730aec *first = field_118->field_0;
    if ((unit->field_28.field_0 >> 8) - (first->field_28.field_0 >> 8) == element->field_4
        && (unit->field_28.field_2 >> 8) - (first->field_28.field_2 >> 8) == element->field_6
        && !((first->field_28.field_4 ^ unit->field_28.field_4) & ~0x1fff))
        return 1;
    return 0;
}

void Class_00733594::FUN_004c4150(Class_0072b6fc *unit)
{
    FUN_004c25a0(unit, 1, 1, 0);
}

// Its units into another list, those that move aside

int Class_00733594::FUN_004c4170(Class_00733594 *list, int b)
{
    if (!list || list == this)
        return 0;
    int count = field_11c;
    for (int i = 0; i < count;) {
        if (!field_118[i].field_0->IsMoving()) {
            Class_0072b6fc *unit = (Class_0072b6fc *)field_118[i].field_0;
            if (unit)
                ++unit->field_8;
            FUN_004c25a0(unit, 0, 0, 0);
            unit->FUN_0040df00(list, 1);
            --count;
            release(unit);
        } else {
            ++i;
        }
    }
    if (!field_11c)
        FUN_00476a20(0);
    field_4 &= ~2;
    return 1;
}

int Class_00733594::FUN_004c4260()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < field_11c; ++i) {
        sum += field_118[i].field_0->field_28.field_0;
        ++count;
    }
    return sum / count;
}

int Class_00733594::FUN_004c4290()
{
    int sum = 0;
    int count = 0;
    for (int i = 0; i < field_11c; ++i) {
        sum += field_118[i].field_0->field_28.field_2;
        ++count;
    }
    return sum / count;
}

void Class_00733594::FUN_004c48f0(int a)
{
    Class_0072b6fc::FUN_0040e4b0(field_150, a);
    clear(field_150, DAT_00733590);
}

// Whose side an object is on, whether its player sees it

int Class_00733594::FUN_004c49c0(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->is_enemy(object->FUN_00477690());
    return 0;
}

int Class_00733594::FUN_004c4a40(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->is_neutral(object->FUN_00477690());
    return 0;
}

int Class_00733594::FUN_004c4ac0(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->is_friend(object->FUN_00477690());
    return 0;
}

int Class_00733594::FUN_004c4b40(Class_007372b8 *object)
{
    if (object) {
        WORD side = FUN_00477690()->field_8->field_30;
        return object->FUN_0054b6c0(side);
    }
    return 0;
}

// Its level's edges, inside the border: left, top, right and bottom

int Class_00733594::FUN_004c4ba0()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.left;
    return edge + FUN_00477690()->FUN_004c82b0()->field_30 + 1;
}

int Class_00733594::FUN_004c4c00()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.top;
    return edge + FUN_00477690()->FUN_004c82b0()->field_30 + 1;
}

int Class_00733594::FUN_004c4c60()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.right;
    return edge - FUN_00477690()->FUN_004c82b0()->field_30 - 1;
}

int Class_00733594::FUN_004c4cc0()
{
    int edge = FUN_00477690()->FUN_004c82b0()->field_8.bottom;
    return edge - FUN_00477690()->FUN_004c82b0()->field_30 - 1;
}

static inline int apart(int a, int b)
{
    int d = a - b;
    return d < 0 ? -d : d;
}

int Class_00733594::FUN_004c4d30(int x, int y)
{
    Class_00730aec *first = field_118->field_0;
    int down = apart(first->field_28.field_2 >> 8, y);
    int along = apart(first->field_28.field_0 >> 8, x);
    if (along < down)
        return along / 2 + down;
    return down / 2 + along;
}

int Class_00733594::FUN_004c4d90()
{
    for (int i = 0; i < field_11c; ++i)
        if (field_118[i].field_0->FUN_0049bd90_s131())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c4de0()
{
    for (int i = 0; i < field_11c; ++i)
        if (field_118[i].field_0->FUN_0049bd90_s132())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c4e30()
{
    for (int i = 0; i < field_11c; ++i)
        if (field_118[i].field_0->FUN_0049bd90_s133())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c4e80()
{
    for (int i = 0; i < field_11c; ++i)
        if (field_118[i].field_0->FUN_0049bd90_s134())
            return 1;
    return 0;
}

int Class_00733594::FUN_004c6590()
{
    for (int i = 0; i < field_11c; ++i)
        if (field_118[i].field_0->IsMoving())
            return 1;
    return 0;
}

void Class_00733594::FUN_004c5160()
{
    for (int i = 0; i < field_11c; ++i) {
        field_118[i].field_4 = i % 4;
        field_118[i].field_6 = i / 4;
    }
}

// Its speeds, by the kinds of ground; the last three are a unit's own where
// the list has 0

const int *Class_00733594::FUN_004c5400(Class_0072b6fc *unit)
{
    DAT_0076cee0[0] = field_f8[0];
    DAT_0076cee0[1] = field_f8[1];
    DAT_0076cee0[2] = field_f8[2];
    DAT_0076cee0[3] = field_f8[3];
    DAT_0076cee0[4] = field_f8[4];
    if (!field_f8[4])
        DAT_0076cee0[4] = unit->field_10[35];
    DAT_0076cee0[5] = field_f8[5];
    if (!field_f8[5])
        DAT_0076cee0[5] = unit->field_10[36];
    DAT_0076cee0[6] = field_f8[6];
    return DAT_0076cee0;
}

void Class_00733594::FUN_004c54b0(int on)
{
    for (int i = 0; i < field_11c; ++i) {
        Type_004c25a0 *element = &field_118[i];
        if (on) {
            element->field_14 |= 1;
            // The game takes the unit's place from itself, so always 0
            Class_00730aec *unit = element->field_0;
            element->field_4 = (unit->field_28.field_0 - unit->field_28.field_0) >> 8;
            element->field_6 = (unit->field_28.field_2 - unit->field_28.field_2) >> 8;
        } else {
            element->field_14 &= ~1;
        }
    }
}

void Class_00733594::FUN_004c5ae0(int)
{
    FUN_004c3680();
}

void Class_00733594::FUN_004c5af0(Class_0073d150 *unit)
{
    for (int i = 0; i < field_11c; ++i) {
        if (field_118[i].field_0 == unit) {
            field_118[i].field_14 |= 4;
            field_118[i].field_14 &= ~0x10;
        }
    }
}

int Class_00733594::FUN_004c5b40(Class_0072b6fc *unit, Class_0072b6fc *other)
{
    if (unit->FUN_0040def0() != other->FUN_0040def0())
        return 0;
    int found = -1;
    for (int i = 0; i < field_11c; ++i) {
        if (field_118[i].field_0 == other && field_118[i].field_14 & 4)
            return 0;
        if (field_118[i].field_0 == unit)
            found = i;
    }
    if (found >= 0)
        field_118[found].field_14 |= 0x10;
    return 1;
}

int Class_00733594::FUN_004c6730()
{
    return field_118->field_0->field_28.field_0 >> 8;
}

int Class_00733594::FUN_004c6750()
{
    return field_118->field_0->field_28.field_2 >> 8;
}

int Class_00733594::FUN_004c6770()
{
    return field_118->field_0->field_28.field_4 >> 13;
}

// The places turned, by the angle: a quarter, a half, three quarters

void Class_00733594::FUN_004c6b00(int angle)
{
    int i;
    switch (angle) {
    case 0x40:
        for (i = 0; i < field_11c; ++i) {
            short x = field_118[i].field_4;
            field_118[i].field_4 = field_118[i].field_6;
            field_118[i].field_6 = -x;
        }
        break;
    case 0x80:
        for (i = 0; i < field_11c; ++i)
            field_118[i].field_4 = -field_118[i].field_4;
        break;
    case 0xc0:
        for (i = 0; i < field_11c; ++i) {
            short x = field_118[i].field_4;
            field_118[i].field_4 = -field_118[i].field_6;
            field_118[i].field_6 = x;
        }
        break;
    }
}
