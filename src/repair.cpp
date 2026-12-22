// The vehicles that repair, capture and paint (Class_007355e0, src/repair.h)
// and the part they do it with. The tick that does it (0x52ee90) and the
// actions taken up (0x52fef0) aren't here.
#include <windows.h>
#include "repair.h"
#include "building.h"
#include "mesh.h"
#include "player.h"
#include "serial.h"

// The null object this file's functions store in a slot they clear: 0
extern "C" Class_0073d150 *const DAT_007355dc;

// The tile slot 217 found, which 218 and 219 return the rest of
extern "C" Type_004127b0 DAT_00781468;

// A frame of the mesh's third animation, unless it hasn't that many
static __forceinline void show_frame(Class_00735148 *part, int frame)
{
    if (frame < part->field_14->frames(2))
        part->field_3c[2] = (BYTE)frame;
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
    field_74 = 1;
    field_75 = 0;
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
    read_value(stream, field_70);
    read_value(stream, field_74);
    read_value(stream, field_75);
    return 1;
}

int Class_00735148::FUN_0052e3e0(Class_0073d078 *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_70);
    write_value(stream, field_74);
    write_value(stream, field_75);
    return 1;
}

int Class_00735148::FUN_0052e450(int a)
{
    if (!FUN_0045e7d0(a))
        return 0;
    if (field_75 & 1 && FUN_0045e980())
        field_75 &= ~1;
    return 1;
}

void Class_00735148::FUN_0052e490()
{
    field_70 = field_10[0x6c / 4] - field_10[0x68 / 4];
    show_frame(this, field_10[0x68 / 4]);
    field_74 = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e4d0()
{
    field_70 = field_10[0x74 / 4] - field_10[0x70 / 4];
    show_frame(this, field_10[0x70 / 4]);
    field_74 = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e510()
{
    int from = field_10[0x78 / 4];
    int to = field_10[0x7c / 4];
    show_frame(this, from);
    if (from < to) {
        field_74 = 1;
        field_70 = to - from;
    } else {
        field_74 = -1;
        field_70 = from - to;
    }
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e560()
{
    field_70 = field_10[0x84 / 4] - field_10[0x80 / 4];
    show_frame(this, field_10[0x80 / 4]);
    field_74 = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e5b0()
{
    field_70 = field_10[0x8c / 4] - field_10[0x88 / 4];
    show_frame(this, field_10[0x88 / 4]);
    field_74 = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e600()
{
    int from = field_10[0x90 / 4];
    int to = field_10[0x94 / 4];
    show_frame(this, from);
    if (from < to) {
        field_74 = 1;
        field_70 = to - from;
    } else {
        field_74 = -1;
        field_70 = from - to;
    }
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e660()
{
    field_70 = field_10[0x9c / 4] - field_10[0x98 / 4];
    show_frame(this, field_10[0x98 / 4]);
    field_74 = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e6b0()
{
    field_70 = field_10[0xa4 / 4] - field_10[0xa0 / 4];
    show_frame(this, field_10[0xa0 / 4]);
    field_74 = 1;
    FUN_00477830(0x10);
}

void Class_00735148::FUN_0052e700()
{
    int from = field_10[0xa8 / 4];
    int to = field_10[0xac / 4];
    show_frame(this, from);
    if (from < to) {
        field_74 = 1;
        field_70 = to - from;
    } else {
        field_74 = -1;
        field_70 = from - to;
    }
    FUN_00477830(0x10);
}

int Class_00735148::FUN_0052e760()
{
    if (field_70 > 0) {
        field_70--;
        show_frame(this, field_3c[2] + field_74);
        return 1;
    }
    FUN_00477880(0x10);
    return 0;
}

int Class_00735148::FUN_0052e7b0(BYTE heading)
{
    if (!field_64) {
        int turn = (BYTE)(heading - FUN_0045e660());
        signed char off = turn - field_5e;
        return (BYTE)(off < 0 ? -off : off) <= field_60 - 3;
    }
    return 1;
}

int Class_00735148::FUN_0052e800(BYTE heading)
{
    Type_006ff9e0 to;
    Type_006ff9e0 from;
    to.field_0 = 0;
    to.field_1 = 0;
    to.field_2 = 0;
    from.field_0 = 0;
    from.field_1 = 0;
    from.field_2 = 0;
    field_75 &= ~1;
    to.field_0 = heading;
    from.field_0 = FUN_0045e640();
    return Class_0072f50c::FUN_0045e810(&from, &to);
}

void Class_00735148::FUN_0052e850()
{
    field_75 |= 1;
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
    field_ca |= 2;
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
    cursors[8] = 10;
    cursors[9] = 10;
    cursors[12] = 11;
    cursors[13] = 11;
    cursors[18] = 11;
    cursors[15] = 10;
    cursors[21] = 10;
    cursors[22] = 10;
    cursors[25] = 10;
    cursors[27] = 10;
    cursors[29] = 10;
    cursors[31] = 10;
    cursors[33] = 10;
    cursors[35] = 10;
    cursors[37] = 10;
    cursors[39] = 10;
    cursors[41] = 10;
}

void Class_007355e0::FUN_0052ee40(Class_00733b90 *part, int b)
{
    Class_00733b90 *own = FUN_00477690();
    if (!own->is_friend(part))
        FUN_00530850(1);
    FUN_004a7e20(part, b);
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
    if (!(object->field_4 & 8) && object->field_44 >= object->FUN_005463b0_s49())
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
    if (!(object->field_4 & 8))
        return 0;
    if (is_building(object) && field_198->FUN_0049bd90_s231()
        || field_198->FUN_0049bd90_s230())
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
            ((Class_0072c744 *)object)->FUN_00429e00(object->field_28.field_0 >> 8,
                object->field_28.field_2 >> 8, object->field_2e, &a, &b, &c, &d);
        else
            a = b = c = d = -1;
        if (!object->FUN_0054a610(&field_28, field_10[0x98 / 4] >> 3 & 7, a, b, c, d,
                                  &DAT_00781468)) {
            DAT_00781468.copy(object->field_28);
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
    return DAT_00781468.field_4;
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
