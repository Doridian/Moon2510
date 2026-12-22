// What a player's part in a level (Class_00733b90, src/player.h) has in Lost
// Souls and hadn't, or not on its own, in the first game.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "mission.h"
#include "lists.h"

extern "C" int LSDAT_00a60fb0;          // set, and the messages 9 to 11 aren't said

void Class_00733b90::LS_004c8b80(Class_0073a940 *level, BYTE kind)
{
    field_c = level;
    field_10 = level_index(level);
    field_24 = kind;
}

void Class_00733b90::LS_004c9a60(int amount)
{
    field_48 += amount;
    field_134.field_0[2] += amount;
    field_134.field_0[0] += amount;
}

void Class_00733b90::LS_004c9dd0()
{
    if (!field_8->field_58->field_1b4[6].field_8)
        return;
    int i = -1;
    while (List<ByDestructor>::next_live(field_2c, i)) {
        Class_0072c744 *building = (Class_0072c744 *)field_2c->field_4[i];
        if (building->FUN_00410c90())
            building->FUN_00411b10();
    }
    i = -1;
    while (List<Inline>::next_live(field_30, i)) {
        Class_0072c744 *building = (Class_0072c744 *)field_30->field_4[i];
        if (building->FUN_00410c90())
            building->FUN_00411b10();
    }
    if (field_8->field_2c == 3) {
        i = -1;
        while (List<Inline>::next_live(field_280, i)) {
            Class_0072c744 *building = (Class_0072c744 *)field_280->field_4[i];
            if (building->FUN_00410c90())
                building->FUN_00411b10();
        }
    }
}

void Class_00733b90::LS_004cbf20()
{
    int waiting = field_e0.field_8;
    for (int k = 0; k < waiting; )
        if (field_e0.field_4[k].field_4-- <= 0) {
            if (field_d8) {
                int message = field_e0.field_4[k].field_0;
                if ((message < 9 || message > 11 || !LSDAT_00a60fb0)
                    && !(field_c->field_20->field_7c & 8))
                    FUN_006755b0(field_d8, message);
            }
            field_e0.remove_at(k);
            waiting--;
        } else {
            k++;
        }
}

extern "C" int __stdcall LS_004cc3f0(Class_0072b6fc *unit)
{
    if (!(unit->FUN_00546c40_s294() & 1) && (unit->FUN_00404110() & 0x8c00101) != 0x8c00101)
        return 0;
    return FUN_004cba20(unit);
}
