// Entering the scripts (docs/SCRIPTS.md, "Entering a script"): a running
// copy made, ticked, its handler slots and events called, and the image's
// links and descriptors.
#include <string.h>
#include "script.h"
#include "string.h"
#include "mission.h"
#include "levels.h"
#include "unit.h"

// --- the image ---------------------------------------------------------------

Type_006ce670_f Class_0073cf04::FUN_006ce260(int slot)
{
    return field_84.FUN_005376a0(slot)->field_0;
}

Type_006ce670_f Class_0073cf04::FUN_006ce3d0(int event)
{
    return *field_98.FUN_004961d0(event);
}

Type_006ce670_f Class_0073cf04::FUN_006ce530(int state)
{
    return *field_ac.FUN_004961d0(state);
}

unsigned Class_0073cf04::FUN_006ce650()
{
    return field_c0;
}

int Class_0073ceec::FUN_006cef40()
{
    if (--field_c4)
        return field_c4;
    DAT_00a66cb8.remove(field_c8);
    if (this)
        FUN_006ef080(1);
    return 0;
}

int Class_0073ceec::FUN_006ce760()
{
    return ++field_c4;
}

// Each native call's rel32 pointed at the native, by its registration index
void Class_0073cf04::FUN_006d02d0(void *const *natives)
{
    for (int i = 0; i < field_5c.field_8; i++) {
        unsigned offset = field_5c.field_4[i].field_0;
        BYTE *site = field_8.field_4 + offset;
        *(int *)site = (BYTE *)natives[field_5c.field_4[i].field_4] - site - 4;
    }
}

// The events' offsets made addresses, the empty ones left 0
void Class_0073cf04::FUN_006cf540()
{
    for (int i = 0; i < field_98.field_8; i++) {
        Type_006ce670_f *event = &field_98.field_4[i];
        if (*event)
            *event = (Type_006ce670_f)(field_8.field_4 + (unsigned)*event);
    }
}

// The states' offsets made addresses
void Class_0073cf04::FUN_006cf580()
{
    for (int i = 0; i < field_ac.field_8; i++)
        field_ac.field_4[i] = (Type_006ce670_f)((unsigned)field_ac.field_4[i]
                                                + field_8.field_4);
}

// --- the reference to a script ---------------------------------------------------

Type_006ce730 *Type_006ce730::FUN_006ce730(Class_0073ceec *script)
{
    Class_0073ceec *old = field_0;
    field_0 = script;
    if (script)
        script->FUN_006ce760();
    if (old)
        old->FUN_006cef40();
    return this;
}

Type_006ce730 *Type_006ce730::FUN_006ce7b0()
{
    if (field_0)
        field_0->FUN_006cef40();
    field_0 = 0;
    return this;
}

// --- a running copy ------------------------------------------------------------

static Class_0073ceec *const DAT_0073ced4 = 0;     // a null script, static

extern "C" Type_006ce670 *__stdcall FUN_006ce670(Class_0073ceec *script, Type_006ce670_0 owner)
{
    Type_006ce670 *copy = (Type_006ce670 *)FUN_006f32e0(script->FUN_006ce650() + 12);
    copy->field_8.field_0 = 0;
    copy->field_8.FUN_006ce730(script);
    copy->field_0 = owner;
    memset(&copy->field_c, 0, script->FUN_006ce650());
    copy->field_c.field_4 = 200;
    copy->field_4 = 0;
    return copy;
}

// A running copy with no script yet, for its variables to be loaded into
extern "C" Type_006ce670 *__stdcall FUN_006ce6e0(unsigned size)
{
    Type_006ce670 *copy = (Type_006ce670 *)FUN_006f32e0(size + 12);
    copy->field_8.field_0 = 0;
    copy->field_0.unit = 0;
    memset(&copy->field_c, 0, size);
    copy->field_c.field_4 = 200;
    copy->field_4 = 0;
    return copy;
}

void Type_006ce670::FUN_006ce660(int budget)
{
    field_c.field_4 = budget;
}

void Type_006ce670::FUN_006ce200()
{
    FUN_006ce230(this, 0);
    field_8.FUN_00537560(DAT_0073ced4);
    field_8.FUN_00537550();
}

extern "C" void __stdcall FUN_006ce4f0(Type_006ce670 *copy)
{
    if (copy->field_4 > 0) {
        copy->field_4--;
        return;
    }
    Type_006ce670_f state = copy->field_8.FUN_004a5110()->FUN_006ce530(copy->field_c.field_0);
    if (state)
        copy->field_4 = state(&copy->field_c);
}

// --- the handler slots -----------------------------------------------------------

extern "C" int __stdcall FUN_006ce230(Type_006ce670 *copy, int slot)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return f(&copy->field_c);
}

extern "C" int __stdcall FUN_006ce280(Type_006ce670 *copy, int slot, int a)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return ((Type_006ce670_f1)f)(&copy->field_c, a);
}

extern "C" int __stdcall FUN_006ce2c0(Type_006ce670 *copy, int slot, int a, int b, int c)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return ((Type_006ce670_f3)f)(&copy->field_c, a, b, c);
}

extern "C" int __stdcall FUN_006ce300(Type_006ce670 *copy, int slot, int a, int b, int c, int d,
                                      int e)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce260(slot);
    if (!f)
        return 0;
    return ((Type_006ce670_f5)f)(&copy->field_c, a, b, c, d, e);
}

extern "C" int __stdcall FUN_006ce350(Type_006ce670 *copy, int slot, int a, int b, int c, int d,
                                      int e, int f)
{
    Type_006ce670_f g = copy->field_8.FUN_004a5110()->FUN_006ce260(slot);
    if (!g)
        return 0;
    return ((Type_006ce670_f6)g)(&copy->field_c, a, b, c, d, e, f);
}

// --- the events ------------------------------------------------------------------

extern "C" int __stdcall FUN_006ce3a0(Type_006ce670 *copy, int event)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return f(&copy->field_c);
}

extern "C" int __stdcall FUN_006ce4b0(Type_006ce670 *copy, int event, int a)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return ((Type_006ce670_f1)f)(&copy->field_c, a);
}

extern "C" int __stdcall FUN_006ce470(Type_006ce670 *copy, int event, int a, int b)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return ((Type_006ce670_f2)f)(&copy->field_c, a, b);
}

extern "C" int __stdcall FUN_006ce3f0(Type_006ce670 *copy, int event, int a, int b, int c)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return ((Type_006ce670_f3)f)(&copy->field_c, a, b, c);
}

extern "C" int __stdcall FUN_006ce430(Type_006ce670 *copy, int event, int a, int b, int c, int d)
{
    Type_006ce670_f f = copy->field_8.FUN_004a5110()->FUN_006ce3d0(event);
    if (!f)
        return 0;
    return ((Type_006ce670_f4)f)(&copy->field_c, a, b, c, d);
}

// --- the owners --------------------------------------------------------------------

int Class_0073ac24::FUN_005906a0(int)
{
    if (field_48) {
        FUN_006ce4f0(field_48);
        for (int i = 0; i < 8; i++)
            if ((unsigned)field_4c->field_40 % (unsigned)field_94[i] == 0)
                FUN_006ce3a0(field_48, i);
    }
    return 0;
}

void Class_0073ac24::FUN_005b5550()
{
    if (field_48)
        FUN_006ce3a0(field_48, 13);
}

void Class_0073ac24::FUN_005b5560(Class_00730aec *a)
{
    if (field_48)
        FUN_006ce4b0(field_48, 11, (int)a);
}

void Class_0073ac24::FUN_005b5580(Class_00730aec *a)
{
    if (field_48)
        FUN_006ce4b0(field_48, 12, (int)a);
}

// The player's part in the mission's level, with a
int Class_0073ac24::FUN_005b54f0(int a, int player)
{
    if (!field_48 || !DAT_00767a6c[player])
        return 0;
    return FUN_006ce470(field_48, 10, a,
                        (int)DAT_00767a6c[player]->FUN_0046ded0(level_index(field_4c)));
}

// The campaign's event 2, with that number first
extern "C" void __stdcall FUN_005722c0(int a, int b)
{
    FUN_006ce3f0(DAT_009d0944, 3, DAT_009d0900, a, b);
}

// The campaign's script's tick, from the world tick (0x469610): the
// state's function, the timers' events, event 0 with a number 0x572320
// left (once), and once EndMission has asked for it (0x5722f0 sets
// DAT_009d08dc), the end of the mission: its event 13, then the
// campaign's event 1 with EndMission's value
extern "C" int DAT_007497ec;            // -1 for none
extern "C" int DAT_009d08d4;
extern "C" int DAT_009d08d8;            // with DAT_009d08dc, from 0x572310
extern "C" int DAT_009d08dc;
extern "C" int DAT_009d08d0;            // EndMission's value, kept
extern "C" int DAT_00767a40;
extern "C" void __stdcall FUN_00657b80(const WCHAR *text);
extern "C" void __stdcall FUN_0046a1c0(int a, int b);

extern "C" int __stdcall FUN_00571440(int)
{
    if (DAT_009d0944) {
        FUN_006ce4f0(DAT_009d0944);
        for (int i = 0; i < 8; i++)
            if (DAT_00767a50 % DAT_009d08e0[i] == 0)
                FUN_006ce3a0(DAT_009d0944, i + 4);
        if (DAT_007497ec >= 0) {
            FUN_006ce4b0(DAT_009d0944, 0, DAT_007497ec);
            DAT_007497ec = -1;
            DAT_009d08d4 = 1;
        }
    }
    if (DAT_009d08dc) {
        DAT_009d08dc = 0;
        DAT_009d08d8 = 0;
        DAT_009d0930[0] = -1;
        int levels = 0;
        for (int i = 0; i < 4; i++)
            if (DAT_00767aac[i])
                levels++;
        if (levels <= 1) {
            FUN_00657b80(0);
            return 0;
        }
        Class_0073a940 *level = DAT_00767aac[0];
        level->field_20->FUN_005b5550();
        int value = level->field_20->field_78;
        DAT_009d08d0 = value;
        if (DAT_009d0944)
            FUN_006ce470(DAT_009d0944, 1, DAT_009d0900, value);
        if (value)
            for (int i = 0; i < 16; i++)
                if (DAT_00767a6c[i])
                    DAT_00767a6c[i]->FUN_00473630();
        FUN_0046a1c0(value, -1);
        FUN_004691d0(DAT_00767aac[0], 0);
        if (DAT_009d0944)
            FUN_006ce470(DAT_009d0944, 2, DAT_009d0900, value);
        DAT_009d08d4 = 1;
        if (DAT_00767a40 > 0)
            DAT_00767a68->FUN_0048e370();
    }
    return 0;
}

void Class_0073619c::FUN_00535880(Class_0073ceec *script)
{
    Type_006ce670_0 owner;
    owner.unit = this;
    field_f4 = FUN_006ce670(script, owner);
}

void Class_0073619c::FUN_005358a0()
{
    FUN_0040c7a0();
    FUN_006ce230(field_f4, 3);
}

int Class_0073619c::FUN_005358c0(int a)
{
    if (!FUN_004a7da0_s363())
        return 1;
    if (!FUN_0040e800(a))
        return 0;
    FUN_00535c00();
    if (field_f4)
        FUN_006ce4f0(field_f4);
    return 1;
}

void Class_0073619c::FUN_00535960(int event)
{
    FUN_006ce3a0(field_f4, event);
}

void Class_0073619c::FUN_00535980(int event, int a)
{
    FUN_006ce4b0(field_f4, event, a);
}

void Class_0073619c::FUN_005359a0(int event, int a, int b)
{
    FUN_006ce470(field_f4, event, a, b);
}

void Class_0073619c::FUN_005359c0(int event, int a, int b)
{
    FUN_006ce470(field_f4, event, a, b);
}
