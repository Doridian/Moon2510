// The vehicles that carry a load from one building to another
// (Class_0072de08, src/carrier.h)
#include <windows.h>
#include "carrier.h"
#include "globals.h"
#include "mapfind.h"
#include "player.h"
#include "serial.h"

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_0072de04 = 0;

// Where slot 225 (0x45bc10) found it would go, which slots 226 and 227 give
extern "C" Type_004127b0 DAT_0075f368;

// Whether a thing on the ground is one that can be taken: its values' bit 5
static __forceinline int is_load(Class_0073d150 *const &object)
{
    return (object->FUN_00404110() & 0x201) == 0x201
        && ((Class_00730aec *)object)->field_10[0x54 / 4] & 0x20;
}

// Whether a mount is one that carries
static __forceinline int is_carrying(Class_00730aec *mount)
{
    return (mount->FUN_00404110() & 0x402) == 0x402;
}

// Whether two positions are on the same tile, in the same layer
static __forceinline int same_tile(const Type_004127b0 &a, const Type_004127b0 &b)
{
    return (WORD)high_byte(a.field_0) == (WORD)high_byte(b.field_0)
        && (WORD)high_byte(a.field_2) == (WORD)high_byte(b.field_2)
        && ((a.field_4 ^ b.field_4) & 0xe000) == 0;
}

// Whether a held building is still there; forgotten if it isn't
static __forceinline int is_there(Class_0072c744 *building)
{
    return building && building->field_4 & 2;
}

// Whether a building loads or is loaded: its values' +0xf4
static __forceinline int has_dock(Class_0072c744 *building)
{
    return building->field_10[0xf4 / 4] & 0x11;
}

__forceinline void Class_0072de08::unreserve()
{
    if (field_1bc) {
        if (field_1c0)
            field_1c0->FUN_00423840();
        clear(field_1c0, DAT_0072de04);
        field_1bc = 0;
    }
}

__forceinline void Class_0072de08::reserve(Class_0072c744 *const &building)
{
    unreserve();
    Class_0072c744 *old = field_1c0;
    field_1c0 = building;
    if (building)
        ++building->field_8;
    let_go(old);
    field_1c0->FUN_00423820();
    field_1bc = 1;
}

// --- made, let go of, saved ---------------------------------------------------

Class_0072de08 *Class_0072de08::FUN_00459380()
{
    FUN_004a59b0();
    field_198 = 0;
    field_19e.copy(Type_004127b0(0, 0, 0));
    field_1a4 = 0;
    field_1a8.copy(Type_004127b0(0, 0, 0));
    field_1b0 = 0;
    field_1b4.copy(Type_004127b0(0, 0, 0));
    field_1c0 = 0;
    set_vftable(this, &vftable);
    field_c2 |= 4;
    field_19c = 0;
    field_1bc = 0;
    return this;
}

Class_0072de08 *Class_0072de08::FUN_00459410(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_1c0);
    let_go(field_1b0);
    let_go(field_1a4);
    let_go(field_198);
    FUN_004a5b60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072de08::FUN_004594f0(Class_0073d078 *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    read_object(stream, field_198);
    read_value(stream, field_19c);
    read_position(stream, field_19e);
    read_object(stream, field_1a4);
    read_position(stream, field_1a8);
    read_object(stream, field_1b0);
    read_position(stream, field_1b4);
    read_value(stream, field_1bc);
    read_object(stream, field_1c0);
    read_value(stream, field_1c4);
    read_value(stream, field_1c6);
    return 1;
}

int Class_0072de08::FUN_004596b0(Class_0073d078 *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->FUN_006ef0b0(field_198);
    write_value(stream, field_19c);
    write_position(stream, field_19e);
    stream->FUN_006ef0b0(field_1a4);
    write_position(stream, field_1a8);
    stream->FUN_006ef0b0(field_1b0);
    write_position(stream, field_1b4);
    write_value(stream, field_1bc);
    stream->FUN_006ef0b0(field_1c0);
    write_value(stream, field_1c4);
    write_value(stream, field_1c6);
    return 1;
}

void Class_0072de08::FUN_004597c0()
{
    clear(field_1a4, DAT_0072de04);
    clear(field_1b0, DAT_0072de04);
    if (field_1c0) {
        field_1c0->FUN_00423840();
        clear(field_1c0, DAT_0072de04);
    }
    field_1bc = 0;
    FUN_004a6ef0();
}

void Class_0072de08::FUN_004598a0(Class_0073a940 *level)
{
    FUN_004a6f70(level);
    if (field_1a4 && field_1a4->FUN_00477690()->FUN_004c82b0() == level) {
        clear(field_1a4, DAT_0072de04);
    }
    if (field_1b0 && field_1b0->FUN_00477690()->FUN_004c82b0() == level) {
        clear(field_1b0, DAT_0072de04);
    }
    if (field_1c0 && field_1c0->FUN_00477690()->FUN_004c82b0() == level) {
        field_1c0->FUN_00423840();
        clear(field_1c0, DAT_0072de04);
    }
}

void Class_0072de08::FUN_004599d0(int a)
{
    if (field_1bc) {
        if (field_1c0) {
            field_1c0->FUN_00423840();
            clear(field_1c0, DAT_0072de04);
        }
        field_1bc = 0;
    }
    FUN_004a6000(a);
}

void Class_0072de08::FUN_00459a50()
{
    FUN_00459a70();
    FUN_005358a0();
}

void Class_0072de08::FUN_00459a70()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (mount && (is_carrying(mount) || (mount = mount->FUN_005463a0(i)) != 0 && is_carrying(mount))) {
            Class_0072e3d8 *old = field_198;
            field_198 = (Class_0072e3d8 *)mount;
            ++mount->field_8;
            let_go(old);
            return;
        }
    }
}

// --- its action ---------------------------------------------------------------

void Class_0072de08::FUN_00459b40(int *cursors)
{
    FUN_004a9160(cursors);
    cursors[0x98 / 4] = 5;
    cursors[0x9c / 4] = 5;
    cursors[0xf4 / 4] = 6;
    cursors[0xa8 / 4] = 7;
    cursors[0xac / 4] = 7;
    cursors[0xc0 / 4] = 7;
    cursors[0xc4 / 4] = 7;
}

void Class_0072de08::FUN_00459b80(Class_00733b90 *part, int b)
{
    if (!FUN_00477690()->is_friend(part)) {
        FUN_0045ada0(1);
        clear(field_1a4, DAT_0072de04);
        clear(field_1b0, DAT_0072de04);
    }
    FUN_004a7e20(part, b);
}

int Class_0072de08::FUN_00459c50()
{
    if (FUN_004a7ef0())
        return 1;
    switch (field_f8) {
    case 0x19:
    case 0x1a:
        if (FUN_004a90d0())
            return 1;
        if (flies()) {
            FUN_004a9150();
            FUN_00536610(0);
        }
        if (field_f8 == 0x19) {
            if (field_19c == 1) {
                FUN_00535bb0(0x1b);
            } else {
                Held<Class_0073d150> found(0, 0);
                FUN_00549010(field_19e.field_0, field_19e.field_2, field_19e.field_4,
                             &found.field_0);
                if (found.field_0 && is_load(found.field_0)) {
                    field_198->FUN_0045bfc0();
                    FUN_00535bb0(0x1c);
                } else {
                    FUN_00536610(1);
                    FUN_00535bb0(0);
                }
            }
        } else {
            unreserve();
            FUN_00536610(1);
            FUN_00535bb0(0);
        }
        return 1;
    case 0x1b:
        if (is_there(field_1a4)) {
            if (field_1a4->FUN_004236e0()) {
                reserve(field_1a4);
                field_198->FUN_0045bfc0();
                FUN_00535bb0(0x1c);
            } else {
                FUN_00535bb0(0x1b);
            }
        } else {
            clear(field_1a4, DAT_0072de04);
            FUN_00536610(1);
            FUN_00535bb0(0);
        }
        return 1;
    case 0x1c:
        if (!field_198->FUN_0045c030())
            FUN_00535bb0(0x1d);
        return 1;
    case 0x1d:
        if (field_19c == 1) {
            unreserve();
            if (is_there(field_1a4)) {
                Held<Class_00730aec> load(field_1a4->FUN_00423670().field_0);
                if (load.field_0)
                    field_198->FUN_0045c1c0(load.field_0);
            }
            field_19c = 0;
        } else {
            Held<Class_0073d150> found(0, 0);
            FUN_00549010(field_19e.field_0, field_19e.field_2, field_19e.field_4, &found.field_0);
            if (found.field_0 && is_load(found.field_0)) {
                ((Class_00730aec *)found.field_0)->FUN_00476a20(0);
                field_198->FUN_0045c1c0((Class_00730aec *)found.field_0);
            }
            field_19c = 0;
        }
        field_198->FUN_0045c000();
        FUN_00535bb0(0x1e);
        return 1;
    case 0x1e:
    case 0x1f:
    case 0x20:
        if (!field_198->FUN_0045c030()) {
            unreserve();
            if (field_f8 == 0x1e) {
                FUN_00536610(1);
                FUN_00535bb0(0);
            } else if (field_f8 == 0x1f) {
                FUN_004a8fc0(field_1c4, field_1c6);
                FUN_00535bb0(0x19);
            } else {
                FUN_004a8fc0(field_1c4, field_1c6);
                FUN_00535bb0(0x21);
            }
        }
        return 1;
    case 0x21:
    case 0x22:
        if (FUN_004a90d0())
            return 1;
        if (flies()) {
            FUN_004a9150();
            FUN_00536610(0);
        }
        if (field_f8 == 0x21) {
            FUN_00535bb0(0x23);
        } else {
            unreserve();
            FUN_00536610(1);
            FUN_00535bb0(0);
        }
        return 1;
    case 0x23:
        if (is_there(field_1b0)) {
            if (field_1b0->FUN_004237e0()) {
                reserve(field_1b0);
                field_198->FUN_0045c070();
                FUN_00535bb0(0x24);
            } else {
                FUN_00535bb0(0x23);
            }
        } else {
            clear(field_1b0, DAT_0072de04);
            FUN_00536610(1);
            FUN_00535bb0(0);
        }
        return 1;
    case 0x24:
        if (!field_198->FUN_0045c0e0())
            FUN_00535bb0(0x25);
        return 1;
    case 0x25:
        unreserve();
        if (is_there(field_1b0)) {
            Held<Class_00730aec> load(field_198->FUN_0045c140().field_0);
            field_1b0->FUN_004237b0(load.field_0);
        }
        field_198->FUN_0045c0b0();
        FUN_00535bb0(0x26);
        return 1;
    case 0x26:
    case 0x27:
    case 0x28:
        if (!field_198->FUN_0045c0e0()) {
            unreserve();
            if (field_f8 == 0x26) {
                FUN_00536610(1);
                FUN_00535bb0(0);
            } else if (field_f8 == 0x27) {
                FUN_004a8fc0(field_1c4, field_1c6);
                FUN_00535bb0(0x19);
            } else {
                FUN_004a8fc0(field_1c4, field_1c6);
                FUN_00535bb0(0x21);
            }
        }
        return 1;
    case 0x29:
        unreserve();
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    }
    return 0;
}

void Class_0072de08::FUN_0045a720()
{
    int asked = field_100.field_0;
    if (asked >= 0x10 && asked <= 0x12) {
        if (field_f8 == 0 || (field_f8 > 0x18 && field_f8 <= 0x29)) {
            FUN_0045a770();
            return;
        }
    } else if (field_f8 >= 0x19 && field_f8 <= 0x29) {
        FUN_0045ada0(0);
        return;
    }
    FUN_004a8980();
}

// Back out of it, or with nothing under way, done
__forceinline void Class_0072de08::turn_back()
{
    if (takes()) {
        field_198->FUN_0045c000();
        FUN_00536610(0);
        FUN_00535bf0(0x1e);
    } else if (gives()) {
        field_198->FUN_0045c0b0();
        FUN_00536610(0);
        FUN_00535bf0(0x26);
    } else {
        FUN_00536610(1);
        FUN_00535bf0(0);
    }
}

void Class_0072de08::FUN_0045a770()
{
    Type_00535210 action;
    action.field_10.field_0 = 0;
    action.FUN_0043bc50(field_100);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_0072de04);
    switch (action.field_0) {
    case 0x12:
        unreserve();
        if (FUN_0045b130(action.field_2, action.field_4, action.field_6, &field_1c4, &field_1c6)) {
            field_19c = 2;
            field_19e.field_0 = action.field_2;
            field_19e.field_2 = action.field_4;
            field_19e.field_4 = action.field_6;
            if (takes()) {
                FUN_00536610(0);
                field_198->FUN_0045c000();
                FUN_00535bf0(0x1f);
            } else if (gives()) {
                FUN_00536610(0);
                field_198->FUN_0045c0b0();
                FUN_00535bf0(0x27);
            } else {
                if (!flies())
                    FUN_00536610(0);
                FUN_004a8fc0(field_1c4, field_1c6);
                FUN_00535bf0(0x19);
            }
        } else {
            turn_back();
        }
        break;
    case 0x11:
        unreserve();
        if (!is_there(field_1b0))
            clear(field_1b0, DAT_0072de04);
        if (field_198->FUN_0049bd90_s202() && FUN_0045af80(field_1b0, &field_1c4, &field_1c6)) {
            if (takes()) {
                FUN_00536610(0);
                field_198->FUN_0045c000();
                FUN_00535bf0(0x20);
            } else if (gives()) {
                FUN_00536610(0);
                field_198->FUN_0045c0b0();
                FUN_00535bf0(0x28);
            } else {
                if (!flies())
                    FUN_00536610(0);
                FUN_004a8fc0(field_1c4, field_1c6);
                FUN_00535bf0(0x21);
            }
        } else {
            turn_back();
        }
        break;
    case 0x10:
        unreserve();
        if (!is_there(field_1a4))
            clear(field_1a4, DAT_0072de04);
        if (!field_198->FUN_0049bd90_s202() && FUN_0045af80(field_1a4, &field_1c4, &field_1c6)) {
            field_19c = 1;
            if (takes()) {
                FUN_00536610(0);
                field_198->FUN_0045c000();
                FUN_00535bf0(0x1f);
            } else if (gives()) {
                FUN_00536610(0);
                field_198->FUN_0045c0b0();
                FUN_00535bf0(0x27);
            } else {
                if (!flies())
                    FUN_00536610(0);
                FUN_004a8fc0(field_1c4, field_1c6);
                FUN_00535bf0(0x19);
            }
        } else {
            turn_back();
        }
        break;
    }
    let_go(action.field_10.field_0);
}

void Class_0072de08::FUN_0045ada0(int)
{
    unreserve();
    switch (field_f8) {
    case 0x19:
        FUN_00535bf0(0x1a);
        break;
    case 0x1c:
    case 0x1d:
        field_198->FUN_0045c000();
    case 0x1f:
    case 0x20:
        FUN_00535bf0(0x1e);
        break;
    case 0x21:
        FUN_00535bf0(0x22);
        break;
    case 0x24:
    case 0x25:
        field_198->FUN_0045c0b0();
    case 0x27:
    case 0x28:
        FUN_00535bf0(0x26);
        break;
    case 0x1b:
    case 0x23:
        FUN_00535bf0(0x29);
        break;
    }
}

void Class_0072de08::FUN_0045aeb0()
{
    FUN_004a8f40();
    FUN_0045ada0(1);
    clear(field_1a4, DAT_0072de04);
    clear(field_1b0, DAT_0072de04);
    clear(field_1c0, DAT_0072de04);
}

int Class_0072de08::FUN_0045af80(Class_0072c744 *building, BYTE *angle, WORD *height)
{
    if (building) {
        Type_004127b0 point(0, 0, 0);
        int direction;
        if (flies()) {
            building->FUN_0042e7a0(&point, &direction, 2);
            if (same_tile(field_24, point)) {
                *height = point.field_4;
                *angle = (BYTE)direction;
                return 1;
            }
        } else {
            building->FUN_0042e7a0(&point, &direction, 0);
            if (same_tile(field_24, point)) {
                *angle = (BYTE)direction;
                return 1;
            }
            building->FUN_0042e7a0(&point, &direction, 1);
            if (same_tile(field_24, point)) {
                *angle = (BYTE)direction;
                return 1;
            }
        }
    }
    return 0;
}

int Class_0072de08::FUN_0045b130(int x, int y, int z, BYTE *angle, WORD *height)
{
    Held<Class_0073d150> found(0, 0);
    FUN_00549010(x, y, z, &found.field_0);
    if (found.field_0 && is_load(found.field_0)) {
        int facing;
        int up;
        if (((Class_00733060 *)found.field_0)->FUN_004bfe60(&field_24, flies(), &facing, &up)) {
            *height = (WORD)up;
            *angle = (BYTE)facing;
            return 1;
        }
    }
    return 0;
}

int Class_0072de08::FUN_0045b280(Class_0072c744 *building)
{
    int direction;
    if (field_1a4 != building) {
        if ((building->FUN_00404110() & 0x10101) == 0x10101
            && (building->field_fc == 9 || building->field_fc == 0x1f || building->field_fc == 0x20)
            && has_dock(building) && building->FUN_00477690()
            && FUN_00477690()->is_friend(building->FUN_00477690())) {
            hold(field_1a4, building);
            field_1a4->FUN_0042e850(&field_1a8, &direction, flies() ? 2 : -1);
            if (field_f8 == 0x19) {
                FUN_00535bf0(0x1a);
            } else if (takes()) {
                field_198->FUN_0045c000();
                FUN_00535bf0(0x1e);
            }
            return 1;
        }
        return 0;
    }
    field_1a4->FUN_0042e850(&field_1a8, &direction, flies() ? 2 : -1);
    return 1;
}

int Class_0072de08::FUN_0045b450(Class_0072c744 *building)
{
    int direction;
    if (field_1b0 != building) {
        if ((building->FUN_00404110() & 0x10101) == 0x10101
            && (building->field_fc == 10 || building->field_fc == 0x1f || building->field_fc == 11
                || building->field_fc == 0x20)
            && has_dock(building) && building->FUN_00477690()
            && FUN_00477690()->is_friend(building->FUN_00477690())) {
            hold(field_1b0, building);
            field_1b0->FUN_0042e850(&field_1b4, &direction, flies() ? 2 : -1);
            if (field_f8 == 0x21) {
                FUN_00535bf0(0x22);
            } else if (gives()) {
                field_198->FUN_0045c000();
                FUN_00535bf0(0x1e);
            }
            return 1;
        }
        return 0;
    }
    field_1b0->FUN_0042e850(&field_1b4, &direction, flies() ? 2 : -1);
    return 1;
}

// --- what a script asks of it -------------------------------------------------

int Class_0072de08::FUN_0045b620()
{
    return field_1a4 != 0;
}

void Class_0072de08::FUN_0045b630(Type_004127b0 *out)
{
    out->field_0 = high_byte(field_1a8.field_0);
    out->field_2 = high_byte(field_1a8.field_2);
    out->field_4 = field_1a8.field_4 >> 13;
}

int Class_0072de08::FUN_0045b660()
{
    return field_1b0 != 0;
}

void Class_0072de08::FUN_0045b670(Type_004127b0 *out)
{
    out->field_0 = high_byte(field_1b4.field_0);
    out->field_2 = high_byte(field_1b4.field_2);
    out->field_4 = field_1b4.field_4 >> 13;
}

void Class_0072de08::FUN_0045b6c0()
{
    FUN_00535e10(0x10);
}

void Class_0072de08::FUN_0045b6f0()
{
    FUN_00535e10(0x11);
}

void Class_0072de08::FUN_0045b730(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z))
        FUN_00535ef0(0x12, x, y, z);
}

int Class_0072de08::FUN_0045b790()
{
    return field_f8 == 0x1f || field_f8 == 0x27 || field_f8 == 0x19 || field_f8 == 0x1a
        || field_f8 == 0x1b || field_f8 == 0x1c || field_f8 == 0x1d || field_f8 == 0x1e;
}

int Class_0072de08::FUN_0045b7f0()
{
    return field_f8 == 0x20 || field_f8 == 0x28 || field_f8 == 0x21 || field_f8 == 0x22
        || field_f8 == 0x23 || field_f8 == 0x24 || field_f8 == 0x25 || field_f8 == 0x26;
}

int Class_0072de08::FUN_0045b850()
{
    return field_198->FUN_0049bd90_s202();
}

int Class_0072de08::FUN_0045b880(Class_0072c744 *building)
{
    if (building)
        return FUN_0045b280(building);
    clear(field_1a4, DAT_0072de04);
    return 0;
}

Class_0072c744 *Class_0072de08::FUN_0045b900()
{
    if (field_1a4) {
        if (field_1a4->field_4 & 2)
            return field_1a4;
        clear(field_1a4, DAT_0072de04);
    }
    return 0;
}

int Class_0072de08::FUN_0045b980()
{
    if (field_1a4)
        return high_byte(field_1a8.field_0);
    return 0;
}

int Class_0072de08::FUN_0045b9c0()
{
    if (field_1a4)
        return high_byte(field_1a8.field_2);
    return 0;
}

int Class_0072de08::FUN_0045ba00()
{
    if (field_1a4)
        return field_1a8.field_4 >> 13;
    return 0;
}

int Class_0072de08::FUN_0045ba40(Class_0072c744 *building)
{
    if (building)
        return FUN_0045b450(building);
    clear(field_1b0, DAT_0072de04);
    return 0;
}

Class_0072c744 *Class_0072de08::FUN_0045bac0()
{
    if (field_1b0) {
        if (field_1b0->field_4 & 2)
            return field_1b0;
        clear(field_1b0, DAT_0072de04);
    }
    return 0;
}

int Class_0072de08::FUN_0045bb40()
{
    if (field_1b0)
        return high_byte(field_1b4.field_0);
    return 0;
}

int Class_0072de08::FUN_0045bb80()
{
    if (field_1b0)
        return high_byte(field_1b4.field_2);
    return 0;
}

int Class_0072de08::FUN_0045bbc0()
{
    if (field_1b0)
        return field_1b4.field_4 >> 13;
    return 0;
}

int Class_0072de08::FUN_0045bc10(int x, int y, int z)
{
    if (FUN_00414dc0(x, y, z)) {
        Held<Class_0073d150> found(0, 0);
        FUN_00549010(x, y, z, &found.field_0);
        if (found.field_0 && is_load(found.field_0)) {
            int facing;
            ((Class_00733060 *)found.field_0)->FUN_004bfb40(&DAT_0075f368, flies(), &facing);
            return high_byte(DAT_0075f368.field_0);
        }
    }
    return 0;
}

int Class_0072de08::FUN_0045bd60(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    return high_byte(DAT_0075f368.field_2);
}

int Class_0072de08::FUN_0045bdc0(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    return DAT_0075f368.field_4 >> 13;
}

Class_0072c744 *Class_0072de08::FUN_0045be10()
{
    Class_0072c744 *building = FUN_00412f80(9);
    return building && has_dock(building) ? building : 0;
}

Class_0072c744 *Class_0072de08::FUN_0045be50()
{
    Class_0072c744 *building = FUN_00412f80(10);
    return building && has_dock(building) ? building : 0;
}

Class_0072c744 *Class_0072de08::FUN_0045be90()
{
    Class_0072c744 *building = FUN_00412f80(11);
    return building && has_dock(building) ? building : 0;
}

Class_0073d150 *Class_0072de08::FUN_0045bed0()
{
    return FUN_00414990(FUN_0049bd90());
}

// --- the mount it carries with -------------------------------------------------

Held<Class_00730aec> Class_0072e3d8::FUN_0045c140()
{
    if (FUN_005463a0_s33(0)) {
        Held<Class_00730aec> load(FUN_005463a0_s33(0));
        FUN_005463a0_s35(0);
        return load;
    }
    return Held<Class_00730aec>(DAT_0072de04, 0);
}

void Class_0072e3d8::FUN_0045c1c0(Class_00730aec *load)
{
    load->field_2a = 0;
    FUN_00630160_s34(load, 0);
}

// An action copied, its object held
Type_00535210 &Type_00535210::FUN_0043bc50(const Type_00535210 &other)
{
    field_0 = other.field_0;
    field_2 = other.field_2;
    field_4 = other.field_4;
    field_6 = other.field_6;
    field_8 = other.field_8;
    field_a = other.field_a;
    field_c = other.field_c;
    field_e = other.field_e;
    hold(field_10.field_0, other.field_10.field_0);
    return *this;
}
