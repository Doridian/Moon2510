// The artefacts (Artefact): made at a tile, taken by the unit that
// comes there, and shown to one player or to all.
#include <windows.h>
#include "artefact.h"
#include "player.h"
#include "mesh.h"
#include "stream.h"
#include "serial.h"
#include "objectkind.h"
#include "unitvalues.h"

extern "C" Level *g_current_level;          // the current level
extern "C" int DAT_0074112c;            // artefactRespawnDivide

// Whether the saved game being read is of this version or later (src/setup.cpp)
extern "C" int __stdcall save_is_at_least(int major, int minor);

// An object made of an entry, for a player's part
extern "C" MapObject *__stdcall make_map_object(int entry, PlayerPart *part, int a);

Artefact *Artefact::construct()
{
    WatchingScenery::construct();
    set_vftable(this, &vftable);
    script_number = -1;
    message_kind = -1;
    only_seen_by = -1;
    field_7c = 0;
    calls_to_go = 30;
    return this;
}

Artefact *Artefact::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Artefact::own_read(Stream *stream)
{
    int result = WatchingScenery::own_read(stream);
    if (!result)
        return result;
    read_value(stream, script_number);
    read_value(stream, message_kind);
    read_value(stream, only_seen_by);
    read_value(stream, field_7c);
    read_value(stream, calls_to_go);
    return 1;
}

int Artefact::own_write(Stream *stream)
{
    int result = WatchingScenery::own_write(stream);
    if (!result)
        return result;
    write_value(stream, script_number);
    write_value(stream, message_kind);
    write_value(stream, only_seen_by);
    write_value(stream, field_7c);
    write_value(stream, calls_to_go);
    return 1;
}

int Artefact::own_tick(int bits)
{
    animation_frames[0]++;
    if (animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    return WatchingScenery::own_tick(bits);
}

// An artefact made at a tile, of the entry with an id
static __forceinline int make_artefact(int id, int x, int y, int layer, int number, int message,
                                       int player)
{
    Artefact *artefact = (Artefact *)make_map_object(id, 0, 1);
    if (!artefact)
        return 0;
    artefact->script_number = number;
    artefact->message_kind = message;
    artefact->only_seen_by = player;
    if (player != -1 && (player >= 16 || !g_players[player]))
        artefact->only_seen_by = -1;
    artefact->put_at_tile(x, y, layer, 0, 1);
    release(artefact);
    return 1;
}

// Taken, or not after all: ARTEFACT_TICKS is how long until another is there; 0 if it stays, -1 if it doesn't come back
__forceinline void Artefact::leave(int &taken)
{
    unsigned ticks = entry_values[ARTEFACT_TICKS];
    if (ticks != -1 && DAT_0074112c != -1) {
        if (!ticks) {
            taken = 0;
            return;
        }
        if (DAT_0074112c > 0)
            ticks /= DAT_0074112c;
        g_current_level->FUN_00568470(entry_id, position.tile_x(), position.tile_y(),
                                      position.layer(), script_number, message_kind, ticks);
    }
    leave_map(0);
}

// What it is by its kinds' bits, given to a unit: whether anything of it was of
// use, so that it's taken
__forceinline int Artefact::take(CActive *unit)
{
    int taken = 0;
    references++;
    if (entry_values[ARTEFACT_KINDS] & ARTEFACT_FOR_SCRIPT) {
        // Only by what stands where it is; then it stays held
        if (unit->position.tile_x() != position.tile_x() || unit->position.tile_y() != position.tile_y()
            || unit->position.layer() != position.layer())
            return 1;
        if (g_current_level->mission) {
            int player = unit->player_part()->player_number;
            Mission *mission = g_current_level->mission;
            taken = mission->FUN_005b54f0(script_number, player);
            if (taken) {
                if (message_kind == 1)
                    unit->say_message(0x13, 1);
                else if (message_kind == 2)
                    unit->say_message(0x14, 1);
            }
        }
    } else {
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_HIT_POINTS)
            taken = unit->FUN_004152f0();
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_TEMPERATURE)
            taken |= unit->FUN_00415310();
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_ELECTRONICS)
            taken |= unit->FUN_00415340();
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_SHIELD)
            taken |= unit->FUN_00415370();
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_AMMUNITION)
            taken |= unit->FUN_004154f0();
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_OTHER_AMMUNITION)
            taken |= unit->FUN_00415640();
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_NEW_SHIELD)
            taken |= unit->FUN_00415750(entry_values[ARTEFACT_AMOUNT]);
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_MONEY) {
            unit->player_part()->receive_money(entry_values[ARTEFACT_AMOUNT], 2);
            taken = 1;
        }
        if (entry_values[ARTEFACT_KINDS] & ARTEFACT_SHOWS_LAYER) {
            int layer = entry_values[ARTEFACT_AMOUNT];
            PlayerPart *part = unit->player_part();
            part->player->FUN_0046fbc0(part->level, layer);
            taken = 1;
        }
        if (taken)
            unit->say_message_at(0x12, &position, 0);
    }
    if (taken)
        leave(taken);
    release(this);
    return !taken;
}

int Artefact::FUN_00416710(CActive *unit)
{
    if (!unit || !IS_A(unit, OBJECT_ACTIVE))
        return 1;
    return take(unit);
}

void Artefact::own_set_seen_by_player(int slow)
{
    if (only_seen_by == -1)
        return;
    if (calls_to_go && !slow) {
        calls_to_go--;
        return;
    }
    if (only_seen_by < 16 && g_players[only_seen_by]) {
        calls_to_go = 30;
        if ((field_7c & g_sight_shown_bit) && !(seen_by & g_sight_shown_bit))
        {
            show_on_tiles(0);
            field_7c = seen_by;
            seen_by = g_players[only_seen_by]->friends | g_players[only_seen_by]->lent_views;
        } else {
            field_7c = seen_by;
            seen_by = g_players[only_seen_by]->friends | g_players[only_seen_by]->lent_views;
        }
    }
}

int Artefact::own_is_seen_by(WORD players)
{
    if (only_seen_by != -1)
        return (field_7c | seen_by) & players;
    return seen_by & players;
}

int Artefact::FUN_00416a30(WORD players)
{
    return (WORD)(seen_by & players) == players;
}

WORD Artefact::own_players_seeing()
{
    if (only_seen_by != -1)
        return field_7c | seen_by;
    return seen_by;
}

// The players it's shown to are told, if it's for all
void Artefact::own_seen_by_more(WORD players)
{
    if (only_seen_by != -1) {
        if ((g_sight_shown_bit & players) && !(field_7c & players)) {
            seen_by |= players;
            show_on_tiles(1);
        } else
            seen_by |= players;
        return;
    }
    if (g_sight_shown_bit & players) {
        seen_by |= players;
        show_on_tiles(1);
    } else
        seen_by |= players;
    int level = level_index(g_current_level);
    for (int i = 0; i < 16; i++)
        if ((players & 1 << i) && g_players[i]
            && g_players[i]->part_in(level)) {
            Player *player = g_players[i];
            player->part_in(level)->say_at(0x11, &position, 0);
        }
}
