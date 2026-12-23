// What the buildings (Class_0072c744, src/building.h) do in a tick, by their
// kind: mines, those that make units, those that let vehicles through under
// ground, those that shoot rockets, and one being put up. The functions are
// in the building's +0xf4, which 0x4180b0 sets.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "params.h"
#include "effects.h"
#include "objects.h"
#include "production.h"
#include "levels.h"
#include "editor.h"
#include "shot.h"
#include "transport.h"
#include "mapfind.h"
#include "state.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_0072c740 = 0;

extern "C" void *__stdcall FUN_0045fcf0(unsigned size);
extern "C" Class_0073d150 *__stdcall FUN_00474d90(const Class_00732cc0 *record,
                                                  Class_00733b90 *part);

// --- by its kind -------------------------------------------------------------

void Class_0072c744::FUN_004180b0()
{
    if (field_fc == 0)
        field_f4 = &Class_0072c744::FUN_00546c50_s0;
    else if (field_fc == 1)
        field_f4 = &Class_0072c744::FUN_00546c50_s0;
    else if (field_fc == 2)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 3)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 4)
        field_f4 = &Class_0072c744::FUN_004255d0;
    else if (field_fc == 5 || field_fc == 0x21)
        field_f4 = &Class_0072c744::FUN_00425da0;
    else if (field_fc == 6)
        field_f4 = &Class_0072c744::FUN_00425da0;
    else if (field_fc == 7)
        field_f4 = &Class_0072c744::FUN_00425da0;
    else if (field_fc == 8)
        field_f4 = &Class_0072c744::FUN_00425db0;
    else if (field_fc == 9 || field_fc == 0x1f || field_fc == 0x20) {
        field_f4 = &Class_0072c744::FUN_004260a0;
        if (field_fc == 0xa || field_fc == 0x1f)
            field_f4 = &Class_0072c744::FUN_004262c0;
        else if (field_fc == 0xb || field_fc == 0x20)
            field_f4 = &Class_0072c744::FUN_004268c0;
    } else if (field_fc == 0xa)
        field_f4 = &Class_0072c744::FUN_00426580;
    else if (field_fc == 0xb)
        field_f4 = &Class_0072c744::FUN_00426750;
    else if (field_fc == 0xc)
        field_f4 = &Class_0072c744::FUN_00546c50_s0;
    else if (field_fc == 0xd)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0xe)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0xf)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x10)
        field_f4 = &Class_0072c744::FUN_004274d0;
    else if (field_fc == 0x11)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x12)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x13)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x14)
        field_f4 = &Class_0072c744::FUN_00426ac0;
    else if (field_fc == 0x15)
        field_f4 = &Class_0072c744::FUN_00426f50;
    else if (field_fc == 0x16)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x17)
        field_f4 = &Class_0072c744::FUN_004272a0;
    else if (field_fc == 0x18)
        field_f4 = &Class_0072c744::FUN_004273f0;
    else if (field_fc == 0x19)
        field_f4 = &Class_0072c744::FUN_004274d0;
    else if (field_fc == 0x1a)
        field_f4 = &Class_0072c744::FUN_00427d80;
    else if (field_fc == 0x1b)
        field_f4 = &Class_0072c744::FUN_004280d0;
    else if (field_fc == 0x1c)
        field_f4 = &Class_0072c744::FUN_00428190;
    else if (field_fc == 0x1d)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x1e)
        field_f4 = &Class_0072c744::LS_00428830;
    else if (field_fc == 0x22)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x23)
        field_f4 = &Class_0072c744::LS_00557310;
    else if (field_fc == 0x24)
        field_f4 = &Class_0072c744::FUN_00428430;
    else
        field_f4 = &Class_0072c744::FUN_00546c50_s0;
}

void Class_0072c744::FUN_00417d00()
{
    field_150 = 0;
    if (field_fc == 0) {
    } else if (field_fc == 1) {
        field_16c = values()->field_e4;
    } else if (field_fc == 2) {
        field_170 = Class_00733b90::FUN_004c95d0(DAT_00767a50 >> 6 & 0xff);
        field_16c = (unsigned)(field_170 * values()->field_e4) / 100;
    } else if (field_fc == 3) {
    } else if (field_fc == 4) {
        field_150 = 0;
        field_190 = values()->field_f0 << 14;
        field_19c = (unsigned)(field_190 * 25) / 100;
        field_198 = 10;
        field_1a0 = 0;
        set_frame(2, (field_14->frames(2) - 1) * 25 / 100);
    } else if (field_fc == 5) {
    } else if (field_fc == 0x21) {
    } else if (field_fc == 6) {
    } else if (field_fc == 7) {
    } else if (field_fc == 8) {
        field_1a0 = 0x28;
    } else if (field_fc == 9 || field_fc == 0x1f || field_fc == 0x20) {
        if (field_fc == 0xa || field_fc == 0x1f) {
            field_208 = 0;
            field_20c = 0;
            field_210 = 0;
            field_214 = 0;
        } else if (field_fc == 0xb || field_fc == 0x20) {
            field_218 = 0;
            field_21c = 0;
            field_214 = 0;
        }
        field_1f4 = 1;
        field_1f8 = 0;
        field_150 = 0;
    } else if (field_fc == 0xa) {
        field_208 = 0;
        field_20c = 0;
        field_210 = 0;
        field_1f4 = 0;
        field_1f8 = 0;
        field_214 = 0;
        field_150 = 0;
    } else if (field_fc == 0xb) {
        field_1f4 = 0;
        field_1f8 = 0;
        field_218 = 0;
        field_21c = 0;
        field_214 = 0;
        field_150 = 0;
    } else if (field_fc == 0xc) {
    } else if (field_fc == 0xd) {
        field_2ef = -1;
    } else if (field_fc == 0xe) {
    } else if (field_fc == 0xf) {
    } else if (field_fc == 0x10) {
        field_298 = 0;
        field_150 = 0;
    } else if (field_fc == 0x11) {
        field_150 = 10;
    } else if (field_fc == 0x12) {
    } else if (field_fc == 0x13) {
    } else if (field_fc == 0x14) {
        field_224 = values()->field_118;
        field_150 = 0xd;
    } else if (field_fc == 0x15) {
        field_224 = values()->field_118;
        field_150 = 0xc;
        field_1a0 = values()->field_128;
    } else if (field_fc == 0x16) {
        field_16c = values()->field_e4;
    } else if (field_fc == 0x17) {
        field_170 = Class_00733b90::FUN_004c95d0(DAT_00767a50 >> 6 & 0xff);
        field_16c = (unsigned)(field_170 * values()->field_e4) / 100;
        field_150 = 0x22;
    } else if (field_fc == 0x18) {
        field_150 = 0x25;
        field_1a0 = 0;
    } else if (field_fc == 0x19) {
        field_298 = 0;
        field_150 = 0;
    } else if (field_fc == 0x1a) {
    } else if (field_fc == 0x1b) {
        field_280 = 0;
        field_150 = 0;
    } else if (field_fc == 0x1c) {
        field_218 = 0;
        field_21c = 0;
        field_28c = 0;
        field_290 = ((int *)DAT_00767ac0.values(values()->field_110))[0x24];
    } else if (field_fc == 0x1d) {
    } else if (field_fc == 0x1e) {
        field_1a0 = 0;
        field_150 = 0;
    }
}

// The weapons its entry names, or what its player's research has made of
// them, put in their places
__forceinline void Class_0072c744::mount(Held<Class_0072b6fc> &weapon, int entry, int place)
{
    if (entry == -1)
        return;
    Class_00735134 *research = FUN_00477690()->field_8->field_58;
    int better = research->FUN_0052c0d0(entry);
    if (better != -1)
        entry = better;
    Class_00730aec *made = FUN_00475550(entry, 0, 0);
    let_go(weapon.field_0);
    weapon.field_0 = (Class_0072b6fc *)made;
    FUN_00667c90(made, place, 0);
    made->FUN_00547ac0(-1);
}

void Class_0072c744::FUN_00417ad0(int a)
{
    Held<Class_0072b6fc> weapon(0, 0);
    Class_0072b6fc::FUN_0040c260(a);
    mount(weapon, ((int *)values())[0x23], 0);
    mount(weapon, ((int *)values())[0x25], 1);
    mount(weapon, ((int *)values())[0x27], 2);
    mount(weapon, ((int *)values())[0x29], 3);
    if (LS_00415740())
        LS_004353d0(FUN_00477690()->field_8->field_4c == 2);
}

// --- the way in or out of one under ground -----------------------------------

void Class_0072c744::FUN_0041a220()
{
    if (field_fc == 0x1a && (field_150 == 0x16 || field_150 == 0x17))
        return;
    Class_0072b6fc::FUN_00547570();
    if (values()->field_7c == 0x10 || values()->field_7c == 0x19 || values()->field_7c == 0x1e) {
        Type_004127b0 from(0, 0, 0);
        Type_004127b0 to(0, 0, 0);
        int direction;
        int other;
        FUN_00410c40(&from, &direction);
        FUN_005e4480_s331(&to, &other);
        int side;
        if (direction > 0xe0 || direction <= 0x20)
            side = 0;
        else if (direction <= 0x60)
            side = 1;
        else if (direction <= 0xa0)
            side = 2;
        else
            side = 3;
        int count = 0;
        int x = from.tile_x();
        int y = from.tile_y();
        do {
            count++;
            int column = side == 1 || side == 6 ? x + 1 : x;
            if (side == 7)
                column--;
            int row = side == 7 || side == 2 || side == 6 ? y + 1 : y;
            DAT_008dc8a0[row][column] |= 1 << ((side / 4 + (from.field_4 >> 13) * 2 + 2) * 2 + side % 2);
            switch (side) {
            case 0:
                y--;
                break;
            case 1:
                x++;
                break;
            case 2:
                y++;
                break;
            case 3:
                x--;
                break;
            default:
                count = 4;
                break;
            }
        } while ((x != to.tile_x() || y != to.tile_y()) && count < 4);
    } else if (field_fc == 0x1b) {
        FUN_0042cba0();
    }
}

// --- mines, and what is made of what they mine -------------------------------

// A load taken off its tile and out of the level's
static __forceinline void take_load(const Type_004127b0 *tile)
{
    unsigned x = tile->field_0;
    unsigned y = tile->field_2;
    unsigned amount = DAT_0074119c;
    if (DAT_009bc8b8[y][x] < DAT_0074119c)
        amount = DAT_009bc8b8[y][x];
    DAT_009bc8b8[y][x] -= amount;
    tell_map(4, x, y, 0);
    DAT_00767abc->field_48.field_18 -= amount;
    tell_map(4, x, y, 0);
}

// The next of a load's money
__forceinline void Class_0072c744::start_money()
{
    field_210 = values()->field_104;
    field_1ec = 0;
    field_1e8 = (unsigned)DAT_007411a0 / (unsigned)values()->field_104;
}

// The money for its loads, a part in each tick; whether the last is paid
__forceinline int Class_0072c744::sell()
{
    if (field_208) {
        if (field_210-- > 0) {
            FUN_00477690()->FUN_004c9090(field_1e8, 1);
            field_1ec += field_1e8;
        } else {
            if (field_1ec < DAT_007411a0) {
                FUN_00477690()->FUN_004c9090(DAT_007411a0 - field_1ec, 1);
                field_1ec = DAT_007411a0;
            }
            if (--field_20c == 0) {
                field_208 = 0;
                return 1;
            }
            start_money();
        }
    }
    return 0;
}

__forceinline void Class_0072c744::add_load()
{
    field_20c++;
    if (!field_208) {
        field_208 = 1;
        start_money();
    }
}

// A load's money kept, and sent once there's enough
__forceinline void Class_0072c744::keep()
{
    if (!field_218)
        FUN_004157b0();
    field_218 += DAT_007411a0;
    int amount = DAT_007411a0;
    FUN_00477690()->field_134.field_0[0] += amount;
}

__forceinline void Class_0072c744::send_kept()
{
    if (field_218 + field_21c >= values()->field_108 && FUN_00477690()->field_124)
        FUN_00477690()->FUN_004ce220(this);
}

int Class_0072c744::FUN_004260a0()
{
    switch (field_150) {
    case 1:
        if (--field_1a0 <= 0) {
            if (DAT_009bc8b8[field_200.field_2][field_200.field_0] == 0) {
                if (FUN_00423470(&field_200)) {
                    field_150 = 1;
                    field_1a0 = values()->field_f8;
                } else {
                    field_150 = 2;
                    FUN_004107d0(0x16, &field_24, 0);
                    FUN_0041d460();
                    FUN_004157b0();
                }
            } else {
                take_load(&field_200);
                if (!(values()->field_f4 & 0x11)) {
                    field_150 = 0;
                    return 0;
                }
                field_1a0 = field_14->frames(1);
                set_frame(1, 0);
                field_150 = 3;
                Class_00730aec *load = FUN_00475550(values()->field_100, 0, 1);
                load->field_2a = field_14->slot(9).field_6;
                FUN_00630160_s34(load, 0);
                load->give_up();
            }
        }
        break;
    case 3: {
        int frame = field_34[1] + 1;
        if (frame >= field_1a0)
            field_150 = 0;
        else
            set_frame(1, frame);
        break;
    }
    }
    return 0;
}

int Class_0072c744::FUN_004262c0()
{
    if (sell() && field_150 == 2) {
        FUN_0041d460();
        FUN_004157b0();
    }
    if (field_150 == 1 && --field_1a0 <= 0) {
        if (DAT_009bc8b8[field_200.field_2][field_200.field_0] == 0) {
            if (FUN_00423470(&field_200)) {
                field_1a0 = values()->field_f8;
            } else {
                field_150 = 2;
                FUN_004107d0(0x16, &field_24, 0);
                FUN_0041d460();
                FUN_004157b0();
            }
        } else {
            take_load(&field_200);
            if (DAT_009bc8b8[field_200.field_2][field_200.field_0] == 0
                && !FUN_00423470(&field_200)) {
                field_150 = 2;
                FUN_004107d0(0x16, &field_24, 0);
            } else {
                field_1a0 = values()->field_f8;
            }
            add_load();
        }
    }
    return 0;
}

// The door goes up, or down, a frame; it's idle at the end
__forceinline void Class_0072c744::move_door()
{
    int frame = field_34[1];
    if (field_214 == 1) {
        if (frame >= field_14->frames(1) - 1) {
            field_150 = 0;
            return;
        }
        frame++;
    } else {
        if (frame == 0) {
            field_150 = 0;
            return;
        }
        frame--;
    }
    set_frame(1, frame);
}

int Class_0072c744::FUN_00426580()
{
    sell();
    switch (field_150) {
    case 3: {
        int frame = field_34[1] + 1;
        if (frame < field_1a0) {
            set_frame(1, frame);
        } else {
            add_load();
            field_150 = 0;
            FUN_005463a0_s35(0);
        }
        break;
    }
    case 4:
        move_door();
        break;
    }
    return 0;
}

int Class_0072c744::FUN_00426750()
{
    switch (field_150) {
    case 3: {
        int frame = field_34[1] + 1;
        if (!FUN_00477690()->field_124)
            return 0;
        if (frame < field_1a0) {
            set_frame(1, frame);
        } else {
            keep();
            field_150 = 0;
            FUN_005463a0_s35(0);
            send_kept();
        }
        break;
    }
    case 4:
        move_door();
        break;
    }
    return 0;
}

int Class_0072c744::FUN_004268c0()
{
    if (field_150 == 1 && --field_1a0 <= 0) {
        if (DAT_009bc8b8[field_200.field_2][field_200.field_0] == 0) {
            if (FUN_00423470(&field_200)) {
                field_1a0 = values()->field_f8;
            } else {
                field_150 = 2;
                FUN_004107d0(0x16, &field_24, 0);
            }
        } else {
            take_load(&field_200);
            if (DAT_009bc8b8[field_200.field_2][field_200.field_0] == 0
                && !FUN_00423470(&field_200)) {
                field_150 = 2;
                FUN_004107d0(0x16, &field_24, 0);
            } else {
                field_1a0 = values()->field_f8;
            }
            keep();
            send_kept();
        }
    }
    return 0;
}

// --- units made --------------------------------------------------------------

// What something costs, to go in pieces every 20 ticks of its time
__forceinline void Class_0072c744::set_money(int money)
{
    field_1e0 = 0;
    field_1f0 = money;
    field_1ec = 0;
    if (field_1a0 > 20)
        field_1e8 = money / (field_1a0 / 20) + 1;
    else
        field_1e8 = money;
}

// A piece of it paid: whether its player had it all
__forceinline int Class_0072c744::pay(int amount, int reason)
{
    if (FUN_00477690()->field_48 < amount) {
        int money = FUN_00477690()->field_48;
        FUN_00477690()->FUN_004c9110(money, reason);
        field_1e4 = 1;
        field_1ec += money;
        FUN_00410800();
        return 0;
    }
    field_1e4 = 0;
    FUN_00477690()->FUN_004c9110(amount, reason);
    field_1ec += amount;
    return 1;
}

// The next record begun
__forceinline void Class_0072c744::make_next(int index)
{
    field_150 = 1;
    int id = field_1a8.field_4[index];
    field_1bc = id;
    Class_00732cc0 *record = FUN_0042ec60(id);
    if (!record) {
        field_150 = 0;
        return;
    }
    field_1c0 = record->field_c & 0x10;
    field_1c4 = 0;
    field_1a0 = record->field_10;
    field_1a4 = record->field_10;
    set_money(record->field_14);
    FUN_004107b0(9, 1);
}

int Class_0072c744::FUN_00425750()
{
    switch (field_150) {
    case 1:
        if (FUN_00477690()->field_8->field_298)
            break;
        if (field_1c0 && !field_1c4) {
            field_1c4 = FUN_00477690()->FUN_004c9170(field_1f0);
            if (!field_1c4)
                return 1;
        }
        if (field_1e0-- <= 0) {
            field_1e0 = 20;
            if (field_1ec < field_1f0) {
                int amount = field_1e8;
                if (field_1ec + amount > field_1f0)
                    amount = field_1f0 - field_1ec;
                if (!pay(amount, 6))
                    return 1;
                if (field_1a0 < field_1e0 - 1 && !pay(field_1f0 - field_1ec, 6))
                    return 1;
            } else {
                field_1e4 = 0;
            }
        } else if (field_1e4) {
            return 1;
        }
        if (--field_1a0 <= 0) {
            if (field_1ec < field_1f0) {
                field_1a0 = 0;
                return 1;
            }
            Type_004127b0 from(0, 0, 0);
            Type_004127b0 to(0, 0, 0);
            BYTE directions[3] = { 0, 0, 0 };
            Class_00732cc0 *record = FUN_0042ec60(field_1bc);
            if (!record) {
                field_150 = 0;
                return 1;
            }
            field_1c4 = 0;
            Class_0073d150 *made = FUN_00474d90(record, FUN_00477690());
            let_go(field_1d0);
            field_1d0 = (Class_0072b6fc *)made;
            field_1d0->FUN_0054b6f0(FUN_00477df0());
            int direction;
            int other;
            FUN_00410c40(&from, &direction);
            FUN_005e4480_s331(&to, &other);
            directions[0] = direction;
            field_1d0->FUN_004c62b0_s327(&from, directions, 1);
            if (field_1cc == 1)
                field_1c8++;
            else
                field_1a8.remove_at(field_1c8);
            if (field_14->frames(1) > 1) {
                field_150 = 5;
                field_1a0 = field_14->frames(1);
                set_frame(1, 0);
                FUN_004778a0(2);
            } else {
                field_150 = 6;
            }
        }
        break;
    case 5: {
        int frame = field_34[1] + 1;
        if (frame >= field_1a0)
            field_150 = 6;
        else
            set_frame(1, frame);
        break;
    }
    case 6: {
        Type_004127b0 to(0, 0, 0);
        int other;
        FUN_005e4480_s331(&to, &other);
        field_150 = 7;
        field_1d0->FUN_005e4480_s328(this, &to);
        FUN_004107d0(10, &field_24, 0);
        break;
    }
    case 8: {
        int frame = field_34[1] - 1;
        if (frame <= 0)
            field_150 = 9;
        else
            set_frame(1, frame);
        break;
    }
    case 9:
        if (field_1c8 < field_1a8.field_8) {
            make_next(field_1c8);
        } else if (field_1cc == 1 && field_1a8.field_8 > 0) {
            field_1c8 = 0;
            make_next(0);
        } else {
            field_150 = 0;
            field_1c8 = -1;
            field_1bc = -1;
            field_1c0 = 0;
            field_1c4 = 0;
            if (field_1a8.field_8 > 0)
                field_1a8.field_8 = 0;
        }
        break;
    }
    return 1;
}

int Class_0072c744::FUN_00425da0()
{
    return FUN_00425750();
}

// --- effects as it shoots or lets something out ------------------------------

static __forceinline Class_0072f9b0 *make_effect(int entry)
{
    Class_0072f9b0 *made = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
    made = made ? made->FUN_0045eaf0() : 0;
    made->FUN_004768f0(entry);
    return made;
}

// A point of its mesh's slots, on the map
__forceinline void Class_0072c744::point_at(int slot, Type_004127b0 *position)
{
    Type_004127b0 point(0, 0, 0);
    field_14->FUN_005f0100(slot, field_2a, &point);
    position->field_0 = field_24.field_0 + point.field_0;
    position->field_2 = field_24.field_2 + point.field_2;
    position->field_4 = field_24.field_4 + point.field_4;
}

// A shot of its kind, to go to its point
__forceinline Class_00732114 *Class_0072c744::make_rocket()
{
    Class_00732114 *made = (Class_00732114 *)FUN_0045fcf0(sizeof(Class_00732114));
    return made ? made->FUN_0049ba30() : 0;
}

__forceinline void Class_0072c744::aim(Class_00732114 *shot)
{
    int harm = shot->values()->field_84;
    int distance = FUN_00410b80(5) + values()->field_11c;
    shot->FUN_0049bea0(FUN_00410b80(2) * harm / 100, distance, this, -1, 0);
}

int Class_0072c744::FUN_00426ac0()
{
    switch (field_150) {
    case 10:
        if (field_22c) {
            set_frame(1, 0);
            field_150 = 0x10;
            Class_00732114 *made = make_rocket();
            let_go(field_228);
            field_228 = made;
            made->FUN_004768f0(field_224);
            shot()->FUN_0054b6f0(FUN_0042f4c0(field_230));
            aim(shot());
            Type_004127b0 position(0, 0, 0);
            BYTE directions[3] = { 0, 0x40, 0 };
            point_at(4, &position);
            shot()->FUN_00477700(&position, directions, 1);
            shot()->FUN_0049ca20(&field_230);
            shot()->FUN_0049cfc0();
        }
        break;
    case 0x10: {
        unsigned frame = field_34[1] + 1;
        set_frame(1, frame);
        if ((int)frame >= field_14->frames(1) / 2) {
            shot()->FUN_0049cfd0();
            clear(field_228, DAT_0072c740);
            FUN_004778a0(1);
            if (values()->field_124 != -1) {
                Class_0072f9b0 *effect = make_effect(values()->field_124);
                effect->FUN_0054b6f0(FUN_00477df0());
                Type_004127b0 position(0, 0, 0);
                BYTE directions[3] = { 0, 0x40, 0 };
                point_at(4, &position);
                effect->FUN_00477700(&position, directions, 1);
                effect->FUN_0045ebd0();
                effect->give_up();
            }
            field_22c = 0;
            field_150 = 0x11;
            field_1a0 = 0x28;
        }
        break;
    }
    case 0x11:
        if (--field_1a0 <= 0)
            field_150 = 0x12;
        break;
    case 0x12:
        if (field_34[1] >= field_14->frames(1) - 1) {
            field_34[1] = 0;
            field_150 = 0xd;
            FUN_00477690()->FUN_004ce360(this, 0);
        } else {
            set_frame(1, field_34[1] + 1);
        }
        break;
    case 0x2a:
        if (--field_1a0 <= 0)
            field_150 = 10;
        break;
    }
    return 1;
}

int Class_0072c744::FUN_00426f50()
{
    switch (field_150) {
    case 10:
        if (field_22c) {
            field_34[2] = 0;
            field_150 = 0x10;
        }
        break;
    case 0xc:
        if (--field_1a0 <= 0)
            field_150 = 10;
        break;
    case 0x10: {
        Class_00732114 *made = make_rocket();
        made->FUN_004768f0(field_224);
        made->FUN_0054b6f0(FUN_0042f4c0(field_230));
        aim(made);
        Type_004127b0 position(0, 0, 0);
        BYTE directions[3] = { 0, 0x40, 0 };
        point_at(4, &position);
        made->FUN_00477700(&position, directions, 1);
        made->FUN_0049ca20(&field_230);
        FUN_004778a0(1);
        if (values()->field_124 != -1) {
            Class_0072f9b0 *effect = make_effect(values()->field_124);
            effect->FUN_0054b6f0(FUN_00477df0());
            effect->FUN_00477700(&position, directions, 1);
            effect->FUN_0045ebd0();
            effect->give_up();
        }
        field_22c = 0;
        field_150 = 0x12;
        field_34[2] = 0;
        made->give_up();
        break;
    }
    case 0x12:
        if (field_34[2] >= field_14->frames(2) - 1) {
            field_34[2] = 0;
            field_150 = 0xc;
            field_1a0 = values()->field_128;
        } else {
            set_frame(2, field_34[2] + 1);
        }
        break;
    }
    return 1;
}

// An animation's frame of another, unless it's past the last
static __forceinline void show_frame(Class_00730aec *object, int animation, int frame)
{
    if (frame < object->field_14->frames(animation))
        object->field_34[animation] = frame;
}

int Class_0072c744::FUN_004272a0()
{
    switch (field_150) {
    case 0x1e: {
        if (!FUN_005463a0(0))
            break;
        Class_0072f50c *panel = (Class_0072f50c *)FUN_005463a0(0);
        BYTE from[3] = { 0, 0, 0 };
        BYTE to[3] = { 0, 0, 0 };
        from[0] = panel->field_2a;
        from[1] = panel->field_2b;
        from[2] = panel->field_2c;
        to[0] = field_1f4;
        if (panel->FUN_0045e810((Type_006ff9e0 *)from, (Type_006ff9e0 *)to))
            field_150 = 0x20;
        return 0;
    }
    case 0x20: {
        if (!FUN_005463a0(0))
            break;
        Class_00730aec *panel = FUN_005463a0(0);
        if (panel->field_34[2] < panel->field_14->frames(2) - 1)
            show_frame(panel, 2, panel->field_34[2] + 1);
        else
            field_150 = 0x1f;
        return 0;
    }
    case 0x21: {
        if (!FUN_005463a0(0))
            break;
        Class_00730aec *panel = FUN_005463a0(0);
        if (panel->field_34[2] <= 0)
            break;
        show_frame(panel, 2, panel->field_34[2] - 1);
        return 0;
    }
    default:
        return 0;
    }
    field_150 = 0x22;
    return 0;
}

// --- vehicles let through ----------------------------------------------------

int Class_0072c744::FUN_004274d0()
{
    return FUN_004274e0();
}

// An effect at its door as a vehicle goes through, unless it has a door that
// moves. An entry's that isn't there: the one it's a variant of
__forceinline void Class_0072c744::flash_door(int index)
{
    int entry = (values()->field_124 & 0xffff0000) + index;
    if (!DAT_00767ac0.values(entry))
        entry = values()->field_124;
    Class_0072f9b0 *effect = make_effect(entry);
    effect->FUN_0054b6f0(field_1d0->FUN_00477df0() | FUN_00477df0());
    Type_004127b0 position(0, 0, 0);
    BYTE directions[3] = { 0, 0, 0 };
    int direction;
    FUN_00410c40(&position, &direction);
    directions[0] = direction;
    effect->FUN_00477700(&position, directions, 1);
    effect->FUN_0045ebd0();
    effect->give_up();
}

int Class_0072c744::FUN_004274e0()
{
    switch (field_150) {
    case 5: {
        if (field_fc == 0x19) {
            if (field_24.layer() == 0) {
                if (field_14->frames(2) > 1 && field_34[2] > 0) {
                    set_frame(2, field_34[2] - 1);
                    return 0;
                }
            } else if (field_294 && field_294->field_14->frames(2) > 1
                       && field_294->field_34[2] < field_294->field_14->frames(2) - 1) {
                field_294->set_frame(2, field_294->field_34[2] + 1);
                return 0;
            }
        }
        int frame = field_34[1];
        if (frame == 0)
            FUN_004778a0(2);
        if (frame < field_14->frames(1) - 1)
            set_frame(1, frame + 1);
        else if (field_1d0)
            field_150 = 6;
        break;
    }
    case 6:
        if (field_1d0) {
            Type_004127b0 to(0, 0, 0);
            int other;
            FUN_005e4480_s331(&to, &other);
            field_150 = 7;
            field_1d0->FUN_005e4480_s328(this, &to);
        } else {
            field_150 = 0;
        }
        break;
    case 8: {
        int frame = field_34[1];
        if (frame == field_14->frames(1) - 1)
            FUN_004778a0(4);
        if (frame == 0)
            field_150 = field_1d0 ? 0x1d : 0;
        else
            set_frame(1, frame - 1);
        break;
    }
    case 0x1b: {
        if (!field_1d0) {
            field_150 = 0;
            break;
        }
        Type_004127b0 from(0, 0, 0);
        BYTE directions[3] = { 0, 0, 0 };
        int direction;
        FUN_00410c40(&from, &direction);
        directions[0] = direction;
        field_1d0->FUN_004c62b0_s327(&from, directions, 0);
        field_1d0->FUN_0054b6f0(field_1d0->FUN_00477df0() | FUN_00477df0());
        field_1d0->FUN_00414ec0();
        if (field_14->frames(1) > 1) {
            field_34[1] = 0;
            field_150 = 5;
        } else {
            if (values()->field_124 != -1)
                flash_door(1);
            field_150 = 6;
        }
        break;
    }
    case 0x1d:
        if (field_294 && field_294->field_4 & 2) {
            if (!field_1d0) {
                field_150 = 0;
                break;
            }
            if (!field_294->field_114)
                break;
            if (field_14->frames(1) <= 1 && values()->field_124 != -1)
                flash_door(0);
            field_1d0->FUN_00476a20(1);
            int sent = field_1d4;
            Class_0072c744 *other = field_294;
            hold(other->field_1d0, field_1d0);
            other->field_1d4 = sent;
            other->field_150 = 0x1b;
            clear(field_1d0, DAT_0072c740);
            field_1d4 = 0;
            field_298 = 0;
            field_150 = 0;
            FUN_00430770();
        } else {
            field_298 = 0;
            clear(field_294, DAT_0072c740);
            field_150 = 6;
        }
        break;
    }
    return 0;
}

// --- one being put up or taken down ------------------------------------------

// What it's worth now, by its hit points
static __forceinline unsigned by_hit_points(Class_0072b6fc *const &held, unsigned money)
{
    if (held->FUN_005463b0_s49() > 0) {
        Class_0072b6fc *unit = held;
        money = unit->GetHP() * money / unit->FUN_005463b0_s49();
    }
    return money / 100;
}

static __forceinline unsigned worth_now(Class_0072b6fc *unit, unsigned money)
{
    money *= unit->LS_00415d20();
    return by_hit_points(unit, money);
}

// A vehicle's, whose cost is added up from its parts after the share is asked
static __forceinline unsigned worth_now(Class_0072b6fc *const &held)
{
    Class_0072b6fc *vehicle = held;
    unsigned share = vehicle->LS_00415d20();
    return by_hit_points(held, share * FUN_004cba20(vehicle));
}

__forceinline void Class_0072c744::take_off_map()
{
    if (field_238 && field_238->field_4 & 4) {
        field_238->FUN_004a7da0_s61();
        field_238->FUN_00476a20(0);
    }
}

__forceinline void Class_0072c744::turn_work()
{
    if (++field_34[3] >= field_14->frames(3))
        field_34[3] = 0;
}

void Class_0072c744::FUN_0042ad00(Class_0073d150 *object, const Type_004127b0 *position,
                                  int direction, int d, int second)
{
    Class_0072c744 *building = (Class_0072c744 *)object;
    hold(field_238, (Class_00730aec *)object);
    field_1a0 = field_25c = building->values()->field_14;
    field_23c.copy(*position);
    field_244 = direction;
    field_248 = d;
    if (values()->field_134.bits_0) {
        field_150 = 0x13;
        field_34[2] = 0;
        if (values()->field_134.bits_0 & 2)
            set_frame(1, 0);
        FUN_004778a0(2);
    } else {
        FUN_00477830(0x20);
        field_150 = 0x14;
    }
    set_money(building->values()->field_10);
    if (!second && (building->FUN_00404110() & 0x10101) == 0x10101 && building->field_fc == 0x19) {
        // the other end of a way under ground, on the other layer
        field_29c = 1;
        building->field_29c = 1;
        Type_004127b0 place(position->field_0, position->field_2, position->field_4 == 0);
        int entry = building->field_c & 0xffff0000;
        if (place.field_4)
            entry++;
        Class_0072c744 *other = (Class_0072c744 *)FUN_00475550(entry, FUN_00477690(), 1);
        let_go(building->field_294);
        building->field_294 = other;
        hold(other->field_294, building);
        other = (Class_0072c744 *)FUN_00475550(building->field_294->values()->field_ac,
                                               FUN_00477690(), 1);
        let_go(field_294);
        field_294 = other;
        hold(other->field_294, this);
        field_294->FUN_0054b720_s322(building->field_294, &place, direction, d, 1);
    }
}

// The ground under it a step nearer its height
static __forceinline int ground(int layer, int x, int y)
{
    return layer == 0 ? DAT_0099c8b8[y][x] : 0x800;
}

static __forceinline void set_ground(int layer, int x, int y, int height)
{
    DAT_0099c8b8[y][x] = height;
    tell_map(2, x, y, 0);
    if (!(DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7)
        && (layer || (DAT_008dc8a0[y][x] & 15) != 5))
        DAT_0095c8b8[layer][y][x] = height;
}

static __forceinline int ground_kind(DWORD cell, int layer)
{
    return layer == 0 ? cell & 15 : cell >> (layer + 18) & 1 ? 0 : 15;
}

__forceinline void Class_0072c744::level_ground()
{
    FUN_00477690()->FUN_004c82b0();
    int layer = field_24.layer();
    for (int y = field_24c.top; y <= field_24c.bottom; y++)
        for (int x = field_24c.left; x <= field_24c.right; x++) {
            if (field_238 && (field_238->FUN_00404110() & 0x10101) == 0x10101
                && ((Class_0072c744 *)field_238)->field_fc == 7
                && DAT_0073a894 & 1 << ground_kind(DAT_008dc8a0[y][x], layer))
                continue;
            int now = ground(layer, x, y);
            int height = field_260;
            if (now != height) {
                if (size_of(now - height) >= (int)field_264)
                    height = height < now ? now - (int)field_264 : now + (int)field_264;
                set_ground(layer, x, y, height);
            }
        }
}

int Class_0072c744::FUN_0042b470()
{
    if (field_1a0 <= 0)
        return 1;
    if (field_1e0-- <= 0) {
        int reason;
        Class_0072c744 *building = (Class_0072c744 *)field_238;
        if ((building->FUN_00404110() & 0x10101) != 0x10101)
            reason = 7;
        else if (building->field_fc == 0x16 || building->field_fc == 0x17
                 || building->field_fc == 0x14 || building->field_fc == 0x15)
            reason = 9;
        else
            reason = building->field_fc == 0x1b ? 7 : 5;
        field_1e0 = 20;
        if (field_1ec < field_1f0) {
            int amount = field_1e8;
            if (field_1ec + amount > field_1f0)
                amount = field_1f0 - field_1ec;
            if (!pay(amount, reason))
                return 0;
            if (field_1a0 < field_1e0 - 1 && !pay(field_1f0 - field_1ec, reason))
                return 0;
        } else {
            field_1e4 = 0;
        }
    } else if (field_1e4) {
        return 0;
    }
    if (field_248)
        level_ground();
    field_1a0--;
    if (values()->field_134.bits_0 & 2) {
        int frame = 0;
        if (field_25c > 0)
            frame = (field_14->frames(2) - 1) * (field_25c - field_1a0) / field_25c;
        set_frame(2, frame);
    }
    if (field_1a0 > 0)
        return 0;
    if (field_1ec < field_1f0) {
        field_1a0 = 0;
        return 0;
    }
    if (values()->field_134.bits_0) {
        field_150 = 0x16;
        FUN_00547380(0, -1, -1, -1, -1);
        if ((field_238->FUN_00404110() & 0x10101) == 0x10101) {
            Class_0072c744 *building = (Class_0072c744 *)field_238;
            building->field_fc = 0x23;
            building->FUN_004180b0();
            building->FUN_004157b0();
            ((Class_0072c744 *)field_238)->field_260 = field_24.field_4;
        }
        ((Class_0072c744 *)field_238)->FUN_0054b6f0(FUN_00477df0());
        if (values()->field_134.bits_0 & 2 && field_3c < field_3e && field_3e)
            ((Class_0072c744 *)field_238)
                ->FUN_0054b6b0(field_238->FUN_005463b0_s49() * field_3c / field_3e);
        field_238->FUN_0049bd80(field_23c.field_0, field_23c.field_2, field_24.layer(), field_244,
                                1);
        if (values()->field_134.bits_0 & 2)
            ((Class_0072c744 *)field_238)->field_60 = field_60;
        field_150 = 0x17;
        set_frame(2, values()->field_138);
        set_frame(3, 0);
        FUN_00477880(0x20);
        FUN_004778a0(4);
        return 1;
    }
    field_8++;
    {
        Held<Class_0072c744> built((Class_0072c744 *)field_238);
        FUN_00476a20(0);
        built.field_0->FUN_0054b6f0(FUN_00477df0());
        if ((built.field_0->FUN_00404110() & 0x10101) == 0x10101)
            built.field_0->field_260 = field_24.field_4;
        built.field_0->FUN_0049bd80(field_23c.field_0, field_23c.field_2, field_24.layer(),
                                    field_244, 1);
        clear(field_238, DAT_0072c740);
    }
    give_up();
    return 1;
}

int Class_0072c744::FUN_00427d80()
{
    switch (field_150) {
    case 0x13:
        if (values()->field_134.bits_0 & 1) {
            int frame = field_34[2] + 1;
            if (frame == 6)
                FUN_0042b000();
            if (frame == values()->field_138 - 5)
                FUN_0042b080();
            if (frame >= values()->field_138) {
                if (field_25c == -1) {
                    field_1a0 = 0x28;
                    field_150 = 0x15;
                } else {
                    field_150 = 0x14;
                }
                FUN_00477830(0x20);
            }
            set_frame(2, frame);
        } else {
            int frame = field_34[1] + 1;
            if (frame == 1 && field_25c != -1)
                FUN_0041a9a0(field_24.tile_x(), field_24.tile_y(), 0, field_2a);
            if (frame < field_14->frames(1)) {
                set_frame(1, frame);
            } else {
                if (field_25c == -1) {
                    take_off_map();
                    field_1a0 = 0x28;
                    field_150 = 0x15;
                } else {
                    field_150 = 0x14;
                }
                FUN_00477830(0x20);
                set_frame(3, 0);
            }
        }
        break;
    case 0x14:
        if (values()->field_134.bits_0 & 2)
            turn_work();
        FUN_0042b470();
        break;
    case 0x15:
        if (values()->field_134.bits_0 & 2) {
            turn_work();
            if (field_34[2] > 0) {
                set_frame(2, field_34[2] - 1);
                break;
            }
            take_off_map();
            set_frame(3, 0);
        } else {
            if (field_1a0-- > 0)
                break;
            take_off_map();
            set_frame(2, values()->field_138);
            set_frame(3, 0);
        }
        FUN_00477880(0x20);
        FUN_004778a0(4);
        field_150 = 0x17;
        break;
    case 0x17:
        if (values()->field_134.bits_0 & 1) {
            int frame = field_34[2] + 1;
            if (frame < field_14->frames(2)) {
                set_frame(2, frame);
                break;
            }
        } else {
            int frame = field_34[1] - 1;
            if (frame >= 0) {
                set_frame(1, frame);
                break;
            }
        }
        if (field_25c != -1) {
            field_8++;
            Held<Class_0072c744> built((Class_0072c744 *)field_238);
            FUN_00476a20(0);
            if (built.field_0 && built.field_0->field_4 & 2
                && (built.field_0->FUN_00404110() & 0x10101) == 0x10101) {
                built.field_0->field_fc = built.field_0->values()->field_7c;
                built.field_0->FUN_004180b0();
                built.field_0->FUN_004157b0();
                if (built.field_0->field_4 & 2)
                    built.field_0->FUN_0041b520();
            }
            give_up();
        } else {
            if (field_238) {
                Class_0072b6fc *built = (Class_0072b6fc *)field_238;
                unsigned money = worth_now(built, built->field_10[4]);
                FUN_00477690()->LS_004c9a60(money);
            }
            clear(field_238, DAT_0072c740);
            FUN_00476a20(0);
        }
        break;
    }
    return 0;
}

int Class_0072c744::FUN_00428190()
{
    switch (field_150) {
    case 0x10: {
        int frame = field_34[1] + 1;
        if (frame >= field_14->frames(1)) {
            field_288->FUN_00556e60();
            clear(field_288, DAT_0072c740);
            FUN_004778a0(1);
            if (values()->field_124 != -1) {
                Class_0072f9b0 *effect = make_effect(values()->field_124);
                effect->FUN_0054b6f0(FUN_00477df0());
                Type_004127b0 point(0, 0, 0);
                Type_004127b0 position(0, 0, 0);
                BYTE directions[3] = { 0, 0x40, 0 };
                field_14->FUN_005f0100(0x14, field_2a, &point);
                point.field_4 = 0;
                position.field_0 = field_24.field_0 + point.field_0;
                position.field_2 = field_24.field_2 + point.field_2;
                position.field_4 = field_24.field_4 + point.field_4;
                effect->FUN_00477700(&position, directions, 1);
                effect->FUN_0045ebd0();
                effect->give_up();
            }
            field_150 = 0x11;
            field_1a0 = 0x32;
        } else {
            set_frame(1, frame);
        }
        break;
    }
    case 0x11:
        if (--field_1a0 <= 0)
            field_150 = 0x12;
        break;
    case 0x12: {
        int frame = field_34[1] - 1;
        if (frame < 0)
            field_150 = 0;
        else
            set_frame(1, frame);
        break;
    }
    case 0x18: {
        int frame = field_34[1] + 1;
        if (frame >= field_14->frames(1))
            field_150 = 0;
        else
            set_frame(1, frame);
        break;
    }
    case 0x19: {
        int frame = field_34[1] - 1;
        if (frame < 0)
            field_150 = 0;
        else
            set_frame(1, frame);
        break;
    }
    }
    return 0;
}

// --- vehicles recycled -------------------------------------------------------

// Whether an object is a vehicle that flies, has come down and is to be
// recycled
static __forceinline int is_to_recycle(Class_0073d150 *object)
{
    if (!object || (object->FUN_00404110() & 0xc00101) != 0xc00101)
        return 0;
    Class_00732688 *vehicle = (Class_00732688 *)object;
    return vehicle->FUN_0049bd90_s45() && vehicle->is_down()
        && ((vehicle->field_10[38] & 7) != 2 || vehicle->field_178 / 6 == 0)
        && vehicle->field_4 & 0x2000000;
}

int Class_0072c744::LS_00428830()
{
    switch (field_150) {
    case 0: {
        Type_004127b0 to(0, 0, 0);
        Held<Class_00732688> vehicle(0, 0);
        int other;
        FUN_005e4480_s331(&to, &other);
        FUN_005499b0(to.tile_x(), to.tile_y(), to.layer(), (Class_0073d150 **)&vehicle.field_0);
        if (is_to_recycle(vehicle.field_0)) {
            field_4 |= 0x2000000;
            field_1a0 = field_14->frames(1);
            set_frame(1, 0);
            field_150 = 5;
        }
        break;
    }
    case 1:
        if (field_1e0-- <= 0) {
            field_1e0 = 20;
            if (field_1ec < field_1f0) {
                int amount = field_1e8;
                if (field_1ec + amount > field_1f0)
                    amount = field_1f0 - field_1ec;
                FUN_00477690()->LS_004c9a60(amount);
                field_1ec += amount;
                if (field_1a0 < field_1e0 - 1) {
                    amount = field_1f0 - field_1ec;
                    FUN_00477690()->LS_004c9a60(amount);
                    field_1ec += amount;
                }
            }
        }
        if (--field_1a0 <= 0 && field_1ec >= field_1f0) {
            field_150 = 0;
            field_1a0 = 0;
        }
        break;
    case 5: {
        int frame = field_34[1];
        if (frame == 0)
            FUN_004778a0(2);
        if (frame < field_14->frames(1) - 1) {
            set_frame(1, frame + 1);
        } else if (field_4 & 0x2000000) {
            field_4 &= ~0x2000000;
            Type_004127b0 to(0, 0, 0);
            Held<Class_00732688> vehicle(0, 0);
            int other;
            FUN_005e4480_s331(&to, &other);
            FUN_005499b0(to.tile_x(), to.tile_y(), to.layer(),
                         (Class_0073d150 **)&vehicle.field_0);
            if (is_to_recycle(vehicle.field_0)) {
                hold(field_1d0, (Class_0072b6fc *)vehicle.field_0);
                vehicle.field_0->FUN_00476a20(0);
                vehicle.field_0->LS_004b4030();
                vehicle.field_0->field_2a -= field_14->slot(9).field_6 + field_2a;
                FUN_00630160_s34(field_1d0, vehicle.field_0->field_10[20] == 2);
            }
            field_1a0 = field_14->frames(1);
            field_150 = 8;
        }
        break;
    }
    case 8: {
        int frame = field_34[1];
        if (frame == field_14->frames(1) - 1)
            FUN_004778a0(4);
        if (frame == 0) {
            field_150 = field_1d0 ? 0x1d : 0;
            break;
        }
        if (FUN_005463a0_s33(0))
            ((Class_00732688 *)FUN_005463a0_s33(0))->LS_004b4050();
        else if (FUN_005463a0_s33(1))
            ((Class_00732688 *)FUN_005463a0_s33(1))->LS_004b4050();
        set_frame(1, frame - 1);
        break;
    }
    case 0x1d:
        if (!field_1d0) {
            field_1a0 = field_14->frames(1);
            field_150 = 8;
        }
        if (field_14->frames(1) <= 1 && values()->field_124 != -1)
            flash_door(0);
        field_1a0 = values()->field_f8;
        FUN_00477690();
        set_money(worth_now(field_1d0));
        if (field_1d0->field_4 & 4)
            field_1d0->FUN_00476a20(0);
        else if (FUN_005463a0_s33(0))
            FUN_005463a0_s35(0);
        else if (FUN_005463a0_s33(1))
            FUN_005463a0_s35(1);
        clear(field_1d0, DAT_0072c740);
        FUN_00430770();
        field_150 = 1;
        break;
    }
    return 0;
}
