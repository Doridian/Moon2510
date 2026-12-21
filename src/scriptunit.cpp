// The units with a script (Class_0073619c, src/unit.h), beyond the action
// they're asked for (src/unit.cpp) and the calls of their script
// (src/script.cpp): made, read and written, the command their script
// carries out, the script itself, and what the script natives ask of them
// (the base's slots 82 to 95).
#include <windows.h>
#include <string.h>
#include "unit.h"
#include "building.h"
#include "player.h"
#include "command.h"
#include "script.h"
#include "index.h"
#include "serial.h"

// What's known of a command's type (src/command.cpp)
extern "C" Type_004589d0 *__stdcall FUN_00458a60(int type);

// Whether two ids are the same
extern "C" int __stdcall FUN_005360c0(const GUID &a, const GUID &b)
{
    return !memcmp(&a, &b, sizeof a);
}

// Whether the script with the id is one for this kind of unit
extern "C" int __stdcall FUN_00476460(Class_0073619c *unit, GUID id);

// A held object written
extern "C" void __stdcall FUN_006ce790(Class_0073d078 *stream, Type_00537590 *object);

// Whether the save being read is of this version or later
extern "C" int __stdcall FUN_00464ae0(int major, int minor);

// The resources in a tile
extern "C" int __stdcall FUN_00536900(int x, int y)
{
    return DAT_009bc8b8[y][x];
}

// The counted references out of line

int Class_0073d150::FUN_00535da0()
{
    return ++field_8;
}

Type_00537590 *Type_00537590::FUN_00537590(Class_0073d150 *object)
{
    if (field_0)
        field_0->FUN_0040bb50();
    field_0 = object;
    return this;
}

Type_00537590 *Type_00537590::FUN_005375c0(Class_0073d150 *object)
{
    Class_0073d150 *old = field_0;
    field_0 = object;
    if (object)
        object->FUN_00535da0();
    if (old)
        old->FUN_0040bb50();
    return this;
}

int Type_00537590::FUN_005375f0(Class_0073d150 *object)
{
    return field_0 != object;
}

Class_0073d150 **Type_00537590::FUN_00537680()
{
    if (field_0)
        field_0->FUN_0040bb50();
    field_0 = 0;
    return &field_0;
}

// A held object read (0x535da0's kind of reference)
extern "C" int __stdcall FUN_00537610(Class_0073d078 *stream, Type_00537590 *object)
{
    return stream->FUN_006ef240(object->FUN_00537680());
}

// The same for a script's reference

void Type_006ce730::FUN_00537550()
{
    if (field_0)
        field_0->FUN_006cef40();
}

Type_006ce730 *Type_006ce730::FUN_00537560(Class_0073ceec *script)
{
    if (field_0)
        field_0->FUN_006cef40();
    field_0 = script;
    return this;
}

Type_00751cf0 *Class_00751cf0::FUN_005376a0(int index)
{
    return &field_4[index];
}

// A length's size, and the distance of two: the larger and half the smaller
extern "C" int __stdcall FUN_00537630(const int &value)
{
    return value < 0 ? -value : value;
}

extern "C" int __stdcall FUN_00537650(const int &a, const int &b)
{
    return a < b ? a / 2 + b : b / 2 + a;
}

// The action asked for

Type_00535210 *Type_00535210::FUN_00535210()
{
    field_10.FUN_005fff60();
    return this;
}

void Type_00535210::FUN_00535270()
{
    field_10.FUN_00497010();
}

// Read and written, field by field
extern "C" Class_0073d078 *__stdcall FUN_005353a0(Class_0073d078 *stream, Type_00535210 *action)
{
    read_value(stream, action->field_0);
    read_value(stream, action->field_2);
    read_value(stream, action->field_4);
    read_value(stream, action->field_6);
    read_value(stream, action->field_8);
    read_value(stream, action->field_a);
    read_value(stream, action->field_c);
    read_value(stream, action->field_e);
    stream->FUN_006ef240(action->field_10.FUN_00537680());
    return stream;
}

extern "C" Class_0073d078 *__stdcall FUN_00535550(Class_0073d078 *stream, Type_00535210 *action)
{
    write_value(stream, action->field_0);
    write_value(stream, action->field_2);
    write_value(stream, action->field_4);
    write_value(stream, action->field_6);
    write_value(stream, action->field_8);
    write_value(stream, action->field_a);
    write_value(stream, action->field_c);
    write_value(stream, action->field_e);
    stream->FUN_006ef0b0(action->field_10.FUN_004a5110());
    return stream;
}

void Class_0073619c::FUN_00535bb0(int state)
{
    field_f8 = state;
    if (FUN_00535be0())
        FUN_00535c60();
}

int Class_0073619c::FUN_00535c00()
{
    switch (FUN_00535c50()) {
    case 0:
        return 1;
    case 1:
        if (field_114 > 0) {
            --field_114;
            return 1;
        }
        FUN_00536610(1);
        FUN_00535bb0(0);
        return 1;
    default:
        return 0;
    }
}

// Slot 365: action 1 taken up, in state 0 or 1
void Class_0073619c::FUN_00535c60()
{
    switch (FUN_00535c90()) {
    case 1: {
        int state = FUN_00535c50();
        if (state >= 0 && state <= 1)
            FUN_00535ca0();
        break;
    }
    default:
        FUN_00535c50();
    }
}

void Class_0073619c::FUN_00535ca0()
{
    Type_00535210 action;
    action.FUN_00535210();
    FUN_00535cf0(&action);
    field_114 = action.field_e;
    FUN_00536610(0);
    FUN_00535bf0(1);
    action.FUN_00535270();
}

void Class_0073619c::FUN_00535cf0(Type_00535210 *out)
{
    out->field_0 = field_100.field_0;
    out->field_2 = field_100.field_2;
    out->field_4 = field_100.field_4;
    out->field_6 = field_100.field_6;
    out->field_8 = field_100.field_8;
    out->field_a = field_100.field_a;
    out->field_c = field_100.field_c;
    out->field_e = field_100.field_e;
    out->field_10.assign(field_100.field_10.field_0);
    field_100.field_0 = 0;
    field_100.field_10.take(DAT_00736198);
}

// Slot 366: the action and the command let go of
void Class_0073619c::FUN_00535dd0()
{
    FUN_0040c3d0();
    field_fc.FUN_00537590(DAT_00736198);
    field_100.field_0 = 0;
    field_100.field_10.FUN_00537590(DAT_00736198);
    FUN_004157b0();
}

// An action with an object
void Class_0073619c::FUN_00535e80(WORD action, Class_0073d150 *object)
{
    field_100.field_0 = action;
    field_100.field_10.FUN_005375c0(object);
    FUN_00535db0();
}

// An action with an object and one word
void Class_0073619c::FUN_00535eb0(WORD action, Class_0073d150 *object, WORD e)
{
    field_100.field_0 = action;
    field_100.field_10.FUN_005375c0(object);
    field_100.field_e = e;
    FUN_00535db0();
}

// Slot 367: the bit that says it's waiting
void Class_0073619c::FUN_00536610(int done)
{
    if (done)
        FUN_00536640(0x800000, 0);
    else
        FUN_00536640(0x800000, 1);
}

void Class_0073619c::FUN_00536640(DWORD bits, int on)
{
    if (on)
        field_4 |= bits;
    else
        field_4 &= ~bits;
}

// Made and let go of

Class_0073619c *Class_0073619c::FUN_00535190()
{
    FUN_0040bb80();
    field_fc.FUN_005fff60();
    field_100.FUN_00535210();
    field_118.FUN_006fe230();
    set_vftable(this, &vftable);
    field_f4 = 0;
    field_f8 = 0;
    field_114 = 0;
    field_100.field_0 = 0;
    return this;
}

Class_0073619c *Class_0073619c::FUN_005351e0(unsigned flags)
{
    FUN_00535220();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073619c::FUN_00535220()
{
    set_vftable(this, &vftable);
    if (field_f4) {
        field_f4->FUN_00535280(1);
        field_f4 = 0;
    }
    field_118.FUN_0051a310();
    field_100.FUN_00535270();
    field_fc.FUN_00497010();
    FUN_0040beb0();
}

Type_006ce670 *Type_006ce670::FUN_00535280(unsigned flags)
{
    FUN_006ce200();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073619c::FUN_005352b0(Class_0073d078 *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    Type_006ce670_0 owner;
    owner.unit = this;
    if (!FUN_006ce550(stream, &field_f4, owner))
        return 0;
    stream->FUN_00458b80(field_f8);
    FUN_00537610(stream, &field_fc);
    FUN_005353a0(stream, &field_100);
    stream->FUN_00458b80(field_114);
    if (FUN_00464ae0(0, 13)) {
        FUN_006ff0e0(stream, &field_118);
    } else {
        Type_006fe590 none;
        field_118.FUN_00535370(none.FUN_006fe230());
        none.FUN_0051a310();
    }
    return 1;
}

Type_006fe590 *Type_006fe590::FUN_00535370(const Type_006fe590 *other)
{
    release();
    field_0 = other->field_0;
    field_0->field_0++;
    return this;
}

int Class_0073619c::FUN_00535440(Class_0073d078 *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    if (!FUN_006ce5e0(stream, field_f4))
        return 0;
    stream->FUN_00458bf0(field_f8);
    FUN_006ce790(stream, &field_fc);
    FUN_00535550(stream, &field_100);
    stream->FUN_00458bf0(field_114);
    stream->FUN_005354e0(field_118.FUN_005354d0());
    return 1;
}

const char *Type_006fe590::FUN_005354d0()
{
    return field_0->field_c;
}

Class_0073d078 *Class_0073d078::FUN_005354e0(const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(this, length);
        if (length)
            write_bytes(this, text, length);
    } else {
        write_value(this, 0);
    }
    return this;
}

// Slots 5, 14 and 15: its script told (handler 4) as the unit goes, and the
// objects of a level that goes let go of

void Class_0073619c::FUN_005356e0()
{
    FUN_006ce230(field_f4, 4);
    FUN_0040c300();
}

void Class_0073619c::FUN_00535700()
{
    field_fc.FUN_00537590(DAT_00736198);
    field_100.field_0 = 0;
    field_100.field_10.FUN_00537590(DAT_00736198);
    FUN_006ce230(field_f4, 4);
    FUN_0040c3d0();
}

static inline Class_00730aec *mapped(Type_00537590 &object)
{
    return static_cast<Class_00730aec *>(object.FUN_004a5110());
}

static inline Class_00730aec *target(Type_00537590 &command)
{
    return static_cast<Class_00730aec *>(
        static_cast<Class_0072dd94 *>(command.FUN_004a5110())->target());
}

void Class_0073619c::FUN_00535750(Class_0073a940 *level)
{
    FUN_0040c510(level);
    if (field_fc.FUN_004a5110() && target(field_fc)
        && target(field_fc)->FUN_00477690()
        && target(field_fc)->FUN_00477690()->FUN_004c82b0() == level)
        field_fc.FUN_00537590(DAT_00736198);
    if (field_100.field_10.FUN_004a5110() && mapped(field_100.field_10)->FUN_00477690()
        && mapped(field_100.field_10)->FUN_00477690()->FUN_004c82b0() == level) {
        field_100.field_0 = 0;
        field_100.field_10.FUN_00537590(DAT_00736198);
    }
    FUN_006ce230(field_f4, 4);
}

// Slot 360: given to another player; its script's event 7
void Class_0073619c::FUN_00535850(Class_00733b90 *player, int b)
{
    FUN_00410030(player, b);
    FUN_00535960(7);
}

// Slot 346: a command given
int Class_0073619c::FUN_00535910(Class_0072dd94 *command)
{
    if (!FUN_00535940())
        FUN_005359e0(command);
    return 1;
}

int Class_0073619c::FUN_00535940()
{
    return field_cb & 0x11;
}

// Slot 347: whether it's carrying a command out
int Class_0073619c::FUN_00535950()
{
    return field_fc.FUN_005375f0(0);
}

// The commands of types 5 to 0x7c are the script's: its handler of the
// type is called with the command's parameters. One it has no handler for
// is done at once.
void Class_0073619c::FUN_005359e0(Class_0072dd94 *command)
{
    if (!command || command->field_c < 5 || command->field_c > 0x7c)
        return;
    field_fc.FUN_005375c0(command);
    Type_004589d0 *entry = FUN_00458a60(command->field_c);
    if (!entry)
        return;
    int taken;
    switch (entry->field_6) {
    case 0:
        taken = FUN_006ce230(field_f4, command->field_c);
        break;
    case 1:
        taken = FUN_006ce280(field_f4, command->field_c, (signed char)command->field_10[0]);
        FUN_004157b0();
        break;
    case 2:
        taken = FUN_006ce280(field_f4, command->field_c, command->field_10[0]);
        FUN_004157b0();
        break;
    case 3:
        taken = FUN_006ce280(field_f4, command->field_c, (int)holder(command->field_24)->FUN_004a5110());
        break;
    case 4:
        taken = FUN_006ce2c0(field_f4, command->field_c, command->field_10[0],
                             command->field_10[1], command->field_10[2]);
        break;
    case 5:
        taken = FUN_006ce300(field_f4, command->field_c, command->field_10[0],
                             command->field_10[1], command->field_10[2], command->field_10[3],
                             command->field_1c);
        break;
    case 6:
        taken = FUN_006ce350(field_f4, command->field_c, command->field_10[0],
                             command->field_10[1], command->field_10[2], command->field_10[3],
                             command->field_10[4], command->field_10[5]);
        break;
    default:
        taken = 0;
    }
    if (!taken) {
        Class_0072b6fc::FUN_0040e4b0(static_cast<Class_0072dd94 *>(field_fc.FUN_004a5110()), 0);
        field_fc.FUN_00537590(DAT_00736198);
    }
}

// Slot 79: the command done, and the next taken
void Class_0073619c::FUN_005366e0(int a)
{
    Class_0072b6fc::FUN_0040e4b0(static_cast<Class_0072dd94 *>(field_fc.FUN_004a5110()), a);
    field_fc.FUN_00537590(DAT_00736198);
}

// The script: another, by its file's id, if it's one for the unit. The old
// one is told (handler 4) and let go of, the new one started (handler 3).
int Class_0073619c::FUN_00535fa0(GUID id)
{
    if (!FUN_005360c0(id, DAT_0073ded8)) {
        if (field_f4 && FUN_005360c0(id, field_f4->FUN_005360e0()))
            return 1;
        if (FUN_00476460(this, id)) {
            if (field_f4) {
                FUN_006ce230(field_f4, 4);
                if (field_f4)
                    field_f4->FUN_00535280(1);
            }
            Type_006ce730 script;
            script.FUN_005fff60();
            script.FUN_00537560(FUN_006cf5b0(id));
            field_f4 = 0;
            FUN_00410bf0(0);
            if (script.FUN_005375f0(0)) {
                Type_006ce670_0 owner;
                owner.unit = this;
                field_f4 = FUN_006ce670(script.FUN_004a5110(), owner);
                FUN_006ce230(field_f4, 3);
            }
            FUN_00535dd0();
            script.FUN_00537550();
            return 1;
        }
    }
    return 0;
}

GUID Type_006ce670::FUN_005360e0()
{
    return field_8.field_0->field_c8;
}

void Class_0073619c::FUN_00536110(GUID *id)
{
    if (field_f4)
        *id = field_f4->FUN_005360e0();
    else
        *id = DAT_0073ded8;
}

// A handler slot's texts, value and flags, none while it has no function

const char *Type_006ce670::FUN_00536230(int slot)
{
    if (field_8.field_0->has(slot))
        return field_8.field_0->FUN_006cfa00(slot, variables());
    return DAT_00759e7c;
}

const char *Type_006ce670::FUN_00536270(int slot)
{
    if (field_8.field_0->has(slot))
        return field_8.field_0->FUN_006cfb20(slot);
    return DAT_00759e7c;
}

int Type_006ce670::FUN_005362b0(int slot)
{
    if (field_8.field_0->has(slot))
        return field_8.field_0->FUN_006cfba0(slot);
    return 0;
}

int Type_006ce670::FUN_005362f0(int slot)
{
    if (field_8.field_0->has(slot))
        return field_8.field_0->FUN_006cfbd0(slot) & 1;
    return 0;
}

int Type_006ce670::FUN_00536330(int slot)
{
    if (field_8.field_0->has(slot))
        return field_8.field_0->FUN_006cfbd0(slot) & 2;
    return 0;
}

const char *Type_006ce670::FUN_00536370(int slot)
{
    if (field_8.field_0->has(slot))
        return field_8.field_0->FUN_006cfb60(slot);
    return DAT_00759e7c;
}

int Class_0073619c::FUN_00536560(int slot, Type_006fe590 *out)
{
    const char *text = field_f4->FUN_00536230(slot);
    if (text && *text) {
        out->FUN_005365a0(text);
        return 1;
    }
    return 0;
}

Type_006fe590 *Type_006fe590::FUN_005365a0(const char *text)
{
    assign(text);
    return this;
}

// The base's slots 82 to 95

int Class_00733b90::FUN_005367a0()
{
    return field_20;
}

int Class_0073619c::FUN_00536790()
{
    return FUN_00477690()->FUN_005367a0();
}

int Class_00733b90::FUN_00536830(int x, int y, int z)
{
    return DAT_00767f70[z][y >> 2][x >> 2] & field_8->field_30;
}

int Class_0073619c::FUN_005367e0(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z))
        return 0;
    return FUN_00477690()->FUN_00536830(x, y, z);
}

int Class_0073619c::FUN_005368a0(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z) || FUN_00477690()->FUN_00536830(x, y, z) || z)
        return 0;
    return FUN_00536900(x, y) > 0;
}

int Class_0073619c::FUN_00536950(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z) || FUN_00477690()->FUN_00536830(x, y, z) || z)
        return 0;
    return FUN_00536900(x, y);
}

int Class_0073619c::FUN_005369e0(int x, int y, int z)
{
    if (!FUN_00414dc0(x, y, z) || FUN_00477690()->FUN_00536830(x, y, z))
        return 0;
    Type_00537590 object;
    object.FUN_005fff60();
    FUN_00549010(x, y, z, &object.field_0);
    if (object.FUN_005375f0(0) && (object.FUN_004a5110()->FUN_00404110() & 0x201) == 0x201
        && static_cast<Class_007372b8 *>(object.FUN_004a5110())->FUN_00536ae0()
        && static_cast<Class_007372b8 *>(object.FUN_004a5110())
               ->FUN_0054b6c0(FUN_00477690()->FUN_00536ad0())) {
        object.FUN_00497010();
        return 1;
    }
    object.FUN_00497010();
    return 0;
}

WORD Class_00733b90::FUN_00536ad0()
{
    return field_8->field_30;
}

int Class_00730aec::FUN_00536ae0()
{
    return field_10[21] & 0x20;
}

int Class_0073619c::FUN_00536af0(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->FUN_00536b40(object->FUN_00477690());
    return 0;
}

int Class_00733b90::FUN_00536b40(Class_00733b90 *part)
{
    if (!part)
        return 0;
    return field_8->field_44 & part->field_8->field_30;
}

int Class_0073619c::FUN_00536b70(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->FUN_00536bc0(object->FUN_00477690());
    return 0;
}

int Class_00733b90::FUN_00536bc0(Class_00733b90 *part)
{
    if (!part)
        return 0;
    return field_8->field_42 & part->field_8->field_30;
}

int Class_0073619c::FUN_00536bf0(Class_00730aec *object)
{
    if (object && object->FUN_00477690())
        return FUN_00477690()->FUN_00536c40(object->FUN_00477690());
    return 0;
}

int Class_00733b90::FUN_00536c40(Class_00733b90 *part)
{
    if (!part)
        return 0;
    return field_24 & part->field_8->field_30;
}

int Class_0073619c::FUN_00536c70(Class_007372b8 *object)
{
    if (object)
        return object->FUN_0054b6c0(FUN_00477690()->FUN_00536ad0());
    return 0;
}

int Class_0073a940::FUN_00536cf0()
{
    return field_8.left;
}

int Class_0073a940::FUN_00536d50()
{
    return field_8.top;
}

int Class_0073a940::FUN_00536da0()
{
    return field_8.right;
}

int Class_0073a940::FUN_00536df0()
{
    return field_8.bottom;
}

int Class_0073a940::FUN_00536d00()
{
    return field_30;
}

int Class_0073619c::FUN_00536cb0()
{
    return FUN_00477690()->FUN_004c82b0()->FUN_00536cf0()
        + FUN_00477690()->FUN_004c82b0()->FUN_00536d00() + 1;
}

int Class_0073619c::FUN_00536d10()
{
    return FUN_00477690()->FUN_004c82b0()->FUN_00536d50()
        + FUN_00477690()->FUN_004c82b0()->FUN_00536d00() + 1;
}

int Class_0073619c::FUN_00536d60()
{
    return FUN_00477690()->FUN_004c82b0()->FUN_00536da0()
        - FUN_00477690()->FUN_004c82b0()->FUN_00536d00() - 1;
}

int Class_0073619c::FUN_00536db0()
{
    return FUN_00477690()->FUN_004c82b0()->FUN_00536df0()
        - FUN_00477690()->FUN_004c82b0()->FUN_00536d00() - 1;
}

int Class_0073619c::FUN_00536e30(int x, int y)
{
    return FUN_00537650(FUN_00537630((field_28.field_0 >> 8) - x),
                        FUN_00537630((field_28.field_2 >> 8) - y));
}

// The base's small ones the natives call

void Class_00730aec::FUN_00536f20(Type_004127b0 *position)
{
    position->field_0 = field_28.field_0;
    position->field_2 = field_28.field_2;
    position->field_4 = field_28.field_4;
}

int Class_00730aec::FUN_00536f50()
{
    return field_10[31] == 0x10;
}

int Class_00730aec::FUN_00536f60()
{
    return field_10[31] == 0x19;
}

int Class_00733b90::FUN_005371e0()
{
    return field_1c;
}

int Class_0072b6fc::FUN_00537280()
{
    return flies();
}

int Class_0072c744::FUN_005374f0()
{
    return field_fc;
}

BYTE *Class_00730aec::FUN_00537540()
{
    return &field_2e;
}
