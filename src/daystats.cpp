// The array of what the parts have made of their days (src/daystats.h) let
// go of
#include <windows.h>
#include "arrays.h"
#include "daystats.h"

static __forceinline void destruct_elements(PartStatistics *elements, int count)
{
    for (; count; count--, elements++) {
        elements->player_name.release();
        elements->player_name.buffer = 0;
    }
}

PartStatisticsArrayBase *PartStatisticsArrayBase::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}
