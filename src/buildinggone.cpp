// The buildings (Class_0072c744, src/building.h) as they're destroyed or
// taken off the map, their whole tick, which lets them collapse, and what
// flies in the way of one that goes up or down.
#include <windows.h>
#include <string.h>
#include "building.h"
#include "lists.h"
#include "level.h"
#include "player.h"
#include "vehicle.h"
#include "command.h"
#include "weapon.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_0072c740 = 0;

extern "C" int DAT_00757134;            // a random number's seed

// Random's step: 0 to 0x7fff
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 0x343fd + 0x269ec3;
    return (DAT_00757134 >> 16) & 0x7fff;
}

// --- what it holds let go of ---------------------------------------------------

// Slot 14: everything let go of
void Class_0072c744::FUN_004211b0()
{
    int i;
    Class_0072b6fc::FUN_0040c3d0();
    clear(field_10c, DAT_0072c740);
    clear(field_154, DAT_0072c740);
    field_158.FUN_0056cee0(0, -1, 1);
    empty(field_178);
    empty(field_17c);
    clear(field_1d0, DAT_0072c740);
    clear(field_238, DAT_0072c740);
    for (i = 0; i < 2; i++)
        clear(field_124[i], DAT_0072c740);
    clear(field_134, DAT_0072c740);
    clear(field_228, DAT_0072c740);
    clear(field_288, DAT_0072c740);
    clear(field_294, DAT_0072c740);
    for (i = 0; i < 2; i++) {
        clear(field_270[i], DAT_0072c740);
        empty(field_268[i]);
    }
    empty(field_2a4);
    field_2ac.FUN_00438ab0(0, -1, 1);
    field_2c0.FUN_00438ab0(0, -1, 1);
    if (field_2d4.field_4) {
        Type_00438150 *gone = field_2d4.field_4;
        for (int n = field_2d4.field_8; n; n--, gone++)
            gone->FUN_004393f0(0);
        FUN_0071e2bc(field_2d4.field_4);
        field_2d4.field_4 = 0;
    }
    field_2d4.field_c = 0;
    field_2d4.field_8 = 0;
}

// Whether an object's player's part is of the level
static __forceinline int is_of(Class_0073d150 *object, Class_0073a940 *level)
{
    return object && ((Class_0072b6fc *)object)->FUN_00477690()->FUN_004c82b0() == level;
}

// MFC's RemoveAt, the element let go of out of line
static __forceinline void drop_at(Class_0072cd00 &waiting, int index)
{
    int move = waiting.field_8 - (index + 1);
    Type_00437b30 *gone = &waiting.field_4[index];
    for (int n = 1; n; n--, gone++)
        gone->FUN_00431570();
    if (move)
        memcpy(&waiting.field_4[index], &waiting.field_4[index + 1],
               move * sizeof *waiting.field_4);
    waiting.field_8--;
}

// And inline
static __forceinline void remove_at(Class_0072cd00 &waiting, int index)
{
    int move = waiting.field_8 - (index + 1);
    Type_00437b30 *gone = &waiting.field_4[index];
    for (int n = 1; n; n--, gone++) {
        gone->field_10.FUN_00438a50();
        let_go(gone->field_0);
    }
    if (move)
        memcpy(&waiting.field_4[index], &waiting.field_4[index + 1],
               move * sizeof *waiting.field_4);
    waiting.field_8--;
}

// Slot 15: a level going, and what it holds of it
void Class_0072c744::LS_00421490(Class_0073a940 *level)
{
    Class_0072b6fc::FUN_0040c510(level);
    if (is_of(field_1d0, level)) {
        field_150 = 0;
        clear(field_1d0, DAT_0072c740);
    }
    int i = -1;
    while (List<ByDestructor>::next_live(field_2a4, i))
        if (((Class_0072b6fc *)field_2a4->field_4[i])->FUN_00477690()->FUN_004c82b0() == level) {
            ((Type_00455890 *)&field_2a4)->FUN_0056cbf0(i);
            i--;
        }
    int count = field_2ac.field_8;
    for (i = 0; i < count;) {
        if (is_of(field_2ac.field_4[i].field_0, level)) {
            drop_at(field_2ac, i);
            count--;
        } else
            i++;
    }
    count = field_2c0.field_8;
    for (i = 0; i < count;) {
        if (is_of(field_2c0.field_4[i].field_0, level)) {
            remove_at(field_2c0, i);
            count--;
        } else
            i++;
    }
    count = field_2d4.field_8;
    for (i = 0; i < count;) {
        if (is_of(field_2d4.field_4[i].field_0, level) || is_of(field_2d4.field_4[i].field_4, level)) {
            field_2d4.remove_at(i);
            count--;
        } else
            i++;
    }
    int place;
    Class_0073a940 *of;
    if (FUN_005463a0_s33(0) && (FUN_005463a0_s33(0)->FUN_00404110() & 0xc00101) == 0xc00101) {
        of = FUN_005463a0_s33(0)->FUN_00477690()->FUN_004c82b0();
        place = 0;
    } else if (FUN_005463a0_s33(1)
               && (FUN_005463a0_s33(1)->FUN_00404110() & 0xc00101) == 0xc00101) {
        of = FUN_005463a0_s33(1)->FUN_00477690()->FUN_004c82b0();
        place = 1;
    } else
        return;
    if (of == level)
        FUN_005463a0_s35(place);
    else
        FUN_005463a0_s33(place)->FUN_00547ac0_s15(level);
}

// --- destroyed -------------------------------------------------------------------

// The one it goes with forgotten, and it goes too: with the flags of the one
// that's destroyed as if hit, and at once if that isn't enough
__forceinline void Class_0072c744::go_with(int flags)
{
    clear(field_294, DAT_0072c740);
    if (field_4 & 4) {
        if ((BYTE)flags) {
            FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
            if (!(field_4 & 2))
                return;
        }
        FUN_004778d0(0, 0);
    }
}

// The same of a building and of the one it goes with
__forceinline void Class_0072c744::both_go(Class_0072c744 *next)
{
    Held<Class_0072c744> last(next->field_294);
    next->go_with(field_120);
    if (last.field_0)
        last.field_0->go_with(field_120);
}

// Slot 61: taken off the map
void Class_0072c744::FUN_00421a60()
{
    int i;
    if (field_fc == 0x24)
        field_114 = 0;
    FUN_00421990();
    int kind = values()->field_7c;
    if ((kind == 1 && values()->field_dc != -1) || kind == 2 || kind == 0xe
        || (kind == 0xf && !(field_120 & 0x10)))
        FUN_00422170();
    int count = field_158.field_8;
    for (i = 0; i < count; i++) {
        Class_0072c744 *&slot = ((Class_0072c744 *)field_158.field_4[i])->field_154;
        Class_0072c744 *old = slot;
        slot = 0;
        if (old)
            old->give_up();
    }
    if (field_1d0)
        field_1d0->FUN_004778d0(0, 0);
    if ((field_fc == 0x19 || field_fc == 0x10) && field_294 && field_298)
        field_294->field_150 = 0;
    if ((values()->field_7c == 0x19 || field_fc == 0x1a) && field_294 && !(field_120 & 0x10)
        && !(field_294->field_120 & 0x10)) {
        field_294->go_with(field_120);
        Held<Class_0072c744> other(field_294);
        clear(field_294, DAT_0072c740);
        if (field_fc == 0x1a) {
            if (field_238) {
                Held<Class_0072c744> next((Class_0072c744 *)field_238);
                both_go(next.field_0);
            } else if (other.field_0->field_238) {
                Held<Class_0072c744> next((Class_0072c744 *)other.field_0->field_238);
                both_go(next.field_0);
            }
        }
    }
    if (field_fc == 0x10) {
        Class_0072bcd4 **buildings = FUN_00477690()->FUN_004cb610();
        i = -1;
        while (List<ByDestructor>::next_live(*buildings, i)) {
            Class_0072c744 *building = (Class_0072c744 *)(*buildings)->field_4[i];
            if (building != this && building->field_fc == 0x10 && building->field_294 == this)
                building->FUN_00430ba0(0);
        }
    }
    if (field_fc == 0x1a) {
        if (field_238) {
            if ((field_238->FUN_00404110() & 0x10101) == 0x10101 && !(field_238->field_4 & 4)
                && (field_fc != 0x1a || field_25c != -1))
                FUN_00477690()->FUN_004cc8e0(field_23c.field_0, field_23c.field_2, field_24.layer(),
                                             field_244, field_238->field_c,
                                             ((Class_0072c744 *)field_238)->field_154);
            if (field_238->field_4 & 4)
                field_238->FUN_004778d0(0, 0);
        }
    } else if (field_fc == 0x23) {
        FUN_00477690()->FUN_004cc8e0(field_24.tile_x(), field_24.tile_y(), field_24.layer(),
                                     field_2a, field_c, field_154);
    }
    kind = values()->field_7c;
    if (kind != 0x1b && (kind != 0x19 || (field_24.field_4 & 0xe000) != 0x2000)) {
        if (kind == 0x16 || kind == 0x17 || kind == 0x14 || kind == 0x15)
            FUN_00477690()->field_134.field_40[2]++;
        else
            FUN_00477690()->field_134.field_40[0]++;
    }
    Class_0072b6fc::FUN_0040d6e0();
}

// --- its tick --------------------------------------------------------------------

// The height of the ground at a position
static __forceinline int ground_height(const Type_004127b0 &position)
{
    return (position.field_4 & 0xe000)
           + (position.layer() ? 0x800 : DAT_0099c8b8[position.tile_y()][position.tile_x()]);
}

// Whether it's in the middle of its tile
static __forceinline int is_centred(const Type_004127b0 &position)
{
    return !(position.field_0 & 0x7f) && !(position.field_2 & 0x7f);
}
static __forceinline void centre(Type_004127b0 &position)
{
    position.field_0 = (position.field_0 & 0xff00) + 0x80;
    position.field_2 = (position.field_2 & 0xff00) + 0x80;
}

// Slot 40: its tick. While it's falling, that; else what its kind does
int Class_0072c744::FUN_00424f10(int a)
{
    if (!field_120 || !(field_120 & 0xef)) {
        if (field_110 && field_114) {
            if (!FUN_0040e800(a))
                return 0;
        } else {
            if (!FUN_0040eaf0(a))
                return 0;
            if (field_38)
                FUN_00477de0(0);
        }
        if (field_118) {
            if (!field_110)
                return 1;
            if (field_11c <= 0) {
                if (FUN_0041fbb0(1))
                    field_118 = 0;
                else if (field_fc == 3)
                    field_11c = 0x1e;
                else {
                    FUN_00410840();
                    field_11c = 0x50;
                }
            } else
                field_11c--;
        }
        if (field_110 && field_114)
            (this->*field_f4)();
        return 1;
    }
    FUN_0040eaf0(a);
    if (!field_110 || !field_114)
        FUN_00477de0(0);
    if (field_122) {
        if (field_120 & 4) {
            if (field_122 == field_25c && !(field_120 & 0x13))
                FUN_00477b80((WORD)field_264, ((short *)&field_264)[1]);
            int ticks = field_25c;
            if (field_122 <= ticks) {
                WORD ground = ground_height(field_24);
                if (ticks > 0 && ground < field_104.field_4) {
                    int height = field_24.field_4 - (field_104.field_4 - ground) / ticks;
                    field_24.field_4 = height < 1 ? 0 : height;
                    if (is_centred(field_24)) {
                        field_24.field_0 += next_random() % 32 - 0x10;
                        field_24.field_2 += next_random() % 32 - 0x10;
                    } else
                        centre(field_24);
                }
            }
        }
        field_122--;
        FUN_004157b0();
        return 1;
    }
    ++field_8;
    if (field_120 & 4) {
        if (!is_centred(field_24))
            centre(field_24);
        FUN_00476a20(0);
        int x = field_24.tile_x();
        int y = field_24.tile_y();
        int layer = field_24.layer();
        Class_00733c70 *&cell = DAT_009cc8b8[(field_24.field_2 >> 10) * GRID_WIDTH
                                             + (field_24.field_0 >> 10)];
        Held<Class_0072b6fc> found(0, 0);
        int i = -1;
        while (List<Inline>::next_live(cell, i)) {
            hold(found.field_0, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            if ((found.field_0->FUN_00404110() & 0x201) != 0x201)
                continue;
            Type_004127b0 place = found.field_0->field_24;
            if (x != place.tile_x() || y != place.tile_y() || layer != place.layer()
                || found.field_0->field_c != field_10[0x34 / 4])
                continue;
            if ((found.field_0->FUN_00404110() & 0x20201) != 0x20201)
                found.field_0->FUN_00547380(4, -1, -1, -1, -1);
            break;
        }
    } else if (field_120 & 8) {
        LS_00434e80();
    } else if (!(field_120 & 0x10)) {
        if (field_120 & 1)
            FUN_0054a1c0(&field_24, 0, 0x7fff, 3);
        else
            FUN_0054a1c0(&field_24, 0, (WORD)GetHP() + 10, 3);
        Class_00733b90 *part = FUN_00477690();
        if ((FUN_00404110() & 0xc00101) == 0xc00101)
            part->field_134.field_ac[FUN_00477690()->field_1c]++;
        else if ((FUN_00404110() & 0x10101) == 0x10101) {
            int kind = values()->field_7c;
            if (kind != 0x1b && (field_fc != 0x19 || (field_24.field_4 & 0xe000) != 0x2000) && kind != 0x16
                && kind != 0x17 && kind != 0x14 && kind != 0x15)
                part->field_134.field_6c[FUN_00477690()->field_1c]++;
        }
        if (field_4 & 2)
            FUN_00476a20(0);
    }
    give_up();
    return 0;
}
