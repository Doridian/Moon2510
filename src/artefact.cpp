// The artefacts (Class_0072bcf8): made at a tile, taken by the unit that
// comes there, and shown to one player or to all.
#include <windows.h>
#include "artefact.h"
#include "player.h"
#include "mesh.h"
#include "stream.h"
#include "serial.h"
#include "objectkind.h"

extern "C" Level *g_current_level;          // the current level
extern "C" int DAT_0074112c;            // artefactRespawnDivide

// Whether the saved game being read is of this version or later (src/setup.cpp)
extern "C" int __stdcall save_is_at_least(int major, int minor);

// An object made of an entry, for a player's part
extern "C" MapObject *__stdcall make_map_object(int entry, PlayerPart *part, int a);

Class_0072bcf8 *Class_0072bcf8::construct()
{
    Class_00737df8::construct();
    set_vftable(this, &vftable);
    field_70 = -1;
    field_74 = -1;
    field_78 = -1;
    field_7c = 0;
    field_7e = 30;
    return this;
}

Class_0072bcf8 *Class_0072bcf8::FUN_00416410(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0072bcf8::FUN_00416440(Stream *stream)
{
    int result = FUN_0054fb50(stream);
    if (!result)
        return result;
    read_value(stream, field_70);
    read_value(stream, field_74);
    read_value(stream, field_78);
    read_value(stream, field_7c);
    read_value(stream, field_7e);
    return 1;
}

int Class_0072bcf8::FUN_004164f0(Stream *stream)
{
    int result = FUN_0054fb90(stream);
    if (!result)
        return result;
    write_value(stream, field_70);
    write_value(stream, field_74);
    write_value(stream, field_78);
    write_value(stream, field_7c);
    write_value(stream, field_7e);
    return 1;
}

int Class_0072bcf8::FUN_00416590(int a)
{
    animation_frames[0]++;
    if (animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    return FUN_0054fdb0(a);
}

// An artefact made at a tile, of the entry with an id
static __forceinline int make_artefact(int id, int x, int y, int layer, int number, int message,
                                       int player)
{
    Class_0072bcf8 *artefact = (Class_0072bcf8 *)make_map_object(id, 0, 1);
    if (!artefact)
        return 0;
    artefact->field_70 = number;
    artefact->field_74 = message;
    artefact->field_78 = player;
    if (player != -1 && (player >= 16 || !g_players[player]))
        artefact->field_78 = -1;
    artefact->FUN_0049bd80(x, y, layer, 0, 1);
    release(artefact);
    return 1;
}

// Taken, or not after all: its entry's value +0x68 is the ticks until another
// is there; 0 if it stays, -1 if it doesn't come back
__forceinline void Class_0072bcf8::leave(int &taken)
{
    unsigned ticks = entry_values[0x68 / 4];
    if (ticks != -1 && DAT_0074112c != -1) {
        if (!ticks) {
            taken = 0;
            return;
        }
        if (DAT_0074112c > 0)
            ticks /= DAT_0074112c;
        g_current_level->FUN_00568470(entry_id, position.tile_x(), position.tile_y(),
                                      position.layer(), field_70, field_74, ticks);
    }
    FUN_00476a20(0);
}

// Its entry's value +0x60, by bit: 0 to 6 give hit points, temperature,
// electronics, shield and ammunition, 5 for the other weapons, and a shield
// (+0x64); 7 money, so much; 8 shows the player a layer; 15 tells the
// mission's script, which says whether it's taken
__forceinline int Class_0072bcf8::take(CActive *unit)
{
    int taken = 0;
    references++;
    if (entry_values[0x60 / 4] & 0x8000) {
        // Only by what stands where it is; then it stays held
        if (unit->position.tile_x() != position.tile_x() || unit->position.tile_y() != position.tile_y()
            || unit->position.layer() != position.layer())
            return 1;
        if (g_current_level->mission) {
            int player = unit->player_part()->player_number;
            Mission *mission = g_current_level->mission;
            taken = mission->FUN_005b54f0(field_70, player);
            if (taken) {
                if (field_74 == 1)
                    unit->FUN_004107b0(0x13, 1);
                else if (field_74 == 2)
                    unit->FUN_004107b0(0x14, 1);
            }
        }
    } else {
        if (entry_values[0x60 / 4] & 1)
            taken = unit->FUN_004152f0();
        if (entry_values[0x60 / 4] & 2)
            taken |= unit->FUN_00415310();
        if (entry_values[0x60 / 4] & 4)
            taken |= unit->FUN_00415340();
        if (entry_values[0x60 / 4] & 8)
            taken |= unit->FUN_00415370();
        if (entry_values[0x60 / 4] & 0x10)
            taken |= unit->FUN_004154f0();
        if (entry_values[0x60 / 4] & 0x20)
            taken |= unit->FUN_00415640();
        if (entry_values[0x60 / 4] & 0x40)
            taken |= unit->FUN_00415750(entry_values[0x64 / 4]);
        if (entry_values[0x60 / 4] & 0x80) {
            unit->player_part()->FUN_004c9090(entry_values[0x64 / 4], 2);
            taken = 1;
        }
        if (entry_values[0x60 / 4] & 0x100) {
            int layer = entry_values[0x64 / 4];
            PlayerPart *part = unit->player_part();
            part->player->FUN_0046fbc0(part->level, layer);
            taken = 1;
        }
        if (taken)
            unit->FUN_004107d0(0x12, &position, 0);
    }
    if (taken)
        leave(taken);
    release(this);
    return !taken;
}

int Class_0072bcf8::FUN_00416710(CActive *unit)
{
    if (!unit || (unit->class_bits() & OBJECT_ACTIVE) != OBJECT_ACTIVE)
        return 1;
    return take(unit);
}

void Class_0072bcf8::FUN_00416930(int a)
{
    if (field_78 == -1)
        return;
    if (field_7e && !a) {
        field_7e--;
        return;
    }
    if (field_78 < 16 && g_players[field_78]) {
        field_7e = 30;
        if ((field_7c & DAT_0078b094) && !(seen_by & DAT_0078b094))
        {
            FUN_00547ac0_s318(0);
            field_7c = seen_by;
            seen_by = g_players[field_78]->field_42 | g_players[field_78]->field_3e;
        } else {
            field_7c = seen_by;
            seen_by = g_players[field_78]->field_42 | g_players[field_78]->field_3e;
        }
    }
}

int Class_0072bcf8::FUN_004169e0(WORD players)
{
    if (field_78 != -1)
        return (field_7c | seen_by) & players;
    return seen_by & players;
}

int Class_0072bcf8::FUN_00416a30(WORD players)
{
    return (WORD)(seen_by & players) == players;
}

WORD Class_0072bcf8::FUN_00416a50()
{
    if (field_78 != -1)
        return field_7c | seen_by;
    return seen_by;
}

// The players it's shown to are told, if it's for all
void Class_0072bcf8::FUN_00416a70(WORD players)
{
    if (field_78 != -1) {
        if ((DAT_0078b094 & players) && !(field_7c & players)) {
            seen_by |= players;
            FUN_00547ac0_s318(1);
        } else
            seen_by |= players;
        return;
    }
    if (DAT_0078b094 & players) {
        seen_by |= players;
        FUN_00547ac0_s318(1);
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
