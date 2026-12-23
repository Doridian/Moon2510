// The script language's types made, with everything a script can call
#include "scriptnatives.h"
#include "scripttypes.h"

void LSClass_00770c10::FUN_006d1b10(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// --- table --------------------------------------------------------------------
// Everything below is one long expression for each type: the type, then what
// it has, each a call that gives the type back. The compiler makes the last
// argument first, so a native's number, which is how many were made before
// it, counts up from the end of the first type's list to its start, and on
// from the end of the next one's. The numbers are what the scripts have
// (docs/SCRIPTS.md), so the order can't change.
typedef Class_0073cf38 *Type;

enum {
    WITH_OWNER = 0,                     // called with what the script belongs to first
    ALONE = 1                           // with the script's arguments alone
};

template <class T>
static __forceinline T *allocate(T *)
{
    return (T *)FUN_006f32e0(sizeof(T));
}

#define NEW_TYPE(constructor) \
    ((type = allocate((Class_0073cf38 *)0)) != 0 ? type->constructor : 0)
#define NEW(slot, constructor) ((slot = allocate(slot)) != 0 ? slot->constructor : 0)

// A native: its function, how it's called, no name, what it gives, its
// arguments up to the 0; the same with its field_30 set; an event, and a
// state function: no name, what it gives and its arguments
#define NATIVE(arguments) ->FUN_006ee630(NEW(native, FUN_006d13b0 arguments))
#define MARKED(arguments) ->FUN_006ee630(NEW(native, FUN_006d13b0 arguments)->LS_007051d0())
#define EVENT(arguments) ->FUN_006ee790(NEW(function, FUN_006cdba0 arguments))
#define STATE(arguments) ->FUN_006ee6e0(NEW(function, FUN_006d1010 arguments))

// Other compilers make the first argument first (C++17 says so): the numbers
// of a list's natives turned round, once it's made
#ifdef PORT
static void number_backwards(Type type)
{
    Class_0073cf64 *list = type->field_18;
    int count = list ? list->field_8.field_8 : 0;
    for (int i = 0, j = count - 1; i < j; i++, j--) {
        Class_0073cecc *first = list->field_8.field_4[i], *last = list->field_8.field_4[j];
        int one = first->field_24, other = last->field_24;
        const void *function = DAT_00a66ce0.field_4[one];
        DAT_00a66ce0.field_4[one] = DAT_00a66ce0.field_4[other];
        DAT_00a66ce0.field_4[other] = function;
        moon_natives_exchanged(one, other);
        first->field_24 = other;
        last->field_24 = one;
    }
}
#define NUMBERED(type) number_backwards(type)
#else
#define NUMBERED(type)
#endif

// A type made kept for good, the one there let go of; a local
// made, and let go of
static __forceinline void keep(HeldObject<Class_0073cf38> &slot, Type type)
{
    if (slot)
        slot->FUN_00462c20();
    slot.field_0 = type;
}

static __forceinline void make(Type &slot, Type type)
{
    slot = type;
}

static __forceinline void let_go(Type &type)
{
    ((HeldObject<Class_0073cf38> &)type).FUN_006cde90();
}

// One more in the scripts' types
static __forceinline void add(Type type)
{
    int index = DAT_00a66cf8.field_8;
    if (index >= DAT_00a66cf8.field_8)
        DAT_00a66cf8.FUN_0063b4f0(index + 1, -1, 1);
    Type &slot = DAT_00a66cf8.field_4[index].field_0;
    Type old = slot;
    slot = type;
    if (type)
        type->LS_007051e0();
    if (old)
        old->FUN_00462c20();
}

// The types a value of any script has
#define integer DAT_00a66d18.field_0
#define string DAT_00a66d0c.field_0
#define integers DAT_00a66d10.field_0

extern "C" void ScriptNatives_RegisterAll()
{
    Type type;
    Class_0073cf5c *native;
    Class_0073cecc *function;

    keep(DAT_00a66d18, NEW_TYPE(FUN_006d0250(1)));
    keep(DAT_00a66d0c, NEW_TYPE(FUN_006d0250(2)));
    Type nothing;
    make(nothing, NEW_TYPE(FUN_006d0250(3)));
    keep(DAT_00a66d10, NEW_TYPE(FUN_006ee9c0(5, integer)));
    Type any;
    make(any, NEW_TYPE(FUN_006d0250(0)));       // what has the functions that are on nothing

    // The types of objects, by what most of their natives take (kind_N: the
    // Nth kind of script, docs/SCRIPTS.md)
    Type unit;
    make(unit, NEW_TYPE(FUN_006ed670("", 0)));
    Type units;
    make(units, NEW_TYPE(FUN_006ed670("", 0)));
    Type campaign;
    make(campaign, NEW_TYPE(FUN_006ed670("", 0)));
    Type mission;
    make(mission, NEW_TYPE(FUN_006ed670("", 0)));
    Type player;
    make(player, NEW_TYPE(FUN_006ed670("", 0)));
    Type game;
    make(game, NEW_TYPE(FUN_006ed670("", 0)));
    Type object;
    make(object, NEW_TYPE(FUN_006ed670("", 0)));
    Type commanded;
    make(commanded, NEW_TYPE(FUN_006ed670("", 0)));
    Type building;
    make(building, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_3;
    make(kind_3, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_4;
    make(kind_4, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_7;
    make(kind_7, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_10;
    make(kind_10, NEW_TYPE(FUN_006ed670("", 0)));
    Type scripted;
    make(scripted, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_5;
    make(kind_5, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_6;
    make(kind_6, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_8;
    make(kind_8, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_9;
    make(kind_9, NEW_TYPE(FUN_006ed670("", 0)));
    Type kind_16;
    make(kind_16, NEW_TYPE(FUN_006ed670("", 0)));

    // any: natives 0 to 13
    any
        NATIVE((FUN_00547ac0, ALONE, "", integer, string, 0))
        NATIVE((PrintString, ALONE, "", integer, string, 0))
        NATIVE((FUN_00547ac0, ALONE, "", integer, integer, 0))
        NATIVE((PrintNumber, ALONE, "", integer, integer, 0))
        NATIVE((FUN_004a7da0, ALONE, "", integer, 0))
        NATIVE((ScriptHelper_SerializeInt, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_00630160, ALONE, "", integer, integers, integer, 0))
        NATIVE((FUN_00667c90, ALONE, "", nothing, integer, integers, integer, 0))
        NATIVE((Random, ALONE, "", integer, integer, 0))
        NATIVE((GetPositionX_4, ALONE, "", integer, unit, 0))
        NATIVE((GetPositionY_3, ALONE, "", integer, unit, 0))
        NATIVE((GetPositionZ_2, ALONE, "", integer, unit, 0))
        NATIVE((GetHighestPlayerNumber, ALONE, "", integer, 0))
        NATIVE((Distance, ALONE, "", integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0));
    NUMBERED(any);

    integers
        ->LS_007050b0(any);

    // object: natives 14 to 17
    object
        ->LS_007050b0(any)
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, unit, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, integer, integer, integer, integer, integer, integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, object, 0))
        NATIVE((FUN_00537500, WITH_OWNER, "", nothing, 0));
    NUMBERED(object);

    // unit: natives 18 to 128
    unit
        ->LS_007050b0(object)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, unit, 0))
        STATE(("", integer, 0))
        STATE(("", integer, integer, 0))
        STATE(("", integer, integer, 0))
        STATE(("", integer, integer, unit, 0))
        STATE(("", integer, integer, integer, 0))
        STATE(("", integer, integer, 0))
        STATE(("", integer, 0))
        STATE(("", integer, 0))
        STATE(("", integer, 0))
        MARKED((FUN_00537160, WITH_OWNER, "", integer, 0))
        MARKED((GetUnitPlayerNumber, WITH_OWNER, "", integer, 0))
        MARKED((IsBuilding, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00537220, WITH_OWNER, "", integer, 0))
        MARKED((FUN_005372b0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_005372f0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00537330, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00537360, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00537390, WITH_OWNER, "", integer, 0))
        MARKED((FUN_005373c0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_005373f0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00537420, WITH_OWNER, "", integer, 0))
        MARKED((LS_00537f60, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00537450, WITH_OWNER, "", integer, 0))
        NATIVE((Wait, WITH_OWNER, "", nothing, integer, 0))
        MARKED((IsWaiting, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4950, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_00536720, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00536750, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00536770, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_005367b0, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_00536870, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_00536920, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_005369b0, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_004c49a0, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4a20, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4aa0, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4b20, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4b80, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4be0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4c40, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4ca0, WITH_OWNER, "", integer, 0))
        MARKED((DistanceTo, WITH_OWNER, "", integer, integer, integer, 0))
        MARKED((GetHeading, WITH_OWNER, "", integer, 0))
        MARKED((LS_00538090, WITH_OWNER, "", integer, 0))
        NATIVE((IsPlayer, ALONE, "", integer, integer, 0))
        MARKED((GetBuildingKind, WITH_OWNER, "", integer, 0))
        MARKED((LS_005380c0, WITH_OWNER, "", nothing, string, 0))
        MARKED((LS_00538120, WITH_OWNER, "", string, 0))
        NATIVE((MoveToPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004b5970, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004b59e0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004b5a50, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004b5ac0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004b5b30, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004b5ba0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004b5c10, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        NATIVE((MoveToObject, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((StopMoving_63, WITH_OWNER, "", nothing, 0))
        NATIVE((Land, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_004b5e50, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004b5e90, WITH_OWNER, "", nothing, 0))
        MARKED((IsMoving_59, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b5ef0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_004b5f30, WITH_OWNER, "", integer, 0))
        MARKED((FUN_004b5f50, WITH_OWNER, "", integer, 0))
        MARKED((GetHP_55, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxHP_54, WITH_OWNER, "", integer, 0))
        MARKED((GetPositionX_53, WITH_OWNER, "", integer, 0))
        MARKED((GetPositionY_52, WITH_OWNER, "", integer, 0))
        MARKED((GetPositionZ_51, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6040, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6080, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b60b0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b60e0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6110, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004b6150, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((LS_004b7080, WITH_OWNER, "", integer, 0))
        MARKED((LS_004b7130, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b62c0, WITH_OWNER, "", nothing, 0))
        MARKED((FUN_004b6cc0, WITH_OWNER, "", unit, 0))
        MARKED((FUN_004b6cf0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_004b6d60, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((FUN_004b6e10, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004b6fd0, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_004b7330, WITH_OWNER, "", unit, integer, integer, integer, integer, 0))
        NATIVE((FUN_004b7370, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((LS_004b8240, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, 0))
        NATIVE((FUN_004b73b0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_004b73d0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b73f0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7410, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_004b7430, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_004b7450, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_004b7480, WITH_OWNER, "", unit, integer, 0))
        NATIVE((FUN_004b74b0, WITH_OWNER, "", unit, integer, 0))
        NATIVE((LS_004b83e0, WITH_OWNER, "", integer, integer, 0))
        NATIVE((LS_004b8410, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((LS_004b8490, WITH_OWNER, "", integer, 0))
        NATIVE((LS_004b84c0, WITH_OWNER, "", integer, 0))
        NATIVE((LS_004b84f0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b74e0, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004b7660, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7690, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7760, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7790, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b77c0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b77f0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7920, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7950, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6a80, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6b10, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6ba0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6c30, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6dd0, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_00537480, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7980, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b7a80, WITH_OWNER, "", integer, integer, integer, integer, 0));
    NUMBERED(unit);

    // kind_10: natives 129 to 131
    kind_10
        ->LS_007050b0(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_10, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_10, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_10, 0));
    NUMBERED(kind_10);

    // scripted: natives 132 to 152
    scripted
        ->LS_007050b0(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, scripted, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, scripted, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, scripted, 0))
        NATIVE((FUN_004b6320, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b63b0, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004b6400, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004b6450, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004b64a0, WITH_OWNER, "", nothing, integer, unit, integer, 0))
        NATIVE((FUN_004b6590, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            0))
        NATIVE((FUN_004b66b0, WITH_OWNER, "", integer, integer, unit, 0))
        NATIVE((FUN_004b6710, WITH_OWNER, "", integer, integer, integer, integer, integer, 0))
        NATIVE((FUN_004b6790, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((FUN_004b6850, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_004b6900, WITH_OWNER, "", integer, integer, 0))
        MARKED((FUN_004b69c0, WITH_OWNER, "", integer, integer, 0))
        MARKED((LS_004b78c0, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004b7190, WITH_OWNER, "", integer, integer, unit, 0))
        NATIVE((FUN_004b71f0, WITH_OWNER, "", integer, integer, integer, integer, integer, 0))
        NATIVE((FUN_004b72a0, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004b72e0, WITH_OWNER, "", integer, 0))
        NATIVE((GetAmmo_111, WITH_OWNER, "", integer, 0));
    NUMBERED(scripted);

    // kind_9: natives 153 to 155
    kind_9
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_9, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_9, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_9, 0));
    NUMBERED(kind_9);

    // kind_3: natives 156 to 179
    kind_3
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_3, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_3, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_3, 0))
        NATIVE((FUN_005342d0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_00534300, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00534350, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00534380, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_005343b0, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_00534420, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((FUN_005344e0, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((FUN_005345a0, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((FUN_00534660, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((FUN_00534af0, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_00534e30, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_00534e90, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00534ec0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00534f20, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00534f90, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00535000, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00535090, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_005350d0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00535100, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00535130, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00535160, WITH_OWNER, "", integer, 0));
    NUMBERED(kind_3);

    // kind_4: natives 180 to 201
    kind_4
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_4, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_4, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_4, 0))
        NATIVE((FUN_0049b460, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0049b490, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0049b4c0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b510, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b570, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_0049b640, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0049b6c0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_0049b730, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0049b760, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b7a0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b7e0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b820, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b860, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b890, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b920, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b950, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b980, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0049b9b0, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0049b9f0, WITH_OWNER, "", unit, 0));
    NUMBERED(kind_4);

    // kind_5: natives 202 to 227
    kind_5
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_5, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_5, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_5, 0))
        NATIVE((FUN_0045b6a0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0045b6d0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0045b700, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_0045b770, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045b7d0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045b830, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045b860, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_0045b8e0, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0045b960, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045b9a0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045b9e0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045ba20, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_0045baa0, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0045bb20, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045bb60, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045bba0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0045bbe0, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_0045bd30, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_0045bd90, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_0045bdf0, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0045be30, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0045be70, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0045beb0, WITH_OWNER, "", unit, 0));
    NUMBERED(kind_5);

    // kind_6: natives 228 to 259
    kind_6
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_6, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_6, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_6, 0))
        NATIVE((FUN_00530ca0, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((FUN_00530ce0, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((FUN_00530d20, WITH_OWNER, "", nothing, unit, integer, 0))
        NATIVE((FUN_00530d60, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((FUN_00530da0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530e00, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530e60, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530ec0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530f20, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530f50, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530f80, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530fb0, WITH_OWNER, "", integer, 0))
        NATIVE((LS_00531d00, WITH_OWNER, "", integer, 0))
        NATIVE((LS_00531d30, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00530fe0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00531010, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00531040, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_00531140, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_00531260, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_00531310, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_005313f0, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_00531470, WITH_OWNER, "", integer, unit, integer, integer, integer, 0))
        NATIVE((FUN_00531500, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_00531650, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_00531680, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_005316b0, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_00531730, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_00531780, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_005317d0, WITH_OWNER, "", nothing, integer, 0));
    NUMBERED(kind_6);

    // kind_7: natives 260 to 285
    kind_7
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_7, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_7, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_7, 0))
        NATIVE((FUN_0054e710, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0054e740, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0054e770, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054e7c0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054e820, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054e880, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_0054e8c0, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0054e8e0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054e940, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054e970, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054e9a0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ea10, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ea40, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ea70, WITH_OWNER, "", unit, 0))
        NATIVE((FUN_0054eac0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ebc0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ec20, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ed50, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054eeb0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054eee0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ef10, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0054ef50, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0054f040, WITH_OWNER, "", unit, 0));
    NUMBERED(kind_7);

    // kind_8: natives 286 to 308
    kind_8
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_8, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_8, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_8, 0))
        NATIVE((FUN_0044a5c0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0044a5f0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0044a620, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044a680, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            0))
        NATIVE((FUN_0044a860, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_0044a8b0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044a8e0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044a930, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_0044aa00, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044aec0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044aef0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044af20, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((FUN_0044b870, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_0044ba80, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((FUN_0044bbb0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_0044bbf0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044bcf0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044bdf0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044bea0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_0044bf40, WITH_OWNER, "", integer, 0));
    NUMBERED(kind_8);

    // kind_16: natives 309 to 328
    kind_16
        ->LS_007050b0(scripted)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, kind_16, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, kind_16, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, kind_16, 0))
        NATIVE((LS_00552790, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((LS_00552800, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((LS_00552870, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((LS_005528e0, WITH_OWNER, "", integer, 0))
        NATIVE((LS_00552940, WITH_OWNER, "", integer, 0))
        NATIVE((LS_005529a0, WITH_OWNER, "", integer, 0))
        NATIVE((LS_00552a00, WITH_OWNER, "", integer, 0))
        NATIVE((LS_00552a40, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((LS_00552bd0, WITH_OWNER, "", integer, integer, integer, integer, 0))
        NATIVE((LS_00552cf0, WITH_OWNER, "", integer, integer, integer, integer, integer, 0))
        NATIVE((LS_00553290, WITH_OWNER, "", integer, 0))
        NATIVE((LS_005532c0, WITH_OWNER, "", integer, 0))
        NATIVE((LS_005532f0, WITH_OWNER, "", integer, 0))
        NATIVE((LS_00553320, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((LS_00553390, WITH_OWNER, "", nothing, 0))
        NATIVE((LS_005533d0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((LS_00553440, WITH_OWNER, "", nothing, 0));
    NUMBERED(kind_16);

    // units: natives 329 to 398
    units
        ->LS_007050b0(object)
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, units, 0))
        NATIVE((FUN_004c4100, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((FUN_004c6020, WITH_OWNER, "", nothing, integer, integer, unit, 0))
        NATIVE((FUN_004c4950, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_004c4970, WITH_OWNER, "", integer, 0))
        MARKED((FUN_00536770, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c49a0, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4a20, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4aa0, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4b20, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c4b80, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4be0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4c40, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4ca0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_004c4d00, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((FUN_004b6a80, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6b10, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6ba0, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004b6c30, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c4ed0, WITH_OWNER, "", unit, integer, integer, integer, integer, integer, 0))
        NATIVE((FUN_004c4f30, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        NATIVE((FUN_004c4f80, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004c4fc0, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004c5000, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004c5040, WITH_OWNER, "", unit, integer, 0))
        NATIVE((FUN_004c5080, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004c50c0, WITH_OWNER, "", unit, integer, 0))
        NATIVE((FUN_004c5110, WITH_OWNER, "", unit, integer, integer, 0))
        NATIVE((FUN_004c5540, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004c5bc0, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_004c5d00, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004c5d90, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((FUN_004c5dd0, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((FUN_004c5e10, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((FUN_004c5e50, WITH_OWNER, "", nothing, integer, integer, unit, integer, 0))
        NATIVE((FUN_004c5ee0, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((FUN_004c5f80, WITH_OWNER, "", integer, integer, integer, unit, 0))
        NATIVE((FUN_004c5fd0, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            0))
        NATIVE((FUN_004c6020, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004c60b0, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((FUN_004c5c80, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004c5bf0, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((LS_004c6980, WITH_OWNER, "", integer, integer, 0))
        NATIVE((LS_004c69c0, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((LS_004c6a00, WITH_OWNER, "", integer, integer, integer, 0))
        NATIVE((FUN_004c6130, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((FUN_004c61d0, WITH_OWNER, "", nothing, unit, 0))
        NATIVE((FUN_004c6220, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((IsMoving_306, WITH_OWNER, "", integer, 0))
        NATIVE((StopMoving_305, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_004c62b0, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((GetPositionX_303, WITH_OWNER, "", integer, 0))
        NATIVE((GetPositionY_302, WITH_OWNER, "", integer, 0))
        NATIVE((GetPositionZ_301, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c6380, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_004c63f0, WITH_OWNER, "", unit, integer, 0))
        NATIVE((FUN_004c6490, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((FUN_004c6550, WITH_OWNER, "", integer, integer, integer, unit, 0))
        NATIVE((FUN_004c6500, WITH_OWNER, "", integer, integer, integer, integer, integer, integer,
            0))
        NATIVE((GetListSize, WITH_OWNER, "", integer, 0))
        NATIVE((GetListUnit, WITH_OWNER, "", building, integer, 0))
        NATIVE((FUN_004c67e0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_004c6830, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004c6870, WITH_OWNER, "", integer, integer, 0))
        NATIVE((FUN_004c68b0, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((IsInList, WITH_OWNER, "", integer, unit, 0))
        NATIVE((FUN_004c6920, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((FUN_004c40e0, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((SwapListUnits, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((FUN_004c6ae0, WITH_OWNER, "", integer, 0));
    NUMBERED(units);

    // game: natives 399 to 420
    game
        ->LS_007050b0(any)
        NATIVE((FUN_00572560, ALONE, "", nothing, 0))
        NATIVE((FUN_00572570, ALONE, "", nothing, 0))
        NATIVE((FUN_00572580, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_005725a0, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_005725c0, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, 0))
        NATIVE((FUN_005726a0, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((FUN_005727c0, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((FUN_005728a0, ALONE, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, integer, integer, 0))
        NATIVE((LS_00574520, ALONE, "", nothing, integer, 0))
        NATIVE((LS_00574550, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_005723f0, ALONE, "", nothing, string, 0))
        NATIVE((FUN_00572470, ALONE, "", nothing, string, 0))
        NATIVE((FUN_00572550, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_005729d0, ALONE, "", integer, 0))
        NATIVE((FUN_005724d0, ALONE, "", nothing, string, 0))
        NATIVE((FUN_00572a10, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_00572a00, ALONE, "", integer, 0))
        MARKED((FUN_00572b10, ALONE, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((LS_00574bc0, ALONE, "", nothing, string, 0))
        NATIVE((LS_00574be0, ALONE, "", nothing, string, 0))
        NATIVE((LS_00574c10, ALONE, "", nothing, string, integer, 0))
        NATIVE((LS_00574c50, ALONE, "", nothing, integer, integer, 0));
    NUMBERED(game);

    // campaign: natives 421 to 457
    campaign
        ->LS_007050b0(game)
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, campaign, 0))
        EVENT(("", integer, 0))
        STATE(("", nothing, integer, 0))
        STATE(("", nothing, integer, integer, 0))
        STATE(("", nothing, integer, integer, 0))
        STATE(("", nothing, integer, integer, integer, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        NATIVE((FUN_005715c0, ALONE, "", integer, 0))
        NATIVE((FUN_005718c0, ALONE, "", nothing, integer, string, string, string, integer, integer,
            integer, integer, integer, integer, integer, integer, integer, integer, 0))
        NATIVE((FUN_00571a50, ALONE, "", nothing, integer, string, string, string, integer, integer,
            integer, integer, integer, integer, integer, integer, integer, 0))
        NATIVE((FUN_00571aa0, ALONE, "", nothing, integer, string, string, string, integer, integer,
            integer, integer, integer, integer, integer, integer, 0))
        NATIVE((FUN_00571ae0, ALONE, "", nothing, integer, string, string, string, integer, integer,
            integer, integer, integer, integer, integer, 0))
        NATIVE((FUN_00571b20, ALONE, "", nothing, integer, string, string, string, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((FUN_00571b60, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00571bb0, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00571c00, ALONE, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_00571c70, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00571cd0, ALONE, "", nothing, integer, integer, integer, 0))
        NATIVE((FUN_00571d40, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00571f40, ALONE, "", integer, integer, 0))
        NATIVE((FUN_00571f20, ALONE, "", integer, integer, 0))
        NATIVE((FUN_00571de0, ALONE, "", integer, integer, 0))
        NATIVE((FUN_00571da0, ALONE, "", integer, integer, 0))
        NATIVE((FUN_00571e70, ALONE, "", integer, integer, integer, 0))
        NATIVE((FUN_00571e20, ALONE, "", integer, integer, integer, 0))
        NATIVE((FUN_00571ec0, ALONE, "", integer, integer, integer, 0))
        NATIVE((FUN_00571f60, ALONE, "", integer, 0))
        NATIVE((FUN_00572240, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00572280, ALONE, "", nothing, integer, integer, integer, 0))
        NATIVE((LS_00574210, ALONE, "", nothing, integer, 0))
        NATIVE((LS_00574220, ALONE, "", nothing, 0))
        NATIVE((LS_00574230, ALONE, "", nothing, 0))
        NATIVE((FUN_00572340, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00571f00, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00572540, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_005723a0, ALONE, "", nothing, integer, integer, integer, string, 0))
        NATIVE((LS_00574370, ALONE, "", integer, integer, 0))
        NATIVE((LS_00574390, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00572a60, ALONE, "", integer, 0))
        NATIVE((FUN_00572a50, ALONE, "", integer, 0))
        NATIVE((FUN_00572a30, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_00572a90, ALONE, "", nothing, integer, integer, 0))
        NATIVE((FUN_00572ae0, ALONE, "", integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0));
    NUMBERED(campaign);

    // player: natives 458 to 561
    player
        ->LS_007050b0(any)
        EVENT(("", integer, 0))
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, player, 0))
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, player, 0))
        NATIVE((ScriptHelper_SerializePlayer, WITH_OWNER, "", nothing, player, 0))
        MARKED((AddMoney, WITH_OWNER, "", nothing, integer, 0))
        MARKED((SetMoney, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetMoney, WITH_OWNER, "", integer, 0))
        MARKED((SetEnemy, WITH_OWNER, "", nothing, player, 0))
        MARKED((SetNeutral, WITH_OWNER, "", nothing, player, 0))
        MARKED((SetAlly, WITH_OWNER, "", nothing, player, 0))
        MARKED((SetScriptData, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((GetScriptData, WITH_OWNER, "", integer, integer, 0))
        MARKED((GetScriptUnit_468, WITH_OWNER, "", nothing, integer, commanded, 0))
        MARKED((LS_00588e40, WITH_OWNER, "", nothing, integer, commanded, integer, 0))
        MARKED((GetScriptUnit_467, WITH_OWNER, "", commanded, integer, 0))
        MARKED((GiveAllUnitsTo_466, WITH_OWNER, "", nothing, player, 0))
        MARKED((GiveAllUnitsTo_465, WITH_OWNER, "", nothing, player, integer, integer, integer, 0))
        MARKED((GiveAllBuildingsTo_464, WITH_OWNER, "", nothing, player, 0))
        MARKED((GiveAllBuildingsTo_463, WITH_OWNER, "", nothing, player, integer, integer, integer,
            0))
        MARKED((GiveTo, WITH_OWNER, "", nothing, player, commanded, 0))
        MARKED((GetNumberOfUnits_461, WITH_OWNER, "", integer, 0))
        MARKED((GetNumberOfUnits_460, WITH_OWNER, "", integer, integer, 0))
        MARKED((GetNumberOfUnits_459, WITH_OWNER, "", integer, integer, integer, integer, 0))
        MARKED((GetNumberOfBuildings_458, WITH_OWNER, "", integer, 0))
        MARKED((GetNumberOfBuildings_457, WITH_OWNER, "", integer, integer, 0))
        MARKED((GetNumberOfBuildings_456, WITH_OWNER, "", integer, integer, integer, integer, 0))
        MARKED((AIEnable, WITH_OWNER, "", nothing, integer, 0))
        MARKED((AIEnableFeatures, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((AIEnableFeatures2, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((GetStartingPointX, WITH_OWNER, "", integer, 0))
        MARKED((GetStartingPointY, WITH_OWNER, "", integer, 0))
        MARKED((IsPointLocated_450, WITH_OWNER, "", integer, integer, integer, integer, 0))
        MARKED((IsPointLocated_449, WITH_OWNER, "", integer, integer, integer, 0))
        MARKED((Defeat, WITH_OWNER, "", nothing, 0))
        MARKED((Victory, WITH_OWNER, "", nothing, 0))
        MARKED((FUN_005884b0, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, 0))
        MARKED((FUN_00588510, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, 0))
        MARKED((SetName, WITH_OWNER, "", nothing, string, 0))
        MARKED((GetName, WITH_OWNER, "", string, 0))
        MARKED((GetMoneyCollectedByNow, WITH_OWNER, "", integer, 0))
        MARKED((GetMoneySentToBase, WITH_OWNER, "", integer, 0))
        MARKED((GetMoneySentToOrbit_440, WITH_OWNER, "", integer, 0))
        MARKED((EnableSendingToBase, WITH_OWNER, "", nothing, integer, 0))
        MARKED((EnableMilitaryUnitsLimit, WITH_OWNER, "", nothing, integer, 0))
        MARKED((SetMilitaryUnitsLimit, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetMilitaryUnitsLimit, WITH_OWNER, "", integer, 0))
        MARKED((SetPointToAssemble, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((SetPointToGuard, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((SetPointToAvoid, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((SetPointToQuarter, WITH_OWNER, "", nothing, integer, integer, integer, integer, 0))
        MARKED((GetIFF, WITH_OWNER, "", integer, 0))
        MARKED((GetNumber, WITH_OWNER, "", integer, 0))
        MARKED((GetSideColor, WITH_OWNER, "", integer, 0))
        MARKED((SetSideColor, WITH_OWNER, "", nothing, integer, 0))
        MARKED((EnableResearch, WITH_OWNER, "", nothing, string, integer, 0))
        MARKED((AddResearch, WITH_OWNER, "", nothing, string, 0))
        MARKED((EnableBuilding, WITH_OWNER, "", nothing, string, integer, 0))
        MARKED((EnableCommand, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((IsCommandEnabled, WITH_OWNER, "", integer, integer, 0))
        MARKED((IsCommandDisabled, WITH_OWNER, "", integer, integer, 0))
        MARKED((SetBuildingTypeRecyclePercent, WITH_OWNER, "", nothing, integer, integer, 0))
        MARKED((GetBuildingTypeRecyclePercent, WITH_OWNER, "", integer, integer, 0))
        MARKED((SetDefaultUnitsRecyclePercent, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetDefaultUnitsRecyclePercent, WITH_OWNER, "", integer, 0))
        MARKED((AddUnitToSpecialTab, WITH_OWNER, "", nothing, commanded, integer, integer, 0))
        MARKED((FUN_00588740, WITH_OWNER, "", commanded, integer, integer, integer, string, string,
            string, string, string, string, 0))
        MARKED((GetRace, WITH_OWNER, "", integer, 0))
        MARKED((CreateDefaultUnit, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((RussianAttack_423, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((Attack_422, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((Attack_421, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((RussianAttack_420, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((ChooseEnemy, WITH_OWNER, "", nothing, player, 0))
        MARKED((FUN_0058d2b0, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d2e0, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d310, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d340, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d380, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d3c0, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d400, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d440, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058d480, WITH_OWNER, "", nothing, integer, 0))
        MARKED((SetAIScript, WITH_OWNER, "", nothing, string, 0))
        MARKED((FUN_0058db20, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058db40, WITH_OWNER, "", nothing, player, 0))
        MARKED((FUN_0058d690, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((FUN_0058d8f0, WITH_OWNER, "", nothing, 0))
        MARKED((FUN_0058d980, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058dad0, WITH_OWNER, "", nothing, 0))
        MARKED((FUN_0058dfc0, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058dff0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_0058e280, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058e2a0, WITH_OWNER, "", integer, 0))
        MARKED((FUN_0058e180, WITH_OWNER, "", integer, 0))
        MARKED((IsEnemy, WITH_OWNER, "", integer, player, 0))
        MARKED((IsAlly, WITH_OWNER, "", integer, player, 0))
        MARKED((IsNeutral, WITH_OWNER, "", integer, player, 0))
        MARKED((GetMoneySentToOrbit_1003, WITH_OWNER, "", integer, 0))
        MARKED((FUN_0058e1b0, WITH_OWNER, "", player, 0))
        MARKED((FUN_005885f0, WITH_OWNER, "", commanded, integer, integer, integer, string, string,
            string, string, string, string, 0))
        MARKED((FUN_00588630, WITH_OWNER, "", commanded, integer, integer, integer, string, string,
            string, string, string, string, integer, 0))
        MARKED((FUN_0058e230, WITH_OWNER, "", nothing, integer, 0))
        MARKED((FUN_0058e250, WITH_OWNER, "", integer, 0))
        MARKED((LS_005913f0, WITH_OWNER, "", nothing, integer, 0))
        MARKED((LS_00591410, WITH_OWNER, "", integer, 0));
    NUMBERED(player);

    // mission: natives 562 to 1116
    mission
        ->LS_007050b0(game)
        NATIVE((FUN_00547ac0, WITH_OWNER, "", nothing, mission, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        EVENT(("", integer, integer, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", nothing, 0))
        STATE(("", integer, 0))
        STATE(("", integer, 0))
        STATE(("", integer, integer, player, 0))
        STATE(("", integer, unit, 0))
        STATE(("", integer, unit, 0))
        STATE(("", integer, 0))
        NATIVE((GetWorldNum, WITH_OWNER, "", integer, 0))
        NATIVE((FUN_00590740, ALONE, "", nothing, integer, integer, 0))
        NATIVE((SetTimer, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((EndMission, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((GetMissionTime, WITH_OWNER, "", integer, 0))
        NATIVE((GetPlayer, WITH_OWNER, "", player, integer, 0))
        NATIVE((EnableGoal, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((SetGoalState, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((GetGoalState, WITH_OWNER, "", integer, integer, 0))
        NATIVE((Rain, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((Snow, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((Storm, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((MeteorRain, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((Wind, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((Lighting, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((Meteor, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        NATIVE((KillArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((DamageArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((ShowArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((LS_00593d70, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer,
            integer, 0))
        NATIVE((HideArea, WITH_OWNER, "", nothing, integer, integer, integer, integer, integer, 0))
        NATIVE((GetUnit_879, WITH_OWNER, "", commanded, integer, integer, 0))
        NATIVE((GetUnit_878, WITH_OWNER, "", commanded, integer, integer, integer, 0))
        NATIVE((GetLeft, WITH_OWNER, "", integer, 0))
        NATIVE((GetRight, WITH_OWNER, "", integer, 0))
        NATIVE((GetTop, WITH_OWNER, "", integer, 0))
        NATIVE((GetBottom, WITH_OWNER, "", integer, 0))
        NATIVE((EnableEndMissionButton_873, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((EnableEndMissionButton_872, WITH_OWNER, "", nothing, integer, integer, 0))
        NATIVE((EnableMissionGoalsButton, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((IsGoalEnabled, WITH_OWNER, "", integer, integer, 0))
        NATIVE((CallCamera, WITH_OWNER, "", nothing, 0))
        NATIVE((FUN_005912e0, ALONE, "", nothing, integer, 0))
        NATIVE((PointExist, WITH_OWNER, "", integer, integer, 0))
        NATIVE((GetPointX, WITH_OWNER, "", integer, integer, 0))
        NATIVE((GetPointY, WITH_OWNER, "", integer, integer, 0))
        NATIVE((GetPointZ, WITH_OWNER, "", integer, integer, 0))
        NATIVE((ResourcesLeftInMoney, WITH_OWNER, "", integer, 0))
        NATIVE((CreateArtefact, WITH_OWNER, "", nothing, string, integer, integer, integer, integer,
            integer, 0))
        NATIVE((CreateArtefact2, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((FUN_005b55a0, ALONE, "", nothing, commanded, integer, 0))
        NATIVE((FUN_005912f0, ALONE, "", nothing, integer, 0))
        NATIVE((FUN_00591310, ALONE, "", nothing, integer, 0))
        NATIVE((RegisterGoal_862, WITH_OWNER, "", nothing, integer, string, 0))
        NATIVE((AddBriefing_733, WITH_OWNER, "", nothing, string, 0))
        NATIVE((SetConsoleText, WITH_OWNER, "", nothing, string, 0))
        NATIVE((SetConsoleTextCol, WITH_OWNER, "", nothing, integer, string, 0))
        NATIVE((EnableUnitSounds, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((EnableBuildingSounds, WITH_OWNER, "", nothing, integer, 0))
        NATIVE((GetTerrainType, WITH_OWNER, "", integer, 0))
        NATIVE((RegisterGoal_859, WITH_OWNER, "", nothing, integer, string, integer, 0))
        NATIVE((RegisterGoal_858, WITH_OWNER, "", nothing, integer, string, string, 0))
        NATIVE((RegisterGoal_857, WITH_OWNER, "", nothing, integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_856, WITH_OWNER, "", nothing, integer, string, integer, string, 0))
        NATIVE((RegisterGoal_855, WITH_OWNER, "", nothing, integer, string, string, integer, 0))
        NATIVE((RegisterGoal_854, WITH_OWNER, "", nothing, integer, string, string, string, 0))
        NATIVE((RegisterGoal_853, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, 0))
        NATIVE((RegisterGoal_852, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, 0))
        NATIVE((RegisterGoal_851, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, 0))
        NATIVE((RegisterGoal_850, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            0))
        NATIVE((RegisterGoal_849, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, 0))
        NATIVE((RegisterGoal_848, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            0))
        NATIVE((RegisterGoal_847, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            0))
        NATIVE((RegisterGoal_846, WITH_OWNER, "", nothing, integer, string, string, string, string,
            0))
        NATIVE((RegisterGoal_845, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, 0))
        NATIVE((RegisterGoal_844, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, 0))
        NATIVE((RegisterGoal_843, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, 0))
        NATIVE((RegisterGoal_842, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, 0))
        NATIVE((RegisterGoal_841, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_840, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, 0))
        NATIVE((RegisterGoal_839, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, 0))
        NATIVE((RegisterGoal_838, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, 0))
        NATIVE((RegisterGoal_837, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, 0))
        NATIVE((RegisterGoal_836, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, 0))
        NATIVE((RegisterGoal_835, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, 0))
        NATIVE((RegisterGoal_834, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, 0))
        NATIVE((RegisterGoal_833, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, 0))
        NATIVE((RegisterGoal_832, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, 0))
        NATIVE((RegisterGoal_831, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, 0))
        NATIVE((RegisterGoal_830, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, 0))
        NATIVE((RegisterGoal_829, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_828, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_827, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_826, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, 0))
        NATIVE((RegisterGoal_825, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_824, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, 0))
        NATIVE((RegisterGoal_823, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, 0))
        NATIVE((RegisterGoal_822, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, 0))
        NATIVE((RegisterGoal_821, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_820, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_819, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_818, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_817, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_816, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, string, 0))
        NATIVE((RegisterGoal_815, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, integer, 0))
        NATIVE((RegisterGoal_814, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, string, 0))
        NATIVE((RegisterGoal_813, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_812, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_811, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_810, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, 0))
        NATIVE((RegisterGoal_809, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_808, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, string, 0))
        NATIVE((RegisterGoal_807, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, integer, 0))
        NATIVE((RegisterGoal_806, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, string, 0))
        NATIVE((RegisterGoal_805, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, integer, 0))
        NATIVE((RegisterGoal_804, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, string, 0))
        NATIVE((RegisterGoal_803, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, integer, 0))
        NATIVE((RegisterGoal_802, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, string, 0))
        NATIVE((RegisterGoal_801, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, integer, 0))
        NATIVE((RegisterGoal_800, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, string, 0))
        NATIVE((RegisterGoal_799, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, integer, 0))
        NATIVE((RegisterGoal_798, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, string, 0))
        NATIVE((RegisterGoal_797, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((RegisterGoal_796, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, string, 0))
        NATIVE((RegisterGoal_795, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, integer, 0))
        NATIVE((RegisterGoal_794, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, string, 0))
        NATIVE((RegisterGoal_793, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_792, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, string, 0))
        NATIVE((RegisterGoal_791, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, integer, 0))
        NATIVE((RegisterGoal_790, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, string, 0))
        NATIVE((RegisterGoal_789, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, integer, 0))
        NATIVE((RegisterGoal_788, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, string, 0))
        NATIVE((RegisterGoal_787, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, integer, 0))
        NATIVE((RegisterGoal_786, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, string, 0))
        NATIVE((RegisterGoal_785, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, integer, 0))
        NATIVE((RegisterGoal_784, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, string, 0))
        NATIVE((RegisterGoal_783, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, integer, 0))
        NATIVE((RegisterGoal_782, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, string, 0))
        NATIVE((RegisterGoal_781, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, integer, 0))
        NATIVE((RegisterGoal_780, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, string, 0))
        NATIVE((RegisterGoal_779, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, integer, 0))
        NATIVE((RegisterGoal_778, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, string, 0))
        NATIVE((RegisterGoal_777, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_776, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, string, 0))
        NATIVE((RegisterGoal_775, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, integer, 0))
        NATIVE((RegisterGoal_774, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, string, 0))
        NATIVE((RegisterGoal_773, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_772, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_771, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_770, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_769, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_768, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, integer, string, 0))
        NATIVE((RegisterGoal_767, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, string, integer, 0))
        NATIVE((RegisterGoal_766, WITH_OWNER, "", nothing, integer, string, integer, string, string,
            string, string, string, 0))
        NATIVE((RegisterGoal_765, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, integer, 0))
        NATIVE((RegisterGoal_764, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, string, 0))
        NATIVE((RegisterGoal_763, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, integer, 0))
        NATIVE((RegisterGoal_762, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, string, 0))
        NATIVE((RegisterGoal_761, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, integer, 0))
        NATIVE((RegisterGoal_760, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, string, 0))
        NATIVE((RegisterGoal_759, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, integer, 0))
        NATIVE((RegisterGoal_758, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, string, 0))
        NATIVE((RegisterGoal_757, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_756, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_755, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_754, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_753, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_752, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, integer, string, 0))
        NATIVE((RegisterGoal_751, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, string, integer, 0))
        NATIVE((RegisterGoal_750, WITH_OWNER, "", nothing, integer, string, string, integer, string,
            string, string, string, 0))
        NATIVE((RegisterGoal_749, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_748, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_747, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_746, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            integer, string, string, 0))
        NATIVE((RegisterGoal_745, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_744, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, integer, string, 0))
        NATIVE((RegisterGoal_743, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, string, integer, 0))
        NATIVE((RegisterGoal_742, WITH_OWNER, "", nothing, integer, string, string, string, integer,
            string, string, string, 0))
        NATIVE((RegisterGoal_741, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, integer, integer, 0))
        NATIVE((RegisterGoal_740, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, integer, string, 0))
        NATIVE((RegisterGoal_739, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, string, integer, 0))
        NATIVE((RegisterGoal_738, WITH_OWNER, "", nothing, integer, string, string, string, string,
            integer, string, string, 0))
        NATIVE((RegisterGoal_737, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, integer, integer, 0))
        NATIVE((RegisterGoal_736, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, integer, string, 0))
        NATIVE((RegisterGoal_735, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, string, integer, 0))
        NATIVE((RegisterGoal_734, WITH_OWNER, "", nothing, integer, string, string, string, string,
            string, string, string, 0))
        NATIVE((AddBriefing_732, WITH_OWNER, "", nothing, string, integer, 0))
        NATIVE((AddBriefing_731, WITH_OWNER, "", nothing, string, string, 0))
        NATIVE((AddBriefing_730, WITH_OWNER, "", nothing, string, integer, integer, 0))
        NATIVE((AddBriefing_729, WITH_OWNER, "", nothing, string, integer, string, 0))
        NATIVE((AddBriefing_728, WITH_OWNER, "", nothing, string, string, integer, 0))
        NATIVE((AddBriefing_727, WITH_OWNER, "", nothing, string, string, string, 0))
        NATIVE((AddBriefing_726, WITH_OWNER, "", nothing, string, integer, integer, integer, 0))
        NATIVE((AddBriefing_725, WITH_OWNER, "", nothing, string, integer, integer, string, 0))
        NATIVE((AddBriefing_724, WITH_OWNER, "", nothing, string, integer, string, integer, 0))
        NATIVE((AddBriefing_723, WITH_OWNER, "", nothing, string, integer, string, string, 0))
        NATIVE((AddBriefing_722, WITH_OWNER, "", nothing, string, string, integer, integer, 0))
        NATIVE((AddBriefing_721, WITH_OWNER, "", nothing, string, string, integer, string, 0))
        NATIVE((AddBriefing_720, WITH_OWNER, "", nothing, string, string, string, integer, 0))
        NATIVE((AddBriefing_719, WITH_OWNER, "", nothing, string, string, string, string, 0))
        NATIVE((AddBriefing_718, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_717, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            0))
        NATIVE((AddBriefing_716, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            0))
        NATIVE((AddBriefing_715, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            0))
        NATIVE((AddBriefing_714, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            0))
        NATIVE((AddBriefing_713, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            0))
        NATIVE((AddBriefing_712, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            0))
        NATIVE((AddBriefing_711, WITH_OWNER, "", nothing, string, integer, string, string, string,
            0))
        NATIVE((AddBriefing_710, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            0))
        NATIVE((AddBriefing_709, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            0))
        NATIVE((AddBriefing_708, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            0))
        NATIVE((AddBriefing_707, WITH_OWNER, "", nothing, string, string, integer, string, string,
            0))
        NATIVE((AddBriefing_706, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            0))
        NATIVE((AddBriefing_705, WITH_OWNER, "", nothing, string, string, string, integer, string,
            0))
        NATIVE((AddBriefing_704, WITH_OWNER, "", nothing, string, string, string, string, integer,
            0))
        NATIVE((AddBriefing_703, WITH_OWNER, "", nothing, string, string, string, string, string,
            0))
        NATIVE((AddBriefing_702, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_701, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_700, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            integer, 0))
        NATIVE((AddBriefing_699, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            string, 0))
        NATIVE((AddBriefing_698, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            integer, 0))
        NATIVE((AddBriefing_697, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            string, 0))
        NATIVE((AddBriefing_696, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            integer, 0))
        NATIVE((AddBriefing_695, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            string, 0))
        NATIVE((AddBriefing_694, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_693, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            string, 0))
        NATIVE((AddBriefing_692, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            integer, 0))
        NATIVE((AddBriefing_691, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            string, 0))
        NATIVE((AddBriefing_690, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            integer, 0))
        NATIVE((AddBriefing_689, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            string, 0))
        NATIVE((AddBriefing_688, WITH_OWNER, "", nothing, string, integer, string, string, string,
            integer, 0))
        NATIVE((AddBriefing_687, WITH_OWNER, "", nothing, string, integer, string, string, string,
            string, 0))
        NATIVE((AddBriefing_686, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_685, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            string, 0))
        NATIVE((AddBriefing_684, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            integer, 0))
        NATIVE((AddBriefing_683, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            string, 0))
        NATIVE((AddBriefing_682, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            integer, 0))
        NATIVE((AddBriefing_681, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            string, 0))
        NATIVE((AddBriefing_680, WITH_OWNER, "", nothing, string, string, integer, string, string,
            integer, 0))
        NATIVE((AddBriefing_679, WITH_OWNER, "", nothing, string, string, integer, string, string,
            string, 0))
        NATIVE((AddBriefing_678, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            integer, 0))
        NATIVE((AddBriefing_677, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            string, 0))
        NATIVE((AddBriefing_676, WITH_OWNER, "", nothing, string, string, string, integer, string,
            integer, 0))
        NATIVE((AddBriefing_675, WITH_OWNER, "", nothing, string, string, string, integer, string,
            string, 0))
        NATIVE((AddBriefing_674, WITH_OWNER, "", nothing, string, string, string, string, integer,
            integer, 0))
        NATIVE((AddBriefing_673, WITH_OWNER, "", nothing, string, string, string, string, integer,
            string, 0))
        NATIVE((AddBriefing_672, WITH_OWNER, "", nothing, string, string, string, string, string,
            integer, 0))
        NATIVE((AddBriefing_671, WITH_OWNER, "", nothing, string, string, string, string, string,
            string, 0))
        NATIVE((AddBriefing_670, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((AddBriefing_669, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, string, 0))
        NATIVE((AddBriefing_668, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, integer, 0))
        NATIVE((AddBriefing_667, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, string, 0))
        NATIVE((AddBriefing_666, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_665, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_664, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_663, WITH_OWNER, "", nothing, string, integer, integer, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_662, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_661, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_660, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_659, WITH_OWNER, "", nothing, string, integer, integer, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_658, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_657, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_656, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_655, WITH_OWNER, "", nothing, string, integer, integer, string, string,
            string, string, 0))
        NATIVE((AddBriefing_654, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_653, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_652, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            string, integer, 0))
        NATIVE((AddBriefing_651, WITH_OWNER, "", nothing, string, integer, string, integer, integer,
            string, string, 0))
        NATIVE((AddBriefing_650, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_649, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_648, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_647, WITH_OWNER, "", nothing, string, integer, string, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_646, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_645, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_644, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_643, WITH_OWNER, "", nothing, string, integer, string, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_642, WITH_OWNER, "", nothing, string, integer, string, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_641, WITH_OWNER, "", nothing, string, integer, string, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_640, WITH_OWNER, "", nothing, string, integer, string, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_639, WITH_OWNER, "", nothing, string, integer, string, string, string,
            string, string, 0))
        NATIVE((AddBriefing_638, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_637, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_636, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            string, integer, 0))
        NATIVE((AddBriefing_635, WITH_OWNER, "", nothing, string, string, integer, integer, integer,
            string, string, 0))
        NATIVE((AddBriefing_634, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_633, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_632, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_631, WITH_OWNER, "", nothing, string, string, integer, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_630, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_629, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_628, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_627, WITH_OWNER, "", nothing, string, string, integer, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_626, WITH_OWNER, "", nothing, string, string, integer, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_625, WITH_OWNER, "", nothing, string, string, integer, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_624, WITH_OWNER, "", nothing, string, string, integer, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_623, WITH_OWNER, "", nothing, string, string, integer, string, string,
            string, string, 0))
        NATIVE((AddBriefing_622, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_621, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            integer, string, 0))
        NATIVE((AddBriefing_620, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            string, integer, 0))
        NATIVE((AddBriefing_619, WITH_OWNER, "", nothing, string, string, string, integer, integer,
            string, string, 0))
        NATIVE((AddBriefing_618, WITH_OWNER, "", nothing, string, string, string, integer, string,
            integer, integer, 0))
        NATIVE((AddBriefing_617, WITH_OWNER, "", nothing, string, string, string, integer, string,
            integer, string, 0))
        NATIVE((AddBriefing_616, WITH_OWNER, "", nothing, string, string, string, integer, string,
            string, integer, 0))
        NATIVE((AddBriefing_615, WITH_OWNER, "", nothing, string, string, string, integer, string,
            string, string, 0))
        NATIVE((AddBriefing_614, WITH_OWNER, "", nothing, string, string, string, string, integer,
            integer, integer, 0))
        NATIVE((AddBriefing_613, WITH_OWNER, "", nothing, string, string, string, string, integer,
            integer, string, 0))
        NATIVE((AddBriefing_612, WITH_OWNER, "", nothing, string, string, string, string, integer,
            string, integer, 0))
        NATIVE((AddBriefing_611, WITH_OWNER, "", nothing, string, string, string, string, integer,
            string, string, 0))
        NATIVE((AddBriefing_610, WITH_OWNER, "", nothing, string, string, string, string, string,
            integer, integer, 0))
        NATIVE((AddBriefing_609, WITH_OWNER, "", nothing, string, string, string, string, string,
            integer, string, 0))
        NATIVE((AddBriefing_608, WITH_OWNER, "", nothing, string, string, string, string, string,
            string, integer, 0))
        NATIVE((AddBriefing_607, WITH_OWNER, "", nothing, string, string, string, string, string,
            string, string, 0))
        NATIVE((SetConsoleText2_606, WITH_OWNER, "", nothing, string, integer, 0))
        NATIVE((SetConsoleText2_605, WITH_OWNER, "", nothing, string, string, 0))
        NATIVE((SetConsoleText2_604, WITH_OWNER, "", nothing, string, integer, integer, 0))
        NATIVE((SetConsoleText2_603, WITH_OWNER, "", nothing, string, integer, string, 0))
        NATIVE((SetConsoleText2_602, WITH_OWNER, "", nothing, string, string, integer, 0))
        NATIVE((SetConsoleText2_601, WITH_OWNER, "", nothing, string, string, string, 0))
        NATIVE((SetConsoleText2_600, WITH_OWNER, "", nothing, string, integer, integer, integer, 0))
        NATIVE((SetConsoleText2_599, WITH_OWNER, "", nothing, string, integer, integer, string, 0))
        NATIVE((SetConsoleText2_598, WITH_OWNER, "", nothing, string, integer, string, integer, 0))
        NATIVE((SetConsoleText2_597, WITH_OWNER, "", nothing, string, integer, string, string, 0))
        NATIVE((SetConsoleText2_596, WITH_OWNER, "", nothing, string, string, integer, integer, 0))
        NATIVE((SetConsoleText2_595, WITH_OWNER, "", nothing, string, string, integer, string, 0))
        NATIVE((SetConsoleText2_594, WITH_OWNER, "", nothing, string, string, string, integer, 0))
        NATIVE((SetConsoleText2_593, WITH_OWNER, "", nothing, string, string, string, string, 0))
        NATIVE((SetConsoleText2_592, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, 0))
        NATIVE((SetConsoleText2_591, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, 0))
        NATIVE((SetConsoleText2_590, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, 0))
        NATIVE((SetConsoleText2_589, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, 0))
        NATIVE((SetConsoleText2_588, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, 0))
        NATIVE((SetConsoleText2_587, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, 0))
        NATIVE((SetConsoleText2_586, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, 0))
        NATIVE((SetConsoleText2_585, WITH_OWNER, "", nothing, string, integer, string, string,
            string, 0))
        NATIVE((SetConsoleText2_584, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, 0))
        NATIVE((SetConsoleText2_583, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, 0))
        NATIVE((SetConsoleText2_582, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, 0))
        NATIVE((SetConsoleText2_581, WITH_OWNER, "", nothing, string, string, integer, string,
            string, 0))
        NATIVE((SetConsoleText2_580, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, 0))
        NATIVE((SetConsoleText2_579, WITH_OWNER, "", nothing, string, string, string, integer,
            string, 0))
        NATIVE((SetConsoleText2_578, WITH_OWNER, "", nothing, string, string, string, string,
            integer, 0))
        NATIVE((SetConsoleText2_577, WITH_OWNER, "", nothing, string, string, string, string,
            string, 0))
        NATIVE((SetConsoleText2_576, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_575, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_574, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_573, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_572, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_571, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_570, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_569, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, string, 0))
        NATIVE((SetConsoleText2_568, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_567, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_566, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_565, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_564, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_563, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_562, WITH_OWNER, "", nothing, string, integer, string, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_561, WITH_OWNER, "", nothing, string, integer, string, string,
            string, string, 0))
        NATIVE((SetConsoleText2_560, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_559, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_558, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_557, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_556, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_555, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_554, WITH_OWNER, "", nothing, string, string, integer, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_553, WITH_OWNER, "", nothing, string, string, integer, string,
            string, string, 0))
        NATIVE((SetConsoleText2_552, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, integer, 0))
        NATIVE((SetConsoleText2_551, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, string, 0))
        NATIVE((SetConsoleText2_550, WITH_OWNER, "", nothing, string, string, string, integer,
            string, integer, 0))
        NATIVE((SetConsoleText2_549, WITH_OWNER, "", nothing, string, string, string, integer,
            string, string, 0))
        NATIVE((SetConsoleText2_548, WITH_OWNER, "", nothing, string, string, string, string,
            integer, integer, 0))
        NATIVE((SetConsoleText2_547, WITH_OWNER, "", nothing, string, string, string, string,
            integer, string, 0))
        NATIVE((SetConsoleText2_546, WITH_OWNER, "", nothing, string, string, string, string,
            string, integer, 0))
        NATIVE((SetConsoleText2_545, WITH_OWNER, "", nothing, string, string, string, string,
            string, string, 0))
        NATIVE((SetConsoleText2_544, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_543, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_542, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_541, WITH_OWNER, "", nothing, string, integer, integer, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_540, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_539, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_538, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_537, WITH_OWNER, "", nothing, string, integer, integer, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_536, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_535, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_534, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_533, WITH_OWNER, "", nothing, string, integer, integer, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_532, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_531, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_530, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_529, WITH_OWNER, "", nothing, string, integer, integer, string,
            string, string, string, 0))
        NATIVE((SetConsoleText2_528, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_527, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_526, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_525, WITH_OWNER, "", nothing, string, integer, string, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_524, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_523, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_522, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_521, WITH_OWNER, "", nothing, string, integer, string, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_520, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_519, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_518, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_517, WITH_OWNER, "", nothing, string, integer, string, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_516, WITH_OWNER, "", nothing, string, integer, string, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_515, WITH_OWNER, "", nothing, string, integer, string, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_514, WITH_OWNER, "", nothing, string, integer, string, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_513, WITH_OWNER, "", nothing, string, integer, string, string,
            string, string, string, 0))
        NATIVE((SetConsoleText2_512, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_511, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_510, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_509, WITH_OWNER, "", nothing, string, string, integer, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_508, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_507, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_506, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_505, WITH_OWNER, "", nothing, string, string, integer, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_504, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_503, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_502, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_501, WITH_OWNER, "", nothing, string, string, integer, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_500, WITH_OWNER, "", nothing, string, string, integer, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_499, WITH_OWNER, "", nothing, string, string, integer, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_498, WITH_OWNER, "", nothing, string, string, integer, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_497, WITH_OWNER, "", nothing, string, string, integer, string,
            string, string, string, 0))
        NATIVE((SetConsoleText2_496, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_495, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_494, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_493, WITH_OWNER, "", nothing, string, string, string, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_492, WITH_OWNER, "", nothing, string, string, string, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_491, WITH_OWNER, "", nothing, string, string, string, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_490, WITH_OWNER, "", nothing, string, string, string, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_489, WITH_OWNER, "", nothing, string, string, string, integer,
            string, string, string, 0))
        NATIVE((SetConsoleText2_488, WITH_OWNER, "", nothing, string, string, string, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleText2_487, WITH_OWNER, "", nothing, string, string, string, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleText2_486, WITH_OWNER, "", nothing, string, string, string, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleText2_485, WITH_OWNER, "", nothing, string, string, string, string,
            integer, string, string, 0))
        NATIVE((SetConsoleText2_484, WITH_OWNER, "", nothing, string, string, string, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleText2_483, WITH_OWNER, "", nothing, string, string, string, string,
            string, integer, string, 0))
        NATIVE((SetConsoleText2_482, WITH_OWNER, "", nothing, string, string, string, string,
            string, string, integer, 0))
        NATIVE((SetConsoleText2_481, WITH_OWNER, "", nothing, string, string, string, string,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1134, WITH_OWNER, "", nothing, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1133, WITH_OWNER, "", nothing, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1132, WITH_OWNER, "", nothing, integer, string, integer, integer,
            0))
        NATIVE((SetConsoleTextCol2_1131, WITH_OWNER, "", nothing, integer, string, integer, string,
            0))
        NATIVE((SetConsoleTextCol2_1130, WITH_OWNER, "", nothing, integer, string, string, integer,
            0))
        NATIVE((SetConsoleTextCol2_1129, WITH_OWNER, "", nothing, integer, string, string, string,
            0))
        NATIVE((SetConsoleTextCol2_1128, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1127, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, 0))
        NATIVE((SetConsoleTextCol2_1126, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1125, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, 0))
        NATIVE((SetConsoleTextCol2_1124, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1123, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, 0))
        NATIVE((SetConsoleTextCol2_1122, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, 0))
        NATIVE((SetConsoleTextCol2_1121, WITH_OWNER, "", nothing, integer, string, string, string,
            string, 0))
        NATIVE((SetConsoleTextCol2_1120, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1119, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1118, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1117, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1116, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1115, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1114, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1113, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1112, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1111, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1110, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1109, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1108, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1107, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, 0))
        NATIVE((SetConsoleTextCol2_1106, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, 0))
        NATIVE((SetConsoleTextCol2_1105, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, 0))
        NATIVE((SetConsoleTextCol2_1104, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1103, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1102, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1101, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1100, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1099, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1098, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1097, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1096, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1095, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1094, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1093, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1092, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1091, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1090, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1089, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1088, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1087, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1086, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1085, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1084, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1083, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1082, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1081, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1080, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1079, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1078, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1077, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1076, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1075, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1074, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1073, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1072, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1071, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1070, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1069, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1068, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1067, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1066, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1065, WITH_OWNER, "", nothing, integer, string, integer, integer,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1064, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1063, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1062, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1061, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1060, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1059, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1058, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1057, WITH_OWNER, "", nothing, integer, string, integer, integer,
            string, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1056, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1055, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1054, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1053, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1052, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1051, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1050, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1049, WITH_OWNER, "", nothing, integer, string, integer, string,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1048, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1047, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1046, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1045, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1044, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1043, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1042, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1041, WITH_OWNER, "", nothing, integer, string, integer, string,
            string, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1040, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1039, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1038, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1037, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1036, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1035, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1034, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1033, WITH_OWNER, "", nothing, integer, string, string, integer,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1032, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1031, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1030, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1029, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1028, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1027, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1026, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1025, WITH_OWNER, "", nothing, integer, string, string, integer,
            string, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1024, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1023, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1022, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1021, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1020, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1019, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1018, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1017, WITH_OWNER, "", nothing, integer, string, string, string,
            integer, string, string, string, 0))
        NATIVE((SetConsoleTextCol2_1016, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1015, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1014, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1013, WITH_OWNER, "", nothing, integer, string, string, string,
            string, integer, string, string, 0))
        NATIVE((SetConsoleTextCol2_1012, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, integer, integer, 0))
        NATIVE((SetConsoleTextCol2_1011, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, integer, string, 0))
        NATIVE((SetConsoleTextCol2_1010, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, string, integer, 0))
        NATIVE((SetConsoleTextCol2_1009, WITH_OWNER, "", nothing, integer, string, string, string,
            string, string, string, string, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0))
        STATE(("", integer, integer, integer, integer, integer, 0));
    NUMBERED(mission);

    // commanded: natives 1117 to 1244
    commanded
        ->LS_007050b0(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, commanded, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, commanded, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((GetHP, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxHP, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateHP, WITH_OWNER, "", nothing, 0))
        MARKED((GetAmmo, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxAmmo, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateAmmo, WITH_OWNER, "", nothing, 0))
        MARKED((GetShield, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxShield, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateShield, WITH_OWNER, "", nothing, 0))
        MARKED((GetElectronics, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxElectronics, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateElectronics, WITH_OWNER, "", nothing, 0))
        MARKED((GetTemperature, WITH_OWNER, "", integer, 0))
        MARKED((GetMaxTemperature, WITH_OWNER, "", integer, 0))
        MARKED((RegenerateTemperature, WITH_OWNER, "", nothing, 0))
        MARKED((IsInWorld, WITH_OWNER, "", integer, integer, 0))
        MARKED((ChangePlayer, WITH_OWNER, "", nothing, player, 0))
        MARKED((Repaint, WITH_OWNER, "", nothing, player, 0))
        MARKED((BeginRecord, WITH_OWNER, "", nothing, 0))
        MARKED((EndRecord, WITH_OWNER, "", nothing, 0))
        MARKED((BeginQuickRecord, WITH_OWNER, "", nothing, 0))
        MARKED((EndQuickRecord, WITH_OWNER, "", nothing, 0))
        MARKED((RepeatRecordExecution, WITH_OWNER, "", nothing, 0))
        MARKED((ExecuteRecord, WITH_OWNER, "", nothing, 0))
        MARKED((SetObjectRecyclePercent, WITH_OWNER, "", nothing, integer, 0))
        MARKED((GetObjectRecyclePercent, WITH_OWNER, "", integer, 0))
        MARKED((LS_005912d0, WITH_OWNER, "", nothing, string, 0))
        MARKED((CommandStop, WITH_OWNER, "", nothing, 0))
        MARKED((CommandLand, WITH_OWNER, "", nothing, 0))
        MARKED((CommandMove, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandAttack, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandAttackOnPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandEscort, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandHoldPosition, WITH_OWNER, "", nothing, 0))
        MARKED((CommandPatrol, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandSetHarvestPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandRepair, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandConvert, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandRepaint, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUpgrade, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandSetContainerSource, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandGetSingleContainer, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandSetContainerDestination, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandEnter, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandSendSupplyRequest, WITH_OWNER, "", nothing, 0))
        MARKED((CommandFlyForSupply, WITH_OWNER, "", nothing, 0))
        MARKED((CommandSetTransporterSupplyCenter, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandMoveToSupplyCenterForLoading, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterGetUnit, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandTransporterPutUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterPutUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterDropUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterDropUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoGetUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoPutUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandUserNoParam0, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam1, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam2, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam3, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam4, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam5, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam6, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam7, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam8, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam9, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserObject0, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject1, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject2, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject3, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject4, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject5, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject6, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject7, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject8, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserObject9, WITH_OWNER, "", nothing, commanded, 0))
        MARKED((CommandUserPoint0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint1, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint2, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint3, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint4, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint5, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint6, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint7, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint8, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint9, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((BuildingTurnOnOff, WITH_OWNER, "", nothing, integer, 0))
        MARKED((BuildingSuperAttack, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingAutodestruction, WITH_OWNER, "", nothing, 0))
        MARKED((SoldBuilding, WITH_OWNER, "", nothing, 0))
        MARKED((BuildingCreateRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateSnow, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateRainStorm, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateMeteorRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateWind, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingRemoveCloud, WITH_OWNER, "", nothing, integer, integer, integer, 0));
    NUMBERED(commanded);

    // building: natives 1245 to 1345
    building
        ->LS_007050b0(unit)
        NATIVE((ScriptHelper_Release, WITH_OWNER, "", nothing, building, 0))
        NATIVE((ScriptHelper_Hold, WITH_OWNER, "", nothing, building, 0))
        NATIVE((ScriptHelper_SerializeCounted, WITH_OWNER, "", nothing, building, 0))
        MARKED((CommandStop, WITH_OWNER, "", nothing, 0))
        MARKED((CommandLand, WITH_OWNER, "", nothing, 0))
        MARKED((CommandMove, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandAttack, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandAttackOnPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandEscort, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandHoldPosition, WITH_OWNER, "", nothing, 0))
        MARKED((CommandPatrol, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandSetHarvestPoint, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandRepair, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandConvert, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandRepaint, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUpgrade, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandSetContainerSource, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandGetSingleContainer, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandSetContainerDestination, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandEnter, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandSendSupplyRequest, WITH_OWNER, "", nothing, 0))
        MARKED((CommandFlyForSupply, WITH_OWNER, "", nothing, 0))
        MARKED((CommandSetTransporterSupplyCenter, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandMoveToSupplyCenterForLoading, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterGetUnit, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandTransporterPutUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterPutUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterDropUnit, WITH_OWNER, "", nothing, 0))
        MARKED((CommandTransporterDropUnitToPoint, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoGetUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandTransporterSetAutoPutUnit, WITH_OWNER, "", nothing, integer, integer,
            integer, 0))
        MARKED((CommandUserNoParam0, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam1, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam2, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam3, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam4, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam5, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam6, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam7, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam8, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserNoParam9, WITH_OWNER, "", nothing, 0))
        MARKED((CommandUserObject0, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject1, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject2, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject3, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject4, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject5, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject6, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject7, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject8, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserObject9, WITH_OWNER, "", nothing, unit, 0))
        MARKED((CommandUserPoint0, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint1, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint2, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint3, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint4, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint5, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint6, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint7, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint8, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserPoint9, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((CommandUserLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserDoubleLine9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea0, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea1, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea2, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea3, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea4, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea5, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea6, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea7, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea8, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((CommandUserArea9, WITH_OWNER, "", nothing, integer, integer, integer, integer,
            integer, integer, 0))
        MARKED((BuildingTurnOnOff, WITH_OWNER, "", nothing, integer, 0))
        MARKED((BuildingSuperAttack, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingAutodestruction, WITH_OWNER, "", nothing, 0))
        MARKED((SoldBuilding, WITH_OWNER, "", nothing, 0))
        MARKED((BuildingCreateRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateSnow, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateRainStorm, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateMeteorRain, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingCreateWind, WITH_OWNER, "", nothing, integer, integer, integer, 0))
        MARKED((BuildingRemoveCloud, WITH_OWNER, "", nothing, integer, integer, integer, 0));
    NUMBERED(building);

    commanded->LS_007051c0(0);
    unit->LS_007051c0(1);
    scripted->LS_007051c0(2);
    kind_3->LS_007051c0(3);
    kind_4->LS_007051c0(4);
    kind_5->LS_007051c0(5);
    kind_6->LS_007051c0(6);
    kind_7->LS_007051c0(7);
    kind_8->LS_007051c0(8);
    kind_9->LS_007051c0(9);
    kind_10->LS_007051c0(10);
    units->LS_007051c0(11);
    campaign->LS_007051c0(12);
    player->LS_007051c0(13);
    mission->LS_007051c0(14);
    building->LS_007051c0(15);
    kind_16->LS_007051c0(16);

    add(unit);
    add(commanded);
    add(units);
    add(campaign);
    add(mission);
    add(player);
    add(kind_3);
    add(kind_4);
    add(kind_7);
    add(kind_10);
    add(scripted);
    add(kind_5);
    add(kind_6);
    add(kind_8);
    add(kind_9);
    add(building);
    add(kind_16);

    let_go(kind_16);
    let_go(kind_9);
    let_go(kind_8);
    let_go(kind_6);
    let_go(kind_5);
    let_go(scripted);
    let_go(kind_10);
    let_go(kind_7);
    let_go(kind_4);
    let_go(kind_3);
    let_go(building);
    let_go(commanded);
    let_go(object);
    let_go(game);
    let_go(player);
    let_go(mission);
    let_go(campaign);
    let_go(units);
    let_go(unit);
    let_go(any);
    let_go(nothing);
}
