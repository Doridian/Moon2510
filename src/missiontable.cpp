// The table at 0x9d0918 (src/mission.h): its elements' constructor,
// destructors and assignment, and its array's SetSize and destructor.
#include <windows.h>
#include <string.h>
#include "mission.h"
#include "setsize.h"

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
