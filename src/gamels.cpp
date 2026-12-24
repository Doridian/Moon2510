// The interface's smaller functions the game (GameInterface, src/game.h)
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
#include "commandnumbers.h"

extern "C" int g_panels_shown;          // bits; 4: a tab is chosen as the selection changes

// --- commands given ---------------------------------------------------------

void GameInterface::LS_00490140(BYTE a)
{
    UnitCommand *command = make_command(0x163);
    command->parameters[0] = a;
    give_command(command, 0);
    if (field_338 < 0)
        field_27c = 0;
    command->give_up();
}

void GameInterface::LS_004901b0(BYTE a)
{
    UnitCommand *command = make_command(0x164);
    command->parameters[0] = a;
    give_command(command, 0);
    if (field_338 < 0)
        field_27c = 0;
    command->give_up();
}

void GameInterface::LS_00490220()
{
    UnitCommand *command = make_command(0x165);
    give_command(command, 0);
    release(command);
}

void GameInterface::FUN_0048af30(int on)
{
    if (!on) {
        UnitCommand *command = make_command(COMMAND_END_RECORD);
        give_command(command, 0);
        release(command);
        field_28c = 0;
    } else if (FUN_0047f640()) {
        UnitCommand *command = make_command(COMMAND_BEGIN_RECORD);
        give_command(command, 0);
        release(command);
        field_28c = 1;
    } else if (selection_page) {
        selection_page->FUN_004e2ae0(0);
    }
}

void GameInterface::FUN_0048b010(int on)
{
    if (!on) {
        UnitCommand *command = make_command(COMMAND_END_QUICK_RECORD);
        give_command(command, 0);
        release(command);
        field_28c = 0;
    } else if (FUN_0047f640()) {
        UnitCommand *command = make_command(COMMAND_BEGIN_QUICK_RECORD);
        give_command(command, 0);
        release(command);
        field_28c = 2;
    } else if (selection_page) {
        selection_page->FUN_004e2b20(0);
    }
}

// --- the pages' tabs --------------------------------------------------------

void GameInterface::LS_00487cb0()
{
    if (field_34c && g_panels_shown & 0x10)
        FUN_0048ba70(field_358[2]);
}

void GameInterface::LS_00487cd0()
{
    if (field_350 && g_panels_shown & 0x10)
        FUN_0048ba70(field_358[3]);
}

void GameInterface::LS_00487cf0()
{
    if (field_354 && g_panels_shown & 0x10)
        FUN_0048ba70(field_358[4]);
}

MenuWindow *GameInterface::FUN_0048a390()
{
    return field_340;
}

// --- the views --------------------------------------------------------------

extern "C" int __stdcall LS_00485b40(int level, int view, int a)
{
    if (!g_levels[level])
        return 0;
    if (view < -1)
        return 0;
    if (view > 2)
        return 0;
    if (!view_by_index(view))
        return 0;
    return bring_view_to(g_levels[level], view_by_index(view), a);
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

void MenuCommand::destruct()
{
    field_24.release();
    field_24.buffer = 0;
    field_1c.release();
    field_1c.buffer = 0;
    command_name.release();
    command_name.buffer = 0;
}

MenuCommand *MenuCommand::FUN_0047ad60(const MenuCommand *other)
{
    command_type = other->command_type;
    field_4 = other->field_4;
    field_8 = other->field_8;
    field_c = other->field_c;
    field_10 = other->field_10;
    command_name.ref(&other->command_name);
    field_18 = other->field_18;
    field_1c.ref(&other->field_1c);
    field_20 = other->field_20;
    field_24.ref(&other->field_24);
    return this;
}

// --- entries ----------------------------------------------------------------

// The place in a list of entries of a building of a kind, or of one that does
// for it: of the kind 0, by its second value
extern "C" int __stdcall FUN_004876f0(NumberArray *entries, int kind, int second)
{
    for (int i = 0; i < entries->count; i++) {
        const ParameterValue *values = g_parameters.values(entries->elements[i]);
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
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

LSClass_0074c954 *LSClass_0074c954::deleting_destructor(unsigned flags)
{
    ::destruct(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

void LSClass_0074c954::destruct()
{
    ::destruct(this);
}

int LSClass_0074c954::LS_004973b0(Stream *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    array_remove_all(this);
    for (int i = 0; i < size; i++) {
        LSType_00488a20 value;
        value.field_0 = 0;
        read_value(stream, value.field_0);
        read_position(stream, value.field_4);
        read_value(stream, value.field_c);
        read_value(stream, value.field_10);
        read_value(stream, value.field_14);
        int index = count;
        LS_004981c0(index + 1, -1, 1);
        elements[index] = value;
    }
    return 1;
}

int LSClass_0074c954::LS_004974e0(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        LSType_00488a20 *value = &elements[i];
        write_value(stream, value->field_0);
        write_position(stream, value->field_4);
        write_value(stream, value->field_c);
        write_value(stream, value->field_10);
        write_value(stream, value->field_14);
    }
    return 1;
}

// --- arrays of words let go of as the game ends --------------------------------


extern "C" NumberArray DAT_0076bf78;
extern "C" PositionArray DAT_0076c168;

void __cdecl FUN_00476420()
{
    set_vftable(&DAT_0076bf78, &Class_0072b6b0::vftable);
    if (DAT_0076bf78.elements) {
        deallocate(DAT_0076bf78.elements);
        DAT_0076bf78.elements = 0;
    }
    set_vftable(&DAT_0076bf78, &ArrayRoot::vftable);
}

void __cdecl FUN_004812b0()
{
    set_vftable(&DAT_0076c168, &Class_0072cd20::vftable);
    if (DAT_0076c168.elements) {
        deallocate(DAT_0076c168.elements);
        DAT_0076c168.elements = 0;
    }
    set_vftable(&DAT_0076c168, &ArrayRoot::vftable);
}

// --- the texts kept from their first use to the game's end ------------------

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
