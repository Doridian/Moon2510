// What a player's part in a level (PlayerPart, src/player.h) has in Lost
// Souls and hadn't, or not on its own, in the first game.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "mission.h"
#include "lists.h"
#include "race.h"

extern "C" int LSDAT_00a60fb0;          // set, and the messages 9 to 11 aren't said

void PlayerPart::LS_004c9a60(int amount)
{
    money += amount;
    statistics.money_by_reason[2] += amount;
    statistics.money_by_reason[0] += amount;
}

void PlayerPart::LS_004c9dd0()
{
    if (!player->research->best_entries[6].count)
        return;
    int i = -1;
    while (List<ByDestructor>::next_live(buildings, i)) {
        Building *building = (Building *)buildings->elements[i];
        if (building->FUN_00410c90())
            building->FUN_00411b10();
    }
    i = -1;
    while (List<Inline>::next_live(field_30, i)) {
        Building *building = (Building *)field_30->elements[i];
        if (building->FUN_00410c90())
            building->FUN_00411b10();
    }
    if (player->race == RACE_LC) {
        i = -1;
        while (List<Inline>::next_live(field_280, i)) {
            Building *building = (Building *)field_280->elements[i];
            if (building->FUN_00410c90())
                building->FUN_00411b10();
        }
    }
}

void PlayerPart::LS_004cbf20()
{
    int waiting = field_e0.count;
    for (int k = 0; k < waiting; )
        if (field_e0.elements[k].field_4-- <= 0) {
            if (voice) {
                int message = field_e0.elements[k].field_0;
                if ((message < 9 || message > 11 || !LSDAT_00a60fb0)
                    && !(level->mission->field_7c & 8))
                    FUN_006755b0(voice, message);
            }
            field_e0.remove_at(k);
            waiting--;
        } else {
            k++;
        }
}
