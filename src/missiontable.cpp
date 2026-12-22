// The table at 0x9d0918 (src/mission.h): its elements' constructor,
// destructors and assignment, and its array's SetSize and destructor. And the
// state beside it: the campaign's script let go of, what ends a mission.
#include <windows.h>
#include <string.h>
#include "mission.h"
#include "setsize.h"
#include "script.h"

void Class_0073aa4c::FUN_00573000(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

Class_0073aa4c *Class_0073aa4c::FUN_00573360(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        destruct_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

TableEntry *TableEntry::FUN_00573410()
{
    start(field_0);
    start(field_4);
    start(field_8);
    return this;
}

void TableEntry::FUN_00573450()
{
    end(field_8);
    end(field_4);
    end(field_0);
}

TableEntry *TableEntry::FUN_005734b0(unsigned flags)
{
    end(field_8);
    end(field_4);
    end(field_0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

TableEntry *TableEntry::FUN_00573530(const TableEntry *other)
{
    field_0.ref(&other->field_0);
    field_4.ref(&other->field_4);
    field_8.ref(&other->field_8);
    field_c = other->field_c;
    field_10 = other->field_10;
    field_14 = other->field_14;
    field_18 = other->field_18;
    field_1c = other->field_1c;
    int i;
    for (i = 0; i < 3; i++)
        field_20[i] = other->field_20[i];
    for (i = 0; i < 4; i++)
        field_20[3 + i] = other->field_20[3 + i];
    return this;
}

// --- the state beside it --------------------------------------------------------

extern "C" int DAT_007497ec;            // the mission chosen; -1 for none
extern "C" int DAT_009d08d4;
extern "C" int DAT_009d08d8;            // with DAT_009d08dc, the mission ended
extern "C" int DAT_009d08dc;
extern "C" int DAT_009d0908;            // the levels that take part, a bit each
// Only in Lost Souls
extern "C" int LSDAT_009f1af0;
extern "C" int LSDAT_009f1b08;
extern "C" int LSDAT_009f1b1c;

extern "C" void FUN_00624350();
extern "C" void FUN_00465870();

// The table emptied: MFC's RemoveAll
static __forceinline void empty_table()
{
    if (DAT_009d0918.field_4) {
        TableEntry *entry = DAT_009d0918.field_4;
        for (int count = DAT_009d0918.field_8; count; count--, entry++)
            entry->FUN_00573450();
        FUN_0071e2bc(DAT_009d0918.field_4);
        DAT_009d0918.field_4 = 0;
    }
    DAT_009d0918.field_8 = DAT_009d0918.field_c = 0;
}

Type_00570bc0 *Type_00570bc0::FUN_00570bc0()
{
    DAT_009d0944 = 0;
    DAT_009d0908 = 0xf;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    DAT_009d08d4 = 0;
    empty_table();
    LSDAT_009f1af0 = 0;
    LSDAT_009f1b08 = 0;
    LSDAT_009f1b1c = 0;
    FUN_00624350();
    return this;
}

void Type_00570bc0::FUN_00570c50()
{
    LSDAT_009f1af0 = 0;
    LSDAT_009f1b08 = 0;
    LSDAT_009f1b1c = 0;
}

extern "C" int FUN_00571090()
{
    DAT_009d0918.FUN_00573000(0, -1, 1);
    Type_006ce670 *script = DAT_009d0944;
    if (script) {
        script->FUN_006ce200();
        FUN_0071e2bc(script);
        DAT_009d0944 = 0;
    }
    DAT_009d0908 = 0xf;
    DAT_009d08dc = 0;
    DAT_009d08d8 = 0;
    empty_table();
    LSDAT_009f1af0 = 0;
    LSDAT_009f1b08 = 0;
    LSDAT_009f1b1c = 0;
    FUN_00624350();
    return 1;
}

extern "C" void FUN_005715a0()
{
    if (DAT_009d08d4) {
        DAT_009d08d4 = 0;
        FUN_00465870();
    }
}

extern "C" void FUN_005722f0()
{
    DAT_009d08dc = 1;
    DAT_009d08d8 = 0;
}

extern "C" void FUN_00572310()
{
    DAT_009d08dc = 1;
    DAT_009d08d8 = 1;
}

extern "C" void __stdcall FUN_00572320(int mission)
{
    LSDAT_009f1af0 = 0;
    DAT_007497ec = mission;
}

extern "C" unsigned __stdcall FUN_005729e0(int level)
{
    return DAT_009d0908 & 1 << level;
}
