// The vehicles that repair, capture and paint (Class_007355e0, src/repair.h)
// and the part they do it with: the actions taken up, and the tick that does
// them, by state.
#include <windows.h>
#include "repair.h"
#include "building.h"
#include "mesh.h"
#include "player.h"
#include "production.h"
#include "serial.h"

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_007355dc = 0;

// The tile slot 217 found, which 218 and 219 return the rest of
extern "C" Type_004127b0 DAT_00781468;

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(Class_00735148 *part, int frame)
{
    if (frame < part->field_14->frames(2))
        part->field_34[2] = (BYTE)frame;
}

// A unit or a building that's there: bits 1 and 2 of +4
static __forceinline int is_there(Class_0072b6fc *object)
{
    return (object->FUN_00404110() & 0x101) == 0x101 && object->field_4 & 2
        && object->field_4 & 4;
}

static __forceinline int is_building(Class_0073d150 *object)
{
    return (object->FUN_00404110() & 0x10101) == 0x10101;
}

static __forceinline int is_vehicle(Class_0073d150 *object)
{
    return (object->FUN_00404110() & 0xc00101) == 0xc00101;
}

static __forceinline void hold(Class_00735148 *&slot, Class_00730aec *object)
{
    Class_0073d150 *old = slot;
    slot = (Class_00735148 *)object;
    if (object)
        ++object->field_8;
    if (old)
        old->give_up();
}

// --- the part ---------------------------------------------------------------

Class_00735148 *Class_00735148::FUN_0052e2e0()
{
    FUN_0045dac0();
    set_vftable(this, &vftable);
    field_6c = 1;
    field_6d = 0;
    return this;
}

int Class_00735148::FUN_0052e300()
{
    return field_10[0x4c / 4] & 0x1;
}

int Class_00735148::FUN_0052e310()
{
    return field_10[0x4c / 4] & 0x2;
}

int Class_00735148::FUN_0052e320()
{
    return field_10[0x4c / 4] & 0x4;
}

int Class_00735148::FUN_0052e330()
{
    return field_10[0x4c / 4] & 0x8;
}

int Class_00735148::LS_0052ee80()
{
    return field_10[0x4c / 4] & 0x40;
}

int Class_00735148::LS_0052ee90()
{
    return field_10[0x4c / 4] & 0x80;
}

int Class_00735148::FUN_0052e340()
{
    return field_10[0x4c / 4] & 0x10;
}

Class_00735148 *Class_00735148::FUN_0052e350(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0045dba0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00735148::FUN_0052e380(Class_0073d078 *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_68);
    read_value(stream, field_6c);
    read_value(stream, field_6d);
    return 1;
}

int Class_00735148::FUN_0052e3e0(Class_0073d078 *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_68);
    write_value(stream, field_6c);
    write_value(stream, field_6d);
    return 1;
}

int Class_00735148::FUN_0052e450(int a)
{
    if (!FUN_0045e7d0(a))
        return 0;
    if (field_6d & 1 && FUN_0045e980())
        field_6d &= ~1;
    return 1;
}

void Class_00735148::FUN_0052e490()
{
    field_68 = field_10[0x7c / 4] - field_10[0x78 / 4];
    show_frame(this, field_10[0x78 / 4]);
    field_6c = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e4d0()
{
    field_68 = field_10[0x84 / 4] - field_10[0x80 / 4];
    show_frame(this, field_10[0x80 / 4]);
    field_6c = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e510()
{
    int from = field_10[0x88 / 4];
    int to = field_10[0x8c / 4];
    show_frame(this, from);
    if (from < to) {
        field_6c = 1;
        field_68 = to - from;
    } else {
        field_6c = -1;
        field_68 = from - to;
    }
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e560()
{
    field_68 = field_10[0x94 / 4] - field_10[0x90 / 4];
    show_frame(this, field_10[0x90 / 4]);
    field_6c = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e5b0()
{
    field_68 = field_10[0x9c / 4] - field_10[0x98 / 4];
    show_frame(this, field_10[0x98 / 4]);
    field_6c = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e600()
{
    int from = field_10[0xa0 / 4];
    int to = field_10[0xa4 / 4];
    show_frame(this, from);
    if (from < to) {
        field_6c = 1;
        field_68 = to - from;
    } else {
        field_6c = -1;
        field_68 = from - to;
    }
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e660()
{
    field_68 = field_10[0xac / 4] - field_10[0xa8 / 4];
    show_frame(this, field_10[0xa8 / 4]);
    field_6c = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e6b0()
{
    field_68 = field_10[0xb4 / 4] - field_10[0xb0 / 4];
    show_frame(this, field_10[0xb0 / 4]);
    field_6c = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e700()
{
    int from = field_10[0xb8 / 4];
    int to = field_10[0xbc / 4];
    show_frame(this, from);
    if (from < to) {
        field_6c = 1;
        field_68 = to - from;
    } else {
        field_6c = -1;
        field_68 = from - to;
    }
    FUN_00477830(0x10);
}

int Class_00735148::FUN_0052e760()
{
    if (field_68 > 0) {
        field_68--;
        show_frame(this, field_34[2] + field_6c);
        return 1;
    }
    FUN_00477880(0x10);
    return 0;
}

int Class_00735148::FUN_0052e7b0(int heading)
{
    if (!field_5c) {
        int turn = (BYTE)(heading - FUN_0045e660());
        signed char off = turn - field_56;
        return (BYTE)(off < 0 ? -off : off) <= field_58 - 3;
    }
    return 1;
}

int Class_00735148::FUN_0052e800(int heading)
{
    Type_006ff9e0 to;
    Type_006ff9e0 from;
    to.field_0 = 0;
    to.field_1 = 0;
    to.field_2 = 0;
    from.field_0 = 0;
    from.field_1 = 0;
    from.field_2 = 0;
    field_6d &= ~1;
    to.field_0 = heading;
    from.field_0 = FUN_0045e640();
    return Class_0072f50c::FUN_0045e810(&from, &to);
}

void Class_00735148::FUN_0052e850()
{
    field_6d |= 1;
}

// --- the vehicle ------------------------------------------------------------

extern "C" void __cdecl FUN_0052e860()
{
    DAT_00781468.copy(Type_004127b0(0, 0, 0));
}

Class_007355e0 *Class_007355e0::FUN_0052e880()
{
    FUN_004a59b0();
    field_198 = 0;
    field_1a0 = 0;
    field_1aa.copy(Type_004127b0(0, 0, 0));
    set_vftable(this, &vftable);
    field_c2 |= 2;
    field_1a4 = 0;
    field_1b4 = 0;
    field_1b8 = 0;
    field_1a6 = 0;
    field_1b1 = 0;
    field_19c = 7;
    return this;
}

Class_007355e0 *Class_007355e0::FUN_0052e8f0(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_1a0);
    let_go(field_198);
    FUN_004a5b60();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_007355e0::FUN_0052e980(Class_0073d078 *stream)
{
    if (!FUN_004a6ff0(stream))
        return 0;
    let_go(field_198);
    field_198 = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_198);
    read_value(stream, field_19c);
    let_go(field_1a0);
    field_1a0 = 0;
    stream->FUN_006ef240(&field_1a0);
    read_value(stream, field_1a4);
    int number;
    read_value(stream, number);
    field_1a6 = (short)number;
    read_value(stream, field_1a8);
    if (!field_1aa.FUN_006ff8e0(stream))
        stream->field_8 = 2;
    read_value(stream, field_1b0);
    read_value(stream, field_1b1);
    read_value(stream, field_1b4);
    read_value(stream, field_1b8);
    return 1;
}

int Class_007355e0::FUN_0052eaf0(Class_0073d078 *stream)
{
    if (!FUN_004a7400(stream))
        return 0;
    stream->FUN_006ef0b0(field_198);
    write_value(stream, field_19c);
    stream->FUN_006ef0b0(field_1a0);
    write_value(stream, field_1a4);
    write_value(stream, (int)field_1a6);
    write_value(stream, field_1a8);
    if (!field_1aa.FUN_006ff930(stream))
        stream->field_8 = 2;
    write_value(stream, field_1b0);
    write_value(stream, field_1b1);
    write_value(stream, field_1b4);
    write_value(stream, field_1b8);
    return 1;
}

void Class_007355e0::FUN_0052ec20()
{
    clear(field_1a0, DAT_007355dc);
    FUN_004a6ef0();
}

void Class_007355e0::FUN_0052ec70(Class_0073a940 *level)
{
    FUN_004a6f70(level);
    if (field_1a0
        && ((Class_00730aec *)field_1a0)->FUN_00477690()->FUN_004c82b0() == level)
        clear(field_1a0, DAT_007355dc);
}

void Class_007355e0::FUN_0052ece0()
{
    FUN_0052ed10();
    field_1a8 = (BYTE)FUN_0049bd90_s81();
    FUN_005358a0();
}

void Class_007355e0::FUN_0052ed10()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *mount = FUN_005463a0(i);
        if (!mount)
            continue;
        if ((mount->FUN_00404110() & 0x202) == 0x202) {
            hold(field_198, mount);
            return;
        }
        mount = mount->FUN_005463a0(i);
        if (mount && (mount->FUN_00404110() & 0x202) == 0x202) {
            hold(field_198, mount);
            return;
        }
    }
}

void Class_007355e0::FUN_0052ede0(int *cursors)
{
    FUN_004a9160(cursors);
    if (field_198->FUN_0049bd90_s228()) {
        cursors[9] = 11;
        cursors[10] = 11;
        cursors[11] = 11;
        cursors[12] = 11;
    }
    if (field_198->FUN_0049bd90_s230()) {
        cursors[19] = 12;
        cursors[20] = 12;
        cursors[21] = 12;
        cursors[22] = 12;
        cursors[15] = 12;
        cursors[16] = 12;
    }
    if (field_198->FUN_0049bd90_s231()) {
        cursors[28] = 12;
        cursors[26] = 12;
    }
    if (field_198->FUN_0049bd90_s229()) {
        cursors[24] = 11;
        cursors[31] = 11;
        cursors[32] = 11;
        cursors[35] = 11;
        cursors[37] = 11;
        cursors[39] = 11;
        cursors[41] = 11;
        cursors[43] = 11;
        cursors[45] = 11;
        cursors[47] = 11;
        cursors[49] = 11;
        cursors[51] = 11;
        cursors[53] = 11;
    }
    if (field_198->LS_00557310_s244()) {
        cursors[17] = 12;
        cursors[18] = 12;
        cursors[13] = 12;
        cursors[14] = 12;
    }
    if (field_198->LS_00557310_s245()) {
        cursors[27] = 12;
        cursors[25] = 12;
    }
}

void Class_007355e0::FUN_0052ee40(Class_00733b90 *part, int b)
{
    Class_00733b90 *own = FUN_00477690();
    if (!own->is_friend(part))
        FUN_00530850(1);
    FUN_004a7e20(part, b);
}

// A record's name put together: UTF-16, whatever src/production.h says of it yet
static __forceinline LSType_00715ff0 *name_of(LSType_00715ff0 *out, const Class_00732cc0 *record)
{
    return FUN_0052b650(out, record);
}

// The object made what its player could build now; if its name was the one put
// together of what it was, it's put together again
__forceinline void Class_007355e0::better(Class_0072b6fc *object)
{
    Class_00732cc0 before;
    before.FUN_004b92c0(object);
    if (field_19c & 2)
        ((Class_0072b6fc *)field_1a0)->FUN_00411ce0();
    if (field_19c & 4)
        ((Class_0072b6fc *)field_1a0)->FUN_00411b10();
    if (field_19c & 1)
        ((Class_0072b6fc *)field_1a0)->FUN_004113b0();
    if (field_19c & 3 && (field_1a0->FUN_00404110() & 0x400101) == 0x400101) {
        const WCHAR *text = ((Class_0073619c *)field_1a0)->field_118.field_0->field_c;
        LSType_00715ff0 name;
        const LSType_00715ff0 *made = name_of(&name, &before);
        int same = made->is(text);
        name.release();
        if (same) {
            Class_0073619c *unit = (Class_0073619c *)field_1a0;
            Class_00732cc0 now;
            LSType_00715ff0 now_name;
            share(unit->field_118, *name_of(&now_name, now.FUN_004b92c0(unit)));
            now_name.release();
            now.FUN_004b9460();
        }
    }
    clear(field_1a0, DAT_007355dc);
    before.FUN_004b9460();
}

// Whether the object it works on is still there, with a player and in its level
__forceinline int Class_007355e0::has_object()
{
    Class_0072b6fc *object = (Class_0072b6fc *)field_1a0;
    if (!object || !(object->field_4 & 2) || !(object->field_4 & 4) || !object->FUN_00477690())
        return 0;
    Class_0072b6fc *same = (Class_0072b6fc *)field_1a0;
    Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
    return same->FUN_00477690()->FUN_004c82b0() == level;
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// Whether it's disabled or damaged
static __forceinline int needs_repair(Class_0072b6fc *object)
{
    return object->field_4 & 8 || object->field_3c < object->FUN_005463b0_s49();
}

// Whether a position is still in the tile it works on
static __forceinline int in_tile(const Type_004127b0 &position, const Type_004127b0 &tile)
{
    return tile.field_0 == position.field_0 >> 8 && tile.field_2 == position.field_2 >> 8
        && tile.field_4 == position.field_4 >> 13;
}

// Whether it can work on an object from where it is
__forceinline int Class_007355e0::reaches(Class_0072b6fc *object)
{
    return (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
        && object->FUN_0054a3e0(tile_x(), tile_y(), layer());
}

// Whether its part can capture an object: a disabled one, or with two others of
// the part's values one that isn't
__forceinline int Class_007355e0::captures(Class_0072b6fc *object)
{
    if (object->field_4 & 8)
        return is_vehicle(object) && field_198->FUN_0049bd90_s230()
            || is_building(object) && field_198->FUN_0049bd90_s231();
    return is_vehicle(object) && field_198->LS_00557310_s244()
        || is_building(object) && field_198->LS_00557310_s245();
}

// The object moved: followed (field_1b4) if it can be worked on from here,
// or let go of
__forceinline void Class_007355e0::follow(Class_0072b6fc *object)
{
    if (reaches(object)) {
        field_1b4 = 1;
    } else {
        clear(field_1a0, DAT_007355dc);
        field_1b4 = 0;
    }
}

// The part's animation, by what it does, run back
__forceinline void Class_007355e0::draw_in()
{
    if (field_1a4 == 1 || field_1a4 == 4)
        field_198->FUN_0052e510();
    else if (field_1a4 == 2)
        field_198->FUN_0052e600();
    else
        field_198->FUN_0052e700();
}

int Class_007355e0::FUN_0052ee90()
{
    if (FUN_004a7ef0())
        return 1;
    switch (field_f8) {
    case 42:
        if (has_object()) {
            if (field_1a4 == 1 || field_1a4 == 4)
                ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
                    (field_198->field_10[0x7c / 4] - field_198->field_10[0x78 / 4]) * 2 + 40);
            else if (field_1a4 == 3)
                ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
                    (field_198->field_10[0xac / 4] - field_198->field_10[0xa8 / 4]) * 2 + 40);
            Type_004127b0 position(0, 0, 0);
            position.FUN_00413220(&((Class_0072b6fc *)field_1a0)->field_24);
            field_1aa.field_0 = position.field_0 >> 8;
            field_1aa.field_2 = position.field_2 >> 8;
            field_1aa.field_4 = position.field_4 >> 13;
            field_1b0 = ((Class_0072b6fc *)field_1a0)->FUN_0054b2a0(tile_x(), tile_y(), layer());
            if (field_198->FUN_0052e7b0(field_1b0)) {
                FUN_00535bb0(45);
                return 1;
            }
            FUN_004a9070(field_1b0 - field_198->field_57 & 0xe0);
            FUN_00535bb0(43);
            return 1;
        }
        clear(field_1a0, DAT_007355dc);
        field_1a4 = 0;
        field_198->FUN_0052e850();
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    case 43:
    case 44:
        if (FUN_004a90d0())
            return 1;
        if (field_f8 == 43) {
            FUN_00535bb0(45);
            return 1;
        }
    case 53:
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    case 45:
        if (field_198->FUN_0052e800(field_1b0)) {
            if (field_1a4 == 1 || field_1a4 == 4)
                field_198->FUN_0052e490();
            else if (field_1a4 == 2)
                field_198->FUN_0052e560();
            else
                field_198->FUN_0052e660();
            FUN_00535bb0(46);
        } else {
            FUN_00535bb0(45);
        }
        return 1;
    case 46:
        if (field_198->FUN_0052e760())
            return 1;
        if (field_1a4 == 1) {
            if (field_1a0)
                ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
                    field_198->field_10[0x84 / 4] - field_198->field_10[0x80 / 4] + 10);
            field_198->FUN_0052e4d0();
            field_1a6 = (short)field_198->field_10[0x58 / 4];
            field_1b4 = 0;
            FUN_00535bb0(47);
        } else if (field_1a4 == 2) {
            field_198->FUN_0052e5b0();
            if (field_1a0 && !(field_1a0->field_4 >> 3 & 1)
                && (field_198->LS_00557310_s245() || field_198->LS_00557310_s244()))
                field_1a6 = (short)(is_building(field_1a0) ? field_198->field_10[0x68 / 4]
                                                           : field_198->field_10[0x64 / 4]);
            else
                field_1a6 = (short)(is_building(field_1a0) ? field_198->field_10[0x60 / 4]
                                                           : field_198->field_10[0x5c / 4]);
            FUN_00535bb0(48);
        } else if (field_1a4 == 3) {
            int time = field_1a0 && is_building(field_1a0) ? field_198->field_10[0x70 / 4]
                                                           : field_198->field_10[0x6c / 4];
            if (field_1a0)
                ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
                    time
                    + magnitude(field_198->field_10[0xbc / 4] - field_198->field_10[0xb8 / 4]));
            field_198->FUN_0052e6b0();
            field_1a6 = (short)time;
            field_1b4 = 0;
            FUN_00535bb0(49);
        } else {
            if (field_1a0)
                ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
                    field_198->field_10[0x74 / 4]
                    + magnitude(field_198->field_10[0x8c / 4] - field_198->field_10[0x88 / 4]));
            field_198->FUN_0052e4d0();
            field_1a6 = (short)field_198->field_10[0x74 / 4];
            field_1b4 = 0;
            FUN_00535bb0(50);
        }
        return 1;
    case 47:                            // repairs it, a part of it each time
        if (!field_1b4 && --field_1a6 <= 0) {
            field_1a6 = (short)field_198->field_10[0x58 / 4];
            if (has_object()) {
                Class_0072b6fc *object = (Class_0072b6fc *)field_1a0;
                if (needs_repair(object)) {
                    object = (Class_0072b6fc *)field_1a0;
                    if (in_tile(object->field_24, field_1aa)) {
                        field_1b8 = !field_1b8;
                        if (object->FUN_0040ff20((WORD)field_198->field_10[0x50 / 4],
                                                 field_198->field_10[0x54 / 4], field_1b8))
                            clear(field_1a0, DAT_007355dc);
                    } else {
                        follow(object);
                    }
                } else {
                    clear(field_1a0, DAT_007355dc);
                }
            } else {
                clear(field_1a0, DAT_007355dc);
            }
        }
        if (field_198->FUN_0052e760())
            return 1;
        if (!field_1a0) {
            field_198->FUN_0052e510();
            FUN_00535bb0(51);
            return 1;
        }
        if (!field_1b4) {
            field_198->FUN_0052e4d0();
            ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
                field_198->field_10[0x84 / 4] - field_198->field_10[0x80 / 4] + 10);
            FUN_00535bb0(47);
            return 1;
        }
        field_198->FUN_0052e510();
        ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
            magnitude(field_198->field_10[0x8c / 4] - field_198->field_10[0x88 / 4]) * 2);
        FUN_00535bb0(52);
        return 1;
    case 48:                            // captures it
        if (has_object()) {
            Class_0072b6fc *object = (Class_0072b6fc *)field_1a0;
            if (object->field_4 & 8 || field_198->LS_00557310_s244()
                || field_198->LS_00557310_s245()) {
                if (field_1a6 > 0) {
                    field_1a6--;
                } else {
                    object->ChangePlayer(FUN_00477690(), 0);
                    if (field_1a0->field_4 & 8)
                        ((Class_0072b6fc *)field_1a0)->FUN_00410200();
                    clear(field_1a0, DAT_007355dc);
                }
            } else {
                clear(field_1a0, DAT_007355dc);
            }
        } else {
            clear(field_1a0, DAT_007355dc);
        }
        if (field_198->FUN_0052e760())
            return 1;
        if (field_1a0) {
            field_198->FUN_0052e5b0();
            FUN_00535bb0(48);
        } else {
            field_198->FUN_0052e600();
            FUN_00535bb0(51);
        }
        return 1;
    case 49:                            // paints it
        if (!field_1b4) {
            if (has_object()) {
                Class_0072b6fc *object = (Class_0072b6fc *)field_1a0;
                if (in_tile(object->field_24, field_1aa)) {
                    if (field_1a6 > 0) {
                        field_1a6--;
                    } else {
                        object->FUN_0040deb0(field_1b1);
                        clear(field_1a0, DAT_007355dc);
                    }
                } else {
                    follow(object);
                }
            } else {
                clear(field_1a0, DAT_007355dc);
            }
        }
        if (field_198->FUN_0052e760())
            return 1;
        if (!field_1a0) {
            field_198->FUN_0052e700();
            FUN_00535bb0(51);
            return 1;
        }
        if (!field_1b4) {
            field_198->FUN_0052e6b0();
            FUN_00535bb0(49);
            return 1;
        }
        field_198->FUN_0052e700();
        ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
            magnitude(field_198->field_10[0xbc / 4] - field_198->field_10[0xb8 / 4]) * 2);
        FUN_00535bb0(52);
        return 1;
    case 50:                            // betters it
        if (!field_1b4) {
            if (has_object()) {
                Class_0072b6fc *object = (Class_0072b6fc *)field_1a0;
                if (in_tile(object->field_24, field_1aa)) {
                    if (field_1a6 > 0) {
                        field_1a6--;
                    } else {
                        better(object);
                    }
                } else {
                    follow(object);
                }
            } else {
                clear(field_1a0, DAT_007355dc);
            }
        }
        if (field_198->FUN_0052e760())
            return 1;
        if (!field_1a0) {
            field_198->FUN_0052e510();
            FUN_00535bb0(51);
            return 1;
        }
        if (!field_1b4) {
            field_198->FUN_0052e4d0();
            FUN_00535bb0(50);
            return 1;
        }
        field_198->FUN_0052e510();
        ((Class_0072b6fc *)field_1a0)->FUN_005463a0_s342(
            magnitude(field_198->field_10[0x8c / 4] - field_198->field_10[0x88 / 4]) * 2);
        FUN_00535bb0(52);
        return 1;
    case 51:
    case 52:
        if (field_198->FUN_0052e760())
            return 1;
        field_198->FUN_0052e850();
        if (field_f8 == 51) {
            FUN_00536610(1);
            FUN_00535bb0(0);
        } else {
            FUN_00535bb0(42);
        }
        return 1;
    }
    return 0;
}

void Class_007355e0::FUN_0052fea0()
{
    int action = field_100.field_0;
    if (action >= 19 && action <= 22) {
        if (field_f8 == 0 || field_f8 > 41 && field_f8 <= 53)
            FUN_0052fef0();
        else
            FUN_004a8980();
    } else {
        if (field_f8 >= 42 && field_f8 <= 53)
            FUN_00530850(0);
        else
            FUN_004a8980();
    }
}

// Taken up on an object: its part drawn in first if it's out
__forceinline void Class_007355e0::take_up(Class_0073d150 *object, BYTE what)
{
    FUN_00536610(0);
    if (is_out()) {
        draw_in();
        FUN_00535bf0(52);
    } else {
        FUN_00535bf0(42);
    }
    hold(field_1a0, object);
    field_1a4 = what;
}

// Or not: what it did ends
__forceinline void Class_007355e0::refuse()
{
    field_198->FUN_0052e850();
    if (is_out()) {
        draw_in();
        FUN_00536610(0);
        FUN_00535bf0(51);
    } else {
        FUN_00536610(1);
        FUN_00535bf0(0);
    }
    field_1a4 = 0;
}

void Class_007355e0::FUN_0052fef0()
{
    Type_00535210 action;
    start(action.field_10.field_0, 0);
    action.FUN_0043bc50(field_100);
    field_100.field_0 = 0;
    clear(field_100.field_10.field_0, DAT_007355dc);
    Class_0072b6fc *&object = (Class_0072b6fc *&)action.field_10.field_0;
    BYTE what = 0;
    switch (action.field_0) {
    case 19:
        if (object && (object->FUN_00404110() & 0x101) == 0x101 && object != this
            && FUN_00477690()->is_friend(object->FUN_00477690())
            && needs_repair(object)
            && (is_building(object) && field_198->FUN_0049bd90_s229()
                || field_198->FUN_0049bd90_s228())
            && reaches(object))
            what = 1;
        break;
    case 20:
        if (object && (object->FUN_00404110() & 0x101) == 0x101 && object != this
            && (FUN_00477690()->is_enemy(object->FUN_00477690())
                || FUN_00477690()->is_neutral(object->FUN_00477690()))
            && captures(object)
            && reaches(object))
            what = 2;
        break;
    case 21:
        if (object && (object->FUN_00404110() & 0x101) == 0x101 && object != this
            && FUN_00477690()->is_friend(object->FUN_00477690())
            && field_198->FUN_0049bd90_s232() && action.field_e < player_count()
            && reaches(object))
            what = 3;
        break;
    case 22:
        if (object && FUN_005463a0_s237(object) && reaches(object))
            what = 4;
        break;
    default:
        release(action.field_10.field_0);
        return;
    }
    if (what) {
        take_up(object, what);
        if (what == 3)
            field_1b1 = (BYTE)action.field_e;
    } else {
        refuse();
    }
    release(action.field_10.field_0);
}

void Class_007355e0::FUN_00530850(int done)
{
    field_198->FUN_0052e850();
    switch (field_f8) {
    case 42:
    case 45:
        FUN_00535bf0(53);
        break;
    case 43:
        FUN_00535bf0(44);
        break;
    case 46:
    case 47:
    case 48:
    case 49:
    case 50:
        if (field_1a4 == 1 || field_1a4 == 4)
            field_198->FUN_0052e510();
        else if (field_1a4 == 2)
            field_198->FUN_0052e600();
        else
            field_198->FUN_0052e700();
    case 52:
        FUN_00535bf0(51);
        break;
    }
    if (done)
        field_1a4 = 0;
}

void Class_007355e0::FUN_00530900()
{
    FUN_004a8f40();
    FUN_00530850(1);
    clear(field_1a0, DAT_007355dc);
}

// --- what the scripts ask ---------------------------------------------------

void Class_007355e0::FUN_00530cc0(Class_0073d150 *object)
{
    FUN_00535e80(19, object);
}

void Class_007355e0::FUN_00530d00(Class_0073d150 *object)
{
    FUN_00535e80(20, object);
}

void Class_007355e0::FUN_00530d40(Class_0073d150 *object, WORD color)
{
    FUN_00535eb0(21, object, color);
}

void Class_007355e0::FUN_00530d80(Class_0073d150 *object)
{
    FUN_00535e80(22, object);
}

int Class_007355e0::FUN_00530dc0()
{
    return field_1a4 == 1 && (is_working() || field_f8 == 47 || is_ending());
}

int Class_007355e0::FUN_00530e20()
{
    return field_1a4 == 2 && (is_working() || field_f8 == 48 || is_ending());
}

int Class_007355e0::FUN_00530e80()
{
    return field_1a4 == 3 && (is_working() || field_f8 == 49 || is_ending());
}

int Class_007355e0::FUN_00530ee0()
{
    return field_1a4 == 4 && (is_working() || field_f8 == 50 || is_ending());
}

int Class_007355e0::FUN_00530f40()
{
    return field_198->FUN_0049bd90_s228();
}

int Class_007355e0::FUN_00530f70()
{
    return field_198->FUN_0049bd90_s229();
}

int Class_007355e0::FUN_00530fa0()
{
    return field_198->FUN_0049bd90_s230();
}

int Class_007355e0::FUN_00530fd0()
{
    return field_198->FUN_0049bd90_s231();
}

int Class_007355e0::FUN_00531000()
{
    return field_198->FUN_0049bd90_s232();
}

int Class_007355e0::FUN_00531030()
{
    return field_198->field_10[0x4c / 4] & 0x20;
}

int Class_007355e0::FUN_00531060(Class_0072b6fc *object)
{
    if (!object || !is_there(object))
        return 0;
    Class_00733b90 *part = object->FUN_00477690();
    if (!FUN_00477690()->is_friend(part))
        return 0;
    if (object == this)
        return 0;
    if (!(object->field_4 & 8) && object->field_3c >= object->FUN_005463b0_s49())
        return 0;
    if (is_building(object) && field_198->FUN_0049bd90_s229()
        || field_198->FUN_0049bd90_s228())
        return 1;
    return 0;
}

int Class_007355e0::FUN_00531160(Class_0072b6fc *object)
{
    if (!object || !is_there(object))
        return 0;
    Class_00733b90 *part = object->FUN_00477690();
    if (!FUN_00477690()->is_enemy(part)) {
        part = object->FUN_00477690();
        if (!FUN_00477690()->is_neutral(part))
            return 0;
    }
    if (object == this)
        return 0;
    if (captures(object))
        return 1;
    return 0;
}

int Class_007355e0::FUN_00531280(Class_0072b6fc *object)
{
    if (!object || !is_there(object))
        return 0;
    Class_00733b90 *part = object->FUN_00477690();
    if (!FUN_00477690()->is_friend(part))
        return 0;
    if (object != this && field_198->FUN_0049bd90_s232())
        return 1;
    return 0;
}

int Class_007355e0::FUN_00531330(Class_0072b6fc *object)
{
    if (!(field_198->field_10[0x4c / 4] & 0x20) || !object || !is_there(object))
        return 0;
    WORD player = FUN_00477690()->field_8->field_30;
    if (player != object->FUN_00477690()->field_8->field_30)
        return 0;
    if (object == this)
        return 0;
    if (field_19c & 1 && object->FUN_00411280()
        || field_19c & 2 && object->FUN_00411330()
        || field_19c & 4 && object->FUN_00410c90())
        return 1;
    return 0;
}

int Class_007355e0::FUN_00531410(Class_0072b6fc *object)
{
    if (object && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46()))
        return object->FUN_0054a3e0(tile_x(), tile_y(), layer());
    return 0;
}

int Class_007355e0::FUN_005314a0(Class_0072b6fc *object, int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    if (!object || object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46())
        return 0;
    return object->FUN_0054a3e0(x, y, z);
}

int Class_007355e0::FUN_00531520(Class_0072b6fc *object)
{
    if (object) {
        int a, b, c, d;
        if (is_building(object))
            ((Class_0072c744 *)object)->FUN_00429e00(high_byte(object->field_24.field_0),
                high_byte(object->field_24.field_2), object->field_2a, &a, &b, &c, &d);
        else
            a = b = c = d = -1;
        if (!object->FUN_0054a610(&field_24, field_10[0x98 / 4] >> 3 & 7, a, b, c, d,
                                  &DAT_00781468)) {
            DAT_00781468.copy(object->field_24);
            DAT_00781468.field_0 = DAT_00781468.field_0 >> 8;
            DAT_00781468.field_2 = DAT_00781468.field_2 >> 8;
            DAT_00781468.field_4 = DAT_00781468.field_4 >> 13;
        }
    } else {
        DAT_00781468.field_0 = tile_x();
        DAT_00781468.field_2 = tile_y();
        DAT_00781468.field_4 = layer();
    }
    return DAT_00781468.field_0;
}

int Class_007355e0::FUN_00531670(Class_0072b6fc *object)
{
    return DAT_00781468.field_2;
}

int Class_007355e0::FUN_005316a0(Class_0072b6fc *object)
{
    return (WORD)DAT_00781468.field_4;
}

int Class_007355e0::FUN_005316d0(int color)
{
    if (!field_198->FUN_0049bd90_s232() || color >= player_count())
        return 0;
    field_1a8 = (BYTE)color;
    return 1;
}

void Class_007355e0::FUN_00531750(int off)
{
    if (!off)
        field_19c |= 1;
    else
        field_19c &= ~1;
}

void Class_007355e0::FUN_005317a0(int off)
{
    if (!off)
        field_19c |= 2;
    else
        field_19c &= ~2;
}

void Class_007355e0::FUN_005317f0(int off)
{
    if (!off)
        field_19c |= 4;
    else
        field_19c &= ~4;
}
