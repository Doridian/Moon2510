// The buildings (Class_0072c744, src/building.h): what they do as a vehicle
// comes in and leaves, as they're destroyed or hung from a transport, and
// which of their units is free.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "params.h"
#include "effects.h"
#include "weapon.h"
#include "interface.h"

extern "C" WORD DAT_0099c8b8[256][256];     // the ground's height, by tile

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);

class Class_00731158 { public: static const Vftable vftable; };

// The null object the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_0072c740 = 0;

struct Edges : public RECT {
    __forceinline Edges(int left_, int top_, int right_, int bottom_)
    {
        left = left_;
        top = top_;
        right = right_;
        bottom = bottom_;
    }
};

// The way (0 to 7) that a step goes, whatever its length
static __forceinline int one(int a)
{
    return a < -1 ? -1 : a > 1 ? 1 : a;
}

static __forceinline int step_to(int x, int y)
{
    for (int way = 0;; way++)
        if (one(x) == DAT_0073a8b8[way].field_0 && one(y) == DAT_0073a8b8[way].field_1)
            return way;
}

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

static __forceinline int distance(int x, int y)
{
    return x > y ? y / 2 + x : x / 2 + y;
}

// --- a vehicle let in, or a tick of it ----------------------------------------

// A vehicle that asks to come in: 1 it can, 0 it can't, -1 not yet (the door
// opens). One without the building it goes with (+0x294) forgets that one.
int Class_0072c744::LS_00430bf0(Class_0073619c *vehicle)
{
    if (field_fc != 0x1e && (!field_294 || !(field_294->field_4 & 2))) {
        clear(field_294, DAT_0072c740);
        return 0;
    }
    if (!field_114 || (field_294 && !field_294->field_114))
        return 0;
    if (field_1d0 && field_1d0 != vehicle)
        return 0;
    if (!field_298 && field_294 && field_294->field_150)
        return 0;
    if (field_fc == 0x1e && field_150 == 1)
        return -1;
    if (field_14->frames(1) > 1 && field_150 != 5) {
        if (field_fc != 0x1e) {
            field_298 = 1;
            field_294->field_150 = 0x1c;
        }
        field_150 = 5;
        field_1a0 = field_14->frames(1);
        set_frame(1, 0);
        return -1;
    }
    if (field_14->frames(1) <= 1) {
        if (field_fc != 0x1e) {
            field_298 = 1;
            field_294->field_150 = 0x1c;
        }
    } else if (field_34[1] < field_14->frames(1) - 1) {
        return -1;
    }
    hold(field_1d0, (Class_0072b6fc *)vehicle);
    field_150 = 0x1a;
    if (field_fc != 0x1e) {
        Class_0072dd94 *command = (Class_0072dd94 *)vehicle->field_fc.field_0;
        if (command && command->field_c == 0x1d && command->field_24 == this
            && (!(vehicle->field_d8 & 4) || vehicle->field_f0 == vehicle->field_dc.field_8 - 1))
            field_1d4 = 1;
        else
            field_1d4 = 0;
    }
    return 1;
}

// The step (0 to 7) that takes a vehicle on from its tile, or what it's to do
// there: 0x80000001 wait, 0x80000002 it's in, 0x80000003 wait for the door;
// -1 none
int Class_0072c744::FUN_00437920(Class_0072b6fc *vehicle, int a, int b)
{
    Type_004127b0 point(0, 0, 0);
    int direction;
    int x = vehicle->field_24.tile_x();
    int y = vehicle->field_24.tile_y();
    FUN_005e4480_s331(&point, &direction);
    int to_x = point.tile_x();
    int to_y = point.tile_y();
    if (field_1d0 != vehicle) {
        int let_in = FUN_005463a0_s335((int)vehicle);
        if (!let_in)
            return -1;
        if (let_in == -1)
            return 0x80000003;
    }
    if (field_1d0 != vehicle)
        return -1;
    switch (field_150) {
    case 5:
        break;
    case 7:
        if (x == to_x && y == to_y) {
            if (vehicle->IsMoving())
                return 0x80000001;
            FUN_00547ac0_s332((int)vehicle);
            return 0x80000002;
        }
        return step_to(to_x - x, to_y - y);
    case 0x1a:
        FUN_00410c40(&point, &direction);
        to_x = point.tile_x();
        to_y = point.tile_y();
        if (x == to_x && y == to_y) {
            if (vehicle->IsMoving())
                return 0x80000001;
            FUN_00547ac0_s333((int)vehicle);
            break;
        }
        return step_to(to_x - x, to_y - y);
    }
    return -1;
}

// --- its units ----------------------------------------------------------------

void Class_0072c744::LS_004318a0(Class_0072b6fc *object)
{
    int i = -1;
    while (List<Inline>::next_live(field_2a4, i)) {
        if (field_2a4->field_4[i] == object) {
            List<Inline>::remove(field_2a4, i);
            return;
        }
    }
}

// The nearest of its units that isn't at work (their slot 265)
Class_0072b6fc *Class_0072c744::LS_00433130()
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

// How many it has, and how many of them aren't at work
void Class_0072c744::LS_004333b0(int *all, int *idle)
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

// --- destroyed ----------------------------------------------------------------

// Its recycle percent: its own (+0xc8), or the one its player has for its type
int Class_0072c744::LS_00434e50()
{
    int own = Class_0072b6fc::LS_00415d20();
    if (own != 0xff)
        return own;
    return FUN_00477690()->LS_004d1040(field_fc);
}

// Taken down with those it carries and the one it goes with
void Class_0072c744::LS_00434e80()
{
    if ((field_120 & 0x10) && values()->field_7c == 0x19)
        return;
    field_120 = field_120 & ~8 | 0x10;
    {
        Room<Class_0072bcd4> carried;
        carried->field_4 = 0;
        carried->field_10 = 0;
        carried->field_c = 0;
        carried->field_8 = 0;
        set_vftable(carried.words, &Class_0072bcd4::vftable);
        carried->FUN_0056cee0(field_158.field_8, -1, 1);
        Class_0073d150 **from = field_158.field_4;
        Class_0073d150 **to = carried->field_4;
        for (int n = field_158.field_8; n; n--, to++, from++)
            hold(*to, *from);
        for (int i = 0; i < carried->field_8; i++)
            ((Class_0072c744 *)carried->field_4[i])->LS_00434e80();
        if ((values()->field_7c == 0x19 || field_fc == 0x1a) && field_294)
            field_294->LS_00434e80();
        if (FUN_00477690()->field_8->field_2c == 3 && values()->field_c8 != -1
            && values()->field_ac == -1) {
            if (!(((BYTE *)&field_24.field_4)[1] & 0xe0)) {
                FUN_0041d460();
                FUN_00477690()->LS_004ce970(this);
                FUN_004157b0();
            } else if (!field_294) {
                FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
            }
        } else if (values()->field_ac != -1) {
            if (field_1d0)
                field_1d0->FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
            FUN_0041d460();
            Class_0072c744 *ruin =
                (Class_0072c744 *)FUN_00475550(values()->field_ac, FUN_00477690(), 1);
            ruin->FUN_0054b6f0(FUN_00477df0());
            ruin->field_60 = field_60;
            ruin->LS_0042b930(this);
            ruin->FUN_0049bd80(field_24.tile_x(), field_24.tile_y(), field_24.layer(), field_2a, 1);
            ruin->field_260 = field_24.field_4;
            FUN_004157b0();
            ruin->give_up();
        } else {
            FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
        }
        set_vftable(carried.words, &Class_0072bce4::vftable);
        if (carried->field_4) {
            destruct_held(carried->field_4, carried->field_8, (Inline *)0);
            FUN_0071e2bc(carried->field_4);
        }
    }
}

// --- hung from a transport ----------------------------------------------------

// Left on the ground as a wall is, at half of 100 hit points, by a transport
// that takes it (0x558320)
void Class_0072c744::LS_00435120()
{
    Edges edges(0, 0, 0, 0);
    field_110 = 1;
    field_fc = 0x24;
    FUN_004180b0();
    FUN_004157b0();
    if (field_1d0)
        field_1d0->FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
    if (field_294 && values()->field_7c == 0x19)
        field_294->FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
    int x = field_24.tile_x();
    int y = field_24.tile_y();
    FUN_00547380(0, -1, -1, -1, -1);
    FUN_0041a410(1, x, y, field_2a);
    {
        unsigned cells = FUN_00546c20(field_2a);
        unsigned left = cells >> 30;
        unsigned up = cells >> 28 & 3;
        cells &= 0xffff;
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & cells)
                    DAT_007e80a0[down - up + y][along - left + x] |= 0x8000;
                cell >>= 1;
            }
    }
    if (FUN_005463b0_s49() > 0)
        field_3c = GetHP() * 50 / FUN_005463b0_s49();
    else
        field_3c = GetHP();
    field_3e = 50;
    field_4 &= ~0x10;
    FUN_0041a7d0(x, y, 0, field_2a);
    field_260 = field_24.field_4;
    unsigned cells = FUN_00546c20(field_2a);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    FUN_0054a2d0(cells & 0xffff, &rows);
    FUN_0054a320(rows, x - left - 1, y - up - 1, &edges);
    edges.left -= 2;
    edges.top -= 2;
    edges.right += 3;
    edges.bottom += 3;
    FUN_00477690()->FUN_004c82b0()->FUN_00561180(&edges, 0);
}

// Let go to fall to the ground under it (its state 0x23)
void Class_0072c744::LS_00435370()
{
    int height = DAT_0099c8b8[field_24.tile_y()][field_24.tile_x()];
    field_150 = 0x23;
    field_260 = height;
    field_1a0 = 0;
    field_114 = 1;
}

void Class_0072c744::LS_004353b0()
{
    FUN_004a7da0_s61();
    FUN_00476a20(0);
}

// --- its weapons of the kind 10 -----------------------------------------------

static __forceinline int looks_itself(Class_00730aec *object)
{
    return (object->FUN_00404110() & 0x102) == 0x102
        && ((Class_0072d8d4 *)object)->FUN_00455670() == 10;
}

// Told to look for targets themselves or not; with 0xff, the other than the
// first of them does
void Class_0072c744::LS_004353d0(BYTE how)
{
    if (how == 0xff)
        how = LS_00435480() == 0;
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (!weapon)
            continue;
        if (looks_itself(weapon))
            ((Class_0072d8d4 *)weapon)->FUN_00452990(how);
        weapon = weapon->FUN_005463a0(0);
        if (weapon && looks_itself(weapon))
            ((Class_0072d8d4 *)weapon)->FUN_00452990(how);
    }
}

// Whether the first of them does
BYTE Class_0072c744::LS_00435480()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (!weapon)
            continue;
        if (looks_itself(weapon))
            return ((Class_0072d8d4 *)weapon)->field_70;
        weapon = weapon->FUN_005463a0(0);
        if (weapon && looks_itself(weapon))
            return ((Class_0072d8d4 *)weapon)->field_70;
    }
    return 0;
}

// Whether a command is one it can be given
int Class_0072c744::LS_00439b50(int command)
{
    Room<Class_00731024> commands;
    commands->field_4 = 0;
    commands->field_10 = 0;
    commands->field_c = 0;
    commands->field_8 = 0;
    commands->field_14 = (Class_00731024::Order)FUN_00495e00;
    set_vftable(commands.words, &Class_00731024::vftable);
    FUN_00547ac0_s361(commands.operator->());
    int found = commands->FUN_00477e00(command) != -1;
    set_vftable(commands.words, &Class_00731158::vftable);
    if (commands->field_4) {
        Type_0047ae00 *element = commands->field_4;
        for (int n = commands->field_8; n; n--, element++) {
            element->field_24.FUN_0051a310();
            element->field_1c.FUN_0051a310();
            element->field_14.FUN_0051a310();
        }
        FUN_0071e2bc(commands->field_4);
    }
    return found;
}
