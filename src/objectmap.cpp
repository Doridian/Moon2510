// The live objects by their number (src/objectmap.h): put there as they're
// made (0x54c020), taken out as they go, found by the multiplayer game.
#include <windows.h>
#include <stdlib.h>
#include "player.h"
#include "lists.h"
#include "unit.h"
#include "objectmap.h"
#include "player.h"                     // for VC6: 0x546400 matches with it read here
#include "game.h"

// The number the next object without one gets
extern "C" int DAT_00748ed8;
extern "C" DWORD DAT_00a3ea10;          // the game's kind: bit 2 a multiplayer game
extern "C" BYTE DAT_00789cc0;           // bit 0: the map has been destroyed

extern "C" void FUN_00546400()
{
    if (DAT_00789cc0 & 1)
        return;
    DAT_00789cc0 |= 1;
    set_vftable(&DAT_00789cd0, &Class_007372a8::vftable);
    DAT_00789cd0.remove_all((Inline *)0);
    set_vftable(&DAT_00789cd0, &Class_0072b394::vftable);
}

extern "C" void FUN_005463c0()
{
    set_vftable(&DAT_00789cd0, &Class_007372a8::vftable);
    DAT_00789cd0.field_4 = 0;
    DAT_00789cd0.field_8 = 17;
    DAT_00789cd0.field_c = 0;
    DAT_00789cd0.field_10 = 0;
    DAT_00789cd0.field_14 = 0;
    DAT_00789cd0.field_18 = 10;
    atexit(FUN_00546400);
}

extern "C" void FUN_0054bf40()
{
    DAT_00748ed8 = 1;
}

extern "C" void FUN_0054bf50()
{
    DAT_00789cd0.remove_all((Inline *)0);
}

// In a multiplayer game, an object given a number, if it has none, and put in
void Class_007372b8::FUN_0054c020()
{
    if ((DAT_00a3ea10 & 4) && FUN_00546c50_s297()) {
        if (field_6c == -1)
            field_6c = DAT_00748ed8++;
        hold(DAT_00789cd0.at(field_6c), (Class_0073d150 *)this);
    }
}

// And taken out
void Class_007372b8::FUN_0054c140()
{
    if ((DAT_00a3ea10 & 4) && FUN_00546c50_s297())
        DAT_00789cd0.remove(field_6c, (ByDestructor *)0, (Inline *)0);
}

extern "C" Class_0073d150 *__stdcall FUN_0054c2a0(unsigned number)
{
    Class_0073d150 *object;
    if (!DAT_00789cd0.find(number, object))
        return 0;
    Class_0073d150 *held;
    start(held, object);
    let_go(held);
    return held;
}

Class_007372a8 *Class_007372a8::FUN_0054c310(unsigned flags)
{
    set_vftable(this, &vftable);
    remove_all((Inline *)0);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Type_007372a8 *Class_007372a8::FUN_0054c3f0()
{
    if (!field_10) {
        Type_007372a8 *entry = (Type_007372a8 *)(FUN_006ffe20(&field_14, field_18,
                                                             sizeof(Type_007372a8)) + 1);
        entry += field_18 - 1;
        for (int i = field_18 - 1; i >= 0; i--, entry--) {
            entry->field_0 = field_10;
            field_10 = entry;
        }
    }
    Type_007372a8 *entry = field_10;
    field_10 = entry->field_0;
    field_c++;
    entry->field_8 = 0;
    construct_elements((EmptySlot *)&entry->field_c, 1);
    return entry;
}
