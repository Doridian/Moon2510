// The interface's smaller functions the game (Class_00730f90, src/game.h)
// calls: commands given to what's selected, the pages' tabs, the views, the
// commands' texts and the arrays it keeps.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "pages.h"
#include "interface.h"
#include "command.h"
#include "view.h"
#include "params.h"
#include "array.h"
#include "building.h"
#include "lists.h"
#include "serial.h"
#include "state.h"

extern "C" int DAT_00752078;            // bits; 4: a tab is chosen as the selection changes

// --- commands given ---------------------------------------------------------

void Class_00730f90::LS_00490140(BYTE a)
{
    Class_0072dd94 *command = make_command(0x163);
    command->field_10[0] = a;
    FUN_00491770(command, 0);
    if (field_338 < 0)
        field_27c = 0;
    command->give_up();
}

void Class_00730f90::LS_004901b0(BYTE a)
{
    Class_0072dd94 *command = make_command(0x164);
    command->field_10[0] = a;
    FUN_00491770(command, 0);
    if (field_338 < 0)
        field_27c = 0;
    command->give_up();
}

void Class_00730f90::LS_00490220()
{
    Class_0072dd94 *command = make_command(0x165);
    FUN_00491770(command, 0);
    release(command);
}

void Class_00730f90::FUN_0048af30(int on)
{
    if (!on) {
        Class_0072dd94 *command = make_command(0x11b);
        FUN_00491770(command, 0);
        release(command);
        field_28c = 0;
    } else if (FUN_0047f640()) {
        Class_0072dd94 *command = make_command(0x11a);
        FUN_00491770(command, 0);
        release(command);
        field_28c = 1;
    } else if (field_344) {
        field_344->FUN_004e2ae0(0);
    }
}

void Class_00730f90::FUN_0048b010(int on)
{
    if (!on) {
        Class_0072dd94 *command = make_command(0x11e);
        FUN_00491770(command, 0);
        release(command);
        field_28c = 0;
    } else if (FUN_0047f640()) {
        Class_0072dd94 *command = make_command(0x11d);
        FUN_00491770(command, 0);
        release(command);
        field_28c = 2;
    } else if (field_344) {
        field_344->FUN_004e2b20(0);
    }
}

// --- the pages' tabs --------------------------------------------------------

void Class_00730f90::LS_00487cb0()
{
    if (field_34c && DAT_00752078 & 0x10)
        FUN_0048ba70(field_358[2]);
}

void Class_00730f90::LS_00487cd0()
{
    if (field_350 && DAT_00752078 & 0x10)
        FUN_0048ba70(field_358[3]);
}

void Class_00730f90::LS_00487cf0()
{
    if (field_354 && DAT_00752078 & 0x10)
        FUN_0048ba70(field_358[4]);
}

Class_0073ca8c *Class_00730f90::FUN_0048a390()
{
    return field_340;
}

// --- the views --------------------------------------------------------------

extern "C" int __stdcall LS_00485b40(int level, int view, int a)
{
    if (!DAT_00767aac[level])
        return 0;
    if (view < -1)
        return 0;
    if (view > 2)
        return 0;
    if (!view_by_index(view))
        return 0;
    return FUN_00654380(DAT_00767aac[level], view_by_index(view), a);
}

extern "C" int __stdcall FUN_00484b70(int a, int view, int b)
{
    if (view < -1)
        return 0;
    if (view > 2)
        return 0;
    if (!view_by_index(view))
        return 0;
    return FUN_006544c0(a, view_by_index(view), b);
}

// --- a command and its texts ------------------------------------------------

void Type_0047ae00::FUN_0047ad00()
{
    field_24.release();
    field_24.field_0 = 0;
    field_1c.release();
    field_1c.field_0 = 0;
    field_14.release();
    field_14.field_0 = 0;
}

Type_0047ae00 *Type_0047ae00::FUN_0047ad60(const Type_0047ae00 *other)
{
    field_0 = other->field_0;
    field_4 = other->field_4;
    field_8 = other->field_8;
    field_c = other->field_c;
    field_10 = other->field_10;
    field_14.ref(&other->field_14);
    field_18 = other->field_18;
    field_1c.ref(&other->field_1c);
    field_20 = other->field_20;
    field_24.ref(&other->field_24);
    return this;
}

// --- entries ----------------------------------------------------------------

// The place in a list of entries of a building of a kind, or of one that does
// for it: of the kind 0, by its second value
extern "C" int __stdcall FUN_004876f0(Class_0072b6a0 *entries, int kind, int second)
{
    for (int i = 0; i < entries->field_8; i++) {
        const Type_00550230 *values = DAT_00767ac0.values(entries->field_4[i]);
        int other = values[0x7c / 4].word;
        if (kind == 0) {
            if (other == 0 && (int)values[0x80 / 4].word == second)
                return i;
        } else if (kind == other || kind == 1 && other == 2 || kind == 9 && other == 0x1f
                   || kind == 0xb && other == 0x20 || kind == 5 && other == 0x21
                   || kind == 6 && other == 0x21)
            return i;
    }
    return -1;
}

// --- the arrays -------------------------------------------------------------

static __forceinline void construct_elements(LSType_00488a20 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        ::new ((void *)elements) LSType_00488a20;
}

void LSClass_0074c954::LS_004981c0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

class LSClass_0074c9b4 { public: static const Vftable vftable; };

static __forceinline void destruct(LSClass_0074c954 *array)
{
    set_vftable(array, &LSClass_0074c9b4::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

LSClass_0074c954 *LSClass_0074c954::LS_0047ce30(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void LSClass_0074c954::LS_004983b0()
{
    destruct(this);
}

int LSClass_0074c954::LS_004973b0(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    array_remove_all(this);
    for (int i = 0; i < size; i++) {
        LSType_00488a20 value;
        value.field_0 = 0;
        read_value(stream, value.field_0);
        read_position(stream, value.field_4);
        read_value(stream, value.field_c);
        read_value(stream, value.field_10);
        read_value(stream, value.field_14);
        int index = field_8;
        LS_004981c0(index + 1, -1, 1);
        field_4[index] = value;
    }
    return 1;
}

int LSClass_0074c954::LS_004974e0(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        LSType_00488a20 *value = &field_4[i];
        write_value(stream, value->field_0);
        write_position(stream, value->field_4);
        write_value(stream, value->field_c);
        write_value(stream, value->field_10);
        write_value(stream, value->field_14);
    }
    return 1;
}

// --- arrays of words let go of as the game ends --------------------------------


extern "C" Class_0072b6a0 DAT_0076bf78;
extern "C" Class_0072cd10 DAT_0076c168;

void __cdecl FUN_00476420()
{
    set_vftable(&DAT_0076bf78, &Class_0072b6b0::vftable);
    if (DAT_0076bf78.field_4) {
        FUN_0071e2bc(DAT_0076bf78.field_4);
        DAT_0076bf78.field_4 = 0;
    }
    set_vftable(&DAT_0076bf78, &Class_0072b394::vftable);
}

void __cdecl FUN_004812b0()
{
    set_vftable(&DAT_0076c168, &Class_0072cd20::vftable);
    if (DAT_0076c168.field_4) {
        FUN_0071e2bc(DAT_0076c168.field_4);
        DAT_0076c168.field_4 = 0;
    }
    set_vftable(&DAT_0076c168, &Class_0072b394::vftable);
}

// --- the texts kept from their first use to the game's end ------------------

STATIC_STRING(LSDAT_00788cc8, LS_00475a80)
STATIC_STRING(LSDAT_00788ccc, LS_00475ab0)
STATIC_STRING(LSDAT_00788cd0, LS_00475ae0)
STATIC_STRING(LSDAT_00788cd4, LS_00475b10)
STATIC_STRING(LSDAT_0078d2a8, LS_0048fa10)
STATIC_STRING(LSDAT_0078d2ac, LS_0048fa40)
STATIC_STRING(LSDAT_0078d2b0, LS_0048fa70)
STATIC_STRING(LSDAT_0078d2b4, LS_0048faa0)
STATIC_STRING(LSDAT_0078d2b8, LS_0048fad0)
STATIC_STRING(LSDAT_0078d2bc, LS_0048fb00)
STATIC_STRING(DAT_0076c154, FUN_00484c10)
STATIC_STRING(DAT_0076c124, FUN_00487a30)
STATIC_STRING(DAT_0076c128, FUN_00487a60)
STATIC_STRING(DAT_0076c12c, FUN_00487a90)
STATIC_STRING(DAT_0076c11c, FUN_0048af00)
