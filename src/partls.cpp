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

extern "C" int g_speaks_fewer_messages;  // set, and the messages 9 to 11 aren't said

void PlayerPart::find_money(int amount)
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
        if (building->find_better_shield())
            building->buy_better_shield();
    }
    i = -1;
    while (List<Inline>::next_live(carried_buildings, i)) {
        Building *building = (Building *)carried_buildings->elements[i];
        if (building->find_better_shield())
            building->buy_better_shield();
    }
    if (player->race == RACE_LC) {
        i = -1;
        while (List<Inline>::next_live(field_280, i)) {
            Building *building = (Building *)field_280->elements[i];
            if (building->find_better_shield())
                building->buy_better_shield();
        }
    }
}

void PlayerPart::LS_004cbf20()
{
    int waiting = waiting_messages.count;
    for (int k = 0; k < waiting; )
        if (waiting_messages.elements[k].field_4-- <= 0) {
            if (voice) {
                int message = waiting_messages.elements[k].field_0;
                if ((message < 9 || message > 11 || !g_speaks_fewer_messages)
                    && !(level->mission->mission_flags & 8))
                    say_part_message(voice, message);
            }
            waiting_messages.remove_at(k);
            waiting--;
        } else {
            k++;
        }
}
