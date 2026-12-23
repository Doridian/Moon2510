// The commands a unit's script gives it (src/command.h): each handler slot
// from 5 on that has a name, with its key and texts; for the vehicles that
// repair, those their part can do. And a unit's name.
#include <windows.h>
#include <string.h>
#include "builder.h"
#include "unit.h"
#include "player.h"
#include "command.h"
#include "script.h"
#include "interface.h"
#include "production.h"
#include "repair.h"
#include "serial.h"

extern "C" int __stdcall FUN_006ce470(Type_006ce670 *copy, int event, int a, int b);

int LSType_00715ff0::FUN_005356c0() const
{
    return field_0->field_8;
}

LSType_00715ff0 *LSType_00715ff0::LS_00535d50()
{
    field_0 = 0;
    init();
    return this;
}

void Class_0073619c::FUN_005356e0()
{
    Class_0072b6fc::FUN_0040c300();
}

Class_00735134 *Class_00733b90::FUN_005356d0()
{
    return field_8->field_58;
}

const WCHAR *Class_0073619c::LS_00538140()
{
    return field_118.FUN_005354d0();
}

void Class_0073619c::LS_005380e0(const char *key)
{
    if (key)
        field_118.LS_00538100(key);
}

int LSType_00715ff0::LS_00538100(const char *key)
{
    return look_up_text(this, key);
}

// Held objects written (0x6ef0b0)
extern "C" void __stdcall FUN_006ce790(Class_0073d078 *stream, Type_00537590 *object)
{
    stream->FUN_006ef0b0(object->FUN_004a5110());
}

// A design's name: the record's own, or one made of its parts
void Class_0073619c::FUN_00535630()
{
    FUN_0040cf00();
    if (field_118.FUN_005356c0())
        return;
    int id = field_90;
    if (id != -1) {
        Class_00732cc0 *record = FUN_00477690()->FUN_005356d0()->FUN_0052d3a0(id);
        if (record)
            field_118.FUN_00535370(&record->field_4c);
    } else {
        char room[sizeof(Class_00732cc0)];
        Class_00732cc0 *record = (Class_00732cc0 *)room;
        LSType_00715ff0 name;
        field_118.FUN_00535370(FUN_0052b650(&name, record->FUN_004b92c0(this)));
        name.FUN_0051a310();
        record->FUN_004b9460();
    }
}

int Class_0073619c::LS_00537010(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = field_f4->FUN_00536230(command);
        if (name && *name)
            return 1;
    }
    return 0;
}

int Class_0073619c::LS_00537160()
{
    int own = Class_0073619c::LS_00415d20();
    if (own != 0xff)
        return own;
    return FUN_00477690()->LS_004d1080();
}

void Class_0073619c::FUN_00536180(Class_00731024 *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = field_f4->FUN_00536230(i);
        if (name && *name) {
            const WCHAR *second = field_f4->FUN_00536270(i);
            const WCHAR *description = field_f4->FUN_00536370(i);
            int room[sizeof(Type_0047ae00) / sizeof(int)];
            Type_0047ae00 *made = (Type_0047ae00 *)room;
            commands->FUN_00477e30(*made->FUN_005363b0(i, 0, field_f4->FUN_005362b0(i), name,
                                                       second, description,
                                                       field_f4->FUN_00536330(i),
                                                       field_f4->FUN_005362f0(i)));
            made->FUN_0047ad00();
        }
    }
}

Type_0047ae00 *Type_0047ae00::FUN_005363b0(int command, int parameter, int key,
                                           const WCHAR *name, const WCHAR *second,
                                           const WCHAR *description, int c, int d)
{
    field_14.field_0 = 0;
    field_14.init();
    field_1c.field_0 = 0;
    field_1c.init();
    field_24.field_0 = 0;
    field_24.init();
    return set(command, parameter, key, name, second, description, c, d);
}

// --- the vehicles that repair --------------------------------------------------

int Class_007355e0::LS_00531d20()
{
    return field_198->LS_00557310_s244();
}

int Class_007355e0::LS_00531d50()
{
    return field_198->LS_00557310_s245();
}

extern "C" int __stdcall LS_00531d00(Class_00730aec *unit)
{
    if (unit)
        return unit->LS_00557310_s244();
    return 0;
}

extern "C" int __stdcall LS_00531d30(Class_00730aec *unit)
{
    if (unit)
        return unit->LS_00557310_s245();
    return 0;
}


// The script's handler slot's texts, key and flags, inline
static __forceinline int has(Type_006ce670 *script, int slot)
{
    return script->field_8.field_0->field_84.field_4[slot].field_0 != 0;
}

static __forceinline const WCHAR *name_of(Type_006ce670 *script, int slot)
{
    if (has(script, slot))
        return script->field_8.field_0->FUN_006cfa00(slot, script->variables());
    return L"";
}

static __forceinline int in(int command, int a, int b)
{
    return command == a || command == b;
}

int Class_007355e0::LS_005317d0(int command)
{
    const WCHAR *name;
    if (command == 14 || command == 21) {
        name = name_of(field_f4, command);
        return name && *name
               && (field_198->FUN_0049bd90_s228() || field_198->FUN_0049bd90_s229());
    }
    if (command == 15 || command == 22) {
        name = name_of(field_f4, command);
        return name && *name
               && (field_198->FUN_0049bd90_s230() || field_198->FUN_0049bd90_s231()
                   || field_198->LS_00557310_s244() || field_198->LS_00557310_s245());
    }
    if (command == 16 || command == 23 || command == 0x87) {
        name = name_of(field_f4, command);
        return name && *name && field_198->FUN_0049bd90_s232();
    }
    if (command == 17 || command == 24 || (command >= 18 && command <= 20)) {
        name = name_of(field_f4, command);
        return name && *name && field_198->field_10[0x4c / 4] & 0x20;
    }
    return LS_00537010(command);
}

void Class_007355e0::FUN_00530950(Class_00731024 *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(field_f4, i);
        if (!name || !*name)
            continue;
        if (in(i, 14, 21) && !field_198->FUN_0049bd90_s228() && !field_198->FUN_0049bd90_s229())
            continue;
        if (in(i, 15, 22) && !field_198->FUN_0049bd90_s230() && !field_198->FUN_0049bd90_s231()
            && !field_198->LS_00557310_s244() && !field_198->LS_00557310_s245())
            continue;
        if ((in(i, 16, 23) || i == 0x87) && !field_198->FUN_0049bd90_s232())
            continue;
        if ((in(i, 17, 24) || (i >= 18 && i <= 20)) && !(field_198->field_10[0x4c / 4] & 0x20))
            continue;
        const WCHAR *second = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfb20(i)
                                               : L"";
        const WCHAR *description = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfb60(i)
                                                    : L"";
        int d = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfbd0(i) & 1 : 0;
        int c = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfbd0(i) & 2 : 0;
        int key = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfba0(i) : 0;
        Type_0047ae00 made;
        commands->FUN_00477e30(*made.set(i, 0, key, name, second, description, c, d));
    }
}

// --- the vehicles that build ---------------------------------------------------

// Whether a builder's parameters let it do what a command of its script asks
static __forceinline int can_do(const Type_0043bf80 *values, int command)
{
    if (command == 0x23)
        return values->field_c8 != -1;
    if (in(command, 0x25, 0x26) && values->field_d0 == -1)
        return 0;
    if (command == 0x21)
        return (unsigned)values->field_e0 > 0;
    if (command == 0x22)
        return (unsigned)values->field_dc > 0;
    if (command == 0x24)
        return (unsigned)values->field_d8 > 0;
    if (in(command, 0x27, 0x28))
        return (unsigned)values->field_e4 > 0;
    return 1;
}

void Class_0072d2e4::LS_0044c040(Class_00731024 *commands)
{
    for (int i = 5; i <= 0x8a; i++) {
        const WCHAR *name = name_of(field_f4, i);
        if (!name || !*name)
            continue;
        if (!can_do(values(), i))
            continue;
        const WCHAR *second = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfb20(i)
                                               : L"";
        const WCHAR *description = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfb60(i)
                                                    : L"";
        int d = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfbd0(i) & 1 : 0;
        int c = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfbd0(i) & 2 : 0;
        int key = has(field_f4, i) ? field_f4->field_8.field_0->FUN_006cfba0(i) : 0;
        Type_0047ae00 made;
        commands->FUN_00477e30(*made.set(i, 0, key, name, second, description, c, d));
    }
}

int Class_0072d2e4::LS_0044c3d0(int command)
{
    if (command >= 5 && command <= 0x8a) {
        const WCHAR *name = name_of(field_f4, command);
        if (name && *name)
            return can_do(values(), command);
    }
    return 0;
}
